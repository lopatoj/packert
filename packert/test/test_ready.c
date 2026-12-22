#include "packert/packert.h"
#include "unity/unity.h"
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

  ret = packert_init(&ctx, command, 1,
    state, 1, 0);

  TEST_ASSERT_EQUAL(PACKERT_RET_OK, ret);

  ret = packert_bind_u64(&ctx, PACKERT_COMMAND, "joint1/position", PACKERT_JOINT, &joint1_command);

  TEST_ASSERT_EQUAL(PACKERT_RET_OK, ret);

  ret = packert_bind_u64(&ctx, PACKERT_STATE, "joint1/position", PACKERT_JOINT, &joint1_state);

  TEST_ASSERT_EQUAL(PACKERT_RET_OK, ret);

  ret = packert_ready(&ctx);

  TEST_ASSERT_EQUAL(PACKERT_RET_OK, ret);
  TEST_ASSERT_EQUAL(1, ctx.command.size);
  TEST_ASSERT_EQUAL(1, ctx.state.size);
  TEST_ASSERT_EQUAL(true, ctx.ready);
}

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_basic);
  return UNITY_END();
}
