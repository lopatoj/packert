#include "packert/packert.h"
#include "unity/unity.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_init_fine(void)
{
  packert_ctx_t ctx;
  packert_ret_t ret = packert_init(&ctx, NULL, 0,
    NULL, 0, 0);

  TEST_ASSERT_EQUAL(ret, PACKERT_RET_OK);
}

void test_init_null(void)
{
  packert_ret_t ret = packert_init(NULL, NULL, 0,
    NULL, 0, 0);

  TEST_ASSERT_EQUAL(ret, PACKERT_RET_ERROR);
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_init_fine);
  RUN_TEST(test_init_null);
  return UNITY_END();
}
