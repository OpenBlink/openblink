/* SPDX-License-Identifier: BSD-3-Clause */
#include "openblink/protocol.h"
#include "fixtures/blink_v1.h"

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

#define WIRE_SIZE(frame) (sizeof(frame) - 1)
#define BYTES(literal) ((const uint8_t[]){literal})
#define SEND(decoder, frame) receive(decoder, frame, WIRE_SIZE(frame))
#define EXPECT(decoder, frame, status) expect_status(SEND(decoder, frame), status)

static struct openblink_frame receive(struct openblink_decoder *decoder,
                                      const uint8_t *frame, size_t length)
{
  return openblink_decoder_receive(decoder, openblink_decoder_generation(decoder),
                                   frame, length);
}

static void expect_status(struct openblink_frame result, enum openblink_frame_status status)
{
  CHECK(result.status == status);
  CHECK(result.program == NULL);
  CHECK(result.length == 0);
  if (status != OPENBLINK_FRAME_RESET) {
    CHECK(result.slot == 0);
  }
}

static void expect_program(struct openblink_frame result, uint8_t slot,
                           const void *bytes, size_t length)
{
  CHECK(result.status == OPENBLINK_FRAME_PROGRAM);
  CHECK(result.slot == slot);
  CHECK(result.length == length);
  CHECK(result.program != NULL && memcmp(result.program, bytes, length) == 0);
}

static void expect_reset(struct openblink_frame result, uint8_t slot)
{
  expect_status(result, OPENBLINK_FRAME_RESET);
  CHECK(result.slot == slot);
}

static void test_golden_frames(void)
{
  static const uint8_t vscode_payload[] = "RITE0400\x00\x01\x02\x03\x04\x05\x06\x07";
  static const uint8_t webide_payload[] = "RITE0400\x00" "abcdefghijklmnopqrstuvw";
  uint8_t storage[32];
  struct openblink_decoder decoder;
  openblink_decoder_init(&decoder, storage, sizeof(storage));

  CHECK(openblink_crc16(NULL, 0) == 0xffff);
  CHECK(openblink_crc16((const uint8_t *)"123456789", 9) == 0x97de);
  EXPECT(&decoder, cli_d, OPENBLINK_FRAME_DATA);
  expect_program(SEND(&decoder, cli_p), 1, "123456789", 9);
  EXPECT(&decoder, cli_l, OPENBLINK_FRAME_RELOAD);
  expect_reset(SEND(&decoder, cli_r), 0);
  expect_reset(SEND(&decoder, cli_r_slot), 1);

  EXPECT(&decoder, vscode_d1, OPENBLINK_FRAME_DATA);
  EXPECT(&decoder, vscode_d2, OPENBLINK_FRAME_DATA);
  expect_program(SEND(&decoder, vscode_p), 2, vscode_payload, WIRE_SIZE(vscode_payload));
  EXPECT(&decoder, vscode_l, OPENBLINK_FRAME_RELOAD);
  expect_reset(SEND(&decoder, vscode_r), 0);
  expect_reset(SEND(&decoder, vscode_r_slot), 2);

  EXPECT(&decoder, webide_d, OPENBLINK_FRAME_DATA);
  expect_program(SEND(&decoder, webide_p), 1, webide_payload, WIRE_SIZE(webide_payload));
  EXPECT(&decoder, webide_l, OPENBLINK_FRAME_RELOAD);
  expect_reset(SEND(&decoder, webide_r), 0);
}

static void test_frame_validation(void)
{
  uint8_t storage[32];
  struct openblink_decoder decoder;
  openblink_decoder_init(&decoder, storage, sizeof(storage));

  expect_status(receive(&decoder, NULL, 20), OPENBLINK_FRAME_ERR_LENGTH);
  for (size_t len = 0; len < WIRE_SIZE(cli_d); len++) {
    expect_status(receive(&decoder, cli_d, len), OPENBLINK_FRAME_ERR_LENGTH);
  }
  for (size_t len = 0; len < WIRE_SIZE(cli_p); len++) {
    expect_status(receive(&decoder, cli_p, len), OPENBLINK_FRAME_ERR_LENGTH);
  }
  expect_status(receive(&decoder, cli_d, sizeof(cli_d)), OPENBLINK_FRAME_ERR_LENGTH);
  expect_status(receive(&decoder, cli_p, sizeof(cli_p)), OPENBLINK_FRAME_ERR_LENGTH);
  expect_status(receive(&decoder, cli_l, sizeof(cli_l)), OPENBLINK_FRAME_ERR_LENGTH);
  expect_status(receive(&decoder, cli_r_slot, sizeof(cli_r_slot)), OPENBLINK_FRAME_ERR_LENGTH);
  expect_status(receive(&decoder, cli_r, sizeof(cli_r)), OPENBLINK_FRAME_ERR_SLOT);

  EXPECT(&decoder, BYTES("\x02\x4c"), OPENBLINK_FRAME_ERR_VERSION);
  EXPECT(&decoder, BYTES("\x01?"), OPENBLINK_FRAME_ERR_COMMAND);
  EXPECT(&decoder, BYTES("\x01\x44\x00\x00\x00\x00"), OPENBLINK_FRAME_ERR_LENGTH);
  EXPECT(&decoder, BYTES("\x01\x44\xff\xff\x01\x00x"), OPENBLINK_FRAME_ERR_RANGE);
  EXPECT(&decoder, BYTES("\x01\x44\x20\x00\x01\x00x"), OPENBLINK_FRAME_ERR_RANGE);
  EXPECT(&decoder, BYTES("\x01\x50\x00\x00\xff\xff\x01\x00"),
         OPENBLINK_FRAME_ERR_RANGE);
  EXPECT(&decoder, BYTES("\x01\x50\x21\x00\x00\x00\x01\x00"),
         OPENBLINK_FRAME_ERR_RANGE);
}

static void test_staging(void)
{
  uint8_t storage[32];
  uint8_t program[WIRE_SIZE(cli_p)];
  struct openblink_decoder decoder;
  openblink_decoder_init(&decoder, storage, sizeof(storage));

  EXPECT(&decoder, vscode_d2, OPENBLINK_FRAME_ERR_OFFSET);
  EXPECT(&decoder, cli_p, OPENBLINK_FRAME_ERR_TOTAL);
  EXPECT(&decoder, cli_d, OPENBLINK_FRAME_DATA);
  EXPECT(&decoder, cli_d, OPENBLINK_FRAME_ERR_OFFSET);
  EXPECT(&decoder, cli_p, OPENBLINK_FRAME_ERR_TOTAL);
  EXPECT(&decoder, vscode_d1, OPENBLINK_FRAME_DATA);
  EXPECT(&decoder, vscode_p, OPENBLINK_FRAME_ERR_TOTAL);

  EXPECT(&decoder, cli_d, OPENBLINK_FRAME_DATA);
  memcpy(program, cli_p, sizeof(program));
  program[2]--;
  expect_status(receive(&decoder, program, sizeof(program)), OPENBLINK_FRAME_ERR_TOTAL);
  EXPECT(&decoder, cli_d, OPENBLINK_FRAME_DATA);
  memcpy(program, cli_p, sizeof(program));
  program[6] = 3;
  expect_status(receive(&decoder, program, sizeof(program)), OPENBLINK_FRAME_ERR_SLOT);
  EXPECT(&decoder, cli_d, OPENBLINK_FRAME_DATA);
  memcpy(program, cli_p, sizeof(program));
  program[4] ^= 1;
  expect_status(receive(&decoder, program, sizeof(program)), OPENBLINK_FRAME_ERR_CRC);
  EXPECT(&decoder, cli_l, OPENBLINK_FRAME_RELOAD);
  EXPECT(&decoder, cli_p, OPENBLINK_FRAME_ERR_TOTAL);

  EXPECT(&decoder, cli_d, OPENBLINK_FRAME_DATA);
  expect_program(SEND(&decoder, cli_p), 1, "123456789", 9);
  EXPECT(&decoder, cli_p, OPENBLINK_FRAME_ERR_TOTAL);
}

static void test_disconnect(void)
{
  uint8_t storage[32];
  struct openblink_decoder decoder;
  openblink_decoder_init(&decoder, storage, sizeof(storage));

  uint64_t old = openblink_decoder_generation(&decoder);
  EXPECT(&decoder, vscode_d1, OPENBLINK_FRAME_DATA);
  openblink_decoder_abort(&decoder, old);
  CHECK(openblink_decoder_generation(&decoder) != old);
  EXPECT(&decoder, vscode_d2, OPENBLINK_FRAME_ERR_OFFSET);
  EXPECT(&decoder, cli_d, OPENBLINK_FRAME_DATA);
  openblink_decoder_abort(&decoder, old);
  expect_status(openblink_decoder_receive(&decoder, old, cli_r, WIRE_SIZE(cli_r)),
                OPENBLINK_FRAME_ERR_STALE);
  expect_status(openblink_decoder_receive(&decoder, old, cli_p, WIRE_SIZE(cli_p)),
                OPENBLINK_FRAME_ERR_STALE);
  expect_program(SEND(&decoder, cli_p), 1, "123456789", 9);
}

static void test_wire_limit(void)
{
  static uint8_t storage[UINT16_MAX + 1u];
  static uint8_t first[6u + UINT16_MAX - 1u] = {1, 'D', 0, 0, 0xfe, 0xff};
  static const uint8_t last[] = "\x01\x44\xfe\xff\x01\x00x";
  static const uint8_t past_limit[] = "\x01\x44\xff\xff\x01\x00x";
  uint8_t program[] = {1, 'P', 0xff, 0xff, 0, 0, 1, 0};
  struct openblink_decoder decoder;
  openblink_decoder_init(&decoder, storage, sizeof(storage));

  expect_status(receive(&decoder, first, sizeof(first)), OPENBLINK_FRAME_DATA);
  EXPECT(&decoder, last, OPENBLINK_FRAME_DATA);
  uint16_t crc = openblink_crc16(storage, UINT16_MAX);
  program[4] = (uint8_t)crc;
  program[5] = (uint8_t)(crc >> 8);
  struct openblink_frame result = receive(&decoder, program, sizeof(program));
  CHECK(result.status == OPENBLINK_FRAME_PROGRAM);
  CHECK(result.length == UINT16_MAX && result.program[UINT16_MAX - 1u] == 'x');
  expect_status(receive(&decoder, first, sizeof(first)), OPENBLINK_FRAME_DATA);
  EXPECT(&decoder, last, OPENBLINK_FRAME_DATA);
  EXPECT(&decoder, past_limit, OPENBLINK_FRAME_ERR_RANGE);
}

int main(void)
{
  test_golden_frames();
  test_frame_validation();
  test_staging();
  test_disconnect();
  test_wire_limit();
  return EXIT_SUCCESS;
}
