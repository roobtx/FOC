/**
 ******************************************************************************
 * @file    bsp_pwm.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   PWM底层驱动（AT32F403 TIM1）
 ******************************************************************************
 */

#include "bsp_pwm.h"
#include "board_config.h"
#include "at32f403_periph.h"  // AT32固件库头文件

/* ==================== 私有变量 ==================== */
static uint32_t pwm_frequency = PWM_FREQUENCY;
static uint32_t pwm_period = 0;
static uint32_t deadtime_ticks = 0;
static bool pwm_enabled = false;

/* ==================== 私有函数 ==================== */
static void bsp_pwm_gpio_config(void);
static void bsp_pwm_timer_config(uint32_t frequency, uint32_t deadtime_ns);
static uint32_t bsp_pwm_calc_deadtime(uint32_t deadtime_ns);

/**
 * @brief  初始化PWM
 * @param  frequency: PWM频率 (Hz)
 * @param  deadtime_ns: 死区时间 (ns)
 * @retval 0: 成功, -1: 失败
 */
int bsp_pwm_init(uint32_t frequency, uint32_t deadtime_ns)
{
    pwm_frequency = frequency;

    // 使能时钟
    crm_periph_clock_enable(CRM_TMR1_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_GPIOB_PERIPH_CLOCK, TRUE);

    // 配置GPIO
    bsp_pwm_gpio_config();

    // 配置定时器
    bsp_pwm_timer_config(frequency, deadtime_ns);

    pwm_enabled = false;

    return 0;
}

/**
 * @brief  反初始化PWM
 * @param  None
 * @retval 0: 成功
 */
int bsp_pwm_deinit(void)
{
    // 禁用PWM输出
    tmr_output_enable(TMR1, FALSE);

    // 禁用定时器
    tmr_counter_enable(TMR1, FALSE);

    // 复位定时器
    crm_periph_reset(CRM_TMR1_PERIPH_RESET, TRUE);
    crm_periph_reset(CRM_TMR1_PERIPH_RESET, FALSE);

    pwm_enabled = false;

    return 0;
}

/**
 * @brief  配置PWM GPIO
 * @param  None
 * @retval None
 */
static void bsp_pwm_gpio_config(void)
{
    gpio_init_type gpio_init_struct;

    // 配置TIM1 PWM输出引脚为复用推挽输出
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode = GPIO_MODE_MUX;
    gpio_init_struct.gpio_out_type = GPIO_OUTPUT_PUSH_PULL;
    gpio_init_struct.gpio_pull = GPIO_PULL_NONE;
    gpio_init_struct.gpio_drive_strength = GPIO_DRIVE_STRENGTH_STRONGER;

    // U相高侧 (PA8 - TIM1_CH1)
    gpio_init_struct.gpio_pins = PWM_U_HIGH_PIN;
    gpio_init(PWM_U_HIGH_PORT, &gpio_init_struct);

    // V相高侧 (PA9 - TIM1_CH2)
    gpio_init_struct.gpio_pins = PWM_V_HIGH_PIN;
    gpio_init(PWM_V_HIGH_PORT, &gpio_init_struct);

    // W相高侧 (PA10 - TIM1_CH3)
    gpio_init_struct.gpio_pins = PWM_W_HIGH_PIN;
    gpio_init(PWM_W_HIGH_PORT, &gpio_init_struct);

    // U相低侧 (PB13 - TIM1_CH1N)
    gpio_init_struct.gpio_pins = PWM_U_LOW_PIN;
    gpio_init(PWM_U_LOW_PORT, &gpio_init_struct);

    // V相低侧 (PB14 - TIM1_CH2N)
    gpio_init_struct.gpio_pins = PWM_V_LOW_PIN;
    gpio_init(PWM_V_LOW_PORT, &gpio_init_struct);

    // W相低侧 (PB15 - TIM1_CH3N)
    gpio_init_struct.gpio_pins = PWM_W_LOW_PIN;
    gpio_init(PWM_W_LOW_PORT, &gpio_init_struct);

    // 使能引脚配置（可选）
    #ifdef PWM_ENABLE_PORT
    gpio_init_struct.gpio_mode = GPIO_MODE_OUTPUT;
    gpio_init_struct.gpio_pins = PWM_ENABLE_PIN;
    gpio_init(PWM_ENABLE_PORT, &gpio_init_struct);
    gpio_bits_reset(PWM_ENABLE_PORT, PWM_ENABLE_PIN);  // 初始禁用
    #endif
}

/**
 * @brief  配置PWM定时器
 * @param  frequency: PWM频率 (Hz)
 * @param  deadtime_ns: 死区时间 (ns)
 * @retval None
 */
static void bsp_pwm_timer_config(uint32_t frequency, uint32_t deadtime_ns)
{
    tmr_base_init_type tmr_base_struct;
    tmr_output_config_type tmr_output_struct;
    tmr_brkdt_config_type tmr_brkdt_struct;

    // 计算ARR值（中心对齐模式，计数两次）
    // PWM_freq = Timer_CLK / (ARR * 2)
    // ARR = Timer_CLK / (PWM_freq * 2)
    uint32_t timer_clock = APB2_CLOCK * 2;  // APB2预分频器不为1时，定时器时钟x2
    pwm_period = timer_clock / (frequency * 2);

    // 基本定时器配置
    tmr_base_default_para_init(&tmr_base_struct);
    tmr_base_struct.tmr_period = pwm_period - 1;
    tmr_base_struct.tmr_div = 0;  // 不分频
    tmr_base_struct.tmr_clock_div = TMR_CLOCK_DIV1;
    tmr_base_struct.tmr_cnt_dir = TMR_COUNT_UP;
    tmr_base_struct.tmr_pr_value_config = TMR_PR_IMMEDIATE;
    tmr_base_init(TMR1, &tmr_base_struct);

    // 设置中心对齐模式1（向上向下计数，向下计数时比较标志置位）
    tmr_cnt_dir_set(TMR1, TMR_COUNT_TWO_WAY_1);

    // 配置PWM输出通道
    tmr_output_default_para_init(&tmr_output_struct);
    tmr_output_struct.oc_mode = TMR_OUTPUT_CONTROL_PWM_MODE_A;
    tmr_output_struct.oc_output_state = TRUE;
    tmr_output_struct.oc_polarity = TMR_OUTPUT_ACTIVE_HIGH;
    tmr_output_struct.oc_idle_state = FALSE;
    tmr_output_struct.occ_output_state = TRUE;  // 互补输出使能
    tmr_output_struct.occ_polarity = TMR_OUTPUT_ACTIVE_HIGH;
    tmr_output_struct.occ_idle_state = FALSE;

    // 通道1 (U相)
    tmr_output_channel_config(TMR1, TMR_SELECT_CHANNEL_1, &tmr_output_struct);
    tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_1, pwm_period / 2);
    tmr_output_channel_buffer_enable(TMR1, TMR_SELECT_CHANNEL_1, TRUE);

    // 通道2 (V相)
    tmr_output_channel_config(TMR1, TMR_SELECT_CHANNEL_2, &tmr_output_struct);
    tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_2, pwm_period / 2);
    tmr_output_channel_buffer_enable(TMR1, TMR_SELECT_CHANNEL_2, TRUE);

    // 通道3 (W相)
    tmr_output_channel_config(TMR1, TMR_SELECT_CHANNEL_3, &tmr_output_struct);
    tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_3, pwm_period / 2);
    tmr_output_channel_buffer_enable(TMR1, TMR_SELECT_CHANNEL_3, TRUE);

    // 配置刹车和死区
    tmr_brkdt_default_para_init(&tmr_brkdt_struct);
    tmr_brkdt_struct.brk_enable = TRUE;  // 使能刹车功能
    tmr_brkdt_struct.brk_polarity = TMR_BRK_INPUT_ACTIVE_LOW;  // 刹车输入低电平有效
    tmr_brkdt_struct.auto_output_enable = FALSE;  // 禁用自动输出
    tmr_brkdt_struct.fcsodis_state = FALSE;
    tmr_brkdt_struct.fcsoen_state = FALSE;
    tmr_brkdt_struct.deadtime = bsp_pwm_calc_deadtime(deadtime_ns);
    tmr_brkdt_struct.wp_level = TMR_WP_OFF;
    tmr_brkdt_config(TMR1, &tmr_brkdt_struct);

    // 使能ARR预装载
    tmr_period_buffer_enable(TMR1, TRUE);

    // 使能定时器（但不使能PWM输出）
    tmr_counter_enable(TMR1, TRUE);
}

/**
 * @brief  计算死区时间寄存器值
 * @param  deadtime_ns: 死区时间 (ns)
 * @retval 死区时间寄存器值
 * @note   死区时间计算公式比较复杂，参考AT32 Reference Manual
 */
static uint32_t bsp_pwm_calc_deadtime(uint32_t deadtime_ns)
{
    // 定时器时钟周期 (ns)
    uint32_t timer_clock = APB2_CLOCK * 2;
    uint32_t t_dts_ns = 1000000000UL / timer_clock;  // 1个时钟周期的纳秒数

    // 死区时间寄存器值计算
    // DTG[7:5]=0xx: DT = DTG[7:0] × t_dts
    // DTG[7:5]=10x: DT = (64 + DTG[5:0]) × 2 × t_dts
    // DTG[7:5]=110: DT = (32 + DTG[4:0]) × 8 × t_dts
    // DTG[7:5]=111: DT = (32 + DTG[4:0]) × 16 × t_dts

    uint32_t dtg;

    if (deadtime_ns < 128 * t_dts_ns) {
        // 范围1: 0 ~ 127 × t_dts
        dtg = deadtime_ns / t_dts_ns;
    } else if (deadtime_ns < (64 + 63) * 2 * t_dts_ns) {
        // 范围2: 128 × t_dts ~ 254 × t_dts (实际是 (64+DTG[5:0]) × 2 × t_dts)
        dtg = 0x80 | ((deadtime_ns / (2 * t_dts_ns)) - 64);
    } else if (deadtime_ns < (32 + 31) * 8 * t_dts_ns) {
        // 范围3: 254 × t_dts ~ 504 × t_dts
        dtg = 0xC0 | ((deadtime_ns / (8 * t_dts_ns)) - 32);
    } else {
        // 范围4: 504 × t_dts ~ 1008 × t_dts
        dtg = 0xE0 | ((deadtime_ns / (16 * t_dts_ns)) - 32);
        if (dtg > 0xFF) dtg = 0xFF;  // 最大值限制
    }

    deadtime_ticks = dtg;
    return dtg;
}

/**
 * @brief  设置PWM占空比
 * @param  channel: 通道 (1-3)
 * @param  duty: 占空比 (0.0 - 1.0)
 * @retval None
 */
void bsp_pwm_set_duty(uint8_t channel, float duty)
{
    // 限制占空比范围
    if (duty < 0.0f) duty = 0.0f;
    if (duty > 1.0f) duty = 1.0f;

    // 计算比较值
    uint32_t compare = (uint32_t)(duty * pwm_period);

    // 设置通道比较值
    switch (channel) {
        case 1:
            tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_1, compare);
            break;
        case 2:
            tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_2, compare);
            break;
        case 3:
            tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_3, compare);
            break;
        default:
            break;
    }
}

/**
 * @brief  设置PWM比较值（直接）
 * @param  channel: 通道 (1-3)
 * @param  compare: 比较值 (0 - period)
 * @retval None
 */
void bsp_pwm_set_compare(uint8_t channel, uint32_t compare)
{
    // 限制比较值
    if (compare > pwm_period) compare = pwm_period;

    switch (channel) {
        case 1:
            tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_1, compare);
            break;
        case 2:
            tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_2, compare);
            break;
        case 3:
            tmr_channel_value_set(TMR1, TMR_SELECT_CHANNEL_3, compare);
            break;
        default:
            break;
    }
}

/**
 * @brief  启用PWM输出
 * @param  None
 * @retval None
 */
void bsp_pwm_enable(void)
{
    // 使能主输出
    tmr_output_enable(TMR1, TRUE);

    // 使能硬件引脚（如果有）
    #ifdef PWM_ENABLE_PORT
    gpio_bits_set(PWM_ENABLE_PORT, PWM_ENABLE_PIN);
    #endif

    pwm_enabled = true;
}

/**
 * @brief  禁用PWM输出
 * @param  None
 * @retval None
 */
void bsp_pwm_disable(void)
{
    // 禁用主输出
    tmr_output_enable(TMR1, FALSE);

    // 禁用硬件引脚（如果有）
    #ifdef PWM_ENABLE_PORT
    gpio_bits_reset(PWM_ENABLE_PORT, PWM_ENABLE_PIN);
    #endif

    pwm_enabled = false;
}

/**
 * @brief  紧急刹车（强制所有下桥臂导通）
 * @param  None
 * @retval None
 */
void bsp_pwm_emergency_brake(void)
{
    // 禁用PWM输出
    bsp_pwm_disable();

    // 设置所有通道占空比为0（下桥臂导通）
    bsp_pwm_set_duty(1, 0.0f);
    bsp_pwm_set_duty(2, 0.0f);
    bsp_pwm_set_duty(3, 0.0f);
}

/**
 * @brief  获取PWM周期值
 * @param  None
 * @retval 周期值
 */
uint32_t bsp_pwm_get_period(void)
{
    return pwm_period;
}

/**
 * @brief  获取PWM频率
 * @param  None
 * @retval 频率 (Hz)
 */
uint32_t bsp_pwm_get_frequency(void)
{
    return pwm_frequency;
}

/**
 * @brief  检查PWM是否使能
 * @param  None
 * @retval true: 已使能, false: 未使能
 */
bool bsp_pwm_is_enabled(void)
{
    return pwm_enabled;
}

/**
 * @brief  设置PWM频率
 * @param  frequency: 频率 (Hz)
 * @retval 0: 成功, -1: 失败
 */
int bsp_pwm_set_frequency(uint32_t frequency)
{
    bool was_enabled = pwm_enabled;

    // 禁用PWM
    if (was_enabled) {
        bsp_pwm_disable();
    }

    // 重新配置定时器
    bsp_pwm_timer_config(frequency, PWM_DEADTIME_NS);

    pwm_frequency = frequency;

    // 恢复使能状态
    if (was_enabled) {
        bsp_pwm_enable();
    }

    return 0;
}
