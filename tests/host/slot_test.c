/* SPDX-License-Identifier: BSD-3-Clause */
#include "openblink/openblink.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);             \
      exit(EXIT_FAILURE);                                                      \
    }                                                                          \
  } while (0)

enum { SLOT1_ID = 42, SLOT2_ID = 735, IMAGE_SIZE = 21 };
static const uint8_t version4[IMAGE_SIZE] = "RITE0400\x00\x00\x00\x15" "MATZ0000a";
static const uint8_t factory[IMAGE_SIZE] = "RITE0400\x00\x00\x00\x15" "MATZ0000f";
static const uint8_t version3[IMAGE_SIZE] = "RITE0300\x00\x00\x00\x15" "MATZ0000a";
static const uint8_t bad_size[IMAGE_SIZE] = "RITE0400\x00\x00\x01\x15" "MATZ0000a";
static uint8_t staging[64];

struct fake_port {
  const uint8_t *stored_data;
  size_t stored_length;
  size_t read_length;
  size_t written_length;
  enum openblink_status length_status;
  enum openblink_status read_status;
  enum openblink_status write_status;
  const uint8_t *factory_data;
  unsigned writes;
  unsigned reads;
  unsigned deletes;
  unsigned responses;
  uint32_t last_id;
  uint8_t factory_slot;
  char response[48];
  size_t response_length;
};

static enum openblink_status fake_length(void *user, uint32_t id, size_t *length)
{
  struct fake_port *port = user;
  port->last_id = id;
  *length = port->stored_length;
  return port->length_status;
}

static enum openblink_status fake_read(void *user, uint32_t id, uint8_t *data,
                                     size_t capacity, size_t *count)
{
  struct fake_port *port = user;
  port->last_id = id;
  port->reads++;
  *count = port->read_length;
  if (port->read_status == OPENBLINK_OK && port->stored_data) {
    CHECK(capacity == IMAGE_SIZE);
    memcpy(data, port->stored_data, capacity);
  }
  return port->read_status;
}

static enum openblink_status fake_write(void *user, uint32_t id, const uint8_t *data,
                                      size_t length, size_t *count)
{
  struct fake_port *port = user;
  port->last_id = id;
  port->writes++;
  CHECK(length == sizeof(version4) && memcmp(data, version4, length) == 0);
  *count = port->written_length;
  return port->write_status;
}

static enum openblink_status fake_delete(void *user, uint32_t id)
{
  struct fake_port *port = user;
  port->last_id = id;
  port->deletes++;
  return OPENBLINK_OK;
}

static enum openblink_status fake_default(void *user, uint8_t slot,
                                        const uint8_t **data, size_t *length)
{
  struct fake_port *port = user;
  port->factory_slot = slot;
  *data = port->factory_data;
  *length = IMAGE_SIZE;
  return *data ? OPENBLINK_OK : OPENBLINK_NOT_FOUND;
}

static void fake_response(void *user, const char *text, size_t length)
{
  struct fake_port *port = user;
  CHECK(length < sizeof(port->response));
  memcpy(port->response, text, length);
  port->response_length = length;
  port->responses++;
}

static struct openblink_port_ops ops(void)
{
  return (struct openblink_port_ops){
    .storage_read = fake_read, .storage_write = fake_write,
    .storage_length = fake_length, .storage_delete = fake_delete,
    .default_bytecode = fake_default, .send_response = fake_response,
  };
}

static struct openblink_config config(struct fake_port *port, const struct openblink_port_ops *ops)
{
  return (struct openblink_config){
    .ops = ops, .user = port, .staging = staging,
    .staging_capacity = sizeof(staging), .storage_ids = {SLOT1_ID, SLOT2_ID},
  };
}

static void init(struct fake_port *port)
{
  struct openblink_port_ops callbacks = ops();
  struct openblink_config cfg = config(port, &callbacks);
  CHECK(openblink_init(&cfg) == OPENBLINK_OK);
}

static void test_init(void)
{
  struct fake_port port = {0};
  struct openblink_port_ops callbacks = ops();
  struct openblink_config cfg = config(&port, &callbacks);
  CHECK(openblink_slot_delete(1) == OPENBLINK_NOT_INITIALIZED);
  CHECK(openblink_receive(0, NULL, 0, NULL) == OPENBLINK_NOT_INITIALIZED);
  CHECK(openblink_init(NULL) == OPENBLINK_INVALID_ARGUMENT);
  cfg.storage_ids[1] = SLOT1_ID;
  CHECK(openblink_init(&cfg) == OPENBLINK_INVALID_ARGUMENT);
  cfg.storage_ids[1] = SLOT2_ID;
  cfg.staging_capacity = 19;
  CHECK(openblink_init(&cfg) == OPENBLINK_INVALID_ARGUMENT);
  cfg.staging_capacity = sizeof(staging);
  callbacks.storage_read = NULL;
  CHECK(openblink_init(&cfg) == OPENBLINK_INVALID_ARGUMENT);
  callbacks.storage_read = fake_read;
  CHECK(openblink_init(&cfg) == OPENBLINK_OK);
  CHECK(openblink_init(&cfg) == OPENBLINK_ALREADY_INITIALIZED);
  CHECK(openblink_slot_delete(0) == OPENBLINK_INVALID_ARGUMENT);
  CHECK(openblink_slot_delete(2) == OPENBLINK_OK);
  CHECK(port.deletes == 1 && port.last_id == SLOT2_ID);
  openblink_deinit();
}

static void test_load(void)
{
  uint8_t buffer[IMAGE_SIZE];
  size_t length;
  enum openblink_status stored;
  struct fake_port port = {
    .stored_data = version4, .stored_length = IMAGE_SIZE, .read_length = IMAGE_SIZE,
    .factory_data = factory,
  };
  init(&port);
  CHECK(openblink_slot_load(1, buffer, sizeof(buffer), &length, &stored) == OPENBLINK_OK);
  CHECK(port.last_id == SLOT1_ID && port.factory_slot == 0 && stored == OPENBLINK_OK);
  CHECK(length == IMAGE_SIZE && memcmp(buffer, version4, length) == 0);

  static const struct {
    const uint8_t *data;
    size_t stored_length;
    size_t read_length;
    enum openblink_status length_status;
    enum openblink_status read_status;
    enum openblink_status expected;
  } cases[] = {
    {version3, IMAGE_SIZE, IMAGE_SIZE, OPENBLINK_OK, OPENBLINK_OK, OPENBLINK_LEGACY_BYTECODE},
    {bad_size, IMAGE_SIZE, IMAGE_SIZE, OPENBLINK_OK, OPENBLINK_OK, OPENBLINK_INVALID_BYTECODE},
    {version4, IMAGE_SIZE, IMAGE_SIZE - 1, OPENBLINK_OK, OPENBLINK_OK, OPENBLINK_IO_ERROR},
    {version4, IMAGE_SIZE, IMAGE_SIZE, OPENBLINK_OK, OPENBLINK_IO_ERROR, OPENBLINK_IO_ERROR},
    {NULL, 0, 0, OPENBLINK_NOT_FOUND, OPENBLINK_OK, OPENBLINK_NOT_FOUND},
    {NULL, 0, 0, OPENBLINK_IO_ERROR, OPENBLINK_OK, OPENBLINK_IO_ERROR},
    {NULL, 19, 0, OPENBLINK_OK, OPENBLINK_OK, OPENBLINK_SIZE_ERROR},
    {NULL, sizeof(staging) + 1, 0, OPENBLINK_OK, OPENBLINK_OK, OPENBLINK_SIZE_ERROR},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    port.stored_data = cases[i].data;
    port.stored_length = cases[i].stored_length;
    port.read_length = cases[i].read_length;
    port.length_status = cases[i].length_status;
    port.read_status = cases[i].read_status;
    unsigned reads = port.reads;
    CHECK(openblink_slot_load(2, buffer, sizeof(buffer), &length, &stored) ==
          OPENBLINK_FACTORY_DEFAULT);
    CHECK(stored == cases[i].expected && port.last_id == SLOT2_ID && port.factory_slot == 2);
    CHECK(length == IMAGE_SIZE && memcmp(buffer, factory, length) == 0);
    CHECK(port.reads == reads + (cases[i].data != NULL));
  }

  port.length_status = OPENBLINK_NOT_FOUND;
  port.factory_data = bad_size;
  CHECK(openblink_slot_load(2, buffer, sizeof(buffer), &length, &stored) ==
        OPENBLINK_INVALID_BYTECODE);
  CHECK(length == 0 && stored == OPENBLINK_NOT_FOUND);
  port.factory_data = factory;
  CHECK(openblink_slot_load(2, buffer, sizeof(buffer) - 1, &length, NULL) ==
        OPENBLINK_SIZE_ERROR);
  CHECK(length == 0);
  port.factory_data = NULL;
  CHECK(openblink_slot_load(2, buffer, sizeof(buffer), &length, NULL) == OPENBLINK_NOT_FOUND);
  CHECK(length == 0 && port.writes == 0 && port.deletes == 0);
  openblink_deinit();
}

static void stage(const uint8_t *image)
{
  uint8_t frame[6 + IMAGE_SIZE] = {1, 'D', 0, 0, IMAGE_SIZE, 0};
  memcpy(frame + 6, image, IMAGE_SIZE);
  enum openblink_frame_status status;
  CHECK(openblink_receive(openblink_generation(), frame, sizeof(frame), &status) == OPENBLINK_OK);
  CHECK(status == OPENBLINK_FRAME_DATA);
}

static void check_response(const struct fake_port *port, unsigned count, const char *text)
{
  CHECK(port->responses == count);
  CHECK(port->response_length == strlen(text));
  CHECK(memcmp(port->response, text, port->response_length) == 0);
}

static void test_program(void)
{
  struct fake_port port = {.written_length = IMAGE_SIZE};
  init(&port);
  uint64_t generation = openblink_generation();
  uint16_t crc = openblink_crc16(version4, IMAGE_SIZE);
  uint8_t p[] = {1, 'P', IMAGE_SIZE, 0, (uint8_t)crc, (uint8_t)(crc >> 8), 2, 0};
  enum openblink_frame_status decoded;
  stage(version4);
  CHECK(openblink_receive(generation, p, sizeof(p), &decoded) == OPENBLINK_OK);
  CHECK(decoded == OPENBLINK_FRAME_PROGRAM && port.last_id == SLOT2_ID);
  check_response(&port, 1, "OK slot:2");

  static const struct {
    enum openblink_status write_status;
    size_t written;
    enum openblink_status expected;
    const char *ack;
  } cases[] = {
    {OPENBLINK_UNCHANGED, 0, OPENBLINK_UNCHANGED, "OK slot:1"},
    {OPENBLINK_OK, IMAGE_SIZE - 1, OPENBLINK_IO_ERROR, "ERROR: Blink program error"},
    {OPENBLINK_IO_ERROR, 0, OPENBLINK_IO_ERROR, "ERROR: Blink program error"},
    {OPENBLINK_READ_ONLY, 0, OPENBLINK_READ_ONLY, "ERROR: Blink program error"},
  };
  unsigned count = 1;
  p[6] = 1;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    port.write_status = cases[i].write_status;
    port.written_length = cases[i].written;
    stage(version4);
    CHECK(openblink_receive(generation, p, sizeof(p), NULL) == cases[i].expected);
    CHECK(port.last_id == SLOT1_ID);
    check_response(&port, ++count, cases[i].ack);
  }
  unsigned writes = port.writes;
  stage(version4);
  p[4] ^= 1;
  CHECK(openblink_receive(generation, p, sizeof(p), NULL) == OPENBLINK_INVALID_FRAME);
  check_response(&port, ++count, "ERROR: CRC mismatch");
  CHECK(openblink_receive(generation, p, sizeof(p) - 1, NULL) == OPENBLINK_INVALID_FRAME);
  check_response(&port, ++count, "ERROR: Blink size mismatch");
  p[0] = 2;
  CHECK(openblink_receive(generation, p, sizeof(p), NULL) == OPENBLINK_INVALID_FRAME);
  check_response(&port, ++count, "ERROR: Blink version mismatch");
  p[0] = 1;
  p[2] = sizeof(staging) + 1;
  CHECK(openblink_receive(generation, p, sizeof(p), NULL) == OPENBLINK_INVALID_FRAME);
  check_response(&port, ++count, "ERROR: Size exceeds buffer limits");

  p[2] = IMAGE_SIZE;
  CHECK(openblink_receive(generation, p, sizeof(p), &decoded) == OPENBLINK_INVALID_FRAME);
  CHECK(decoded == OPENBLINK_FRAME_ERR_TOTAL);
  check_response(&port, ++count, "ERROR: Blink program error");
  stage(version3);
  crc = openblink_crc16(version3, IMAGE_SIZE);
  p[4] = (uint8_t)crc;
  p[5] = (uint8_t)(crc >> 8);
  CHECK(openblink_receive(generation, p, sizeof(p), NULL) == OPENBLINK_LEGACY_BYTECODE);
  check_response(&port, ++count, "ERROR: Blink program error");
  CHECK(openblink_slot_store(1, bad_size, IMAGE_SIZE) == OPENBLINK_INVALID_BYTECODE);
  CHECK(openblink_slot_store(3, version4, IMAGE_SIZE) == OPENBLINK_INVALID_ARGUMENT);
  CHECK(port.writes == writes && port.deletes == 0);

  openblink_abort(generation);
  CHECK(openblink_receive(generation, p, sizeof(p), &decoded) == OPENBLINK_INVALID_FRAME);
  CHECK(decoded == OPENBLINK_FRAME_ERR_STALE && port.responses == count);
  CHECK(port.writes == writes);
  openblink_deinit();
}

int main(void)
{
  test_init();
  test_load();
  test_program();
  return EXIT_SUCCESS;
}
