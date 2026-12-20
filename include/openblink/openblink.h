/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef OPENBLINK_OPENBLINK_H
#define OPENBLINK_OPENBLINK_H

#include "openblink/port.h"
#include "openblink/protocol.h"

/* One instance. The core copies cfg and its ops table; user and staging
 * remain caller-owned and must outlive deinit. Staging capacity sets the
 * maximum slot size and must be 20..OPENBLINK_V1_MAX_PROGRAM_SIZE. Storage,
 * default_bytecode and send_response are required; lock/unlock are paired.
 *
 * The consumer must serialize all API calls (including generation/abort)
 * across its tasks. Callbacks execute inside that serialization boundary;
 * they must not reenter the core. Serialize any direct access to the same
 * storage with the core too. Drop queued frames before deinit or reinit.
 */
enum openblink_status openblink_init(const struct openblink_config *cfg);
void openblink_deinit(void);

/* Load copies into a caller-owned buffer, distinct from staging. Returns
 * OK for stored data or FACTORY_DEFAULT for a validated factory image.
 * If provided, stored_status reports the primary lookup result even after
 * fallback, if a lookup was attempted. On failure length is zero; buffer
 * contents are unspecified. A missing default leaves the lookup error
 * unchanged; an invalid default reports its own error.
 * Load never writes or deletes storage. These are header/size checks only,
 * not full bytecode validation or a guarantee that it is safe to execute.
 */
enum openblink_status openblink_slot_load(uint8_t slot, uint8_t *buffer,
                                         size_t capacity, size_t *length,
                                         enum openblink_status *stored_status);
/* Store accepts only RITE0400. Returns OK for a full write or UNCHANGED
 * for an identical stored value, otherwise a validation or storage error. */
enum openblink_status openblink_slot_store(uint8_t slot, const uint8_t *data,
                                           size_t length);
/* Explicitly delete only the configured storage ID; no implicit migration. */
enum openblink_status openblink_slot_delete(uint8_t slot);

/* The transport tags writes with the current generation (zero if not
 * initialized) and aborts the departing connection's generation. */
uint64_t openblink_generation(void);
void openblink_abort(uint64_t generation);

/* Synchronously decode one frame. A current-generation P sends one legacy
 * Program response and returns the store/validation status. Stale frames
 * never respond. Other commands only decode: returns OK for accepted D/L/R
 * or INVALID_FRAME for any decoder rejection. The consumer handles L/R.
 * On an initialized call, frame_status receives the decoder result if
 * non-NULL. Input must not overlap staging and is not retained.
 */
enum openblink_status openblink_receive(uint64_t generation, const uint8_t *frame,
                                       size_t length, enum openblink_frame_status *frame_status);

#endif
