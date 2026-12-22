#include "packert/packert.h"
#include "unity/unity.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_crc32(void)
{
  const uint8_t s[] = "123456789";
  TEST_ASSERT_EQUAL_HEX32(0xCBF43926, packert_crc32(PACKERT_CRC32_INIT, s, 9));
}

void test_crc16(void)
{
  const uint8_t s[] = "123456789";
  TEST_ASSERT_EQUAL_HEX16(0x29B1, packert_crc16(PACKERT_CRC16_INIT, s, 9));
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_crc32);
  RUN_TEST(test_crc16);
  return UNITY_END();
}
