/**
 ******************************************************************************
 * @file    bsp_timer.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   定时器底层驱动实现
 ******************************************************************************
 */

#include "bsp_timer.h"
#include "board_config.h"
#include "at32f403_periph.h"

/* ==================== 私有变量 ==================== */
static volatile uint32_t systick_count = 0;
static void (*timer_callbacks[5])(void) = {NULL};  // TIM1-TIM5回调

/* ==================== 系统时钟实现 ==================== */

/**
 * @brief  初始化SysTick（1ms中断）
 * @param  None
 * @retval 0: 成功
 */
int bsp_systick_init(void)
{
    // 配置SysTick为1ms中断
    // SysTick时钟 = 240MHz
    // 计数值 = 240MHz / 1000 = 240000
    if (systick_clock_source_config(SYSTICK_CLOCK_SOURCE_AHBCLK_DIV8) != ERROR) {
        // 时钟源 = 240MHz / 8 = 30MHz
        // 计数值 = 30MHz / 1000 = 30000
        SysTick_Config(30000);
        return 0;
    }

    return -1;
}

/**
 * @brief  获取系统时钟（毫秒）
 * @param  None
 * @retval 系统时钟 (ms)
 */
uint32_t bsp_get_tick(void)
{
    return systick_count;
}

/**
 * @brief  延时（毫秒）
 * @param  ms: 延时时间
 * @retval None
 */
void bsp_delay_ms(uint32_t ms)
{
    uint32_t start = systick_count;
    while ((systick_count - start) < ms);
}

/**
 * @brief  微秒延时（使用循环）
 * @param  us: 延时时间
 * @retval None
 * @note   240MHz下，每个循环约4个时钟周期，1us需要约60次循环
 */
void bsp_delay_us(uint32_t us)
{
    uint32_t loops = us * 60;  // 240MHz / 4 cycles per loop
    while (loops--) {
        __NOP();
    }
}

/**
 * @brief  SysTick中断处理函数
 * @param  None
 * @retval None
 */
void SysTick_Handler(void)
{
    systick_count++;
}

/* ==================== TIM2 ADC触发实现 ==================== */

/**
 * @brief  初始化TIM2用于ADC触发
 * @note   TIM2配置为主模式，输出触发信号给ADC
 *         触发频率 = PWM频率（在PWM中心点触发）
 * @param  frequency: PWM频率 (Hz)
 * @retval 0: 成功, -1: 失败
 */
int bsp_timer2_adc_trigger_init(uint32_t frequency)
{
    tmr_base_init_type tmr_base_struct;
    tmr_output_config_type tmr_output_struct;

    // 使能TIM2时钟
    crm_periph_clock_enable(CRM_TMR2_PERIPH_CLOCK, TRUE);

    // 计算定时器参数
    // TIM2时钟 = APB1 * 2 = 240MHz
    // ARR = 时钟 / 频率 / 2 (中心对齐模式计数两次)
    uint32_t timer_clock = APB1_CLOCK * 2;
    uint32_t period = timer_clock / frequency / 2;

    // 基本配置
    tmr_base_default_para_init(&tmr_base_struct);
    tmr_base_struct.tmr_period = period - 1;
    tmr_base_struct.tmr_div = 0;  // 不分频
    tmr_base_struct.tmr_clock_division = TMR_CLOCK_DIV1;
    tmr_base_struct.tmr_count_mode = TMR_COUNT_UP;
    tmr_base_init(TMR2, &tmr_base_struct);

    // 配置输出比较模式（用于生成TRGO）
    tmr_output_default_para_init(&tmr_output_struct);
    tmr_output_struct.oc_mode = TMR_OUTPUT_CONTROL_PWM_MODE_A;
    tmr_output_struct.oc_output_state = TRUE;
    tmr_output_struct.oc_polarity = TMR_OUTPUT_ACTIVE_HIGH;
    tmr_output_struct.oc_idle_state = FALSE;
    tmr_output_channel_config(TMR2, TMR_SELECT_CHANNEL_1, &tmr_output_struct);

    // 设置比较值为周期的一半（在中心点触发）
    tmr_channel_value_set(TMR2, TMR_SELECT_CHANNEL_1, period / 2);

    // 配置主模式输出（TRGO）
    // 使用OC1REF作为触发输出
    tmr_sub_sync_mode_set(TMR2, TRUE);
    tmr_output_channel_buffer_enable(TMR2, TMR_SELECT_CHANNEL_1, TRUE);

    // 使能ARR预装载
    tmr_period_buffer_enable(TMR2, TRUE);

    return 0;
}

/**
 * @brief  启动TIM2
 * @param  None
 * @retval None
 */
void bsp_timer2_start(void)
{
    tmr_counter_enable(TMR2, TRUE);
}

/**
 * @brief  停止TIM2
 * @param  None
 * @retval None
 */
void bsp_timer2_stop(void)
{
    tmr_counter_enable(TMR2, FALSE);
}

/* ==================== 通用定时器实现 ==================== */

/**
 * @brief  获取定时器寄存器指针
 * @param  timer_num: 定时器编号
 * @retval 定时器寄存器指针
 */
static tmr_type* bsp_timer_get_instance(uint8_t timer_num)
{
    switch (timer_num) {
        case 1: return TMR1;
        case 2: return TMR2;
        case 3: return TMR3;
        case 4: return TMR4;
        case 5: return TMR5;
        default: return NULL;
    }
}

/**
 * @brief  初始化通用定时器
 * @param  timer_num: 定时器编号 (2-5)
 * @param  frequency: 定时器频率 (Hz)
 * @param  enable_irq: 使能中断
 * @retval 0: 成功, -1: 失败
 */
int bsp_timer_init(uint8_t timer_num, uint32_t frequency, bool enable_irq)
{
    tmr_type *timer = bsp_timer_get_instance(timer_num);
    if (timer == NULL) {
        return -1;
    }

    // 使能时钟
    switch (timer_num) {
        case 2: crm_periph_clock_enable(CRM_TMR2_PERIPH_CLOCK, TRUE); break;
        case 3: crm_periph_clock_enable(CRM_TMR3_PERIPH_CLOCK, TRUE); break;
        case 4: crm_periph_clock_enable(CRM_TMR4_PERIPH_CLOCK, TRUE); break;
        case 5: crm_periph_clock_enable(CRM_TMR5_PERIPH_CLOCK, TRUE); break;
        default: return -1;
    }

    // 计算定时器参数
    uint32_t timer_clock = (timer_num == 1) ? (APB2_CLOCK * 2) : (APB1_CLOCK * 2);
    uint32_t period = timer_clock / frequency;

    // 配置定时器
    tmr_base_init_type tmr_base_struct;
    tmr_base_default_para_init(&tmr_base_struct);
    tmr_base_struct.tmr_period = period - 1;
    tmr_base_struct.tmr_div = 0;
    tmr_base_struct.tmr_clock_division = TMR_CLOCK_DIV1;
    tmr_base_struct.tmr_count_mode = TMR_COUNT_UP;
    tmr_base_init(timer, &tmr_base_struct);

    // 使能ARR预装载
    tmr_period_buffer_enable(timer, TRUE);

    // 配置中断
    if (enable_irq) {
        tmr_interrupt_enable(timer, TMR_OVF_INT, TRUE);

        // 配置NVIC
        IRQn_Type irqn;
        switch (timer_num) {
            case 2: irqn = TMR2_GLOBAL_IRQn; break;
            case 3: irqn = TMR3_GLOBAL_IRQn; break;
            case 4: irqn = TMR4_GLOBAL_IRQn; break;
            case 5: irqn = TMR5_GLOBAL_IRQn; break;
            default: return -1;
        }
        nvic_irq_enable(irqn, 2, 0);
    }

    return 0;
}

/**
 * @brief  启动定时器
 * @param  timer_num: 定时器编号
 * @retval None
 */
void bsp_timer_start(uint8_t timer_num)
{
    tmr_type *timer = bsp_timer_get_instance(timer_num);
    if (timer != NULL) {
        tmr_counter_enable(timer, TRUE);
    }
}

/**
 * @brief  停止定时器
 * @param  timer_num: 定时器编号
 * @retval None
 */
void bsp_timer_stop(uint8_t timer_num)
{
    tmr_type *timer = bsp_timer_get_instance(timer_num);
    if (timer != NULL) {
        tmr_counter_enable(timer, FALSE);
    }
}

/**
 * @brief  获取定时器计数值
 * @param  timer_num: 定时器编号
 * @retval 计数值
 */
uint32_t bsp_timer_get_count(uint8_t timer_num)
{
    tmr_type *timer = bsp_timer_get_instance(timer_num);
    if (timer != NULL) {
        return tmr_counter_value_get(timer);
    }
    return 0;
}

/**
 * @brief  复位定时器计数
 * @param  timer_num: 定时器编号
 * @retval None
 */
void bsp_timer_reset_count(uint8_t timer_num)
{
    tmr_type *timer = bsp_timer_get_instance(timer_num);
    if (timer != NULL) {
        tmr_counter_value_set(timer, 0);
    }
}

/**
 * @brief  注册定时器回调
 * @param  timer_num: 定时器编号
 * @param  callback: 回调函数
 * @retval None
 */
void bsp_timer_register_callback(uint8_t timer_num, void (*callback)(void))
{
    if (timer_num >= 1 && timer_num <= 5) {
        timer_callbacks[timer_num - 1] = callback;
    }
}

/* ==================== 定时器中断处理 ==================== */

/**
 * @brief  TIM2中断处理函数
 * @param  None
 * @retval None
 */
void TMR2_GLOBAL_IRQHandler(void)
{
    if (tmr_flag_get(TMR2, TMR_OVF_FLAG) != RESET) {
        tmr_flag_clear(TMR2, TMR_OVF_FLAG);
        if (timer_callbacks[1] != NULL) {
            timer_callbacks[1]();
        }
    }
}

/**
 * @brief  TIM3中断处理函数
 * @param  None
 * @retval None
 */
void TMR3_GLOBAL_IRQHandler(void)
{
    if (tmr_flag_get(TMR3, TMR_OVF_FLAG) != RESET) {
        tmr_flag_clear(TMR3, TMR_OVF_FLAG);
        if (timer_callbacks[2] != NULL) {
            timer_callbacks[2]();
        }
    }
}

/**
 * @brief  TIM4中断处理函数
 * @param  None
 * @retval None
 */
void TMR4_GLOBAL_IRQHandler(void)
{
    if (tmr_flag_get(TMR4, TMR_OVF_FLAG) != RESET) {
        tmr_flag_clear(TMR4, TMR_OVF_FLAG);
        if (timer_callbacks[3] != NULL) {
            timer_callbacks[3]();
        }
    }
}

/**
 * @brief  TIM5中断处理函数
 * @param  None
 * @retval None
 */
void TMR5_GLOBAL_IRQHandler(void)
{
    if (tmr_flag_get(TMR5, TMR_OVF_FLAG) != RESET) {
        tmr_flag_clear(TMR5, TMR_OVF_FLAG);
        if (timer_callbacks[4] != NULL) {
            timer_callbacks[4]();
        }
    }
}
