// Copyright 2026 Justin Lopato
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef PACKERT__PACKERT_H_
#define PACKERT__PACKERT_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Magic byte used in header
#define PACKERT_MAGIC 0x67

/// Delimiter used when hashing hardware description
#define PACKERT_DELIMITER "|"

/// Aligned size of packet header
#define PACKERT_HEADER_OFFSET 12

/// Aligned size of handshake
#define PACKERT_HANDSHAKE_SIZE 32

/// CRC16 initialization value
#define PACKERT_CRC16_INIT 0xFFFF
#define PACKERT_CRC32_INIT 0x00000000

typedef int32_t packert_ret_t;

#define PACKERT_RET_OK 0
#define PACKERT_RET_ERROR 1

typedef enum
{
  PACKERT_COMMAND = 0x01,
  PACKERT_STATE = 0x02
} packert_dir_t;


typedef enum
{
  PACKERT_JOINT = 0x01,
  PACKERT_SENSOR = 0x02,
  PACKERT_GPIO = 0x03,
} packert_component_t;

typedef enum
{
  PACKERT_F64 = 0,
  PACKERT_F32,
  PACKERT_BOOL,
  PACKERT_U8,
  PACKERT_I8,
  PACKERT_U16,
  PACKERT_I16,
  PACKERT_U32,
  PACKERT_I32,
  PACKERT_U64,
  PACKERT_I64
} packert_type_t;

/// Represents a named handle to user memory corresponding to a ros2_control component interface.
typedef struct
{
  const char *name;
  void *ptr;
  packert_component_t component;
  packert_type_t data_type;
} packert_entry_t;

typedef struct
{
  packert_entry_t *entries;
  size_t capacity;
  size_t size;
} packert_entries_t;

typedef struct
{
  uint8_t magic;
  uint8_t version;
  uint8_t dir;
  uint8_t flags;
  uint16_t sequence;
  uint32_t payload_len;
} packert_header_t;

typedef struct
{
  uint32_t hash;
  uint32_t session_id;
  uint32_t period_us;
  uint32_t timeout_us;
  uint64_t stamp_us;
  uint8_t version;
  uint8_t reserved[3];
} packert_handshake_t;

typedef struct packert_ctx
{
  packert_entries_t command;
  size_t command_length;
  packert_entries_t state;
  size_t state_length;
  uint32_t hash;
  uint16_t sequence;
  uint8_t version;
  bool ready;
  uint32_t (*crc32_func)(uint32_t crc, const uint8_t *data, size_t len);
  uint16_t (*crc16_func)(uint16_t crc, const uint8_t *data, size_t len);
} packert_ctx_t;

/**
 * Initializes the buffers used to store field definitions of the command
 * and state protocols.
 *
 * \param[in,out] ctx Packert context to initialize.
 * \param[in] command_entries The buffer to use for command entries.
 * \param[in] command_capacity The number of entries in \p command_entries.
 * \param[in] state_entries The buffer to use for state entries.
 * \param[in] state_capacity The number of entries in \p state_entries.
 * \retval PACKERT_RET_OK Success
 * \retval PACKERT_RET_ERROR An invalid pointer was passed
 */
packert_ret_t
packert_init(
  packert_ctx_t *ctx, packert_entry_t *command_entries,
  size_t command_capacity,
  packert_entry_t *state_entries,
  size_t state_capacity, uint8_t version);

/**
 * Replaces the default library-provided implementation of CRC32 hashing,
 * for example if a hardware-accelerated alternative is available.
 *
 * \param[in,out] ctx The packert context to update.
 * \param[in] crc32_func The CRC32 implementation to use.
 * \retval PACKERT_RET_OK Success
 * \retval PACKERT_RET_ERROR An invalid pointer was passed
 */
packert_ret_t
packert_set_crc32(
  packert_ctx_t *ctx,
  uint32_t (*crc32_func)(uint32_t crc, const uint8_t *data, size_t len));

/**
 * Replaces the default library-provided implementation of CRC16 hashing,
 * for example if a hardware-accelerated alternative is available.
 *
 * \param[in,out] ctx The packert context to update.
 * \param[in] crc16_func The CRC32 implementation to use.
 * \retval PACKERT_RET_OK Success
 * \retval PACKERT_RET_ERROR An invalid pointer was passed
 */
packert_ret_t
packert_set_crc16(
  packert_ctx_t *ctx,
  uint16_t (*crc16_func)(uint16_t crc, const uint8_t *data, size_t len));

/**
 * Binds a field of the communication protocol to a pointer to user's
 * memory.
 *
 * \param[in,out] ctx The packert context to bind to.
 * \retval PACKERT_RET_OK Success
 * \retval PACKERT_RET_ERROR An invalid pointer was passed
 */
packert_ret_t
packert_bind(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component, void *ptr,
  packert_type_t type);

static inline
packert_ret_t packert_bind_f64(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  double *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_F64);
}

static inline
packert_ret_t packert_bind_f32(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  float *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_F32);
}

static inline
packert_ret_t packert_bind_bool(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  bool *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_BOOL);
}

static inline
packert_ret_t packert_bind_u8(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  uint8_t *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_U8);
}

static inline
packert_ret_t packert_bind_i8(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  int8_t *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_I8);
}

static inline
packert_ret_t packert_bind_u16(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  uint16_t *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_U16);
}

static inline
packert_ret_t packert_bind_i16(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  int16_t *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_I16);
}

static inline
packert_ret_t packert_bind_u32(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  uint32_t *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_U32);
}

static inline
packert_ret_t packert_bind_i32(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  int32_t *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_I32);
}

static inline
packert_ret_t packert_bind_u64(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  uint64_t *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_U64);
}

static inline
packert_ret_t packert_bind_i64(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component,
  int64_t *ptr)
{
  return packert_bind(ctx, dir, name, component, ptr, PACKERT_I64);
}

/**
 * Sorts fields lexicographically, generates canonical string and hash,
 * and locks new fields.
 *
 * \retval PACKERT_RET_OK Success
 * \retval PACKERT_RET_ERROR An invalid pointer was passed
 */
packert_ret_t
packert_ready(packert_ctx_t *ctx);

uint32_t
packert_hash(packert_ctx_t *ctx);

size_t
packert_serialize_header(
  packert_ctx_t *ctx, uint8_t *data, size_t len, packert_header_t *header);

size_t
packert_deserialize_header(
  const uint8_t *data, size_t len,
  packert_header_t *header);

size_t
packert_serialize_handshake(
  packert_ctx_t *ctx, uint8_t *data, size_t len,
  packert_handshake_t *handshake);

size_t
packert_deserialize_handshake(
  packert_ctx_t *ctx, const uint8_t *data, size_t len, packert_handshake_t *handshake);

size_t
packert_serialize_message(
  packert_ctx_t *ctx, uint8_t *data, size_t len, packert_dir_t dir);

size_t
packert_deserialize_message(
  packert_ctx_t *ctx, const uint8_t *data, size_t len, packert_dir_t dir);

uint32_t
packert_crc32(uint32_t crc, const uint8_t *data, size_t len);

uint16_t
packert_crc16(uint16_t crc, const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif // PACKERT__PACKERT_H_
