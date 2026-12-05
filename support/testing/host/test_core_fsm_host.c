#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#error "host tests require active assertions"
#endif

#include "bb_core_fsm.h"
#include "blackbox_contracts.h"
#include "blackbox_core.h"
#include "blackbox_storage.h"
#include "blackbox_storage_writer.h"

#define TEST_SD_DIR "./build_test_core_fsm_sd"

typedef struct {
    bb_sample_msg_t samples[64];
    size_t s_head;
    size_t s_tail;
    size_t s_count;

    bb_write_req_t write_reqs[8];
    size_t wr_count;
    bool fail_write_req_send;

    bb_write_done_t write_dones[8];
    size_t wd_head;
    size_t wd_tail;
    size_t wd_count;

    int64_t now_us;
    int64_t step_us;
    bool storage_ready;
} mock_fsm_bus_t;

static void bus_reset(mock_fsm_bus_t *bus)
{
    memset(bus, 0, sizeof(*bus));
    bus->now_us = 1000000LL;
    bus->step_us = 5000LL;
    bus->storage_ready = true;
}

static void bus_push_sample(mock_fsm_bus_t *bus, const bb_sample_msg_t *msg)
{
    assert(bus->s_count < 64U);
    bus->samples[bus->s_tail] = *msg;
    bus->s_tail = (bus->s_tail + 1U) % 64U;
    bus->s_count++;
}

static void bus_push_done(mock_fsm_bus_t *bus, const bb_write_done_t *done)
{
    assert(bus->wd_count < 8U);
    bus->write_dones[bus->wd_tail] = *done;
    bus->wd_tail = (bus->wd_tail + 1U) % 8U;
    bus->wd_count++;
}

static bool io_recv_sample(void *ctx, bb_sample_msg_t *out_msg, uint32_t wait_ms)
{
    (void)wait_ms;
    mock_fsm_bus_t *bus = (mock_fsm_bus_t *)ctx;
    if (bus->s_count == 0U) {
        return false;
    }
    *out_msg = bus->samples[bus->s_head];
    bus->s_head = (bus->s_head + 1U) % 64U;
    bus->s_count--;
    return true;
}

static bool io_recv_write_done(void *ctx, bb_write_done_t *out_done)
{
    mock_fsm_bus_t *bus = (mock_fsm_bus_t *)ctx;
    if (bus->wd_count == 0U) {
        return false;
    }
    *out_done = bus->write_dones[bus->wd_head];
    bus->wd_head = (bus->wd_head + 1U) % 8U;
    bus->wd_count--;
    return true;
}

static bool io_send_write_req(void *ctx, const bb_write_req_t *req)
{
    mock_fsm_bus_t *bus = (mock_fsm_bus_t *)ctx;
    if (bus->fail_write_req_send) {
        return false;
    }
    assert(bus->wr_count < 8U);
    bus->write_reqs[bus->wr_count++] = *req;
    return true;
}

static int64_t io_now_us(void *ctx)
{
    mock_fsm_bus_t *bus = (mock_fsm_bus_t *)ctx;
    bus->now_us += bus->step_us;
    return bus->now_us;
}

static bool io_storage_is_ready(void *ctx)
{
    mock_fsm_bus_t *bus = (mock_fsm_bus_t *)ctx;
    return bus->storage_ready;
}

static bb_core_fsm_io_t make_io(mock_fsm_bus_t *bus)
{
    bb_core_fsm_io_t io = {
        .recv_sample = io_recv_sample,
        .recv_write_done = io_recv_write_done,
        .send_write_req = io_send_write_req,
        .now_us = io_now_us,
        .storage_is_ready = io_storage_is_ready,
        .ctx = bus
    };
    return io;
}

static bb_sample_msg_t make_valid_msg(bb_core_sensor_id_t sensor,
                                      uint8_t storage_id,
                                      int32_t ax, int32_t ay, int32_t az,
                                      int32_t gx, int32_t gy, int32_t gz)
{
    bb_sample_msg_t msg;
    memset(&msg, 0, sizeof(msg));
    msg.core_sensor = sensor;
    msg.storage_sensor_id = storage_id;
    msg.valid = 1U;
    msg.flags = (uint8_t)(BB_SAMPLE_FLAG_ACCEL_VALID | BB_SAMPLE_FLAG_GYRO_VALID);
    msg.acq_timestamp_us = 12345ULL; /* queue-only lifetime */
    msg.accel_mg[0] = ax;
    msg.accel_mg[1] = ay;
    msg.accel_mg[2] = az;
    msg.gyro_mdps[0] = gx;
    msg.gyro_mdps[1] = gy;
    msg.gyro_mdps[2] = gz;
    msg.read_err = ESP_OK;
    return msg;
}

static void init_core_and_fsm(bb_core_t *core,
                              uint8_t *hist_mem,
                              uint32_t hist_sz,
                              bb_sample_t *event_mem,
                              uint32_t event_cap,
                              bb_core_fsm_t *fsm,
                              bool mpu_ok,
                              bool spi_ok,
                              bool writer_ready,
                              uint32_t next_id)
{
    bb_core_sensor_id_t trig_sensor = BB_SENSOR_0;
    bb_core_fsm_select_trigger(mpu_ok, spi_ok, true, &trig_sensor, NULL, NULL);

    bb_config_t core_cfg = {
        .trigger_sensor = trig_sensor,
        .high_mg = 2000,
        .low_mg = 1200,
        .streak = 2U,
        .pre_count = 2U,
        .post_count = 2U,
        .max_post_us = 100000ULL
    };
    memset(core, 0, sizeof(*core));
    assert(bb_core_init(core, &core_cfg, hist_mem, hist_sz, event_mem, event_cap) == BB_OK);

    bb_core_fsm_task_config_t fsm_cfg = {
        .sample_queue = (bb_queue_handle_t)1,
        .write_req_queue = (bb_queue_handle_t)2,
        .write_done_queue = (bb_queue_handle_t)3,
        .core_id = 1,
        .priority = 10U,
        .stack_bytes = 4096U,
        .tick_wait_ms = 10U,
        .status_push_period_ms = 500U,
        .sample_rate_hz = 100U,
        .sensor0_storage_id = (uint8_t)BB_SENSOR_MPU6050_I2C,
        .sensor1_storage_id = (uint8_t)BB_SENSOR_BMI160_SPI,
        .allow_trigger_fallback = true
    };
    assert(bb_core_fsm_init(fsm, core, &fsm_cfg, mpu_ok, spi_ok, writer_ready, next_id) == BB_OK);
}

static void cleanup_test_sd(void)
{
    (void)bb_storage_deinit();
    bb_storage_test_reset_faults();
    remove(TEST_SD_DIR "/E0000001.CSV");
    remove(TEST_SD_DIR "/E0000002.CSV");
    remove(TEST_SD_DIR "/E0000001.TMP");
    remove(TEST_SD_DIR "/E0000002.TMP");
}

static void test_six_axis_e2e_csv_and_crc32(void)
{
    bb_core_t core;
    uint8_t hist[16U * sizeof(bb_sample_t)];
    bb_sample_t ev_buf[8];
    bb_core_fsm_t fsm;
    mock_fsm_bus_t bus;
    bb_storage_sample_t scratch[16];
    bb_write_done_t done;
    char final_path[BB_STORAGE_MAX_PATH_LEN];

    cleanup_test_sd();
    bb_storage_config_t scfg = BB_STORAGE_CONFIG_DEFAULT();
    scfg.mount_point = TEST_SD_DIR;
    scfg.host_id = SPI2_HOST;
    scfg.gpio_mosi = 11;
    scfg.gpio_miso = 13;
    scfg.gpio_sclk = 12;
    scfg.gpio_cs = 10;
    assert(bb_storage_init(&scfg) == ESP_OK);

    bus_reset(&bus);
    init_core_and_fsm(&core, hist, sizeof(hist), ev_buf, 8U, &fsm, true, true, true, 1UL);
    assert(fsm.active_trigger_sensor == BB_SENSOR_0);
    assert(fsm.active_trigger_flag == (uint32_t)BB_EVENT_FLAG_TRIG_I2C);

    /* Feed 2 pre-samples (MPU6050=1, BMI160=3) + 2 trigger samples + 2 post samples */
    bb_sample_msg_t m0 = make_valid_msg(BB_SENSOR_0, 1U, 100, -50, 990, -12345, 67890, -111);
    bb_sample_msg_t m1 = make_valid_msg(BB_SENSOR_1, 3U, -200, 300, 1010, 54321, -9876, 222);
    bb_sample_msg_t t1 = make_valid_msg(BB_SENSOR_0, 1U, 2500, 0, 0, 1000, -2000, 3000);
    bb_sample_msg_t t2 = make_valid_msg(BB_SENSOR_0, 1U, 2600, 0, 0, -4000, 5000, -6000);
    bb_sample_msg_t p1 = make_valid_msg(BB_SENSOR_1, 3U, 150, 0, 1000, -7777, 8888, -9999);
    bb_sample_msg_t p2 = make_valid_msg(BB_SENSOR_0, 1U, 100, 0, 1000, 123, -456, 789);

    bus_push_sample(&bus, &m0);
    bus_push_sample(&bus, &m1);
    bus_push_sample(&bus, &t1);
    bus_push_sample(&bus, &t2);
    bus_push_sample(&bus, &p1);
    bus_push_sample(&bus, &p2);

    bb_core_fsm_io_t io = make_io(&bus);
    bb_core_fsm_step(&fsm, &io);

    assert(bus.wr_count == 1U);
    assert(bus.write_reqs[0].event_id == 1UL);
    assert(bus.write_reqs[0].event_flags == (uint32_t)BB_EVENT_FLAG_TRIG_I2C);
    assert(bus.write_reqs[0].job.count == 5U); /* 2 pre + 1 trigger + 2 post */

    assert(bb_storage_writer_process_request(&bus.write_reqs[0], scratch, 16U,
                                             &done, final_path, sizeof(final_path)) == ESP_OK);
    assert(done.result == BB_COMPLETE_OK);
    assert(bb_storage_verify_event_file(final_path, 1UL, 5U) == ESP_OK);

    /* Verify exact serialized signed gyro values and sensor IDs 1 & 3 in CSV */
    FILE *fp = fopen(final_path, "rb");
    assert(fp != NULL);
    char csv[4096];
    size_t n = fread(csv, 1U, sizeof(csv) - 1U, fp);
    fclose(fp);
    csv[n] = '\0';
    assert(strstr(csv, ",3,-200,300,1010,54321,-9876,222") != NULL);
    assert(strstr(csv, ",1,2500,0,0,1000,-2000,3000") != NULL);
    assert(strstr(csv, ",1,2600,0,0,-4000,5000,-6000") != NULL);
    assert(strstr(csv, ",3,150,0,1000,-7777,8888,-9999") != NULL);
    assert(strstr(csv, ",1,100,0,1000,123,-456,789") != NULL);

    /* Feed completion back to Core FSM and verify event ID continuity */
    bus_push_done(&bus, &done);
    bb_core_fsm_step(&fsm, &io);
    assert(fsm.completions_ok == 1U);
    assert(bb_status(&core).state == BB_STATE_MONITORING);
    assert(bb_status(&core).completed_ok == 1ULL);

    uint32_t max_id = 0UL, next_id = 0UL;
    assert(bb_storage_get_event_id_state(&max_id, &next_id) == ESP_OK);
    assert(max_id == 1UL && next_id == 2UL);

    cleanup_test_sd();
}

static void test_invalid_stale_and_trigger_fallback(void)
{
    bb_core_t core;
    uint8_t hist[16U * sizeof(bb_sample_t)];
    bb_sample_t ev_buf[8];
    bb_core_fsm_t fsm;
    mock_fsm_bus_t bus;

    /* Boot-time fallback: MPU unavailable, BMI healthy -> BB_SENSOR_1 + TRIG_SPI */
    bus_reset(&bus);
    init_core_and_fsm(&core, hist, sizeof(hist), ev_buf, 8U, &fsm, false, true, true, 5UL);
    assert(fsm.active_trigger_sensor == BB_SENSOR_1);
    assert(fsm.active_trigger_flag == (uint32_t)BB_EVENT_FLAG_TRIG_SPI);
    assert(fsm.trigger_fallback_active == true);

    /* Invalid sample breaks streak; valid BMI samples trigger */
    bb_sample_msg_t trig_hi = make_valid_msg(BB_SENSOR_1, 3U, 2500, 0, 0, 100, -200, 300);
    bb_sample_msg_t bad_err = trig_hi;
    bad_err.valid = 0U;
    bad_err.flags = (uint8_t)BB_SAMPLE_FLAG_READ_ERR;
    bad_err.read_err = ESP_ERR_TIMEOUT;

    assert(bb_core_fsm_handle_sample_msg(&fsm, &trig_hi, 1000ULL) == BB_OK);
    assert(bb_core_fsm_handle_sample_msg(&fsm, &bad_err, 2000ULL) == BB_ERR_ARG);
    assert(fsm.stats.invalid_samples == 1U);
    assert(bb_core_fsm_get_sensor_health(&fsm, BB_SENSOR_1, 2000ULL) == BB_FSM_HEALTH_FAULT);

    /* Stale timestamp rejection */
    assert(bb_core_fsm_handle_sample_msg(&fsm, &trig_hi, 1000ULL) == BB_ERR_STALE);
    assert(fsm.stats.stale_rejects == 1U);

    /* Now two consecutive valid samples trigger event on BB_SENSOR_1 */
    assert(bb_core_fsm_handle_sample_msg(&fsm, &trig_hi, 3000ULL) == BB_OK);
    assert(bb_core_fsm_handle_sample_msg(&fsm, &trig_hi, 4000ULL) == BB_OK);
    assert(bb_status(&core).state == BB_STATE_POST_CAPTURE);
    assert(bb_core_fsm_get_sensor_health(&fsm, BB_SENSOR_1, 4000ULL) == BB_FSM_HEALTH_OK);

    /* Stale health timeout after > 500 ms without valid sample */
    assert(bb_core_fsm_get_sensor_health(&fsm, BB_SENSOR_1, 600000ULL) == BB_FSM_HEALTH_FAULT);

    /* Missing sensor post-capture timeout via bb_tick() */
    bus.now_us = 200000ULL;
    bb_core_fsm_io_t io = make_io(&bus);
    bb_core_fsm_step(&fsm, &io);
    assert(bus.wr_count == 1U);
    assert(bus.write_reqs[0].event_id == 5UL);
    assert(bus.write_reqs[0].event_flags == (uint32_t)BB_EVENT_FLAG_TRIG_SPI);
    assert(bus.write_reqs[0].job.timed_out == 1U);
}

static void test_queue_fail_token_mismatch_and_fairness(void)
{
    bb_core_t core;
    uint8_t hist[16U * sizeof(bb_sample_t)];
    bb_sample_t ev_buf[8];
    bb_core_fsm_t fsm;
    mock_fsm_bus_t bus;
    bb_core_fsm_io_t io = make_io(&bus);

    /* 1. Queue submission failure releases Core lease immediately */
    bus_reset(&bus);
    bus.fail_write_req_send = true;
    init_core_and_fsm(&core, hist, sizeof(hist), ev_buf, 8U, &fsm, true, false, true, 1UL);

    bb_sample_msg_t t1 = make_valid_msg(BB_SENSOR_0, 1U, 2500, 0, 0, 0, 0, 0);
    bb_sample_msg_t p1 = make_valid_msg(BB_SENSOR_0, 1U, 100, 0, 1000, 0, 0, 0);
    bus_push_sample(&bus, &t1);
    bus_push_sample(&bus, &t1);
    bus_push_sample(&bus, &p1);
    bus_push_sample(&bus, &p1);
    bb_core_fsm_step(&fsm, &io);

    assert(fsm.stats.write_req_drops == 1U);
    assert(bb_status(&core).state == BB_STATE_MONITORING);
    assert(bb_status(&core).completed_fail == 1ULL);
    assert(fsm.next_event_id == 1UL); /* ID not consumed on send fail */

    /* 2. Token mismatch does not release wrong buffer; matching token + FAIL completes */
    bus.fail_write_req_send = false;
    bus_push_sample(&bus, &t1);
    bus_push_sample(&bus, &t1);
    bus_push_sample(&bus, &p1);
    bus_push_sample(&bus, &p1);
    bb_core_fsm_step(&fsm, &io);
    assert(bus.wr_count == 1U);
    assert(bb_status(&core).state == BB_STATE_EVENT_LEASED);

    bb_write_done_t wrong_done = {
        .token = bus.write_reqs[0].job.token + 99ULL,
        .result = BB_COMPLETE_OK,
        .storage_err = ESP_OK,
        .write_duration_ms = 5U
    };
    bus_push_done(&bus, &wrong_done);
    bb_core_fsm_step(&fsm, &io);
    assert(fsm.token_mismatches == 1U);
    assert(bb_status(&core).state == BB_STATE_EVENT_LEASED);

    bb_write_done_t fail_done = {
        .token = bus.write_reqs[0].job.token,
        .result = BB_COMPLETE_FAIL,
        .storage_err = ESP_FAIL,
        .write_duration_ms = 12U
    };
    bus_push_done(&bus, &fail_done);

    /* 3. Bounded fairness: flood > MAX_DRAIN_PER_ITER samples; completion still processes */
    for (int i = 0; i < 25; i++) {
        bus_push_sample(&bus, &p1);
    }
    bb_core_fsm_step(&fsm, &io);
    assert(fsm.completions_fail == 1U);
    assert(bb_status(&core).state == BB_STATE_MONITORING);
    assert(bus.s_count == (25U - BB_CORE_FSM_MAX_DRAIN_PER_ITER));

    /* 4. Degraded no-SD mode releases lease immediately without dispatch */
    bus.storage_ready = false;
    bus.wr_count = 0U;
    bus_push_sample(&bus, &t1);
    bus_push_sample(&bus, &t1);
    bus_push_sample(&bus, &p1);
    bus_push_sample(&bus, &p1);
    /* Drain remaining buffered p1 + new event */
    bb_core_fsm_step(&fsm, &io);
    bb_core_fsm_step(&fsm, &io);
    assert(bus.wr_count == 0U);
    assert(bb_status(&core).state == BB_STATE_MONITORING);
}

int main(void)
{
    test_six_axis_e2e_csv_and_crc32();
    test_invalid_stale_and_trigger_fallback();
    test_queue_fail_token_mismatch_and_fairness();
    printf("[PASS] test_core_fsm_host: all Phase 15E integration checks passed.\n");
    return 0;
}
