/* SPDX-License-Identifier: BSD-3-Clause */
#include "openblink/protocol.h"

#include <string.h>

enum {
  COMMAND_HEADER_SIZE = 2,
  DATA_HEADER_SIZE = 6,
  PROGRAM_HEADER_SIZE = 8,
  RESET_SLOT_SIZE = 3,
};

static uint16_t read_le16(const uint8_t *bytes)
{
  return (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
}

static int valid_slot(uint8_t slot)
{
  return slot == 1 || slot == 2;
}

uint16_t openblink_crc16(const uint8_t *bytes, size_t length)
{
  uint16_t crc = 0xffff;
  for (size_t i = 0; i < length; i++) {
    crc ^= bytes[i];
    for (unsigned bit = 0; bit < 8; bit++) {
      crc = (uint16_t)((crc >> 1) ^ ((crc & 1u) ? 0xd175u : 0u));
    }
  }
  return crc;
}

void openblink_decoder_init(struct openblink_decoder *decoder, uint8_t *storage,
                            size_t capacity)
{
  if (capacity > OPENBLINK_V1_MAX_PROGRAM_SIZE) {
    capacity = OPENBLINK_V1_MAX_PROGRAM_SIZE;
  }
  *decoder = (struct openblink_decoder){
    .storage = storage,
    .capacity = storage ? capacity : 0,
  };
}

uint64_t openblink_decoder_generation(const struct openblink_decoder *decoder)
{
  return decoder->generation;
}

void openblink_decoder_abort(struct openblink_decoder *decoder, uint64_t generation)
{
  if (generation == decoder->generation) {
    decoder->staged = 0;
    decoder->generation++;
  }
}

static struct openblink_frame discard(struct openblink_decoder *decoder,
                                       enum openblink_frame_status status)
{
  decoder->staged = 0;
  return (struct openblink_frame){.status = status};
}

static struct openblink_frame receive_data(struct openblink_decoder *decoder,
                                           const uint8_t *frame, size_t length)
{
  if (length < DATA_HEADER_SIZE) {
    return discard(decoder, OPENBLINK_FRAME_ERR_LENGTH);
  }
  size_t offset = read_le16(frame + 2);
  size_t size = read_le16(frame + 4);
  if (size == 0 || size != length - DATA_HEADER_SIZE) {
    return discard(decoder, OPENBLINK_FRAME_ERR_LENGTH);
  }
  if (offset > decoder->capacity || size > decoder->capacity - offset) {
    return discard(decoder, OPENBLINK_FRAME_ERR_RANGE);
  }
  if (offset != decoder->staged) {
    return discard(decoder, OPENBLINK_FRAME_ERR_OFFSET);
  }
  memcpy(decoder->storage + offset, frame + DATA_HEADER_SIZE, size);
  decoder->staged += size;
  return (struct openblink_frame){.status = OPENBLINK_FRAME_DATA};
}

static struct openblink_frame receive_program(struct openblink_decoder *decoder,
                                              const uint8_t *frame, size_t length)
{
  if (length != PROGRAM_HEADER_SIZE) {
    return discard(decoder, OPENBLINK_FRAME_ERR_LENGTH);
  }
  size_t total = read_le16(frame + 2);
  uint16_t crc = read_le16(frame + 4);
  uint8_t slot = frame[6];
  if (total == 0 || total > decoder->capacity) {
    return discard(decoder, OPENBLINK_FRAME_ERR_RANGE);
  }
  if (total != decoder->staged) {
    return discard(decoder, OPENBLINK_FRAME_ERR_TOTAL);
  }
  if (!valid_slot(slot)) {
    return discard(decoder, OPENBLINK_FRAME_ERR_SLOT);
  }
  if (crc != openblink_crc16(decoder->storage, total)) {
    return discard(decoder, OPENBLINK_FRAME_ERR_CRC);
  }
  decoder->staged = 0;
  return (struct openblink_frame){
    .status = OPENBLINK_FRAME_PROGRAM, .program = decoder->storage,
    .length = total, .slot = slot,
  };
}

struct openblink_frame openblink_decoder_receive(struct openblink_decoder *decoder,
                                                 uint64_t generation,
                                                 const uint8_t *frame, size_t length)
{
  if (generation != decoder->generation) {
    return (struct openblink_frame){.status = OPENBLINK_FRAME_ERR_STALE};
  }
  if (!frame || length < COMMAND_HEADER_SIZE) {
    return discard(decoder, OPENBLINK_FRAME_ERR_LENGTH);
  }
  if (frame[0] != OPENBLINK_V1) {
    return discard(decoder, OPENBLINK_FRAME_ERR_VERSION);
  }
  switch (frame[1]) {
    case 'D':
      return receive_data(decoder, frame, length);
    case 'P':
      return receive_program(decoder, frame, length);
    case 'L':
      return discard(decoder, length == COMMAND_HEADER_SIZE
                                ? OPENBLINK_FRAME_RELOAD : OPENBLINK_FRAME_ERR_LENGTH);
    case 'R': {
      if (length == COMMAND_HEADER_SIZE) {
        return discard(decoder, OPENBLINK_FRAME_RESET);
      }
      if (length != RESET_SLOT_SIZE) {
        return discard(decoder, OPENBLINK_FRAME_ERR_LENGTH);
      }
      if (!valid_slot(frame[2])) {
        return discard(decoder, OPENBLINK_FRAME_ERR_SLOT);
      }
      struct openblink_frame result = discard(decoder, OPENBLINK_FRAME_RESET);
      result.slot = frame[2];
      return result;
    }
    default:
      return discard(decoder, OPENBLINK_FRAME_ERR_COMMAND);
  }
}
