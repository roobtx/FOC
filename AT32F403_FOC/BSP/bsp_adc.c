/**
 ******************************************************************************
 * @file    bsp_adc.c
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   ADC底层驱动（AT32F403 ADC1 + DMA）
 ******************************************************************************
 */

#include "bsp_adc.h"
#include "board_config.h"
#include "at32f403_periph.h"

/* ==================== 私有定义 ==================== */
#define ADC_CHANNEL_COUNT       6       // 采样通道数

/* ==================== 私有变量 ==================== */
static volatile uint16_t adc_dma_buffer[ADC_CHANNEL_COUNT];
static volatile bool adc_conversion_complete = false;
static void (*adc_callback)(void) = NULL;

// ADC偏置
static float adc_offset_u = 0.0f;
static float adc_offset_v = 0.0f;
static float adc_offset_w = 0.0f;

/* ==================== 私有函数 ==================== */
static void bsp_adc_gpio_config(void);
static void bsp_adc_peripheral_config(void);
static void bsp_adc_dma_config(void);

/**
 * @brief  初始化ADC
 * @param  None
 * @retval 0: 成功, -1: 失败
 */
int bsp_adc_init(void)
{
    // 使能时钟
    crm_periph_clock_enable(CRM_ADC1_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_DMA1_PERIPH_CLOCK, TRUE);

    // 配置ADC时钟分频（ADC时钟不能超过14MHz）
    // APB2 = 120MHz, 分频到12MHz
    crm_adc_clock_div_set(CRM_ADC_DIV_10);  // 120MHz / 10 = 12MHz

    // 配置GPIO
    bsp_adc_gpio_config();

    // 配置DMA
    bsp_adc_dma_config();

    // 配置ADC外设
    bsp_adc_peripheral_config();

    return 0;
}

/**
 * @brief  反初始化ADC
 * @param  None
 * @retval 0: 成功
 */
int bsp_adc_deinit(void)
{
    // 禁用ADC
    adc_enable(ADC1, FALSE);

    // 禁用DMA
    dma_channel_enable(DMA1_CHANNEL1, FALSE);

    // 复位ADC
    crm_periph_reset(CRM_ADC1_PERIPH_RESET, TRUE);
    crm_periph_reset(CRM_ADC1_PERIPH_RESET, FALSE);

    return 0;
}

/**
 * @brief  配置ADC GPIO
 * @param  None
 * @retval None
 */
static void bsp_adc_gpio_config(void)
{
    gpio_init_type gpio_init_struct;

    // 配置为模拟输入
    gpio_default_para_init(&gpio_init_struct);
    gpio_init_struct.gpio_mode = GPIO_MODE_ANALOG;
    gpio_init_struct.gpio_pins = ADC_CURRENT_U_PIN | ADC_CURRENT_V_PIN |
                                  ADC_CURRENT_W_PIN | ADC_VBUS_PIN |
                                  ADC_TEMP_FET_PIN | ADC_TEMP_MOTOR_PIN;
    gpio_init(GPIOA, &gpio_init_struct);
}

/**
 * @brief  配置ADC外设
 * @param  None
 * @retval None
 */
static void bsp_adc_peripheral_config(void)
{
    adc_base_config_type adc_base_struct;
    adc_common_config_type adc_common_struct;

    // ADC通用配置
    adc_common_default_para_init(&adc_common_struct);
    adc_common_struct.combine_mode = ADC_INDEPENDENT_MODE;
    adc_common_struct.div = ADC_HCLK_DIV_4;
    adc_common_struct.common_dma_mode = ADC_COMMON_DMAMODE_DISABLE;
    adc_common_struct.common_dma_request_repeat_state = FALSE;
    adc_common_struct.sampling_interval = ADC_SAMPLING_INTERVAL_5CYCLES;
    adc_common_struct.tempervintrv_state = FALSE;
    adc_common_struct.vbat_state = FALSE;
    adc_common_config(&adc_common_struct);

    // ADC基本配置
    adc_base_default_para_init(&adc_base_struct);
    adc_base_struct.sequence_mode = TRUE;  // 序列转换模式
    adc_base_struct.repeat_mode = TRUE;    // 连续转换模式
    adc_base_struct.data_align = ADC_RIGHT_ALIGNMENT;
    adc_base_struct.ordinary_channel_length = ADC_CHANNEL_COUNT;
    adc_base_config(ADC1, &adc_base_struct);

    // 配置规则通道
    // 通道0: U相电流
    adc_ordinary_channel_set(ADC1, ADC_CURRENT_U_CHANNEL, 1, ADC_SAMPLETIME_28_5);
    // 通道1: V相电流
    adc_ordinary_channel_set(ADC1, ADC_CURRENT_V_CHANNEL, 2, ADC_SAMPLETIME_28_5);
    // 通道2: W相电流
    adc_ordinary_channel_set(ADC1, ADC_CURRENT_W_CHANNEL, 3, ADC_SAMPLETIME_28_5);
    // 通道3: 母线电压
    adc_ordinary_channel_set(ADC1, ADC_VBUS_CHANNEL, 4, ADC_SAMPLETIME_28_5);
    // 通道4: MOSFET温度
    adc_ordinary_channel_set(ADC1, ADC_TEMP_FET_CHANNEL, 5, ADC_SAMPLETIME_28_5);
    // 通道5: 电机温度
    adc_ordinary_channel_set(ADC1, ADC_TEMP_MOTOR_CHANNEL, 6, ADC_SAMPLETIME_28_5);

    // 配置外部触发（TIM2 TRGO）
    adc_ordinary_conversion_trigger_set(ADC1, ADC12_ORDINARY_TRIG_TMR2TRGOUT, TRUE);

    // 使能DMA
    adc_dma_mode_enable(ADC1, TRUE);
    adc_dma_request_repeat_enable(ADC1, TRUE);

    // ADC校准
    adc_enable(ADC1, TRUE);
    adc_calibration_init(ADC1);
    while(adc_calibration_init_status_get(ADC1));
    adc_calibration_start(ADC1);
    while(adc_calibration_status_get(ADC1));
}

/**
 * @brief  配置ADC DMA
 * @param  None
 * @retval None
 */
static void bsp_adc_dma_config(void)
{
    dma_init_type dma_init_struct;

    // DMA配置
    dma_reset(DMA1_CHANNEL1);
    dma_default_para_init(&dma_init_struct);
    dma_init_struct.buffer_size = ADC_CHANNEL_COUNT;
    dma_init_struct.direction = DMA_DIR_PERIPHERAL_TO_MEMORY;
    dma_init_struct.memory_base_addr = (uint32_t)adc_dma_buffer;
    dma_init_struct.memory_data_width = DMA_MEMORY_DATA_WIDTH_HALFWORD;
    dma_init_struct.memory_inc_enable = TRUE;
    dma_init_struct.peripheral_base_addr = (uint32_t)&ADC1->odt;
    dma_init_struct.peripheral_data_width = DMA_PERIPHERAL_DATA_WIDTH_HALFWORD;
    dma_init_struct.peripheral_inc_enable = FALSE;
    dma_init_struct.priority = DMA_PRIORITY_HIGH;
    dma_init_struct.loop_mode_enable = TRUE;  // 循环模式
    dma_init(DMA1_CHANNEL1, &dma_init_struct);

    // 使能DMA传输完成中断
    dma_interrupt_enable(DMA1_CHANNEL1, DMA_FDT_INT, TRUE);

    // 配置NVIC
    nvic_irq_enable(DMA1_Channel1_IRQn, 0, 0);

    // 使能DMA通道
    dma_channel_enable(DMA1_CHANNEL1, TRUE);
}

/**
 * @brief  启动ADC转换
 * @param  None
 * @retval None
 */
void bsp_adc_start(void)
{
    adc_ordinary_software_trigger_enable(ADC1, TRUE);
}

/**
 * @brief  停止ADC转换
 * @param  None
 * @retval None
 */
void bsp_adc_stop(void)
{
    adc_ordinary_software_trigger_enable(ADC1, FALSE);
}

/**
 * @brief  获取ADC原始值
 * @param  channel: 通道索引 (0-5)
 * @retval ADC原始值 (0-4095)
 */
uint16_t bsp_adc_get_raw(uint8_t channel)
{
    if (channel >= ADC_CHANNEL_COUNT) {
        return 0;
    }

    return adc_dma_buffer[channel];
}

/**
 * @brief  获取DMA缓冲区指针（直接访问）
 * @param  None
 * @retval DMA缓冲区指针
 */
volatile uint16_t* bsp_adc_get_dma_buffer(void)
{
    return adc_dma_buffer;
}

/**
 * @brief  设置ADC偏置
 * @param  offset_u: U相偏置
 * @param  offset_v: V相偏置
 * @param  offset_w: W相偏置
 * @retval None
 */
void bsp_adc_set_offset(float offset_u, float offset_v, float offset_w)
{
    adc_offset_u = offset_u;
    adc_offset_v = offset_v;
    adc_offset_w = offset_w;
}

/**
 * @brief  获取ADC偏置
 * @param  offset_u: U相偏置输出
 * @param  offset_v: V相偏置输出
 * @param  offset_w: W相偏置输出
 * @retval None
 */
void bsp_adc_get_offset(float *offset_u, float *offset_v, float *offset_w)
{
    *offset_u = adc_offset_u;
    *offset_v = adc_offset_v;
    *offset_w = adc_offset_w;
}

/**
 * @brief  注册ADC回调函数
 * @param  callback: 回调函数指针
 * @retval None
 */
void bsp_adc_register_callback(void (*callback)(void))
{
    adc_callback = callback;
}

/**
 * @brief  DMA1通道1中断处理函数
 * @param  None
 * @retval None
 */
void DMA1_Channel1_IRQHandler(void)
{
    if (dma_flag_get(DMA1_FDT1_FLAG) != RESET) {
        // 清除中断标志
        dma_flag_clear(DMA1_FDT1_FLAG);

        adc_conversion_complete = true;

        // 调用回调函数
        if (adc_callback != NULL) {
            adc_callback();
        }
    }
}

/**
 * @brief  检查ADC转换是否完成
 * @param  None
 * @retval true: 完成, false: 未完成
 */
bool bsp_adc_is_conversion_complete(void)
{
    bool result = adc_conversion_complete;
    adc_conversion_complete = false;  // 读取后清除
    return result;
}
