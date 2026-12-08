/**
 * @file main.c
 *
 * @brief Test runner of the CANopen suite.
 */

#include "unity_fixture.h"

static void canopen_run_tests(void)
{
    RUN_TEST_GROUP(canopen_od);
    RUN_TEST_GROUP(canopen_sdo);
    RUN_TEST_GROUP(canopen_nmt);
}

int main(int argc, const char *argv[])
{
    return UnityMain(argc, argv, canopen_run_tests);
}
