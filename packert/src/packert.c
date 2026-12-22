#include "packert/packert.h"
#include "packert/version.h"
#include "ucdr/microcdr.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

uint32_t
packert_crc32(uint32_t crc, const uint8_t *data, size_t len)
{
  crc = ~crc;
  for (size_t i = 0; i < len; i++) {
    crc ^= *data++;
    for (int k = 0; k < 8; k++) {
      crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
    }
  }
  return ~crc;
}

uint16_t
packert_crc16(uint16_t crc, const uint8_t *data, size_t len)
{
  for (size_t i = 0; i < len; i++) {
    crc ^= (uint16_t)(*data++) << 8;
    for (int i = 0; i < 8; i++) {
      crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) :
        (uint16_t)(crc << 1);
    }
  }
  return crc;
}

packert_ret_t
packert_read_header(packert_ctx_t *ctx, const packert_header_t *header)
{
  if(header->magic != PACKERT_MAGIC || header->version != ctx->version) {
    return PACKERT_RET_ERROR;
  }
  return PACKERT_RET_OK;
}

packert_ret_t
packert_write_header(
  packert_ctx_t * ctx, packert_header_t *header, packert_dir_t dir,
  size_t payload_len)
{
  header->magic = PACKERT_MAGIC;
  header->version = ctx->version;
  header->dir = dir;
  header->flags = 0x00;
  header->sequence = ctx->sequence;
  header->payload_len = payload_len;

  return PACKERT_RET_OK;
}


packert_ret_t
packert_init(
  packert_ctx_t * ctx, packert_entry_t * command_entries,
  size_t command_capacity, packert_entry_t * state_entries,
  size_t state_capacity, uint8_t version)
{
  if (ctx == NULL) {
    return PACKERT_RET_ERROR;
  }

  ctx->command.entries = command_entries;
  ctx->command.capacity = command_capacity;
  ctx->command.size = 0;
  ctx->command_length = 0;

  ctx->state.entries = state_entries;
  ctx->state.capacity = state_capacity;
  ctx->state.size = 0;
  ctx->state_length = 0;

  ctx->version = version;
  ctx->hash = 0xFFFFFFF;
  ctx->sequence = 0;
  ctx->ready = false;

  ctx->crc32_func = packert_crc32;
  ctx->crc16_func = packert_crc16;

  return PACKERT_RET_OK;
}

packert_ret_t
packert_set_crc32(
  packert_ctx_t *ctx,
  uint32_t (*crc32_func)(uint32_t crc, const uint8_t *data, size_t len))
{
  if (ctx == NULL || ctx->ready || crc32_func == NULL) {
    return PACKERT_RET_ERROR;
  }

  ctx->crc32_func = crc32_func;

  return PACKERT_RET_OK;
}

packert_ret_t
packert_set_crc16(
  packert_ctx_t *ctx,
  uint16_t (*crc16_func)(uint16_t crc, const uint8_t *data, size_t len))
{
  if (ctx == NULL || ctx->ready || crc16_func == NULL) {
    return PACKERT_RET_ERROR;
  }

  ctx->crc16_func = crc16_func;

  return PACKERT_RET_OK;
}

packert_ret_t
packert_bind(
  packert_ctx_t *ctx, packert_dir_t dir, const char *name, packert_component_t component, void *ptr,
  packert_type_t data_type)
{
  packert_entries_t *entries;
  packert_entry_t entry;

  if(ctx == NULL || ctx->ready || name == NULL) {
    return PACKERT_RET_ERROR;
  }

  entry.name = name;
  entry.ptr = ptr;
  entry.data_type = data_type;
  entry.component = component;

  switch (dir) {
    case PACKERT_COMMAND:
      entries = &ctx->command;
      break;
    case PACKERT_STATE:
      entries = &ctx->state;
      break;
  }

  if (entries->size >= entries->capacity) {
    return PACKERT_RET_ERROR;
  }

  entries->entries[entries->size++] = entry;

  return PACKERT_RET_OK;
}

static int compare_entries(const void *a, const void *b)
{
  const packert_entry_t *entry_a = a;
  const packert_entry_t *entry_b = b;

  if(entry_a->component != entry_b->component) {
    return entry_a->component < entry_b->component;
  }

  return strcmp(entry_a->name, entry_b->name);
}

packert_ret_t
packert_ready(packert_ctx_t *ctx)
{
  size_t version_len = strlen(PACKERT_VERSION_STR);
  const uint8_t *name;
  size_t len;

  if(ctx == NULL || ctx->ready) {
    return PACKERT_RET_ERROR;
  }

  qsort(ctx->command.entries, ctx->command.size, sizeof(packert_entry_t), compare_entries);
  qsort(ctx->state.entries, ctx->state.size, sizeof(packert_entry_t), compare_entries);

  ctx->hash = ctx->crc32_func(ctx->hash, (const uint8_t *)PACKERT_VERSION_STR, version_len);
  ctx->hash = ctx->crc32_func(ctx->hash, (const uint8_t *)PACKERT_DELIMITER, 1);

  for (size_t i = 0; i < ctx->command.size; i++) {
    name = (const uint8_t *)ctx->command.entries[i].name;
    len = strlen(ctx->command.entries[i].name);
    ctx->hash = ctx->crc32_func(ctx->hash, name, len);
    ctx->hash = ctx->crc32_func(ctx->hash, (const uint8_t *)PACKERT_DELIMITER, 1);
  }

  for (size_t i = 0; i < ctx->state.size; i++) {
    name = (const uint8_t *)ctx->state.entries[i].name;
    len = strlen(ctx->state.entries[i].name);
    ctx->hash = ctx->crc32_func(ctx->hash, name, len);
    ctx->hash = ctx->crc32_func(ctx->hash, (const uint8_t *)PACKERT_DELIMITER, 1);
  }

  ctx->ready = true;

  return PACKERT_RET_OK;
}

uint32_t
packert_hash(packert_ctx_t *ctx)
{
  if (ctx == NULL || !ctx->ready) {
    return 0;
  }

  return ctx->hash;
}

size_t
packert_serialize_header(
  packert_ctx_t *ctx, uint8_t *data, size_t len, packert_header_t *header)
{
  ucdrBuffer writer;

  ucdr_init_buffer(&writer, data, len);
  ucdr_serialize_uint8_t(&writer, header->magic);
  ucdr_serialize_uint8_t(&writer, header->version);
  ucdr_serialize_uint8_t(&writer, header->dir);
  ucdr_serialize_uint8_t(&writer, header->flags);
  ucdr_serialize_uint16_t(&writer, header->sequence);
  ucdr_serialize_uint32_t(&writer, header->payload_len);

  return ucdr_buffer_length(&writer);
}

size_t
packert_deserialize_header(
  const uint8_t *data, size_t len,
  packert_header_t *header)
{
  ucdrBuffer reader;

  ucdr_init_buffer(&reader, (uint8_t *)data, len);
  ucdr_deserialize_uint8_t(&reader, &header->magic);
  ucdr_deserialize_uint8_t(&reader, &header->version);
  ucdr_deserialize_uint8_t(&reader, &header->dir);
  ucdr_deserialize_uint8_t(&reader, &header->flags);
  ucdr_deserialize_uint16_t(&reader, &header->sequence);
  ucdr_deserialize_uint32_t(&reader, &header->payload_len);

  return ucdr_buffer_length(&reader);
}

size_t
packert_serialize_handshake(
  packert_ctx_t *ctx, uint8_t *data, size_t len,
  packert_handshake_t *handshake)
{
  ucdrBuffer writer;

  ucdr_init_buffer(&writer, data, len);
  ucdr_serialize_uint32_t(&writer, handshake->hash);
  ucdr_serialize_uint32_t(&writer, handshake->session_id);
  ucdr_serialize_uint32_t(&writer, handshake->period_us);
  ucdr_serialize_uint32_t(&writer, handshake->timeout_us);
  ucdr_serialize_uint64_t(&writer, handshake->stamp_us);
  ucdr_serialize_uint8_t(&writer, handshake->version);

  // Reserved
  ucdr_serialize_uint8_t(&writer, 0x00);
  ucdr_serialize_uint8_t(&writer, 0x00);
  ucdr_serialize_uint8_t(&writer, 0x00);

  return ucdr_buffer_length(&writer);
}

size_t
packert_deserialize_handshake(
  packert_ctx_t *ctx, const uint8_t *data, size_t len, packert_handshake_t *handshake)
{

  ucdrBuffer reader;
  uint8_t byte;

  ucdr_init_buffer(&reader, (uint8_t *)data, len);
  ucdr_deserialize_uint32_t(&reader, &handshake->hash);
  ucdr_deserialize_uint32_t(&reader, &handshake->session_id);
  ucdr_deserialize_uint32_t(&reader, &handshake->period_us);
  ucdr_deserialize_uint32_t(&reader, &handshake->timeout_us);
  ucdr_deserialize_uint64_t(&reader, &handshake->stamp_us);
  ucdr_deserialize_uint8_t(&reader, &handshake->version);

  // Reserved, read for length correctness
  ucdr_deserialize_uint8_t(&reader, &byte);
  ucdr_deserialize_uint8_t(&reader, &byte);
  ucdr_deserialize_uint8_t(&reader, &byte);

  return ucdr_buffer_length(&reader);
}

size_t
packert_serialize_message(
  packert_ctx_t *ctx, uint8_t *data, size_t len, packert_dir_t dir)
{
  packert_entries_t *entries;
  packert_entry_t *entry;
  ucdrBuffer writer;
  packert_header_t header;
  bool err;

  if (ctx == NULL || !ctx->ready) {
    return 0;
  }

  // Write message directly to position following header
  ucdr_init_buffer_origin_offset(&writer, data, len, 0, PACKERT_HEADER_OFFSET);

  switch (dir) {
    case PACKERT_COMMAND:
      entries = &ctx->command;
      break;
    case PACKERT_STATE:
      entries = &ctx->state;
      break;
  }

  for (size_t i = 0; i < entries->size; i++) {
    entry = &entries->entries[i];
    switch (entry->data_type) {
      case PACKERT_F64:
        err = ucdr_serialize_double(&writer, *(double *)entry->ptr);
        break;
      case PACKERT_F32:
        err = ucdr_serialize_float(&writer, *(float *)entry->ptr);
        break;
      case PACKERT_BOOL:
        err = ucdr_serialize_bool(&writer, *(bool *)entry->ptr);
        break;
      case PACKERT_U8:
        err = ucdr_serialize_uint8_t(&writer, *(uint8_t *)entry->ptr);
        break;
      case PACKERT_I8:
        err = ucdr_serialize_int8_t(&writer, *(int8_t *)entry->ptr);
        break;
      case PACKERT_U16:
        err = ucdr_serialize_uint16_t(&writer, *(uint16_t *)entry->ptr);
        break;
      case PACKERT_I16:
        err = ucdr_serialize_int16_t(&writer, *(int16_t *)entry->ptr);
        break;
      case PACKERT_U32:
        err = ucdr_serialize_uint32_t(&writer, *(uint32_t *)entry->ptr);
        break;
      case PACKERT_I32:
        err = ucdr_serialize_int32_t(&writer, *(int32_t *)entry->ptr);
        break;
      case PACKERT_U64:
        err = ucdr_serialize_uint64_t(&writer, *(uint64_t *)entry->ptr);
        break;
      case PACKERT_I64:
        err = ucdr_serialize_int64_t(&writer, *(int64_t *)entry->ptr);
        break;
    }

    if(err) {
      return 0;
    }
  }

  // Need length of payload to write header
  size_t payload_len = ucdr_buffer_length(&writer);

  packert_write_header(ctx, &header, dir, payload_len);

  packert_serialize_header(ctx, data, len, &header);

  // CRC32 written after payload
  uint16_t crc = ctx->crc16_func(PACKERT_CRC16_INIT, data, ucdr_buffer_length(&writer));
  ucdr_serialize_uint16_t(&writer, crc);

  // Return final serialized length
  return ucdr_buffer_length(&writer);
}

size_t
packert_deserialize_message(
  packert_ctx_t *ctx, const uint8_t *data, size_t len, packert_dir_t dir)
{
  packert_entries_t *entries;
  packert_entry_t *entry;
  ucdrBuffer reader;
  bool err;
  packert_header_t header;

  if (ctx == NULL || !ctx->ready) {
    return 0;
  }

  if(packert_deserialize_header(data, len, &header) == 0) {
    return 0;
  }

  if(packert_read_header(ctx, &header) == PACKERT_RET_ERROR) {
    return 0;
  }

  // Not enough buffer space to read message + crc16
  // TODO: test this returns correct error
  if (len < header.payload_len + PACKERT_HEADER_OFFSET + 2) {
    return 0;
  }

  ucdr_init_buffer_origin_offset(&reader, (uint8_t *)data, len, 0, PACKERT_HEADER_OFFSET);

  switch (dir) {
    case PACKERT_COMMAND:
      entries = &ctx->command;
      break;
    case PACKERT_STATE:
      entries = &ctx->state;
      break;
  }

  for (size_t i = 0; i < entries->size; i++) {
    entry = &entries->entries[i];
    switch (entry->data_type) {
      case PACKERT_F64:
        err = ucdr_deserialize_double(&reader, entry->ptr);
        break;
      case PACKERT_F32:
        err = ucdr_deserialize_float(&reader, entry->ptr);
        break;
      case PACKERT_BOOL:
        err = ucdr_deserialize_bool(&reader, entry->ptr);
        break;
      case PACKERT_U8:
        err = ucdr_deserialize_uint8_t(&reader, entry->ptr);
        break;
      case PACKERT_I8:
        err = ucdr_deserialize_int8_t(&reader, entry->ptr);
        break;
      case PACKERT_U16:
        err = ucdr_deserialize_uint16_t(&reader, entry->ptr);
        break;
      case PACKERT_I16:
        err = ucdr_deserialize_int16_t(&reader, entry->ptr);
        break;
      case PACKERT_U32:
        err = ucdr_deserialize_uint32_t(&reader, entry->ptr);
        break;
      case PACKERT_I32:
        err = ucdr_deserialize_int32_t(&reader, entry->ptr);
        break;
      case PACKERT_U64:
        err = ucdr_deserialize_uint64_t(&reader, entry->ptr);
        break;
      case PACKERT_I64:
        err = ucdr_deserialize_int64_t(&reader, entry->ptr);
        break;
    }

    if(err) {
      return 0;
    }
  }

  uint16_t crc_actual = ctx->crc16_func(PACKERT_CRC16_INIT, data, ucdr_buffer_length(&reader));
  uint16_t crc_expected;
  ucdr_deserialize_uint16_t(&reader, &crc_expected);

  if (crc_expected != crc_actual) {
    return 0;
  }

  // Return final deserialized length
  return ucdr_buffer_length(&reader);
}
