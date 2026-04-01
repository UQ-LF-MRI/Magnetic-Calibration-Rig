#include "unity.h"
#include "DumbExample.h"

void setUp(void)
{
    // This is run before each test
}

void tearDown(void)
{
    // This is run after each test
}

void test_AverageThreeBytes_should_AverageValues(void)
{
    // Test case
    TEST_ASSERT_EQUAL_INT8(2, AverageThreeBytes(1, 2, 3));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_AverageThreeBytes_should_AverageValues);
    return UNITY_END();
}