/* SPDX-License-Identifier: BSD-3-Clause */
#include "openblink/openblink.h"
#include "openblink_internal.h"

#include <string.h>

enum { RITE_HEADER_SIZE = 20 };

struct openblink_core {
  int initialized;
  struct openblink_port_ops ops;
  void *user;
  uint32_t storage_ids[2];
  struct openblink_decoder decoder;
};

static struct openblink_core core;

const struct openblink_port_ops *openblink_core_port(void **user)
{
  *user = core.user;
  return core.initialized ? &core.ops : NULL;
}

enum openblink_status openblink_init(const struct openblink_config *cfg)
{
  if (core.initialized) {
    return OPENBLINK_ALREADY_INITIALIZED;
  }
  if (!cfg || !cfg->ops || !cfg->staging ||
      cfg->staging_capacity < RITE_HEADER_SIZE ||
      cfg->staging_capacity > OPENBLINK_V1_MAX_PROGRAM_SIZE ||
      cfg->storage_ids[0] == cfg->storage_ids[1]) {
    return OPENBLINK_INVALID_ARGUMENT;
  }
  const struct openblink_port_ops *ops = cfg->ops;
  if (!ops->storage_read || !ops->storage_write || !ops->storage_length ||
      !ops->storage_delete || !ops->default_bytecode || !ops->send_response ||
      ((ops->lock == NULL) != (ops->unlock == NULL))) {
    return OPENBLINK_INVALID_ARGUMENT;
  }
  core.ops = *ops;
  core.user = cfg->user;
  memcpy(core.storage_ids, cfg->storage_ids, sizeof(core.storage_ids));
  openblink_decoder_init(&core.decoder, cfg->staging, cfg->staging_capacity);
  core.initialized = 1;
  return OPENBLINK_OK;
}

void openblink_deinit(void)
{
  core = (struct openblink_core){0};
}

static enum openblink_status check_slot(uint8_t slot)
{
  if (!core.initialized) {
    return OPENBLINK_NOT_INITIALIZED;
  }
  return slot == 1 || slot == 2 ? OPENBLINK_OK : OPENBLINK_INVALID_ARGUMENT;
}

static enum openblink_status check_bytecode(const uint8_t *data, size_t length)
{
  if (length < RITE_HEADER_SIZE || length > core.decoder.capacity) {
    return OPENBLINK_SIZE_ERROR;
  }
  if (!data) {
    return OPENBLINK_INVALID_BYTECODE;
  }
  if (memcmp(data, "RITE0300", 8) == 0) {
    return OPENBLINK_LEGACY_BYTECODE;
  }
  if (memcmp(data, "RITE0400", 8) != 0) {
    return OPENBLINK_INVALID_BYTECODE;
  }
  uint32_t declared = ((uint32_t)data[8] << 24) | ((uint32_t)data[9] << 16) |
                      ((uint32_t)data[10] << 8) | data[11];
  return declared == length ? OPENBLINK_OK : OPENBLINK_INVALID_BYTECODE;
}

static enum openblink_status load_stored(uint32_t id, uint8_t *buffer, size_t capacity,
                                        size_t *length)
{
  size_t size = 0;
  enum openblink_status status = core.ops.storage_length(core.user, id, &size);
  if (status != OPENBLINK_OK) {
    return status;
  }
  if (size < RITE_HEADER_SIZE || size > core.decoder.capacity || size > capacity) {
    return OPENBLINK_SIZE_ERROR;
  }
  size_t count = 0;
  status = core.ops.storage_read(core.user, id, buffer, size, &count);
  if (status != OPENBLINK_OK) {
    return status;
  }
  if (count != size) {
    return OPENBLINK_IO_ERROR;
  }
  status = check_bytecode(buffer, size);
  if (status == OPENBLINK_OK) {
    *length = size;
  }
  return status;
}

enum openblink_status openblink_slot_load(uint8_t slot, uint8_t *buffer,
                                         size_t capacity, size_t *length,
                                         enum openblink_status *stored_status)
{
  if (!length) {
    return OPENBLINK_INVALID_ARGUMENT;
  }
  *length = 0;
  enum openblink_status status = check_slot(slot);
  if (status != OPENBLINK_OK || !buffer) {
    return status != OPENBLINK_OK ? status : OPENBLINK_INVALID_ARGUMENT;
  }
  status = load_stored(core.storage_ids[slot - 1], buffer, capacity, length);
  if (stored_status) {
    *stored_status = status;
  }
  if (status == OPENBLINK_OK) {
    return status;
  }

  const uint8_t *factory = NULL;
  size_t size = 0;
  enum openblink_status fallback = core.ops.default_bytecode(core.user, slot, &factory, &size);
  if (fallback != OPENBLINK_OK) {
    return fallback == OPENBLINK_NOT_FOUND ? status : fallback;
  }
  if (size > capacity) {
    return OPENBLINK_SIZE_ERROR;
  }
  fallback = check_bytecode(factory, size);
  if (fallback != OPENBLINK_OK) {
    return fallback;
  }
  memmove(buffer, factory, size);
  *length = size;
  return OPENBLINK_FACTORY_DEFAULT;
}

enum openblink_status openblink_slot_store(uint8_t slot, const uint8_t *data,
                                           size_t length)
{
  enum openblink_status status = check_slot(slot);
  if (status != OPENBLINK_OK) {
    return status;
  }
  status = check_bytecode(data, length);
  if (status != OPENBLINK_OK) {
    return status;
  }
  size_t count = 0;
  status = core.ops.storage_write(core.user, core.storage_ids[slot - 1], data, length, &count);
  return status == OPENBLINK_OK && count != length ? OPENBLINK_IO_ERROR : status;
}

enum openblink_status openblink_slot_delete(uint8_t slot)
{
  enum openblink_status status = check_slot(slot);
  return status == OPENBLINK_OK
             ? core.ops.storage_delete(core.user, core.storage_ids[slot - 1]) : status;
}

uint64_t openblink_generation(void)
{
  return openblink_decoder_generation(&core.decoder);
}

void openblink_abort(uint64_t generation)
{
  if (core.initialized) {
    openblink_decoder_abort(&core.decoder, generation);
  }
}

static const char *program_error(enum openblink_frame_status status)
{
  switch (status) {
    case OPENBLINK_FRAME_ERR_LENGTH:
      return "ERROR: Blink size mismatch";
    case OPENBLINK_FRAME_ERR_VERSION:
      return "ERROR: Blink version mismatch";
    case OPENBLINK_FRAME_ERR_RANGE:
      return "ERROR: Size exceeds buffer limits";
    case OPENBLINK_FRAME_ERR_CRC:
      return "ERROR: CRC mismatch";
    default:
      return "ERROR: Blink program error";
  }
}

enum openblink_status openblink_receive(uint64_t generation, const uint8_t *frame,
                                       size_t length, enum openblink_frame_status *frame_status)
{
  if (!core.initialized) {
    return OPENBLINK_NOT_INITIALIZED;
  }
  struct openblink_frame decoded = openblink_decoder_receive(&core.decoder, generation,
                                                              frame, length);
  if (frame_status) {
    *frame_status = decoded.status;
  }
  switch (decoded.status) {
    case OPENBLINK_FRAME_DATA:
    case OPENBLINK_FRAME_RELOAD:
    case OPENBLINK_FRAME_RESET:
      return OPENBLINK_OK;
    case OPENBLINK_FRAME_ERR_STALE:
      return OPENBLINK_INVALID_FRAME;
    case OPENBLINK_FRAME_PROGRAM: {
      enum openblink_status status = openblink_slot_store(decoded.slot, decoded.program,
                                                         decoded.length);
      const char *response = status == OPENBLINK_OK || status == OPENBLINK_UNCHANGED
                                 ? (decoded.slot == 1 ? "OK slot:1" : "OK slot:2")
                                 : "ERROR: Blink program error";
      core.ops.send_response(core.user, response, strlen(response));
      return status;
    }
    default:
      if (frame && length >= 2 && frame[1] == 'P') {
        const char *response = program_error(decoded.status);
        core.ops.send_response(core.user, response, strlen(response));
      }
      return OPENBLINK_INVALID_FRAME;
  }
}
