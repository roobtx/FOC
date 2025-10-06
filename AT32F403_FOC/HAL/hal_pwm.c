/**
 ******************************************************************************
 * @file    hal_pwm.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   PWM硬件抽象层实现
 ******************************************************************************
 */

#include "hal_pwm.h"
#include "bsp_pwm.h"
#include <string.h>

/* ==================== 私有变量 ==================== */
static pwm_state_t pwm_state = {0};
static void (*pwm_callback)(void) = NULL;

/* ==================== PWM初始化 ==================== */
/**
 * @brief  初始化PWM
 * @param  config: PWM配置参数
 * @retval HAL状态
 */
hal_status_t hal_pwm_init(const pwm_config_t *config)
{
    if (config == NULL) {
        return HAL_ERROR;
    }

    // 调用底层驱动初始化
    if (bsp_pwm_init(config->frequency, config->deadtime_ns) != 0) {
        return HAL_ERROR;
    }

    // 保存状态
    pwm_state.frequency = config->frequency;
    pwm_state.top_value = bsp_pwm_get_period();
    pwm_state.duty_u = 0.5f;
    pwm_state.duty_v = 0.5f;
    pwm_state.duty_w = 0.5f;
    pwm_state.enabled = false;

    // 设置初始占空比为50%（中点）
    hal_pwm_set_duty_all(0.5f, 0.5f, 0.5f);

    return HAL_OK;
}

/**
 * @brief  反初始化PWM
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_pwm_deinit(void)
{
    // 禁用PWM
    hal_pwm_disable();

    // 调用底层驱动反初始化
    if (bsp_pwm_deinit() != 0) {
        return HAL_ERROR;
    }

    // 清除状态
    memset(&pwm_state, 0, sizeof(pwm_state));
    pwm_callback = NULL;

    return HAL_OK;
}

/* ==================== PWM控制 ==================== */
/**
 * @brief  设置单相PWM占空比
 * @param  phase: PWM相位 (U/V/W)
 * @param  duty: 占空比 (0.0 - 1.0)
 * @retval None
 */
void hal_pwm_set_duty(pwm_phase_t phase, float duty)
{
    // 限制占空比范围
    if (duty < 0.0f) duty = 0.0f;
    if (duty > 1.0f) duty = 1.0f;

    // 保存状态
    switch (phase) {
        case PWM_PHASE_U:
            pwm_state.duty_u = duty;
            bsp_pwm_set_duty(1, duty);
            break;
        case PWM_PHASE_V:
            pwm_state.duty_v = duty;
            bsp_pwm_set_duty(2, duty);
            break;
        case PWM_PHASE_W:
            pwm_state.duty_w = duty;
            bsp_pwm_set_duty(3, duty);
            break;
        default:
            break;
    }
}

/**
 * @brief  批量设置三相PWM占空比
 * @param  duty_u: U相占空比 (0.0 - 1.0)
 * @param  duty_v: V相占空比 (0.0 - 1.0)
 * @param  duty_w: W相占空比 (0.0 - 1.0)
 * @retval None
 */
void hal_pwm_set_duty_all(float duty_u, float duty_v, float duty_w)
{
    // 限制占空比范围
    if (duty_u < 0.0f) duty_u = 0.0f;
    if (duty_u > 1.0f) duty_u = 1.0f;
    if (duty_v < 0.0f) duty_v = 0.0f;
    if (duty_v > 1.0f) duty_v = 1.0f;
    if (duty_w < 0.0f) duty_w = 0.0f;
    if (duty_w > 1.0f) duty_w = 1.0f;

    // 保存状态
    pwm_state.duty_u = duty_u;
    pwm_state.duty_v = duty_v;
    pwm_state.duty_w = duty_w;

    // 设置PWM
    bsp_pwm_set_duty(1, duty_u);
    bsp_pwm_set_duty(2, duty_v);
    bsp_pwm_set_duty(3, duty_w);
}

/**
 * @brief  直接设置PWM比较值（高级用法）
 * @param  phase: PWM相位
 * @param  compare: 比较值 (0 - top_value)
 * @retval None
 */
void hal_pwm_set_compare(pwm_phase_t phase, uint32_t compare)
{
    uint8_t channel = (uint8_t)phase + 1;
    bsp_pwm_set_compare(channel, compare);

    // 更新状态
    float duty = (float)compare / (float)pwm_state.top_value;
    switch (phase) {
        case PWM_PHASE_U:
            pwm_state.duty_u = duty;
            break;
        case PWM_PHASE_V:
            pwm_state.duty_v = duty;
            break;
        case PWM_PHASE_W:
            pwm_state.duty_w = duty;
            break;
        default:
            break;
    }
}

/* ==================== PWM使能控制 ==================== */
/**
 * @brief  启用PWM输出
 * @param  None
 * @retval None
 */
void hal_pwm_enable(void)
{
    bsp_pwm_enable();
    pwm_state.enabled = true;
}

/**
 * @brief  禁用PWM输出
 * @param  None
 * @retval None
 */
void hal_pwm_disable(void)
{
    bsp_pwm_disable();
    pwm_state.enabled = false;
}

/**
 * @brief  紧急刹车（所有下桥臂导通）
 * @param  None
 * @retval None
 */
void hal_pwm_emergency_brake(void)
{
    bsp_pwm_emergency_brake();
    pwm_state.enabled = false;
}

/**
 * @brief  释放刹车，恢复正常模式
 * @param  None
 * @retval None
 */
void hal_pwm_release_brake(void)
{
    // 恢复之前的占空比
    hal_pwm_set_duty_all(pwm_state.duty_u, pwm_state.duty_v, pwm_state.duty_w);
}

/* ==================== PWM信息获取 ==================== */
/**
 * @brief  获取PWM计数器顶值
 * @param  None
 * @retval 顶值
 */
uint32_t hal_pwm_get_top(void)
{
    return pwm_state.top_value;
}

/**
 * @brief  获取当前PWM频率
 * @param  None
 * @retval 频率 (Hz)
 */
uint32_t hal_pwm_get_frequency(void)
{
    return pwm_state.frequency;
}

/**
 * @brief  获取PWM状态
 * @param  state: 状态结构体指针
 * @retval HAL状态
 */
hal_status_t hal_pwm_get_state(pwm_state_t *state)
{
    if (state == NULL) {
        return HAL_ERROR;
    }

    memcpy(state, &pwm_state, sizeof(pwm_state_t));
    return HAL_OK;
}

/**
 * @brief  检查PWM是否使能
 * @param  None
 * @retval true: 已使能, false: 未使能
 */
bool hal_pwm_is_enabled(void)
{
    return pwm_state.enabled;
}

/* ==================== PWM中断回调 ==================== */
/**
 * @brief  注册PWM更新中断回调函数
 * @param  callback: 回调函数指针
 * @retval HAL状态
 */
hal_status_t hal_pwm_register_callback(void (*callback)(void))
{
    pwm_callback = callback;
    return HAL_OK;
}

/**
 * @brief  PWM更新中断回调（弱定义，用户可重载）
 * @param  None
 * @retval None
 */
__attribute__((weak)) void hal_pwm_update_callback(void)
{
    // 用户可以重载此函数
}

/**
 * @brief  TIM1更新中断处理函数
 * @param  None
 * @retval None
 */
void TMR1_OVF_TMR10_IRQHandler(void)
{
    // TODO: 检查中断标志

    // 调用回调函数
    if (pwm_callback != NULL) {
        pwm_callback();
    }

    hal_pwm_update_callback();

    // TODO: 清除中断标志
}

/* ==================== 死区时间配置 ==================== */
/**
 * @brief  设置死区时间
 * @param  deadtime_ns: 死区时间 (纳秒)
 * @retval HAL状态
 */
hal_status_t hal_pwm_set_deadtime(uint32_t deadtime_ns)
{
    // 需要重新初始化定时器
    bool was_enabled = pwm_state.enabled;

    if (was_enabled) {
        hal_pwm_disable();
    }

    // 重新初始化
    if (bsp_pwm_init(pwm_state.frequency, deadtime_ns) != 0) {
        return HAL_ERROR;
    }

    // 恢复占空比
    hal_pwm_set_duty_all(pwm_state.duty_u, pwm_state.duty_v, pwm_state.duty_w);

    if (was_enabled) {
        hal_pwm_enable();
    }

    return HAL_OK;
}

/**
 * @brief  获取当前死区时间
 * @param  None
 * @retval 死区时间 (纳秒)
 */
uint32_t hal_pwm_get_deadtime(void)
{
    // 从配置返回
    return PWM_DEADTIME_NS;
}

/* ==================== PWM频率配置 ==================== */
/**
 * @brief  设置PWM频率
 * @param  frequency: 频率 (Hz)
 * @retval HAL状态
 */
hal_status_t hal_pwm_set_frequency(uint32_t frequency)
{
    if (bsp_pwm_set_frequency(frequency) != 0) {
        return HAL_ERROR;
    }

    pwm_state.frequency = frequency;
    pwm_state.top_value = bsp_pwm_get_period();

    // 恢复占空比
    hal_pwm_set_duty_all(pwm_state.duty_u, pwm_state.duty_v, pwm_state.duty_w);

    return HAL_OK;
}

/* ==================== PWM极性配置 ==================== */
/**
 * @brief  设置PWM输出极性
 * @param  phase: PWM相位
 * @param  high_polarity: 高侧极性 (true: 高电平有效, false: 低电平有效)
 * @param  low_polarity: 低侧极性
 * @retval HAL状态
 */
hal_status_t hal_pwm_set_polarity(pwm_phase_t phase, bool high_polarity, bool low_polarity)
{
    // TODO: 实现极性配置
    // 需要访问TIM寄存器设置CCER寄存器的CCxP和CCxNP位
    (void)phase;
    (void)high_polarity;
    (void)low_polarity;

    return HAL_OK;
}
