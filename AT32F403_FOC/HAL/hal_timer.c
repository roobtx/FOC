/**
 ******************************************************************************
 * @file    hal_timer.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   定时器硬件抽象层实现
 ******************************************************************************
 */

#include "hal_timer.h"
#include "bsp_timer.h"
#include "board_config.h"

/* ==================== 私有变量 ==================== */
static struct {
    bool initialized[TIMER_COUNT];
    timer_config_t config[TIMER_COUNT];
    void (*callbacks[TIMER_COUNT])(void);
} timer_state = {0};

static uint32_t perf_counter_base = 0;

/* ==================== 私有函数 ==================== */
static void timer_irq_callback(timer_id_t timer);

/* ==================== 系统时钟实现 ==================== */

/**
 * @brief  初始化系统时钟（SysTick）
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_systick_init(void)
{
    if (bsp_systick_init() != 0) {
        return HAL_ERROR;
    }
    return HAL_OK;
}

/**
 * @brief  获取系统时钟（毫秒）
 * @param  None
 * @retval 系统时钟 (ms)
 */
uint32_t hal_get_tick(void)
{
    return bsp_get_tick();
}

/**
 * @brief  延时（毫秒）
 * @param  ms: 延时时间 (ms)
 * @retval None
 */
void hal_delay(uint32_t ms)
{
    bsp_delay_ms(ms);
}

/**
 * @brief  微秒延时
 * @param  us: 延时时间 (us)
 * @retval None
 */
void hal_delay_us(uint32_t us)
{
    bsp_delay_us(us);
}

/* ==================== 定时器管理实现 ==================== */

/**
 * @brief  初始化定时器
 * @param  timer: 定时器ID
 * @param  config: 定时器配置
 * @retval HAL状态
 */
hal_status_t hal_timer_init(timer_id_t timer, const timer_config_t *config)
{
    if (timer >= TIMER_COUNT || config == NULL) {
        return HAL_ERROR;
    }

    // 保存配置
    timer_state.config[timer] = *config;

    // TIM1已在PWM驱动中配置，跳过
    if (timer == TIMER_TIM1) {
        timer_state.initialized[timer] = true;
        return HAL_OK;
    }

    // 初始化BSP层定时器
    uint8_t timer_num = timer + 1;  // TIMER_TIM2=1 -> TIM2=2
    if (bsp_timer_init(timer_num, config->frequency, config->enable_interrupt) != 0) {
        return HAL_ERROR;
    }

    // 注册回调
    if (config->enable_interrupt) {
        bsp_timer_register_callback(timer_num, (void (*)(void))timer_irq_callback);
    }

    timer_state.initialized[timer] = true;
    return HAL_OK;
}

/**
 * @brief  反初始化定时器
 * @param  timer: 定时器ID
 * @retval HAL状态
 */
hal_status_t hal_timer_deinit(timer_id_t timer)
{
    if (timer >= TIMER_COUNT) {
        return HAL_ERROR;
    }

    timer_state.initialized[timer] = false;
    return HAL_OK;
}

/**
 * @brief  启动定时器
 * @param  timer: 定时器ID
 * @retval HAL状态
 */
hal_status_t hal_timer_start(timer_id_t timer)
{
    if (timer >= TIMER_COUNT || !timer_state.initialized[timer]) {
        return HAL_ERROR;
    }

    uint8_t timer_num = timer + 1;
    bsp_timer_start(timer_num);
    return HAL_OK;
}

/**
 * @brief  停止定时器
 * @param  timer: 定时器ID
 * @retval HAL状态
 */
hal_status_t hal_timer_stop(timer_id_t timer)
{
    if (timer >= TIMER_COUNT) {
        return HAL_ERROR;
    }

    uint8_t timer_num = timer + 1;
    bsp_timer_stop(timer_num);
    return HAL_OK;
}

/**
 * @brief  复位定时器计数
 * @param  timer: 定时器ID
 * @retval HAL状态
 */
hal_status_t hal_timer_reset(timer_id_t timer)
{
    if (timer >= TIMER_COUNT) {
        return HAL_ERROR;
    }

    uint8_t timer_num = timer + 1;
    bsp_timer_reset_count(timer_num);
    return HAL_OK;
}

/**
 * @brief  设置定时器周期
 * @param  timer: 定时器ID
 * @param  period: 周期 (定时器计数值)
 * @retval HAL状态
 */
hal_status_t hal_timer_set_period(timer_id_t timer, uint32_t period)
{
    if (timer >= TIMER_COUNT) {
        return HAL_ERROR;
    }

    // 直接操作寄存器（需要实现）
    // 暂不实现
    return HAL_OK;
}

/**
 * @brief  获取定时器计数值
 * @param  timer: 定时器ID
 * @retval 计数值
 */
uint32_t hal_timer_get_count(timer_id_t timer)
{
    if (timer >= TIMER_COUNT) {
        return 0;
    }

    uint8_t timer_num = timer + 1;
    return bsp_timer_get_count(timer_num);
}

/* ==================== ADC触发定时器实现 ==================== */

/**
 * @brief  初始化ADC触发定时器（TIM2）
 * @note   TIM2用于在PWM中心点触发ADC采样
 * @param  pwm_frequency: PWM频率 (Hz)
 * @retval HAL状态
 */
hal_status_t hal_timer_adc_trigger_init(uint32_t pwm_frequency)
{
    if (bsp_timer2_adc_trigger_init(pwm_frequency) != 0) {
        return HAL_ERROR;
    }

    timer_state.initialized[TIMER_TIM2] = true;
    return HAL_OK;
}

/**
 * @brief  启动ADC触发定时器
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_timer_adc_trigger_start(void)
{
    if (!timer_state.initialized[TIMER_TIM2]) {
        return HAL_ERROR;
    }

    bsp_timer2_start();
    return HAL_OK;
}

/**
 * @brief  停止ADC触发定时器
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_timer_adc_trigger_stop(void)
{
    bsp_timer2_stop();
    return HAL_OK;
}

/* ==================== 定时器中断回调实现 ==================== */

/**
 * @brief  注册定时器中断回调
 * @param  timer: 定时器ID
 * @param  callback: 回调函数
 * @retval HAL状态
 */
hal_status_t hal_timer_register_callback(timer_id_t timer, void (*callback)(void))
{
    if (timer >= TIMER_COUNT || callback == NULL) {
        return HAL_ERROR;
    }

    timer_state.callbacks[timer] = callback;
    return HAL_OK;
}

/**
 * @brief  定时器中断回调（弱定义，用户可重载）
 * @param  timer: 定时器ID
 * @retval None
 */
__attribute__((weak)) void hal_timer_callback(timer_id_t timer)
{
    // 用户可以重载此函数
}

/**
 * @brief  定时器内部IRQ回调
 * @param  timer: 定时器ID
 * @retval None
 */
static void timer_irq_callback(timer_id_t timer)
{
    // 调用用户回调
    if (timer < TIMER_COUNT && timer_state.callbacks[timer] != NULL) {
        timer_state.callbacks[timer]();
    }

    // 调用弱定义回调
    hal_timer_callback(timer);
}

/* ==================== 性能计数器实现 ==================== */

/**
 * @brief  初始化性能计数器（用于微秒级计时）
 * @note   使用TIM5作为性能计数器（32位定时器）
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_perf_counter_init(void)
{
    // 配置TIM5为1MHz计数（1us分辨率）
    timer_config_t config = {
        .frequency = 1000000,  // 1MHz
        .auto_reload = true,
        .enable_interrupt = false
    };

    if (hal_timer_init(TIMER_TIM4, &config) != HAL_OK) {
        return HAL_ERROR;
    }

    hal_timer_start(TIMER_TIM4);
    perf_counter_base = 0;

    return HAL_OK;
}

/**
 * @brief  获取性能计数器值（微秒）
 * @param  None
 * @retval 计数值 (us)
 */
uint32_t hal_perf_counter_get_us(void)
{
    uint32_t count = hal_timer_get_count(TIMER_TIM4);
    return count - perf_counter_base;
}

/**
 * @brief  复位性能计数器
 * @param  None
 * @retval None
 */
void hal_perf_counter_reset(void)
{
    perf_counter_base = hal_timer_get_count(TIMER_TIM4);
}
