/**
 ******************************************************************************
 * @file    hal_pwm.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   PWM硬件抽象层接口
 ******************************************************************************
 */

#ifndef __HAL_PWM_H
#define __HAL_PWM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_common.h"

/* ==================== PWM相位定义 ==================== */
typedef enum {
    PWM_PHASE_U = 0,
    PWM_PHASE_V = 1,
    PWM_PHASE_W = 2,
    PWM_PHASE_COUNT
} pwm_phase_t;

/* ==================== PWM配置结构 ==================== */
typedef struct {
    uint32_t frequency;         // PWM频率 (Hz)
    uint32_t deadtime_ns;       // 死区时间 (ns)
    float    max_duty;          // 最大占空比 (0-1)
    bool     complementary;     // 互补输出
    bool     brake_enable;      // 使能刹车功能
} pwm_config_t;

/* ==================== PWM状态结构 ==================== */
typedef struct {
    uint32_t frequency;         // 当前PWM频率
    uint32_t top_value;         // 计数器顶值
    float    duty_u;            // U相占空比
    float    duty_v;            // V相占空比
    float    duty_w;            // W相占空比
    bool     enabled;           // PWM使能状态
} pwm_state_t;

/* ==================== PWM初始化 ==================== */
/**
 * @brief  初始化PWM
 * @param  config: PWM配置参数
 * @retval HAL状态
 */
hal_status_t hal_pwm_init(const pwm_config_t *config);

/**
 * @brief  反初始化PWM
 * @param  None
 * @retval HAL状态
 */
hal_status_t hal_pwm_deinit(void);

/* ==================== PWM控制 ==================== */
/**
 * @brief  设置单相PWM占空比
 * @param  phase: PWM相位 (U/V/W)
 * @param  duty: 占空比 (0.0 - 1.0)
 * @retval None
 */
void hal_pwm_set_duty(pwm_phase_t phase, float duty);

/**
 * @brief  批量设置三相PWM占空比
 * @param  duty_u: U相占空比 (0.0 - 1.0)
 * @param  duty_v: V相占空比 (0.0 - 1.0)
 * @param  duty_w: W相占空比 (0.0 - 1.0)
 * @retval None
 */
void hal_pwm_set_duty_all(float duty_u, float duty_v, float duty_w);

/**
 * @brief  直接设置PWM比较值（高级用法）
 * @param  phase: PWM相位
 * @param  compare: 比较值 (0 - top_value)
 * @retval None
 */
void hal_pwm_set_compare(pwm_phase_t phase, uint32_t compare);

/* ==================== PWM使能控制 ==================== */
/**
 * @brief  启用PWM输出
 * @param  None
 * @retval None
 */
void hal_pwm_enable(void);

/**
 * @brief  禁用PWM输出
 * @param  None
 * @retval None
 */
void hal_pwm_disable(void);

/**
 * @brief  紧急刹车（所有下桥臂导通）
 * @param  None
 * @retval None
 */
void hal_pwm_emergency_brake(void);

/**
 * @brief  释放刹车，恢复正常模式
 * @param  None
 * @retval None
 */
void hal_pwm_release_brake(void);

/* ==================== PWM信息获取 ==================== */
/**
 * @brief  获取PWM计数器顶值
 * @param  None
 * @retval 顶值
 */
uint32_t hal_pwm_get_top(void);

/**
 * @brief  获取当前PWM频率
 * @param  None
 * @retval 频率 (Hz)
 */
uint32_t hal_pwm_get_frequency(void);

/**
 * @brief  获取PWM状态
 * @param  state: 状态结构体指针
 * @retval HAL状态
 */
hal_status_t hal_pwm_get_state(pwm_state_t *state);

/**
 * @brief  检查PWM是否使能
 * @param  None
 * @retval true: 已使能, false: 未使能
 */
bool hal_pwm_is_enabled(void);

/* ==================== PWM中断回调 ==================== */
/**
 * @brief  注册PWM更新中断回调函数
 * @param  callback: 回调函数指针
 * @retval HAL状态
 */
hal_status_t hal_pwm_register_callback(void (*callback)(void));

/**
 * @brief  PWM更新中断回调（弱定义，用户可重载）
 * @param  None
 * @retval None
 */
void hal_pwm_update_callback(void) WEAK;

/* ==================== 死区时间配置 ==================== */
/**
 * @brief  设置死区时间
 * @param  deadtime_ns: 死区时间 (纳秒)
 * @retval HAL状态
 */
hal_status_t hal_pwm_set_deadtime(uint32_t deadtime_ns);

/**
 * @brief  获取当前死区时间
 * @param  None
 * @retval 死区时间 (纳秒)
 */
uint32_t hal_pwm_get_deadtime(void);

/* ==================== PWM频率配置 ==================== */
/**
 * @brief  设置PWM频率
 * @param  frequency: 频率 (Hz)
 * @retval HAL状态
 */
hal_status_t hal_pwm_set_frequency(uint32_t frequency);

/* ==================== PWM极性配置 ==================== */
/**
 * @brief  设置PWM输出极性
 * @param  phase: PWM相位
 * @param  high_polarity: 高侧极性 (true: 高电平有效, false: 低电平有效)
 * @param  low_polarity: 低侧极性
 * @retval HAL状态
 */
hal_status_t hal_pwm_set_polarity(pwm_phase_t phase, bool high_polarity, bool low_polarity);

#ifdef __cplusplus
}
#endif

#endif /* __HAL_PWM_H */
