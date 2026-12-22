#include "packert/packert.h"
#include "unity/unity.h"
#include <stddef.h>
#include <stdint.h>


void setUp(void)
{

}

void tearDown(void)
{
}

void test_basic(void)
{
  packert_ctx_t ctx;
  uint64_t joint1_command = 0;
  uint64_t joint1_state = 0;
  packert_entry_t command[1];
  packert_entry_t state[1];
  packert_ret_t ret;
  size_t size;
  uint8_t buffer[512];

  ret = packert_init(&ctx, NULL, 0,
    NULL, 0, 0);

  TEST_ASSERT_EQUAL(PACKERT_RET_OK, ret);

  ret = packert_ready(&ctx);

  TEST_ASSERT_EQUAL(PACKERT_RET_OK, ret);

  packert_header_t header = {
    .magic = PACKERT_MAGIC,
    .version = 0,
    .dir = PACKERT_COMMAND,
    .flags = 0x00,
    .sequence = 0,
    .payload_len = 0,
  };

  size = packert_serialize_header(
    &ctx, buffer, 512, &header);

  TEST_ASSERT_EQUAL(PACKERT_HEADER_OFFSET, size);

  size = packert_deserialize_header(buffer, 512, &header);

  TEST_ASSERT_EQUAL(PACKERT_HEADER_OFFSET, size);

  TEST_ASSERT_EQUAL(PACKERT_MAGIC, header.magic);
  TEST_ASSERT_EQUAL(0, header.version);
  TEST_ASSERT_EQUAL(PACKERT_COMMAND, header.dir);
  TEST_ASSERT_EQUAL(0, header.flags);
  TEST_ASSERT_EQUAL(0, header.sequence);
  TEST_ASSERT_EQUAL(0, header.payload_len);
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_basic);
  return UNITY_END();
}
