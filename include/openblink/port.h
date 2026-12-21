/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef OPENBLINK_PORT_H
#define OPENBLINK_PORT_H

#include <stddef.h>
#include <stdint.h>

enum openblink_status {
  OPENBLINK_OK = 0,
  OPENBLINK_UNCHANGED = 1,
  OPENBLINK_FACTORY_DEFAULT = 2,
  OPENBLINK_INVALID_ARGUMENT = -1,
  OPENBLINK_NOT_INITIALIZED = -2,
  OPENBLINK_ALREADY_INITIALIZED = -3,
  OPENBLINK_NOT_FOUND = -4,
  OPENBLINK_IO_ERROR = -5,
  OPENBLINK_READ_ONLY = -6,
  OPENBLINK_SIZE_ERROR = -7,
  OPENBLINK_INVALID_BYTECODE = -8,
  OPENBLINK_LEGACY_BYTECODE = -9,
  OPENBLINK_INVALID_FRAME = -10,
};

/* All callbacks are synchronous task-context calls, never ISR calls.
 * Slot operations call storage/default on the calling task (typically the
 * VM owner for loading and the transport task for programming). The frame
 * handler calls send_response on its caller's task after the storage result.
 * Byte and text pointers passed to callbacks may not be retained. Callback
 * output pointers are valid only for the duration of that callback.
 */
struct openblink_port_ops {
  /* Storage callbacks report OK, NOT_FOUND, IO_ERROR or READ_ONLY as
   * appropriate. On OK, length/read/write set the output byte count.
   * read must never write past capacity. write returns UNCHANGED only if
   * identical bytes are already stored; short writes are failures. Ports
   * should replace blobs atomically and leave the previous value on failure.
   */
  enum openblink_status (*storage_read)(void *user, uint32_t id, uint8_t *data,
                                        size_t capacity, size_t *read);
  enum openblink_status (*storage_write)(void *user, uint32_t id, const uint8_t *data,
                                         size_t length, size_t *written);
  enum openblink_status (*storage_length)(void *user, uint32_t id, size_t *length);
  enum openblink_status (*storage_delete)(void *user, uint32_t id);

  /* Immutable, borrowed bytes; keep any returned data valid until deinit.
   * Return NOT_FOUND for a slot without a factory default.
   */
  enum openblink_status (*default_bytecode)(void *user, uint8_t slot,
                                            const uint8_t **data, size_t *length);
  /* Best-effort Program notification; length excludes the terminating NUL. */
  void (*send_response)(void *user, const char *text, size_t length);

  /* Optional VM hooks; not invoked by the slot or frame APIs. lock/unlock,
   * console_sink (HAL writes to fd 1 and fd 2), and register_api belong to
   * the VM owner task.
   * Console forwarding should not block and must not call the console HAL
   * recursively. register_api runs once per VM generation; return OK or an
   * error. reboot belongs to the port's supervisor task and requests reboot.
   */
  void (*lock)(void *user);
  void (*unlock)(void *user);
  void (*reboot)(void *user);
  void (*console_sink)(void *user, int fd, const void *bytes, size_t length);
  enum openblink_status (*register_api)(void *user);
};

struct openblink_config {
  const struct openblink_port_ops *ops;
  void *user;
  uint8_t *staging;
  size_t staging_capacity;
  /* Index 0 maps slot 1, index 1 maps slot 2. IDs must be distinct. Use
   * separate writable IDs from legacy storage if rollback must retain it.
   */
  uint32_t storage_ids[2];
};

#endif
