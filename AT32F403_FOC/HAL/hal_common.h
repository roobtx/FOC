/**
 ******************************************************************************
 * @file    hal_common.h
 * @author  AT32F403 FOC Project
 * @version V1.0.0
 * @date    2025-10-06
 * @brief   HAL层通用定义
 ******************************************************************************
 */

#ifndef __HAL_COMMON_H
#define __HAL_COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

/* ==================== 通用定义 ==================== */
#ifndef NULL
#define NULL    ((void *)0)
#endif

#ifndef TRUE
#define TRUE    1
#endif

#ifndef FALSE
#define FALSE   0
#endif

/* ==================== 数学常量 ==================== */
#ifndef M_PI
#define M_PI                3.14159265358979323846f
#endif

#define M_2PI               (2.0f * M_PI)
#define M_PI_2              (M_PI / 2.0f)
#define M_PI_4              (M_PI / 4.0f)

#define DEG_TO_RAD          (M_PI / 180.0f)
#define RAD_TO_DEG          (180.0f / M_PI)
#define RPM_TO_RAD_S        (M_2PI / 60.0f)
#define RAD_S_TO_RPM        (60.0f / M_2PI)

#define SQRT3               1.732050807568877f
#define ONE_BY_SQRT3        0.577350269189626f
#define TWO_BY_SQRT3        1.154700538379252f

/* ==================== 数学宏 ==================== */
#define ABS(x)              ((x) < 0 ? -(x) : (x))
#define MIN(a, b)           ((a) < (b) ? (a) : (b))
#define MAX(a, b)           ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max)  (MIN(MAX((x), (min)), (max)))
#define SIGN(x)             ((x) < 0 ? -1.0f : 1.0f)
#define SQR(x)              ((x) * (x))

// 角度归一化到 [0, 2π]
#define NORMALIZE_ANGLE(x)  do { \
    while ((x) > M_2PI) (x) -= M_2PI; \
    while ((x) < 0.0f) (x) += M_2PI; \
} while(0)

// 角度归一化到 [-π, π]
#define NORMALIZE_ANGLE_PI(x)  do { \
    while ((x) > M_PI) (x) -= M_2PI; \
    while ((x) < -M_PI) (x) += M_2PI; \
} while(0)

// 低通滤波宏 (IIR一阶)
#define LP_FILTER(out, in, coeff) \
    ((out) = (out) * (1.0f - (coeff)) + (in) * (coeff))

// 角度差值（考虑环绕）
static inline float angle_difference(float a, float b) {
    float diff = a - b;
    NORMALIZE_ANGLE_PI(diff);
    return diff;
}

/* ==================== 状态码定义 ==================== */
typedef enum {
    HAL_OK       = 0x00,
    HAL_ERROR    = 0x01,
    HAL_BUSY     = 0x02,
    HAL_TIMEOUT  = 0x03
} hal_status_t;

/* ==================== 位操作宏 ==================== */
#define BIT(n)              (1UL << (n))
#define SET_BIT(reg, bit)   ((reg) |= (bit))
#define CLEAR_BIT(reg, bit) ((reg) &= ~(bit))
#define READ_BIT(reg, bit)  ((reg) & (bit))
#define TOGGLE_BIT(reg, bit) ((reg) ^= (bit))

/* ==================== 数组大小 ==================== */
#define ARRAY_SIZE(arr)     (sizeof(arr) / sizeof((arr)[0]))

/* ==================== 编译器相关 ==================== */
// 强制内联
#define FORCE_INLINE        __attribute__((always_inline)) inline

// 对齐
#define ALIGN(n)            __attribute__((aligned(n)))

// 不优化
#define NO_OPTIMIZE         __attribute__((optimize("O0")))

// 弱符号
#define WEAK                __attribute__((weak))

// 内存屏障
#define MEMORY_BARRIER()    __asm__ volatile ("" ::: "memory")

/* ==================== 断言 ==================== */
#ifdef DEBUG
    #define ASSERT(expr)    do { \
        if (!(expr)) { \
            __asm__ volatile ("bkpt #0"); \
        } \
    } while(0)
#else
    #define ASSERT(expr)    ((void)0)
#endif

/* ==================== 调试宏 ==================== */
#ifdef DEBUG
    #define DEBUG_PRINT(...)    printf(__VA_ARGS__)
#else
    #define DEBUG_PRINT(...)    ((void)0)
#endif

/* ==================== 错误处理 ==================== */
#define CHECK_RET(expr)     do { \
    hal_status_t __ret = (expr); \
    if (__ret != HAL_OK) { \
        return __ret; \
    } \
} while(0)

/* ==================== NaN和Inf检查 ==================== */
#define IS_NAN(x)           (isnan(x))
#define IS_INF(x)           (isinf(x))
#define IS_FINITE(x)        (isfinite(x))

// NaN置零
#define NAN_ZERO(x)         do { if (IS_NAN(x)) (x) = 0.0f; } while(0)

/* ==================== 时间相关 ==================== */
// 延时函数声明（在hal_timer.h中实现）
void hal_delay_us(uint32_t us);
void hal_delay_ms(uint32_t ms);
uint32_t hal_get_tick(void);        // 获取系统tick（ms）
uint64_t hal_get_tick_us(void);     // 获取系统tick（us）

/* ==================== 临界区保护 ==================== */
extern uint32_t __critical_nested;

#define ENTER_CRITICAL()    do { \
    __disable_irq(); \
    __critical_nested++; \
} while(0)

#define EXIT_CRITICAL()     do { \
    if (--__critical_nested == 0) { \
        __enable_irq(); \
    } \
} while(0)

/* ==================== 常用结构体 ==================== */
// 向量结构（2D）
typedef struct {
    float x;
    float y;
} vector2_t;

// 向量结构（3D）
typedef struct {
    float x;
    float y;
    float z;
} vector3_t;

// PID控制器结构
typedef struct {
    float kp;               // 比例增益
    float ki;               // 积分增益
    float kd;               // 微分增益
    float integral;         // 积分累积
    float prev_error;       // 上次误差
    float output_min;       // 输出下限
    float output_max;       // 输出上限
} pid_controller_t;

// 一阶低通滤波器
typedef struct {
    float value;            // 当前值
    float coeff;            // 滤波系数
} lpf_t;

// 移动平均滤波器
typedef struct {
    float *buffer;          // 缓冲区
    uint32_t size;          // 缓冲区大小
    uint32_t index;         // 当前索引
    float sum;              // 总和
} moving_avg_t;

/* ==================== 工具函数 ==================== */
// 快速反平方根（Quake III算法）
static inline float fast_inv_sqrt(float x) {
    union {
        float f;
        uint32_t i;
    } conv = { .f = x };

    conv.i = 0x5f3759df - (conv.i >> 1);
    conv.f *= 1.5f - (x * 0.5f * conv.f * conv.f);
    return conv.f;
}

// 快速平方根
static inline float fast_sqrt(float x) {
    return x * fast_inv_sqrt(x);
}

// 线性插值
static inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

// 映射函数
static inline float map_value(float x, float in_min, float in_max, float out_min, float out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// 限幅
static inline float clamp_f(float x, float min, float max) {
    return CLAMP(x, min, max);
}

// 死区
static inline float deadband(float x, float threshold) {
    if (ABS(x) < threshold) return 0.0f;
    return x;
}

#ifdef __cplusplus
}
#endif

#endif /* __HAL_COMMON_H */
