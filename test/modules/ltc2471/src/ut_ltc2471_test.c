/*
 * ut_ltc2471_test.c
 *
 *  Created on: 2020. dec. 30.
 *      Author: jszeman
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "unity_fixture.h"
#include "crf.h"
#include "ut_i2c_driver_mock.h"
#include "mod/crf_i2c_master.h"
#include "mod/crf_ltc2471.h"

TEST_GROUP(ltc2471);

ut_i2c_driver_mock_tst  drv_mock_st;
i2c_driver_if_tst*      drv_pst = (i2c_driver_if_tst *)&drv_mock_st;

CRF_HSM_DEFINE(i2c_master_tst, i2c_master_st, 4, 4);

CRF_HSM_DEFINE(ltc2471_tst, ltc2471_st, 8, 4);


ltc2471_tst *self =     &ltc2471_st; // This is necessary for macros like ltc2471_READ_PERIOD to work here

crf_hsm_tst*                hsm_apst[] = {
    (crf_hsm_tst*)(&i2c_master_st),
    (crf_hsm_tst*)(&ltc2471_st),
    NULL};

uint8_t                 pool_buff_au8[1024];
crf_pool_tst                pool_ast[1];

crf_tst                 crf;

const crf_event_tst*       events_apst[4];
crf_queue_tst              app_q_st;


static void send_unhandled_fail(crf_tst *self, crf_hsm_tst *hsm_pst, const crf_event_tst *e_pst)
{
    (void)self;
    (void)hsm_pst;
    (void)e_pst;

    TEST_FAIL_MESSAGE("The module emitted a signal its send example does not handle.");
}

static void tick_ms(uint32_t tick_cnt_u32)
{
    while(tick_cnt_u32--)
    {
        drv_mock_st.tick(&drv_mock_st);

        CRF_POST(&sys_event_tick_1ms_st, &ltc2471_st);

        while(CRF_STEP())
        {
            printf("|");
        }
    }
}

TEST_SETUP(ltc2471)
{
    memset(events_apst, 0, sizeof events_apst);
    memset(&app_q_st, 0, sizeof app_q_st);
    memset(&drv_mock_st, 0, sizeof drv_mock_st);
    memset(&i2c_master_st, 0, sizeof i2c_master_st);
    memset(&crf, 0, sizeof crf);
    memset(&pool_buff_au8, 0, sizeof pool_buff_au8);
    memset(&pool_ast, 0, sizeof pool_ast);
    memset(&ltc2471_st, 0, sizeof ltc2471_st);

    crf_pool_init(pool_ast+0, pool_buff_au8, 24, 16);

    crf_queue_init(&app_q_st, events_apst, 4);

    ut_i2c_driver_mock_init(&drv_mock_st);

    i2c_master_st.config_st.driver_pst = drv_pst;
    CRF_HSM_CTOR(i2c_master_st, i2c_master_top);
    CRF_HSM_CTOR(ltc2471_st, ltc2471_top);
    
    ltc2471_st.config_st = (ltc2471_cfg_tst){
        .address_u8 =           0x12,
        .read_timeout_ms_u16 =  10,
        };
    ltc2471_st.super.send = ltc2471_send_example;

    crf_init(&crf, hsm_apst, pool_ast, 1);
    crf.send_unhandled = send_unhandled_fail;
    crf_hsm_init((crf_hsm_tst *)&i2c_master_st);
    crf_hsm_init((crf_hsm_tst *)&ltc2471_st);
}

TEST_TEAR_DOWN(ltc2471)
{
}

/*
 * Just call setup
 */
TEST(ltc2471, init)
{
    //tick_ms(10);
}

/*
 * Read one sample
 */
TEST(ltc2471, read_one)
{
    i2c_mock_slave_device_tst dev_st = {
        .address_u8 = 0x12,
        .nack_idx_u16 = 20,
        .tx_data_au8 = {0x55, 0x66, 0x77, 0x88, 0x99, 0xaa}
    };

    
    const ltc2471_sample_tst* s_pst;

    drv_mock_st.slave_pst = &dev_st;

    tick_ms(14);

    s_pst = (ltc2471_sample_tst*)app_q_st.get(&app_q_st);
    TEST_ASSERT(s_pst);
    TEST_ASSERT_EQUAL(SIG_LTC2471_SAMPLE, s_pst->super.sig);
    TEST_ASSERT_EQUAL_HEX(0x5566, s_pst->sample_u16);
}

/*
 * Read two samples
 */
TEST(ltc2471, read_two)
{
    i2c_mock_slave_device_tst dev_st = {
        .address_u8 = 0x12,
        .nack_idx_u16 = 20,
        .tx_data_au8 = {0x55, 0x66, 0x77, 0x88, 0x99, 0xaa}
    };

    
    const ltc2471_sample_tst* s_pst;

    drv_mock_st.slave_pst = &dev_st;

    tick_ms(14);

    s_pst = (ltc2471_sample_tst*)app_q_st.get(&app_q_st);
    TEST_ASSERT(s_pst);
    TEST_ASSERT_EQUAL(SIG_LTC2471_SAMPLE, s_pst->super.sig);
    TEST_ASSERT_EQUAL_HEX(0x5566, s_pst->sample_u16);

    s_pst = (ltc2471_sample_tst*)app_q_st.get(&app_q_st);
    TEST_ASSERT_NULL(s_pst);

    tick_ms(14);

    s_pst = (ltc2471_sample_tst*)app_q_st.get(&app_q_st);
    TEST_ASSERT(s_pst);
    TEST_ASSERT_EQUAL(SIG_LTC2471_SAMPLE, s_pst->super.sig);
    TEST_ASSERT_EQUAL_HEX(0x7788, s_pst->sample_u16);
}



TEST_GROUP_RUNNER(ltc2471)
{
    RUN_TEST_CASE(ltc2471, init);

    RUN_TEST_CASE(ltc2471, read_one);
    RUN_TEST_CASE(ltc2471, read_two);
    //RUN_TEST_CASE(ltc2471, init);
    //RUN_TEST_CASE(ltc2471, init);
    //RUN_TEST_CASE(ltc2471, init);

}
