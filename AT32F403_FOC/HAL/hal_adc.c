/**
 ******************************************************************************
 * @file    hal_adc.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   ADC硬件抽象层实现
 ******************************************************************************
 */

#include "hal_adc.h"
#include "hal_pwm.h"
#include "bsp_adc.h"
#include "board_config.h"
#include <math.h>
#include <string.h>

/* ==================== 私有定义 ==================== */
// ADC转换系数
#define ADC_TO_VOLTAGE(raw)     ((float)(raw) * CURRENT_VREF / ADC_RESOLUTION)

// 电流转换系数（ADC -> 安培）
// V_adc = I * R_shunt * Gain
// I = V_adc / (R_shunt * Gain)
#define ADC_TO_CURRENT(raw)     ((ADC_TO_VOLTAGE(raw) - CURRENT_VREF / 2.0f) / \
                                 (CURRENT_SHUNT_RES * CURRENT_AMP_GAIN))

// 母线电压转换系数（ADC -> 伏特）
// V_bus = V_adc * (R1 + R2) / R2
#define ADC_TO_VBUS(raw)        (ADC_TO_VOLTAGE(raw) * \
                                 (VBUS_DIV_R1 + VBUS_DIV_R2) / VBUS_DIV_R2)

/* ==================== 私有变量 ==================== */
// ADC状态
static struct {
    bool initialized;
    bool calibrated;
    adc_config_t config;
} adc_state = {0};

// ADC偏置
static adc_offset_t adc_offset = {0};

// 滤波器状态
static struct {
    bool enabled[ADC_CH_COUNT];
    float coeff[ADC_CH_COUNT];
    float filtered[ADC_CH_COUNT];
} filter_state = {0};

/* ==================== 私有函数 ==================== */
static float adc_ntc_to_temp(uint16_t adc_raw);
static void adc_apply_filter(adc_channel_t ch, float value);

/**
 * @brief  初始化ADC
 * @param  config: ADC配置参数
 * @retval HAL状态
 */
hal_status_t hal_adc_init(const adc_config_t *config)
{
    if (config == NULL) {
        return HAL_ERROR;
    }

    // 保存配置
    memcpy(&adc_state.config, config, sizeof(adc_config_t));

    // 初始化BSP层
    if (bsp_adc_init() != 0) {
        return HAL_ERROR;
    }

    // 初始化滤波器
    for (int i = 0; i < ADC_CH_COUNT; i++) {
        filter_state.enabled[i] = false;
        filter_state.coeff[i] = 0.1f;  // 默认滤波系数
        filter_state.filtered[i] = 0.0f;
    }

    adc_state.initialized = true;
    adc_state.calibrated = false;

    return HAL_OK;
}

/**
 * @brief  反初始化ADC
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_deinit(void)
{
    if (bsp_adc_deinit() != 0) {
        return HAL_ERROR;
    }

    adc_state.initialized = false;
    adc_state.calibrated = false;

    return HAL_OK;
}

/**
 * @brief  校准ADC偏置
 * @note   需要在电机静止、无PWM输出时调用
 * @param  samples: 校准采样次数 (建议1000次)
 * @retval HAL状态
 */
hal_status_t hal_adc_calibrate_offset(uint32_t samples)
{
    if (!adc_state.initialized) {
        return HAL_ERROR;
    }

    if (samples == 0) {
        samples = 1000;  // 默认1000次
    }

    // 累加器
    uint32_t sum_u = 0;
    uint32_t sum_v = 0;
    uint32_t sum_w = 0;

    // 采样多次取平均
    for (uint32_t i = 0; i < samples; i++) {
        sum_u += bsp_adc_get_raw(ADC_CH_CURRENT_U);
        sum_v += bsp_adc_get_raw(ADC_CH_CURRENT_V);
        sum_w += bsp_adc_get_raw(ADC_CH_CURRENT_W);

        // 简单延时（约1ms）
        for (volatile uint32_t d = 0; d < 10000; d++);
    }

    // 计算平均值（ADC原始值）
    float raw_u = (float)sum_u / samples;
    float raw_v = (float)sum_v / samples;
    float raw_w = (float)sum_w / samples;

    // 转换为电压偏置
    adc_offset.offset_u = raw_u;
    adc_offset.offset_v = raw_v;
    adc_offset.offset_w = raw_w;
    adc_offset.calibrated = true;

    // 设置到BSP层
    bsp_adc_set_offset(raw_u, raw_v, raw_w);

    adc_state.calibrated = true;

    return HAL_OK;
}

/**
 * @brief  获取ADC偏置
 * @param  offset: 偏置结构体指针
 * @retval HAL状态
 */
hal_status_t hal_adc_get_offset(adc_offset_t *offset)
{
    if (offset == NULL) {
        return HAL_ERROR;
    }

    memcpy(offset, &adc_offset, sizeof(adc_offset_t));
    return HAL_OK;
}

/**
 * @brief  设置ADC偏置
 * @param  offset: 偏置结构体指针
 * @retval HAL状态
 */
hal_status_t hal_adc_set_offset(const adc_offset_t *offset)
{
    if (offset == NULL) {
        return HAL_ERROR;
    }

    memcpy(&adc_offset, offset, sizeof(adc_offset_t));
    bsp_adc_set_offset(offset->offset_u, offset->offset_v, offset->offset_w);

    return HAL_OK;
}

/**
 * @brief  获取ADC原始值
 * @param  channel: ADC通道
 * @retval ADC原始值 (0-4095)
 */
uint16_t hal_adc_get_raw(adc_channel_t channel)
{
    if (channel >= ADC_CH_COUNT) {
        return 0;
    }

    return bsp_adc_get_raw((uint8_t)channel);
}

/**
 * @brief  获取电流采样
 * @param  result: 电流采样结果指针
 * @retval HAL状态
 */
hal_status_t hal_adc_get_currents(adc_current_t *result)
{
    if (result == NULL) {
        return HAL_ERROR;
    }

    // 获取ADC原始值
    uint16_t raw_u = bsp_adc_get_raw(ADC_CH_CURRENT_U);
    uint16_t raw_v = bsp_adc_get_raw(ADC_CH_CURRENT_V);
    uint16_t raw_w = bsp_adc_get_raw(ADC_CH_CURRENT_W);
    uint16_t raw_vbus = bsp_adc_get_raw(ADC_CH_VBUS);

    // 去偏置
    float offset_u, offset_v, offset_w;
    bsp_adc_get_offset(&offset_u, &offset_v, &offset_w);

    // 转换为电流（安培）
    float iu = ADC_TO_CURRENT(raw_u - offset_u);
    float iv = ADC_TO_CURRENT(raw_v - offset_v);
    float iw = ADC_TO_CURRENT(raw_w - offset_w);

    // 应用滤波
    adc_apply_filter(ADC_CH_CURRENT_U, iu);
    adc_apply_filter(ADC_CH_CURRENT_V, iv);
    adc_apply_filter(ADC_CH_CURRENT_W, iw);

    // 返回结果
    if (filter_state.enabled[ADC_CH_CURRENT_U]) {
        result->iu = filter_state.filtered[ADC_CH_CURRENT_U];
    } else {
        result->iu = iu;
    }

    if (filter_state.enabled[ADC_CH_CURRENT_V]) {
        result->iv = filter_state.filtered[ADC_CH_CURRENT_V];
    } else {
        result->iv = iv;
    }

    if (filter_state.enabled[ADC_CH_CURRENT_W]) {
        result->iw = filter_state.filtered[ADC_CH_CURRENT_W];
    } else {
        result->iw = iw;
    }

    // 母线电压
    result->vbus = ADC_TO_VBUS(raw_vbus);

    // 电流限幅（安全保护）
    CLAMP(result->iu, -CURRENT_ABS_MAX, CURRENT_ABS_MAX);
    CLAMP(result->iv, -CURRENT_ABS_MAX, CURRENT_ABS_MAX);
    CLAMP(result->iw, -CURRENT_ABS_MAX, CURRENT_ABS_MAX);

    return HAL_OK;
}

/**
 * @brief  获取单相电流
 * @param  phase: PWM相位
 * @retval 电流值 (A)
 */
float hal_adc_get_current(pwm_phase_t phase)
{
    adc_channel_t ch;

    switch (phase) {
        case PWM_PHASE_U:
            ch = ADC_CH_CURRENT_U;
            break;
        case PWM_PHASE_V:
            ch = ADC_CH_CURRENT_V;
            break;
        case PWM_PHASE_W:
            ch = ADC_CH_CURRENT_W;
            break;
        default:
            return 0.0f;
    }

    uint16_t raw = bsp_adc_get_raw(ch);

    // 获取偏置
    float offset_u, offset_v, offset_w;
    bsp_adc_get_offset(&offset_u, &offset_v, &offset_w);

    float offset = (phase == PWM_PHASE_U) ? offset_u :
                   (phase == PWM_PHASE_V) ? offset_v : offset_w;

    // 转换为电流
    float current = ADC_TO_CURRENT(raw - offset);

    // 应用滤波
    adc_apply_filter(ch, current);

    if (filter_state.enabled[ch]) {
        current = filter_state.filtered[ch];
    }

    // 限幅
    CLAMP(current, -CURRENT_ABS_MAX, CURRENT_ABS_MAX);

    return current;
}

/**
 * @brief  获取母线电压
 * @param  None
 * @retval 电压值 (V)
 */
float hal_adc_get_vbus(void)
{
    uint16_t raw = bsp_adc_get_raw(ADC_CH_VBUS);
    float vbus = ADC_TO_VBUS(raw);

    // 应用滤波
    adc_apply_filter(ADC_CH_VBUS, vbus);

    if (filter_state.enabled[ADC_CH_VBUS]) {
        vbus = filter_state.filtered[ADC_CH_VBUS];
    }

    // 限幅
    CLAMP(vbus, 0.0f, VBUS_MAX_LIMIT);

    return vbus;
}

/**
 * @brief  获取MOSFET温度
 * @param  None
 * @retval 温度 (°C)
 */
float hal_adc_get_temp_fet(void)
{
    uint16_t raw = bsp_adc_get_raw(ADC_CH_TEMP_FET);
    float temp = adc_ntc_to_temp(raw);

    // 应用滤波
    adc_apply_filter(ADC_CH_TEMP_FET, temp);

    if (filter_state.enabled[ADC_CH_TEMP_FET]) {
        temp = filter_state.filtered[ADC_CH_TEMP_FET];
    }

    return temp;
}

/**
 * @brief  获取电机温度
 * @param  None
 * @retval 温度 (°C)
 */
float hal_adc_get_temp_motor(void)
{
    uint16_t raw = bsp_adc_get_raw(ADC_CH_TEMP_MOTOR);
    float temp = adc_ntc_to_temp(raw);

    // 应用滤波
    adc_apply_filter(ADC_CH_TEMP_MOTOR, temp);

    if (filter_state.enabled[ADC_CH_TEMP_MOTOR]) {
        temp = filter_state.filtered[ADC_CH_TEMP_MOTOR];
    }

    return temp;
}

/**
 * @brief  启动ADC转换
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_start(void)
{
    if (!adc_state.initialized) {
        return HAL_ERROR;
    }

    bsp_adc_start();
    return HAL_OK;
}

/**
 * @brief  停止ADC转换
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_stop(void)
{
    bsp_adc_stop();
    return HAL_OK;
}

/**
 * @brief  软件触发ADC转换
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_trigger(void)
{
    bsp_adc_start();
    return HAL_OK;
}

/**
 * @brief  注册ADC转换完成回调函数
 * @param  callback: 回调函数指针
 * @retval HAL状态
 */
hal_status_t hal_adc_register_callback(void (*callback)(void))
{
    if (callback == NULL) {
        return HAL_ERROR;
    }

    bsp_adc_register_callback(callback);
    return HAL_OK;
}

/**
 * @brief  ADC转换完成回调（弱定义，用户可重载）
 * @param  None
 * @retval None
 */
__attribute__((weak)) void hal_adc_conversion_complete_callback(void)
{
    // 用户可以重载此函数
}

/**
 * @brief  使能ADC DMA
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_enable_dma(void)
{
    // DMA在初始化时已启用
    return HAL_OK;
}

/**
 * @brief  禁用ADC DMA
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_adc_disable_dma(void)
{
    // 暂不实现
    return HAL_OK;
}

/**
 * @brief  获取DMA缓冲区指针
 * @param  None
 * @retval DMA缓冲区指针
 */
uint16_t* hal_adc_get_dma_buffer(void)
{
    return (uint16_t*)bsp_adc_get_dma_buffer();
}

/**
 * @brief  检查ADC是否忙碌
 * @param  None
 * @retval true: 忙碌, false: 空闲
 */
bool hal_adc_is_busy(void)
{
    return false;  // 使用DMA，ADC总是空闲
}

/**
 * @brief  检查ADC转换是否完成
 * @param  None
 * @retval true: 完成, false: 未完成
 */
bool hal_adc_is_conversion_complete(void)
{
    return bsp_adc_is_conversion_complete();
}

/**
 * @brief  设置ADC软件滤波系数
 * @param  channel: ADC通道
 * @param  coeff: 滤波系数 (0.0 - 1.0)
 * @retval HAL状态
 */
hal_status_t hal_adc_set_filter_coeff(adc_channel_t channel, float coeff)
{
    if (channel >= ADC_CH_COUNT) {
        return HAL_ERROR;
    }

    if (coeff < 0.0f || coeff > 1.0f) {
        return HAL_ERROR;
    }

    filter_state.coeff[channel] = coeff;
    return HAL_OK;
}

/**
 * @brief  启用ADC滤波
 * @param  channel: ADC通道
 * @param  enable: true启用, false禁用
 * @retval HAL状态
 */
hal_status_t hal_adc_enable_filter(adc_channel_t channel, bool enable)
{
    if (channel >= ADC_CH_COUNT) {
        return HAL_ERROR;
    }

    filter_state.enabled[channel] = enable;

    // 如果禁用，重置滤波值
    if (!enable) {
        filter_state.filtered[channel] = 0.0f;
    }

    return HAL_OK;
}

/* ==================== 私有函数实现 ==================== */

/**
 * @brief  NTC热敏电阻转温度
 * @param  adc_raw: ADC原始值
 * @retval 温度 (°C)
 *
 * @note   使用Steinhart-Hart方程简化版
 *         1/T = 1/T0 + (1/B) * ln(R/R0)
 *         T = 1 / (1/T0 + (1/B) * ln(R/R0))
 */
static float adc_ntc_to_temp(uint16_t adc_raw)
{
    // ADC电压
    float v_adc = ADC_TO_VOLTAGE(adc_raw);

    // NTC电阻计算
    // V_adc = V_ref * R_ntc / (R_ntc + R_pullup)
    // R_ntc = R_pullup * V_adc / (V_ref - V_adc)
    float r_ntc = TEMP_PULLUP_R * v_adc / (CURRENT_VREF - v_adc);

    // 温度计算（Steinhart-Hart简化）
    // T = 1 / (1/T0 + (1/B) * ln(R/R0))
    const float T0 = 25.0f + 273.15f;  // 25°C转开尔文
    float ln_ratio = logf(r_ntc / TEMP_NTC_R0);
    float temp_k = 1.0f / (1.0f / T0 + ln_ratio / TEMP_NTC_B);
    float temp_c = temp_k - 273.15f;  // 转摄氏度

    return temp_c;
}

/**
 * @brief  应用软件滤波（低通滤波）
 * @param  ch: ADC通道
 * @param  value: 当前值
 * @retval None
 */
static void adc_apply_filter(adc_channel_t ch, float value)
{
    if (ch >= ADC_CH_COUNT) {
        return;
    }

    if (filter_state.enabled[ch]) {
        // 低通滤波: y[n] = y[n-1] * (1 - α) + x[n] * α
        LP_FILTER(filter_state.filtered[ch], value, filter_state.coeff[ch]);
    } else {
        filter_state.filtered[ch] = value;
    }
}
