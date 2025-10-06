/**
 ******************************************************************************
 * @file    current_loop.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   FOC电流环控制实现
 ******************************************************************************
 */

#include "current_loop.h"
#include "hal_adc.h"
#include "hal_pwm.h"
#include <string.h>
#include <math.h>

/* ==================== 私有函数声明 ==================== */
static void current_loop_pi_control(current_loop_state_t *state, float vbus);
static void current_loop_decoupling(current_loop_state_t *state);
static void current_loop_modulate(current_loop_state_t *state, float vbus);

/* ==================== 初始化函数 ==================== */

/**
 * @brief  初始化电流环控制器
 */
hal_status_t current_loop_init(current_loop_state_t *state,
                                const current_loop_config_t *config,
                                motor_state_t *motor_state,
                                motor_config_t *motor_config)
{
    if (state == NULL || config == NULL || motor_state == NULL || motor_config == NULL) {
        return HAL_ERROR;
    }

    // 清零状态
    memset(state, 0, sizeof(current_loop_state_t));

    // 保存配置
    memcpy(&state->config, config, sizeof(current_loop_config_t));

    // 保存电机状态指针
    state->motor_state = motor_state;
    state->motor_config = motor_config;

    // 初始化d轴PI控制器
    state->pid_d.kp = config->kp_d;
    state->pid_d.ki = config->ki_d;
    state->pid_d.kd = 0.0f;
    state->pid_d.integral = 0.0f;
    state->pid_d.prev_error = 0.0f;
    state->pid_d.output_min = -config->voltage_max_ratio;
    state->pid_d.output_max = config->voltage_max_ratio;

    // 初始化q轴PI控制器
    state->pid_q.kp = config->kp_q;
    state->pid_q.ki = config->ki_q;
    state->pid_q.kd = 0.0f;
    state->pid_q.integral = 0.0f;
    state->pid_q.prev_error = 0.0f;
    state->pid_q.output_min = -config->voltage_max_ratio;
    state->pid_q.output_max = config->voltage_max_ratio;

    // 默认模式
    state->mode = CURRENT_LOOP_OPENLOOP;
    state->enabled = false;
    state->initialized = true;

    return HAL_OK;
}

/**
 * @brief  反初始化电流环控制器
 */
hal_status_t current_loop_deinit(current_loop_state_t *state)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    state->initialized = false;
    state->enabled = false;

    return HAL_OK;
}

/* ==================== 控制函数 ==================== */

/**
 * @brief  使能电流环控制
 */
hal_status_t current_loop_enable(current_loop_state_t *state, bool enable)
{
    if (state == NULL || !state->initialized) {
        return HAL_ERROR;
    }

    if (enable && !state->enabled) {
        // 使能时重置控制器
        current_loop_reset(state);
    }

    state->enabled = enable;
    return HAL_OK;
}

/**
 * @brief  设置电流环模式
 */
hal_status_t current_loop_set_mode(current_loop_state_t *state, current_loop_mode_t mode)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    state->mode = mode;

    // 切换模式时重置控制器
    if (mode == CURRENT_LOOP_CURRENT) {
        current_loop_reset(state);
    }

    return HAL_OK;
}

/**
 * @brief  设置电流目标值
 */
hal_status_t current_loop_set_current(current_loop_state_t *state, float id_target, float iq_target)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    // 电流限幅
    current_loop_limit_current(&id_target, &iq_target, state->config.current_max);

    state->id_target = id_target;
    state->iq_target = iq_target;

    return HAL_OK;
}

/**
 * @brief  设置占空比（开环模式）
 */
hal_status_t current_loop_set_duty(current_loop_state_t *state, float duty, float angle)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    // 限制占空比
    CLAMP(duty, -1.0f, 1.0f);

    // 计算αβ电压
    float v_alpha = duty * cosf(angle);
    float v_beta = duty * sinf(angle);

    // 保存到状态
    state->motor_state->v_alpha = v_alpha;
    state->motor_state->v_beta = v_beta;
    state->motor_state->duty = fabsf(duty);

    return HAL_OK;
}

/**
 * @brief  电流环主循环（在FOC中断中调用）
 * @note   执行流程：
 *         1. 读取ADC电流
 *         2. Clarke变换 (abc → αβ)
 *         3. Park变换 (αβ → dq)
 *         4. PI控制
 *         5. 解耦补偿
 *         6. 电压限幅
 *         7. 反Park变换 (dq → αβ)
 *         8. SVPWM调制
 *         9. 更新PWM
 */
hal_status_t current_loop_run(current_loop_state_t *state, float vbus)
{
    if (state == NULL || !state->initialized || !state->enabled) {
        return HAL_ERROR;
    }

    motor_state_t *motor = state->motor_state;

    // 1. 读取三相电流
    adc_current_t currents;
    if (hal_adc_get_currents(&currents) != HAL_OK) {
        return HAL_ERROR;
    }

    // 2. Clarke变换 (abc → αβ)
    foc_clarke(currents.iu, currents.iv, currents.iw,
               &motor->i_alpha, &motor->i_beta);

    // 3. Park变换 (αβ → dq)
    foc_park(motor->i_alpha, motor->i_beta, motor->phase,
             &motor->id, &motor->iq);

    // 保存测量值
    state->id_measured = motor->id;
    state->iq_measured = motor->iq;

    // 计算电流幅值
    motor->i_abs = utils_vector_norm(motor->id, motor->iq);

    // 根据模式执行不同控制
    switch (state->mode) {
        case CURRENT_LOOP_CURRENT:
            // 4. PI控制
            current_loop_pi_control(state, vbus);

            // 5. 解耦补偿
            if (state->config.enable_decoupling) {
                current_loop_decoupling(state);
            }

            // 6. 电压限幅
            current_loop_limit_voltage(&state->vd_output, &state->vq_output,
                                       vbus, state->config.voltage_max_ratio);

            // 7. 反Park变换 (dq → αβ)
            foc_inv_park(state->vd_output, state->vq_output, motor->phase,
                        &motor->v_alpha, &motor->v_beta);
            break;

        case CURRENT_LOOP_DUTY:
            // 占空比模式：直接使用设定的αβ电压
            // (已在set_duty中设置)
            break;

        case CURRENT_LOOP_OPENLOOP:
        default:
            // 开环模式：零电压
            motor->v_alpha = 0.0f;
            motor->v_beta = 0.0f;
            break;
    }

    // 8. SVPWM调制
    current_loop_modulate(state, vbus);

    // 9. 更新PWM占空比
    hal_pwm_set_duty_all(state->duty_a, state->duty_b, state->duty_c);

    return HAL_OK;
}

/**
 * @brief  重置电流环控制器
 */
hal_status_t current_loop_reset(current_loop_state_t *state)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    // 重置PI控制器
    foc_pid_reset(&state->pid_d);
    foc_pid_reset(&state->pid_q);

    // 清零输出
    state->vd_output = 0.0f;
    state->vq_output = 0.0f;
    state->duty_a = 0.5f;
    state->duty_b = 0.5f;
    state->duty_c = 0.5f;

    return HAL_OK;
}

/* ==================== 私有函数实现 ==================== */

/**
 * @brief  PI控制器
 */
static void current_loop_pi_control(current_loop_state_t *state, float vbus)
{
    float dt = state->config.dt;

    // d轴PI控制
    float vd_pi = foc_pid_run(&state->pid_d, state->id_target,
                              state->id_measured, dt);

    // q轴PI控制
    float vq_pi = foc_pid_run(&state->pid_q, state->iq_target,
                              state->iq_measured, dt);

    // 归一化到母线电压
    state->vd_output = vd_pi * vbus;
    state->vq_output = vq_pi * vbus;
}

/**
 * @brief  解耦补偿
 * @note   补偿电感耦合和反电动势
 *         Vd = Vd_PI - ω*L*Iq
 *         Vq = Vq_PI + ω*L*Id + ω*λ
 */
static void current_loop_decoupling(current_loop_state_t *state)
{
    motor_state_t *motor = state->motor_state;
    motor_config_t *config = state->motor_config;

    float speed = motor->speed;  // 电角速度 (rad/s)
    float L = config->motor_l;
    float lambda = config->motor_flux_linkage;

    // d轴解耦
    float vd_decoupling = -speed * L * state->iq_measured;
    state->vd_output += vd_decoupling;

    // q轴解耦（包含反电动势）
    float vq_decoupling = speed * L * state->id_measured + speed * lambda;
    state->vq_output += vq_decoupling;
}

/**
 * @brief  SVPWM调制
 */
static void current_loop_modulate(current_loop_state_t *state, float vbus)
{
    motor_state_t *motor = state->motor_state;

    // SVPWM调制
    uint32_t pwm_period = hal_pwm_get_period();
    uint32_t ta, tb, tc, sector;

    foc_svm(motor->v_alpha, motor->v_beta,
            state->config.voltage_max_ratio, pwm_period,
            &ta, &tb, &tc, &sector);

    // 转换为占空比 (0-1)
    state->duty_a = (float)ta / pwm_period;
    state->duty_b = (float)tb / pwm_period;
    state->duty_c = (float)tc / pwm_period;

    // 计算实际占空比
    float max_duty = MAX(state->duty_a, MAX(state->duty_b, state->duty_c));
    float min_duty = MIN(state->duty_a, MIN(state->duty_b, state->duty_c));
    motor->duty = (max_duty - min_duty);

    // 保存母线电压
    motor->vbus = vbus;
}

/* ==================== 辅助函数 ==================== */

/**
 * @brief  获取当前电流
 */
hal_status_t current_loop_get_current(const current_loop_state_t *state, float *id, float *iq)
{
    if (state == NULL || id == NULL || iq == NULL) {
        return HAL_ERROR;
    }

    *id = state->id_measured;
    *iq = state->iq_measured;

    return HAL_OK;
}

/**
 * @brief  获取电流幅值
 */
float current_loop_get_current_magnitude(const current_loop_state_t *state)
{
    if (state == NULL) {
        return 0.0f;
    }

    return state->motor_state->i_abs;
}

/**
 * @brief  获取占空比
 */
hal_status_t current_loop_get_duty(const current_loop_state_t *state,
                                    float *duty_a, float *duty_b, float *duty_c)
{
    if (state == NULL || duty_a == NULL || duty_b == NULL || duty_c == NULL) {
        return HAL_ERROR;
    }

    *duty_a = state->duty_a;
    *duty_b = state->duty_b;
    *duty_c = state->duty_c;

    return HAL_OK;
}

/**
 * @brief  电流限幅（圆形限幅）
 * @note   保持相位不变，只限制幅值
 *         √(Id² + Iq²) ≤ Imax
 */
bool current_loop_limit_current(float *id, float *iq, float max_current)
{
    if (id == NULL || iq == NULL) {
        return false;
    }

    float i_mag = sqrtf(*id * *id + *iq * *iq);

    if (i_mag > max_current) {
        float scale = max_current / i_mag;
        *id *= scale;
        *iq *= scale;
        return true;  // 发生限幅
    }

    return false;  // 未限幅
}

/**
 * @brief  电压限幅（圆形限幅）
 * @note   考虑SVPWM的最大输出电压
 *         Vmax = Vbus * max_ratio / √3
 */
bool current_loop_limit_voltage(float *vd, float *vq, float vbus, float max_ratio)
{
    if (vd == NULL || vq == NULL) {
        return false;
    }

    // SVPWM最大输出电压（线性区）
    float v_max = vbus * max_ratio * SQRT3_BY_2;

    float v_mag = sqrtf(*vd * *vd + *vq * *vq);

    if (v_mag > v_max) {
        float scale = v_max / v_mag;
        *vd *= scale;
        *vq *= scale;
        return true;  // 发生限幅
    }

    return false;  // 未限幅
}
