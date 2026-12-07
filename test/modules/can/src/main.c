/**
 * @file main.c
 *
 * @brief Test runner of the CAN interface suite.
 */

#include "unity_fixture.h"

static void can_run_tests(void)
{
    RUN_TEST_GROUP(can_frame);
    RUN_TEST_GROUP(can_frame_ring);
    RUN_TEST_GROUP(can_driver_mock);
}

int main(int argc, const char *argv[])
{
    return UnityMain(argc, argv, can_run_tests);
}
