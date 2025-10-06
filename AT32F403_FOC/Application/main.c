/**
 ******************************************************************************
 * @file    main.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   主程序
 ******************************************************************************
 */

#include "board_config.h"
#include "foc_config.h"
#include "hal_common.h"
#include "hal_pwm.h"
#include "hal_adc.h"
#include "hal_timer.h"
#include "foc_math.h"
#include "current_loop.h"
#include "bsp_gpio.h"
#include "bsp_usart.h"

/* ==================== 私有变量 ==================== */
static volatile bool system_initialized = false;
static volatile uint32_t system_tick_ms = 0;

// 电机配置
static motor_config_t motor_config = {
    .motor_r = 0.1f,                        // 电阻 0.1Ω (待测量)
    .motor_l = 0.0001f,                     // 电感 100μH (待测量)
    .motor_flux_linkage = 0.005f,           // 磁链 5mWb (待测量)
    .motor_ld_lq_diff = 0.0f,               // 凸极差 (待测量)

    .observer_type = FOC_OBSERVER_MXLEMMING,
    .observer_gain = OBSERVER_GAIN,
    .observer_gain_slow = OBSERVER_GAIN_SLOW,
    .observer_offset = OBSERVER_OFFSET,

    .pll_kp = PLL_KP,
    .pll_ki = PLL_KI,

    .pole_pairs = 7,                        // 7对极 (根据实际电机)
    .max_current = CURRENT_MAX
};

// 电机状态
static motor_state_t motor_state = {0};

// 观测器状态
static observer_state_t observer_state = {0};

// PLL状态
static float pll_phase = 0.0f;
static float pll_speed = 0.0f;

// 电流环状态
static current_loop_state_t current_loop;

/* ==================== 私有函数声明 ==================== */
static void system_init(void);
static void system_clock_config(void);
static void peripheral_init(void);
static void motor_control_task(void);
static void led_task(void);

/**
 * @brief  主函数
 * @param  None
 * @retval None
 */
int main(void)
{
    // 系统初始化
    system_init();

    printf("\r\n");
    printf("*************************************************\r\n");
    printf("*  AT32F403 FOC Motor Controller v1.0.0        *\r\n");
    printf("*  Build: %s %s                       *\r\n", __DATE__, __TIME__);
    printf("*************************************************\r\n");
    printf("\r\n");

    // 延时等待系统稳定
    hal_delay_ms(100);

    // FOC数学库初始化
    foc_math_init();
    printf("[INFO] FOC math library initialized\r\n");

    // ADC偏置校准
    printf("[INFO] Calibrating ADC offset...\r\n");
    if (hal_adc_calibrate_offset(1000) == HAL_OK) {
        printf("[INFO] ADC calibration done\r\n");
    } else {
        printf("[ERROR] ADC calibration failed!\r\n");
    }

    // 初始化电流环控制器
    current_loop_config_t current_loop_cfg = {
        .kp_d = CURRENT_LOOP_KP_D,
        .ki_d = CURRENT_LOOP_KI_D,
        .kp_q = CURRENT_LOOP_KP_Q,
        .ki_q = CURRENT_LOOP_KI_Q,
        .enable_decoupling = true,
        .current_max = CURRENT_MAX,
        .current_max_brake = CURRENT_MAX_BRAKE,
        .voltage_max_ratio = SVPWM_MAX_MODULATION,
        .dt = FOC_CONTROL_PERIOD
    };

    if (current_loop_init(&current_loop, &current_loop_cfg,
                         &motor_state, &motor_config) == HAL_OK) {
        printf("[INFO] Current loop controller initialized\r\n");
    } else {
        printf("[ERROR] Current loop init failed!\r\n");
        while(1);
    }

    // 启用电流环（默认开环模式）
    current_loop_set_mode(&current_loop, CURRENT_LOOP_OPENLOOP);
    current_loop_enable(&current_loop, true);

    // 标记系统初始化完成
    system_initialized = true;
    printf("[INFO] System initialized successfully\r\n");
    printf("[INFO] Current mode: OPENLOOP\r\n");
    printf("\r\n");

    // 主循环
    while (1)
    {
        // LED任务（500ms）
        static uint32_t led_tick = 0;
        if (hal_get_tick() - led_tick > 500) {
            led_tick = hal_get_tick();
            led_task();
        }

        // 电机控制任务（在ADC中断中执行）
        // 这里主循环可以处理通讯、参数更新等低优先级任务

        // 示例：打印调试信息（1s）
        static uint32_t debug_tick = 0;
        if (hal_get_tick() - debug_tick > 1000) {
            debug_tick = hal_get_tick();

            // 读取电压和温度
            float vbus = hal_adc_get_vbus();
            float temp_fet = hal_adc_get_temp_fet();

            printf("[DEBUG] VBus: %.2fV, Temp: %.1fC, RPM: %.0f\r\n",
                   vbus, temp_fet, motor_state.rpm);
        }

        // 低功耗模式（可选）
        // __WFI();
    }
}

/**
 * @brief  系统初始化
 * @param  None
 * @retval None
 */
static void system_init(void)
{
    // 配置系统时钟
    system_clock_config();

    // 初始化外设
    peripheral_init();

    // 初始化SysTick（1ms）
    SysTick_Config(SYSTEM_CORE_CLOCK / 1000);
}

/**
 * @brief  配置系统时钟到240MHz
 * @param  None
 * @retval None
 */
static void system_clock_config(void)
{
    // TODO: 配置AT32时钟到240MHz
    // 这里需要根据AT32F403的时钟树配置
    // 通常步骤：
    // 1. 使能外部晶振 (HSE)
    // 2. 配置PLL倍频系数
    // 3. 等待PLL锁定
    // 4. 切换系统时钟到PLL
    // 5. 配置APB1/APB2分频器

    /* 示例代码（需要AT32库函数）:

    // 使能HSE
    RCC_HSEConfig(RCC_HSE_ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_HSERDY) == RESET);

    // 配置PLL (假设外部晶振8MHz, 倍频到240MHz)
    RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMult_30); // 8MHz * 30 = 240MHz
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

    // Flash等待周期
    FLASH_SetLatency(FLASH_Latency_7);

    // 配置AHB, APB1, APB2分频器
    RCC_HCLKConfig(RCC_SYSCLK_Div1);      // AHB = 240MHz
    RCC_PCLK1Config(RCC_HCLK_Div2);       // APB1 = 120MHz
    RCC_PCLK2Config(RCC_HCLK_Div2);       // APB2 = 120MHz

    // 切换系统时钟到PLL
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);

    */
}

/**
 * @brief  初始化外设
 * @param  None
 * @retval None
 */
static void peripheral_init(void)
{
    // GPIO初始化（LED等）
    bsp_gpio_init();

    // USART初始化（调试串口）
    bsp_usart1_init(USART_MAIN_BAUDRATE);

    // PWM初始化
    pwm_config_t pwm_cfg = {
        .frequency = PWM_FREQUENCY,
        .deadtime_ns = PWM_DEADTIME_NS,
        .max_duty = 0.95f,
        .complementary = true,
        .brake_enable = true
    };

    if (hal_pwm_init(&pwm_cfg) != HAL_OK) {
        // 错误处理
        while(1);
    }

    // ADC初始化
    adc_config_t adc_cfg = {
        .trigger_mode = ADC_TRIGGER_TIMER,
        .sample_rate = FOC_CONTROL_FREQUENCY,
        .use_dma = true,
        .continuous = true
    };

    if (hal_adc_init(&adc_cfg) != HAL_OK) {
        // 错误处理
        while(1);
    }

    // 注册ADC完成回调
    hal_adc_register_callback(motor_control_task);

    // 启动ADC
    hal_adc_start();

    // CAN初始化（可选）
    // TODO: 实现CAN初始化
}

/**
 * @brief  电机控制任务（在ADC中断中调用，30kHz）
 * @param  None
 * @retval None
 *
 * @note   执行流程：
 *         1. 读取ADC电流 (current_loop内部)
 *         2. Clarke变换 (abc → αβ)
 *         3. Park变换 (αβ → dq)
 *         4. 观测器更新（位置估算）
 *         5. PLL速度估算
 *         6. 电流环PI控制
 *         7. 反Park变换 (dq → αβ)
 *         8. SVPWM调制
 *         9. 更新PWM占空比
 */
static void motor_control_task(void)
{
    if (!system_initialized) {
        return;
    }

    // 读取母线电压
    float vbus = hal_adc_get_vbus();

    // ==================== 电流环控制 ====================
    // 电流环run()函数内部完成：
    // - ADC采样
    // - Clarke/Park变换
    // - PI控制
    // - 反Park变换
    // - SVPWM调制
    // - PWM更新
    current_loop_run(&current_loop, vbus);

    // ==================== 观测器和速度估算 ====================
    // 使用电流环计算出的v_alpha, v_beta来更新观测器
    float gamma_now = motor_config.observer_gain;

    // 观测器更新（无感位置估算）
    foc_observer_update(motor_state.v_alpha, motor_state.v_beta,
                        motor_state.i_alpha, motor_state.i_beta,
                        FOC_CONTROL_PERIOD, &observer_state,
                        &motor_state.phase, &motor_config, gamma_now);

    // PLL速度估算
    foc_pll_run(motor_state.phase, FOC_CONTROL_PERIOD,
                &pll_phase, &pll_speed, &motor_config);

    motor_state.speed = pll_speed;
    motor_state.rpm = pll_speed * RAD_S_TO_RPM / motor_config.pole_pairs;

    // ==================== 保护检测 ====================
    // 过流保护
    if (motor_state.i_abs > CURRENT_ABS_MAX) {
        hal_pwm_emergency_brake();
        current_loop_enable(&current_loop, false);
        // TODO: 设置故障标志
    }

    // 过压/欠压保护
    if (vbus > VBUS_MAX_LIMIT || vbus < VBUS_MIN_LIMIT) {
        hal_pwm_emergency_brake();
        current_loop_enable(&current_loop, false);
        // TODO: 设置故障标志
    }
}

/**
 * @brief  LED任务
 * @param  None
 * @retval None
 */
static void led_task(void)
{
    // 状态LED闪烁
    bsp_led_status_toggle();
}

/**
 * @brief  SysTick中断处理（1ms）
 * @param  None
 * @retval None
 */
void SysTick_Handler(void)
{
    system_tick_ms++;
}

/**
 * @brief  获取系统tick（ms）
 * @param  None
 * @retval tick值
 */
uint32_t hal_get_tick(void)
{
    return system_tick_ms;
}

/**
 * @brief  延时（ms）
 * @param  ms: 延时时间
 * @retval None
 */
void hal_delay_ms(uint32_t ms)
{
    uint32_t start = hal_get_tick();
    while ((hal_get_tick() - start) < ms);
}

/**
 * @brief  ADC转换完成回调（重载弱定义）
 * @param  None
 * @retval None
 */
void hal_adc_conversion_complete_callback(void)
{
    // 调用电机控制任务
    motor_control_task();
}

/* ==================== 错误处理 ==================== */
/**
 * @brief  断言失败处理
 * @param  file: 文件名
 * @param  line: 行号
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line)
{
    printf("[ASSERT] %s:%d\r\n", file, line);
    while (1);
}

/**
 * @brief  硬件错误处理
 * @param  None
 * @retval None
 */
void HardFault_Handler(void)
{
    printf("[HARDFAULT] System halted!\r\n");
    while (1);
}
