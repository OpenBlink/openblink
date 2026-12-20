/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef BLINK_V1_FIXTURES_H
#define BLINK_V1_FIXTURES_H

#include <stdint.h>

static const uint8_t cli_d[] = "\x01\x44\x00\x00\x09\x00" "123456789";
static const uint8_t cli_p[] = "\x01\x50\x09\x00\xde\x97\x01\x00";
static const uint8_t cli_l[] = "\x01\x4c";
static const uint8_t cli_r[] = "\x01\x52";
static const uint8_t cli_r_slot[] = "\x01\x52\x01";

static const uint8_t vscode_d1[] = "\x01\x44\x00\x00\x0e\x00"
                                   "RITE0400\x00\x01\x02\x03\x04\x05";
static const uint8_t vscode_d2[] = "\x01\x44\x0e\x00\x02\x00\x06\x07";
static const uint8_t vscode_p[] = "\x01\x50\x10\x00\xf2\x22\x02\x00";
static const uint8_t vscode_l[] = "\x01\x4c";
static const uint8_t vscode_r[] = "\x01\x52";
static const uint8_t vscode_r_slot[] = "\x01\x52\x02";

static const uint8_t webide_d[] = "\x01\x44\x00\x00\x20\x00"
                                  "RITE0400\x00" "abcdefghijklmnopqrstuvw";
static const uint8_t webide_p[] = "\x01\x50\x20\x00\x48\x73\x01\x00";
static const uint8_t webide_l[] = "\x01\x4c";
static const uint8_t webide_r[] = "\x01\x52";

#endif
