/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef OPENBLINK_PROTOCOL_H
#define OPENBLINK_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

enum {
  OPENBLINK_V1 = 1,
  OPENBLINK_V1_MAX_PROGRAM_SIZE = UINT16_MAX,
};

enum openblink_frame_status {
  OPENBLINK_FRAME_DATA,
  OPENBLINK_FRAME_PROGRAM,
  OPENBLINK_FRAME_RELOAD,
  OPENBLINK_FRAME_RESET,
  OPENBLINK_FRAME_ERR_STALE,
  OPENBLINK_FRAME_ERR_LENGTH,
  OPENBLINK_FRAME_ERR_VERSION,
  OPENBLINK_FRAME_ERR_COMMAND,
  OPENBLINK_FRAME_ERR_RANGE,
  OPENBLINK_FRAME_ERR_OFFSET,
  OPENBLINK_FRAME_ERR_TOTAL,
  OPENBLINK_FRAME_ERR_SLOT,
  OPENBLINK_FRAME_ERR_CRC,
};

struct openblink_frame {
  enum openblink_frame_status status;
  /* PROGRAM only: borrowed until the next decoder call. */
  const uint8_t *program;
  size_t length;
  /* PROGRAM or RESET. Zero on a reset without a slot. */
  uint8_t slot;
};

struct openblink_decoder {
  uint8_t *storage;
  size_t capacity;
  size_t staged;
  uint64_t generation;
};

/* Caller owns the staging buffer and serializes access. Frame input must not
 * overlap the buffer. Size is capped at the wire limit. */
void openblink_decoder_init(struct openblink_decoder *decoder, uint8_t *storage,
                            size_t capacity);

/* Tag queued writes with the current generation before handing them off. */
uint64_t openblink_decoder_generation(const struct openblink_decoder *decoder);

/* Disconnect invalidates this generation and its staging. A stale disconnect
 * does not affect the current generation. */
void openblink_decoder_abort(struct openblink_decoder *decoder, uint64_t generation);

/* Accepts one complete v1 frame. D must append contiguously from offset zero.
 * Any current-generation error discards staging, as do P, L and R. A stale
 * frame never changes state. Only a successful P exposes program bytes. */
struct openblink_frame openblink_decoder_receive(struct openblink_decoder *decoder,
                                                 uint64_t generation,
                                                 const uint8_t *frame, size_t length);

uint16_t openblink_crc16(const uint8_t *bytes, size_t length);

#endif
