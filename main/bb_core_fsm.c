#include "bb_core_fsm.h"

#include <string.h>

static void bump_u64(uint64_t *v)
{
    if (*v != UINT64_MAX) {
        (*v)++;
    }
}

static void bump_u32(uint32_t *v)
{
    if (*v != UINT32_MAX) {
        (*v)++;
    }
}

void bb_core_fsm_select_trigger(bool mpu_ok,
                                bool spi_ok,
                                bool allow_fallback,
                                bb_core_sensor_id_t *out_sensor,
                                uint32_t *out_flag,
                                bool *out_fallback_used)
{
    bb_core_sensor_id_t sensor = BB_SENSOR_0;
    uint32_t flag = (uint32_t)BB_EVENT_FLAG_TRIG_I2C;
    bool fallback = false;

    if (!mpu_ok && spi_ok && allow_fallback) {
        sensor = BB_SENSOR_1;
        flag = (uint32_t)BB_EVENT_FLAG_TRIG_SPI;
        fallback = true;
    }

    if (out_sensor != NULL) {
        *out_sensor = sensor;
    }
    if (out_flag != NULL) {
        *out_flag = flag;
    }
    if (out_fallback_used != NULL) {
        *out_fallback_used = fallback;
    }
}

int bb_core_fsm_init(bb_core_fsm_t *fsm,
                     bb_core_t *core,
                     const bb_core_fsm_task_config_t *cfg,
                     bool mpu_ok,
                     bool spi_ok,
                     bool writer_ready,
                     uint32_t initial_next_event_id)
{
    if (fsm == NULL || core == NULL || cfg == NULL) {
        return BB_ERR_ARG;
    }

    memset(fsm, 0, sizeof(*fsm));
    fsm->core = core;
    fsm->cfg = *cfg;
    fsm->writer_ready = writer_ready;
    fsm->next_event_id = (initial_next_event_id <= BB_STORAGE_MAX_EVENT_ID)
        ? initial_next_event_id
        : 0UL;

    bb_core_fsm_select_trigger(mpu_ok,
                               spi_ok,
                               cfg->allow_trigger_fallback,
                               &fsm->active_trigger_sensor,
                               &fsm->active_trigger_flag,
                               &fsm->trigger_fallback_active);

    fsm->sensors[BB_SENSOR_0].initialized = mpu_ok;
    fsm->sensors[BB_SENSOR_1].initialized = spi_ok;

    return BB_OK;
}

void bb_core_fsm_set_sensor_initialized(bb_core_fsm_t *fsm,
                                        bb_core_sensor_id_t sensor,
                                        bool initialized)
{
    if (fsm == NULL) {
        return;
    }
    if (sensor != BB_SENSOR_0 && sensor != BB_SENSOR_1) {
        return;
    }
    fsm->sensors[sensor].initialized = initialized;
}

static bool storage_id_matches(const bb_core_fsm_t *fsm, const bb_sample_msg_t *msg)
{
    if (msg->core_sensor == BB_SENSOR_0) {
        return (fsm->cfg.sensor0_storage_id == 0U) ||
               (msg->storage_sensor_id == fsm->cfg.sensor0_storage_id);
    }
    if (msg->core_sensor == BB_SENSOR_1) {
        return (fsm->cfg.sensor1_storage_id == 0U) ||
               (msg->storage_sensor_id == fsm->cfg.sensor1_storage_id);
    }
    return false;
}

int bb_core_fsm_handle_sample_msg(bb_core_fsm_t *fsm,
                                  const bb_sample_msg_t *msg,
                                  uint64_t now_us)
{
    if (fsm == NULL || fsm->core == NULL || msg == NULL) {
        return BB_ERR_ARG;
    }

    bump_u64(&fsm->stats.samples_dequeued);

    if (msg->core_sensor != BB_SENSOR_0 && msg->core_sensor != BB_SENSOR_1) {
        bump_u32(&fsm->stats.invalid_samples);
        return BB_ERR_ARG;
    }

    bb_core_fsm_sensor_state_t *sstate = &fsm->sensors[msg->core_sensor];

    if (!storage_id_matches(fsm, msg)) {
        sstate->last_read_err = true;
        bump_u64(&sstate->invalid_samples);
        bump_u32(&fsm->stats.invalid_samples);
        return BB_ERR_ARG;
    }

    bool msg_valid = (msg->valid == 1U) &&
                     ((msg->flags & (uint8_t)BB_SAMPLE_FLAG_READ_ERR) == 0U) &&
                     ((msg->flags & (uint8_t)BB_SAMPLE_FLAG_ACCEL_VALID) != 0U) &&
                     (msg->read_err == 0);

    bb_sample_t sample;
    memset(&sample, 0, sizeof(sample));
    sample.sensor = msg->core_sensor;
    sample.timestamp_us = now_us;

    if (!msg_valid) {
        sample.valid = 0U;
        sstate->last_read_err = true;
        bump_u64(&sstate->invalid_samples);
        bump_u32(&fsm->stats.invalid_samples);
        /* Pass invalid sample so blackbox_core resets any selected-source streak. */
        return bb_ingest(fsm->core, &sample);
    }

    sample.valid = 1U;
    sample.accel_mg[0] = msg->accel_mg[0];
    sample.accel_mg[1] = msg->accel_mg[1];
    sample.accel_mg[2] = msg->accel_mg[2];
    if ((msg->flags & (uint8_t)BB_SAMPLE_FLAG_GYRO_VALID) != 0U) {
        sample.gyro_valid = 1U;
        sample.gyro_mdps[0] = msg->gyro_mdps[0];
        sample.gyro_mdps[1] = msg->gyro_mdps[1];
        sample.gyro_mdps[2] = msg->gyro_mdps[2];
    }

    int rc = bb_ingest(fsm->core, &sample);
    if (rc == BB_OK) {
        sstate->has_valid_sample = true;
        sstate->last_read_err = false;
        sstate->last_valid_us = now_us;
        bump_u64(&sstate->valid_samples);
    } else if (rc == BB_ERR_STALE) {
        bump_u32(&fsm->stats.stale_rejects);
    } else {
        bump_u32(&fsm->stats.invalid_samples);
    }
    return rc;
}

static void drain_completions(bb_core_fsm_t *fsm, const bb_core_fsm_io_t *io)
{
    if (io->recv_write_done == NULL) {
        return;
    }

    for (uint32_t i = 0U; i < BB_CORE_FSM_MAX_DONE_PER_ITER; i++) {
        bb_write_done_t done;
        if (!io->recv_write_done(io->ctx, &done)) {
            break;
        }
        int rc = bb_complete(fsm->core, done.token, done.result);
        if (rc == BB_OK) {
            fsm->last_storage_err = done.storage_err;
            if (done.result == BB_COMPLETE_OK) {
                bump_u32(&fsm->completions_ok);
            } else {
                bump_u32(&fsm->completions_fail);
            }
        } else if (rc == BB_ERR_TOKEN) {
            bump_u32(&fsm->token_mismatches);
        }
    }
}

static void dispatch_ready_event(bb_core_fsm_t *fsm, const bb_core_fsm_io_t *io)
{
    bb_job_t job;
    if (bb_take_event(fsm->core, &job) != BB_OK) {
        return;
    }

    bool storage_ready = (io->storage_is_ready != NULL) && io->storage_is_ready(io->ctx);
    bool can_dispatch = fsm->writer_ready &&
                        storage_ready &&
                        (io->send_write_req != NULL) &&
                        (fsm->next_event_id >= 1UL) &&
                        (fsm->next_event_id <= BB_STORAGE_MAX_EVENT_ID);

    if (!can_dispatch) {
        (void)bb_complete(fsm->core, job.token, BB_COMPLETE_FAIL);
        return;
    }

    bb_write_req_t req;
    memset(&req, 0, sizeof(req));
    req.job = job;
    req.event_id = fsm->next_event_id;
    req.event_flags = fsm->active_trigger_flag;
    req.sample_rate_hz = fsm->cfg.sample_rate_hz;
    req.sensor0_storage_id = fsm->cfg.sensor0_storage_id;
    req.sensor1_storage_id = fsm->cfg.sensor1_storage_id;

    if (io->send_write_req(io->ctx, &req)) {
        fsm->next_event_id = (fsm->next_event_id < BB_STORAGE_MAX_EVENT_ID)
            ? (fsm->next_event_id + 1UL)
            : 0UL;
        bump_u32(&fsm->events_dispatched);
    } else {
        bump_u32(&fsm->stats.write_req_drops);
        (void)bb_complete(fsm->core, job.token, BB_COMPLETE_FAIL);
    }
}

void bb_core_fsm_step(bb_core_fsm_t *fsm, const bb_core_fsm_io_t *io)
{
    if (fsm == NULL || fsm->core == NULL || io == NULL || io->now_us == NULL) {
        return;
    }

    /* 1. Process completion tokens first so leased event_buf unlocks promptly. */
    drain_completions(fsm, io);

    /* 2. Wait boundedly for first sample, then drain up to MAX_DRAIN_PER_ITER - 1. */
    if (io->recv_sample != NULL) {
        bb_sample_msg_t msg;
        if (io->recv_sample(io->ctx, &msg, fsm->cfg.tick_wait_ms)) {
            int64_t t = io->now_us(io->ctx);
            if (t >= 0) {
                (void)bb_core_fsm_handle_sample_msg(fsm, &msg, (uint64_t)t);
            }
            for (uint32_t i = 1U; i < BB_CORE_FSM_MAX_DRAIN_PER_ITER; i++) {
                if (!io->recv_sample(io->ctx, &msg, 0U)) {
                    break;
                }
                t = io->now_us(io->ctx);
                if (t >= 0) {
                    (void)bb_core_fsm_handle_sample_msg(fsm, &msg, (uint64_t)t);
                }
            }
        }
    }

    /* 3. Advance monotonic clock unconditionally (handles post-capture timeout). */
    int64_t now = io->now_us(io->ctx);
    if (now >= 0) {
        (void)bb_tick(fsm->core, (uint64_t)now);
    }

    /* 4. Dispatch ready event to Storage writer or release lease immediately. */
    dispatch_ready_event(fsm, io);
}

bb_core_fsm_health_t bb_core_fsm_get_sensor_health(const bb_core_fsm_t *fsm,
                                                   bb_core_sensor_id_t sensor,
                                                   uint64_t now_us)
{
    if (fsm == NULL || (sensor != BB_SENSOR_0 && sensor != BB_SENSOR_1)) {
        return BB_FSM_HEALTH_UNAVAILABLE;
    }

    const bb_core_fsm_sensor_state_t *s = &fsm->sensors[sensor];
    if (!s->initialized) {
        return BB_FSM_HEALTH_UNAVAILABLE;
    }
    if (s->last_read_err) {
        return BB_FSM_HEALTH_FAULT;
    }
    if (!s->has_valid_sample) {
        return BB_FSM_HEALTH_INIT_ONLY;
    }
    if (now_us > s->last_valid_us &&
        (now_us - s->last_valid_us) > BB_CORE_FSM_STALE_TIMEOUT_US) {
        return BB_FSM_HEALTH_FAULT;
    }
    return BB_FSM_HEALTH_OK;
}
