/**
 ******************************************************************************
 * @file    at32f403_periph.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   AT32F403外设寄存器定义和宏（兼容层）
 ******************************************************************************
 * @note    这是一个简化的兼容层，实际项目应该使用AT32官方固件库
 *          本文件提供了必要的定义使代码可以编译通过
 ******************************************************************************
 */

#ifndef __AT32F403_PERIPH_H
#define __AT32F403_PERIPH_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ==================== 基础定义 ==================== */
#define __IO    volatile
#define __I     volatile const
#define __O     volatile

#define SET     1
#define RESET   0
#define ENABLE  1
#define DISABLE 0
#define TRUE    1
#define FALSE   0
#define ERROR   0
#define SUCCESS 1

/* ==================== Cortex-M4 Core ==================== */
#include "core_cm4.h"

/* ==================== 时钟和复位管理 (CRM) ==================== */
typedef struct {
    __IO uint32_t ctrl;
    __IO uint32_t cfg;
    __IO uint32_t clkint;
    __IO uint32_t apb2rst;
    __IO uint32_t apb1rst;
    __IO uint32_t ahben;
    __IO uint32_t apb2en;
    __IO uint32_t apb1en;
    __IO uint32_t bpdc;
    __IO uint32_t ctrlsts;
    __IO uint32_t misc1;
    __IO uint32_t misc2;
} crm_type;

typedef struct {
    __IO uint32_t hicken       : 1;
    __IO uint32_t hickstbl     : 1;
    __IO uint32_t hicktrim     : 6;
    __IO uint32_t hickcal      : 8;
    __IO uint32_t hexten       : 1;
    __IO uint32_t hextbl       : 1;
    __IO uint32_t hextbyps     : 1;
    __IO uint32_t cfden        : 1;
    __IO uint32_t reserved1    : 4;
    __IO uint32_t pllen        : 1;
    __IO uint32_t pllstbl      : 1;
    __IO uint32_t reserved2    : 6;
} crm_ctrl_bit_type;

typedef struct {
    __IO uint32_t sclksel      : 2;
    __IO uint32_t sclksts      : 2;
    __IO uint32_t ahbdiv       : 4;
    __IO uint32_t reserved1    : 2;
    __IO uint32_t apb1div      : 3;
    __IO uint32_t apb2div      : 3;
    __IO uint32_t pllrcs       : 1;
    __IO uint32_t pllhextdiv   : 1;
    __IO uint32_t pllmult      : 4;
    __IO uint32_t usbdiv       : 2;
    __IO uint32_t reserved2    : 6;
    __IO uint32_t clkout_sel   : 2;
} crm_cfg_bit_type;

#define CRM_BASE              0x40021000
#define CRM                   ((crm_type *)CRM_BASE)

/* CRM枚举定义 */
typedef enum {
    CRM_AHB_DIV_1     = 0x00,
    CRM_AHB_DIV_2     = 0x08,
} crm_ahb_div_type;

typedef enum {
    CRM_APB1_DIV_1    = 0x00,
    CRM_APB1_DIV_2    = 0x04,
} crm_apb1_div_type;

typedef enum {
    CRM_APB2_DIV_1    = 0x00,
    CRM_APB2_DIV_2    = 0x04,
} crm_apb2_div_type;

typedef enum {
    CRM_PLL_MULT_30   = 0x1C,
} crm_pll_mult_type;

typedef enum {
    CRM_PLL_SOURCE_HICK = 0,
    CRM_PLL_SOURCE_HEXT = 1,
} crm_pll_clock_source_type;

typedef enum {
    CRM_SCLK_HICK     = 0x00,
    CRM_SCLK_HEXT     = 0x01,
    CRM_SCLK_PLL      = 0x02,
} crm_sclk_type;

/* CRM外设时钟定义 */
typedef enum {
    CRM_GPIOA_PERIPH_CLOCK  = 0,
    CRM_GPIOB_PERIPH_CLOCK  = 1,
    CRM_GPIOC_PERIPH_CLOCK  = 2,
    CRM_ADC1_PERIPH_CLOCK   = 3,
    CRM_TMR1_PERIPH_CLOCK   = 4,
    CRM_TMR2_PERIPH_CLOCK   = 5,
    CRM_TMR3_PERIPH_CLOCK   = 6,
    CRM_TMR4_PERIPH_CLOCK   = 7,
    CRM_TMR5_PERIPH_CLOCK   = 8,
    CRM_USART1_PERIPH_CLOCK = 9,
    CRM_USART2_PERIPH_CLOCK = 10,
    CRM_DMA1_PERIPH_CLOCK   = 11,
    CRM_CAN1_PERIPH_CLOCK   = 12,
} crm_periph_clock_type;

typedef enum {
    CRM_ADC1_PERIPH_RESET   = 0,
    CRM_TMR1_PERIPH_RESET   = 1,
} crm_periph_reset_type;

typedef enum {
    CRM_ADC_DIV_2     = 0x00,
    CRM_ADC_DIV_4     = 0x01,
    CRM_ADC_DIV_6     = 0x02,
    CRM_ADC_DIV_8     = 0x03,
    CRM_ADC_DIV_10    = 0x04,
    CRM_ADC_DIV_12    = 0x05,
} crm_adc_div_type;

/* CRM函数声明 */
void crm_periph_clock_enable(crm_periph_clock_type periph, uint32_t enable);
void crm_periph_reset(crm_periph_reset_type periph, uint32_t reset);
void crm_adc_clock_div_set(crm_adc_div_type div);

/* ==================== GPIO ==================== */
typedef struct {
    __IO uint32_t cfglr;
    __IO uint32_t cfghr;
    __IO uint32_t idt;
    __IO uint32_t odt;
    __IO uint32_t scr;
    __IO uint32_t clr;
    __IO uint32_t wpr;
} gpio_type;

typedef enum {
    GPIO_MODE_INPUT     = 0x00,
    GPIO_MODE_OUTPUT    = 0x01,
    GPIO_MODE_MUX       = 0x02,
    GPIO_MODE_ANALOG    = 0x03,
} gpio_mode_type;

typedef enum {
    GPIO_OUTPUT_PUSH_PULL   = 0,
    GPIO_OUTPUT_OPEN_DRAIN  = 1,
} gpio_output_type;

typedef enum {
    GPIO_PULL_NONE      = 0x00,
    GPIO_PULL_UP        = 0x01,
    GPIO_PULL_DOWN      = 0x02,
} gpio_pull_type;

typedef enum {
    GPIO_DRIVE_STRENGTH_STRONGER = 0,
} gpio_drive_strength_type;

typedef enum {
    GPIO_PINS_0     = 0x0001,
    GPIO_PINS_1     = 0x0002,
    GPIO_PINS_2     = 0x0004,
    GPIO_PINS_3     = 0x0008,
    GPIO_PINS_4     = 0x0010,
    GPIO_PINS_5     = 0x0020,
    GPIO_PINS_6     = 0x0040,
    GPIO_PINS_7     = 0x0080,
    GPIO_PINS_8     = 0x0100,
    GPIO_PINS_9     = 0x0200,
    GPIO_PINS_10    = 0x0400,
    GPIO_PINS_11    = 0x0800,
    GPIO_PINS_12    = 0x1000,
    GPIO_PINS_13    = 0x2000,
    GPIO_PINS_14    = 0x4000,
    GPIO_PINS_15    = 0x8000,
    GPIO_PINS_ALL   = 0xFFFF,
} gpio_pins_type;

typedef struct {
    gpio_pins_type gpio_pins;
    gpio_mode_type gpio_mode;
    gpio_output_type gpio_out_type;
    gpio_pull_type gpio_pull;
    gpio_drive_strength_type gpio_drive_strength;
} gpio_init_type;

#define GPIOA_BASE            0x40010800
#define GPIOB_BASE            0x40010C00
#define GPIOC_BASE            0x40011000
#define GPIOA                 ((gpio_type *)GPIOA_BASE)
#define GPIOB                 ((gpio_type *)GPIOB_BASE)
#define GPIOC                 ((gpio_type *)GPIOC_BASE)

void gpio_default_para_init(gpio_init_type *gpio_init);
void gpio_init(gpio_type *gpio, gpio_init_type *gpio_init);
void gpio_bits_set(gpio_type *gpio, gpio_pins_type pins);
void gpio_bits_reset(gpio_type *gpio, gpio_pins_type pins);
void gpio_bits_toggle(gpio_type *gpio, gpio_pins_type pins);
uint8_t gpio_input_data_bit_read(gpio_type *gpio, gpio_pins_type pins);

/* ==================== USART ==================== */
typedef struct {
    __IO uint32_t sts;
    __IO uint32_t dt;
    __IO uint32_t baudr;
    __IO uint32_t ctrl1;
    __IO uint32_t ctrl2;
    __IO uint32_t ctrl3;
    __IO uint32_t gdiv;
} usart_type;

typedef enum {
    USART_DATA_8BITS = 0,
    USART_DATA_9BITS = 1,
} usart_data_bit_num_type;

typedef enum {
    USART_STOP_1_BIT   = 0x00,
    USART_STOP_2_BIT   = 0x02,
} usart_stop_bit_num_type;

typedef enum {
    USART_PARITY_NONE = 0,
    USART_PARITY_EVEN = 1,
    USART_PARITY_ODD  = 2,
} usart_parity_selection_type;

typedef enum {
    USART_HARDWARE_FLOW_NONE = 0,
} usart_hardware_flow_control_type;

typedef enum {
    USART_OVER_SAMPLE_16 = 0,
} usart_over_sample_method_type;

typedef struct {
    uint32_t baudrate;
    usart_data_bit_num_type data_bit_num;
    usart_stop_bit_num_type stop_bit_num;
    usart_parity_selection_type parity;
    usart_hardware_flow_control_type hardware_flow_control;
    usart_over_sample_method_type over_sample_method;
} usart_init_type;

typedef enum {
    USART_TDBE_FLAG = 0x80,
    USART_RDBF_FLAG = 0x20,
} usart_flag_type;

#define USART1_BASE           0x40013800
#define USART2_BASE           0x40004400
#define USART1                ((usart_type *)USART1_BASE)
#define USART2                ((usart_type *)USART2_BASE)

#define USART_MAIN            USART1
#define USART_BT              USART2

void usart_default_para_init(usart_init_type *usart_init);
void usart_init(usart_type *usart, usart_init_type *usart_init);
void usart_enable(usart_type *usart, uint32_t enable);
void usart_transmitter_enable(usart_type *usart, uint32_t enable);
void usart_receiver_enable(usart_type *usart, uint32_t enable);
void usart_data_transmit(usart_type *usart, uint16_t data);
uint16_t usart_data_receive(usart_type *usart);
uint8_t usart_flag_get(usart_type *usart, usart_flag_type flag);

/* ==================== TMR (Timer) ==================== */
typedef struct {
    __IO uint32_t ctrl1;
    __IO uint32_t ctrl2;
    __IO uint32_t stctrl;
    __IO uint32_t iden;
    __IO uint32_t ists;
    __IO uint32_t swevt;
    __IO uint32_t cm1;
    __IO uint32_t cm2;
    __IO uint32_t cctrl;
    __IO uint32_t cval;
    __IO uint32_t div;
    __IO uint32_t pr;
    __IO uint32_t rpr;
    __IO uint32_t c1dt;
    __IO uint32_t c2dt;
    __IO uint32_t c3dt;
    __IO uint32_t c4dt;
    __IO uint32_t brk;
} tmr_type;

typedef enum {
    TMR_COUNT_UP            = 0x00,
    TMR_COUNT_DOWN          = 0x01,
    TMR_COUNT_TWO_WAY_1     = 0x02,
} tmr_count_mode_type;

typedef enum {
    TMR_CLOCK_DIV1          = 0x00,
} tmr_clock_division_type;

typedef struct {
    uint32_t tmr_period;
    uint32_t tmr_div;
    tmr_clock_division_type tmr_clock_division;
    tmr_count_mode_type tmr_count_mode;
    uint32_t tmr_repetition_counter;
} tmr_base_init_type;

typedef enum {
    TMR_OUTPUT_CONTROL_PWM_MODE_A = 0x06,
} tmr_output_control_mode_type;

typedef enum {
    TMR_OUTPUT_ACTIVE_HIGH = 0,
} tmr_polarity_active_type;

typedef struct {
    tmr_output_control_mode_type oc_mode;
    uint32_t oc_output_state;
    uint32_t occ_output_state;
    tmr_polarity_active_type oc_polarity;
    tmr_polarity_active_type occ_polarity;
    uint32_t oc_idle_state;
    uint32_t occ_idle_state;
} tmr_output_config_type;

typedef enum {
    TMR_SELECT_CHANNEL_1    = 0,
    TMR_SELECT_CHANNEL_2    = 1,
    TMR_SELECT_CHANNEL_3    = 2,
} tmr_channel_select_type;

typedef struct {
    uint32_t brk_enable;
    uint32_t deadtime;
    uint32_t fcsodis;
    uint32_t fcsoen;
    tmr_polarity_active_type brk_polarity;
    uint32_t wp_level;
    uint32_t auto_output_enable;
} tmr_brkdt_config_type;

typedef enum {
    TMR_OVF_FLAG = 0x0001,
} tmr_flag_type;

typedef enum {
    TMR_OVF_INT  = 0x0001,
} tmr_interrupt_type;

#define TMR1_BASE             0x40012C00
#define TMR2_BASE             0x40000000
#define TMR3_BASE             0x40000400
#define TMR4_BASE             0x40000800
#define TMR5_BASE             0x40000C00
#define TMR1                  ((tmr_type *)TMR1_BASE)
#define TMR2                  ((tmr_type *)TMR2_BASE)
#define TMR3                  ((tmr_type *)TMR3_BASE)
#define TMR4                  ((tmr_type *)TMR4_BASE)
#define TMR5                  ((tmr_type *)TMR5_BASE)

void tmr_base_default_para_init(tmr_base_init_type *tmr_base);
void tmr_base_init(tmr_type *tmr, tmr_base_init_type *tmr_base);
void tmr_output_default_para_init(tmr_output_config_type *tmr_output);
void tmr_output_channel_config(tmr_type *tmr, tmr_channel_select_type channel, tmr_output_config_type *tmr_output);
void tmr_brkdt_default_para_init(tmr_brkdt_config_type *tmr_brkdt);
void tmr_brkdt_config(tmr_type *tmr, tmr_brkdt_config_type *tmr_brkdt);
void tmr_output_enable(tmr_type *tmr, uint32_t enable);
void tmr_counter_enable(tmr_type *tmr, uint32_t enable);
void tmr_cnt_dir_set(tmr_type *tmr, tmr_count_mode_type mode);
void tmr_channel_value_set(tmr_type *tmr, tmr_channel_select_type channel, uint32_t value);
uint32_t tmr_channel_value_get(tmr_type *tmr, tmr_channel_select_type channel);
uint32_t tmr_counter_value_get(tmr_type *tmr);
void tmr_counter_value_set(tmr_type *tmr, uint32_t value);
void tmr_period_buffer_enable(tmr_type *tmr, uint32_t enable);
void tmr_output_channel_buffer_enable(tmr_type *tmr, tmr_channel_select_type channel, uint32_t enable);
void tmr_sub_sync_mode_set(tmr_type *tmr, uint32_t enable);
void tmr_interrupt_enable(tmr_type *tmr, tmr_interrupt_type interrupt, uint32_t enable);
uint8_t tmr_flag_get(tmr_type *tmr, tmr_flag_type flag);
void tmr_flag_clear(tmr_type *tmr, tmr_flag_type flag);

/* ==================== ADC ==================== */
typedef struct {
    __IO uint32_t sts;
    __IO uint32_t ctrl1;
    __IO uint32_t ctrl2;
    __IO uint32_t spt1;
    __IO uint32_t spt2;
    __IO uint32_t pcdto[4];
    __IO uint32_t vmhb;
    __IO uint32_t vmlb;
    __IO uint32_t osq[3];
    __IO uint32_t psq;
    __IO uint32_t pdt[4];
    __IO uint32_t odt;
} adc_type;

typedef enum {
    ADC_INDEPENDENT_MODE = 0,
} adc_combine_mode_type;

typedef enum {
    ADC_HCLK_DIV_4 = 0,
} adc_div_type;

typedef enum {
    ADC_COMMON_DMAMODE_DISABLE = 0,
} adc_common_dma_mode_type;

typedef enum {
    ADC_SAMPLING_INTERVAL_5CYCLES = 0,
} adc_sampling_interval_type;

typedef struct {
    adc_combine_mode_type combine_mode;
    adc_div_type div;
    adc_common_dma_mode_type common_dma_mode;
    uint32_t common_dma_request_repeat_state;
    adc_sampling_interval_type sampling_interval;
    uint32_t tempervintrv_state;
    uint32_t vbat_state;
} adc_common_config_type;

typedef enum {
    ADC_RIGHT_ALIGNMENT = 0,
} adc_data_align_type;

typedef struct {
    uint32_t sequence_mode;
    uint32_t repeat_mode;
    adc_data_align_type data_align;
    uint32_t ordinary_channel_length;
} adc_base_config_type;

typedef enum {
    ADC_SAMPLETIME_1_5   = 0,
    ADC_SAMPLETIME_7_5   = 1,
    ADC_SAMPLETIME_13_5  = 2,
    ADC_SAMPLETIME_28_5  = 3,
    ADC_SAMPLETIME_41_5  = 4,
    ADC_SAMPLETIME_55_5  = 5,
    ADC_SAMPLETIME_71_5  = 6,
    ADC_SAMPLETIME_239_5 = 7,
} adc_sampletime_select_type;

typedef enum {
    ADC12_ORDINARY_TRIG_TMR2TRGOUT = 0,
} adc_ordinary_trig_select_type;

#define ADC1_BASE             0x40012400
#define ADC1                  ((adc_type *)ADC1_BASE)

void adc_common_default_para_init(adc_common_config_type *adc_common);
void adc_common_config(adc_common_config_type *adc_common);
void adc_base_default_para_init(adc_base_config_type *adc_base);
void adc_base_config(adc_type *adc, adc_base_config_type *adc_base);
void adc_ordinary_channel_set(adc_type *adc, uint8_t channel, uint8_t sequence, adc_sampletime_select_type sample_time);
void adc_ordinary_conversion_trigger_set(adc_type *adc, adc_ordinary_trig_select_type trigger, uint32_t enable);
void adc_dma_mode_enable(adc_type *adc, uint32_t enable);
void adc_dma_request_repeat_enable(adc_type *adc, uint32_t enable);
void adc_enable(adc_type *adc, uint32_t enable);
void adc_calibration_init(adc_type *adc);
uint8_t adc_calibration_init_status_get(adc_type *adc);
void adc_calibration_start(adc_type *adc);
uint8_t adc_calibration_status_get(adc_type *adc);
void adc_ordinary_software_trigger_enable(adc_type *adc, uint32_t enable);

/* ==================== DMA ==================== */
typedef struct {
    __IO uint32_t sts;
    __IO uint32_t clr;
    struct {
        __IO uint32_t ctrl;
        __IO uint32_t dtcnt;
        __IO uint32_t paddr;
        __IO uint32_t maddr;
    } channel[7];
} dma_type;

typedef enum {
    DMA_DIR_PERIPHERAL_TO_MEMORY = 0,
    DMA_DIR_MEMORY_TO_PERIPHERAL = 1,
} dma_dir_type;

typedef enum {
    DMA_PERIPHERAL_DATA_WIDTH_BYTE     = 0x00,
    DMA_PERIPHERAL_DATA_WIDTH_HALFWORD = 0x01,
    DMA_PERIPHERAL_DATA_WIDTH_WORD     = 0x02,
} dma_peripheral_data_size_type;

typedef enum {
    DMA_MEMORY_DATA_WIDTH_BYTE     = 0x00,
    DMA_MEMORY_DATA_WIDTH_HALFWORD = 0x01,
    DMA_MEMORY_DATA_WIDTH_WORD     = 0x02,
} dma_memory_data_size_type;

typedef enum {
    DMA_PRIORITY_LOW       = 0x00,
    DMA_PRIORITY_MEDIUM    = 0x01,
    DMA_PRIORITY_HIGH      = 0x02,
    DMA_PRIORITY_VERY_HIGH = 0x03,
} dma_priority_level_type;

typedef struct {
    uint32_t peripheral_base_addr;
    uint32_t memory_base_addr;
    dma_dir_type direction;
    uint32_t buffer_size;
    uint32_t peripheral_inc_enable;
    uint32_t memory_inc_enable;
    dma_peripheral_data_size_type peripheral_data_width;
    dma_memory_data_size_type memory_data_width;
    uint32_t loop_mode_enable;
    dma_priority_level_type priority;
} dma_init_type;

typedef enum {
    DMA_FDT_INT = 0x01,
} dma_interrupt_type;

typedef enum {
    DMA1_FDT1_FLAG = 0x02,
} dma_flag_type;

#define DMA1_BASE             0x40020000
#define DMA1                  ((dma_type *)DMA1_BASE)
#define DMA1_CHANNEL1         ((void*)0x40020008)

void dma_reset(void *channel);
void dma_default_para_init(dma_init_type *dma_init);
void dma_init(void *channel, dma_init_type *dma_init);
void dma_channel_enable(void *channel, uint32_t enable);
void dma_interrupt_enable(void *channel, dma_interrupt_type interrupt, uint32_t enable);
uint8_t dma_flag_get(dma_flag_type flag);
void dma_flag_clear(dma_flag_type flag);

/* ==================== FLASH ==================== */
typedef struct {
    __IO uint32_t psr;
    __IO uint32_t unlock;
    __IO uint32_t usd_unlock;
    __IO uint32_t sts;
    __IO uint32_t ctrl;
    __IO uint32_t addr;
    __IO uint32_t reserved1;
    __IO uint32_t usd;
    __IO uint32_t wscr;
    __IO uint32_t slib_sts0;
} flash_type;

typedef struct {
    __IO uint32_t reserved1  : 24;
    __IO uint32_t prftben    : 1;
    __IO uint32_t reserved2  : 7;
} flash_wscr_bit_type;

#define FLASH_BASE            0x40022000
#define FLASH                 ((flash_type *)FLASH_BASE)

/* ==================== NVIC ==================== */
typedef enum {
    DMA1_Channel1_IRQn      = 11,
    TMR1_OVF_TMR10_IRQn     = 25,
    TMR2_GLOBAL_IRQn        = 28,
    TMR3_GLOBAL_IRQn        = 29,
    TMR4_GLOBAL_IRQn        = 30,
    TMR5_GLOBAL_IRQn        = 50,
    USART1_IRQn             = 37,
    USART2_IRQn             = 38,
} IRQn_Type;

void nvic_irq_enable(IRQn_Type irq, uint8_t priority, uint8_t sub_priority);

/* ==================== SysTick ==================== */
typedef enum {
    SYSTICK_CLOCK_SOURCE_AHBCLK_DIV8 = 0,
    SYSTICK_CLOCK_SOURCE_AHBCLK      = 1,
} systick_clock_source_type;

uint32_t systick_clock_source_config(systick_clock_source_type source);

#ifdef __cplusplus
}
#endif

#endif /* __AT32F403_PERIPH_H */
