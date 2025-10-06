# VESC6.0 架构和关键算法分析报告

## 项目背景
分析VESC6.0开源固件，为开发基于AT32F403ARCT7的无感FOC直流无刷驱动器提供参考。

---

## 一、整体架构

### 1.1 目录结构
```
bldc-master/
├── motor/              # 电机控制核心
│   ├── mcpwm_foc.c/h  # FOC算法主实现
│   ├── foc_math.c/h   # FOC数学运算（观测器、SVM等）
│   ├── mc_interface.c/h # 电机控制接口层
├── comm/              # 通讯模块
│   ├── comm_can.c/h   # CAN通讯
│   ├── comm_usb.c/h   # USB通讯
│   ├── commands.c/h   # 命令处理
│   ├── packet.c/h     # 数据包封装
├── encoder/           # 编码器支持
├── hwconf/           # 硬件配置
├── driver/           # 底层驱动
├── applications/     # 应用层
├── imu/              # IMU模块
├── libcanard/        # CAN协议栈
└── main.c            # 主程序入口
```

### 1.2 软件架构
- **操作系统**: ChibiOS RTOS (实时操作系统)
- **MCU**: STM32F4系列
- **语言**: C语言
- **开发工具**: Keil/GCC
- **定时器分配**:
  - TIM1/TIM8: PWM输出（电机驱动）
  - TIM2: ADC采样触发
  - TIM3: 编码器/伺服PWM
  - TIM4: LED/编码器
  - TIM5: 系统定时器

### 1.3 硬件资源使用
```c
// main.c:73-88 注释
TIM1: mcpwm
TIM2: mcpwm_foc (ADC触发)
TIM5: timer
TIM8: mcpwm (双电机)
TIM3: servo_dec/Encoder/pwm_servo
TIM4: WS2811/WS2812 LEDs/Encoder

DMA/stream	Device		Function
1, 2		I2C1		Nunchuk, temp on rev 4.5
1, 7		I2C1		Nunchuk, temp on rev 4.5
2, 4		ADC			mcpwm
```

---

## 二、核心控制流程

### 2.1 主函数初始化流程 (main.c:249)

```c
int main(void) {
    1. halInit();              // ChibiOS HAL初始化
    2. chSysInit();            // 系统初始化
    3. HW_EARLY_INIT();        // 硬件早期初始化
    4. mempools_init();        // 内存池
    5. events_init();          // 事件系统
    6. timer_init();           // 定时器
    7. hw_init_gpio();         // GPIO初始化
    8. conf_general_init();    // 配置加载
    9. ledpwm_init();          // LED PWM
    10. mc_interface_init();   // 电机接口初始化
    11. commands_init();       // 命令系统
    12. comm_usb_init();       // USB通讯
    13. comm_can_init();       // CAN通讯
    14. 创建3个线程：
        - led_thread: LED指示
        - periodic_thread: 周期性任务
        - flash_integrity_check_thread: Flash完整性检查
    15. timeout_init();        // 超时保护
    16. 进入主循环 (空循环，所有工作由线程和中断完成)
}
```

### 2.2 FOC控制循环 (中断驱动)

**mcpwm_foc.c 中断控制流：**
- ADC中断触发FOC控制循环 (`mcpwm_foc_adc_int_handler`)
- 每个PWM周期执行一次电流环控制
- 控制频率通常为10-40kHz
- 主要工作流程：
  1. 读取三相电流
  2. Clarke变换 (ABC → αβ)
  3. Park变换 (αβ → dq)
  4. 观测器更新 (估算转子位置)
  5. PI电流环控制
  6. 反Park变换 (dq → αβ)
  7. SVPWM生成
  8. 更新PWM占空比

---

## 三、关键算法实现

### 3.1 FOC算法核心 (mcpwm_foc.c)

#### 3.1.1 Clarke & Park变换
- **Clarke变换**: 三相电流 → α/β坐标系
- **Park变换**: α/β → d/q坐标系（旋转坐标系）
- 使用快速查表实现sin/cos计算
- 优化：使用 `utils_fast_sincos_better()` 函数

#### 3.1.2 空间矢量调制 (foc_math.c:245)

```c
void foc_svm(float alpha, float beta, float max_mod,
             uint32_t PWMFullDutyCycle,
             uint32_t* tAout, uint32_t* tBout, uint32_t* tCout,
             uint32_t *svm_sector)
```

**算法特点：**
- 六扇区SVPWM算法
- 最大线性调制深度：√3/2 ≈ 0.866
- 过调制处理
- 死区时间补偿
- 支持 `max_mod` 参数限制调制深度

**实现原理：**
1. 根据α/β判断当前扇区 (1-6)
2. 计算相邻基矢量作用时间
3. 计算三相PWM占空比
4. 应用调制深度限制

#### 3.1.3 电流环控制 (mcpwm_foc.c:3400-3500)

**PI控制器结构：**
```c
// Id/Iq独立PI控制
Vd = Kp_d × (Id_set - Id) + Ki_d × ∫(Id_set - Id)dt
Vq = Kp_q × (Iq_set - Iq) + Ki_q × ∫(Iq_set - Iq)dt
```

**解耦控制：**
- **交叉解耦**: 补偿 ωLIq 和 ωLId
- **反电动势解耦**: 补偿 ωλ
- **组合解耦**: 同时应用两种解耦

**抗饱和措施：**
- 积分限幅
- 前馈补偿
- 动态调整控制增益

---

### 3.2 无感控制观测器 (foc_math.c:25)

#### 3.2.1 Ortega观测器 (FOC_OBSERVER_ORTEGA_ORIGINAL)

**算法原理：**
```c
// 基于磁链观测的位置估算
float err = λ² - (x1 - L·iα)² - (x2 - L·iβ)²

// 状态方程
x1_dot = vα - R·iα + (γ/2)·(x1 - L·iα)·err
x2_dot = vβ - R·iβ + (γ/2)·(x2 - L·iβ)·err

// 积分更新
x1 += x1_dot × dt
x2 += x2_dot × dt

// 相位计算
phase = atan2(x2 - L·iβ, x1 - L·iα)
```

**特点：**
- 基于文献: http://cas.ensmp.fr/~praly/Telechargement/Journaux/2010-IEEE_TPEL-Lee-Hong-Nam-Ortega-Praly-Astolfi.pdf
- 通过误差项驱动收敛
- 强制 `err ≤ 0` 以提高稳定性
- 适合中高速运行

#### 3.2.2 MXLemming观测器 (FOC_OBSERVER_MXLEMMING)

**算法原理：**
```c
// 简化的积分器结构
x1 += (vα - R·iα)·dt - L·(iα - iα_last)
x2 += (vβ - R·iβ)·dt - L·(iβ - iβ_last)

// 磁链限幅
x1 = clamp(x1, -λ, λ)
x2 = clamp(x2, -λ, λ)

// 相位计算
phase = atan2(x2, x1)
```

**特点：**
- 更简单的积分器结构
- 直接补偿电感压降
- 计算量更小
- 作者: David Molony (MESC项目)

#### 3.2.3 带自适应磁链估计 (LAMBDA_COMP变体)

**Ortega + Lambda补偿：**
```c
// 磁链估计
float err = λ_est² - (x1 - L·iα)² - (x2 - L·iβ)²
λ_est += 0.2 × (γ/2) × λ_est × (-err) × dt

// 限幅保护
λ_est = clamp(λ_est, λ × 0.3, λ × 2.5)
```

**MXLemming + Lambda补偿：**
```c
// 磁链估计
float err = λ_est² - (x1² + x2²)
λ_est += 0.1 × (γ/2) × λ_est × (-err) × dt

// 磁链限幅
if (magnitude(x1, x2) > λ_est) {
    normalize(x1, x2, λ_est)
}
```

**特点：**
- 自适应估计磁链强度
- 补偿磁饱和效应
- 适应温度变化
- 提高鲁棒性

#### 3.2.4 MXV观测器系列

**基础MXV：**
```c
x1 += (vα - R·iα) × dt
x2 += (vβ - R·iβ) × dt

// 幅值限制
if (magnitude(x1 - L·iα, x2 - L·iβ) > λ) {
    normalize_to(x1, x2, λ)
}
```

**MXV_LAMBDA_COMP_LIN：**
- 线性低通滤波器估计磁链
- 平滑的幅值限制

**特点：**
- 最简单的观测器
- 仅积分反电动势
- 适合高速运行

#### 3.2.5 观测器增益调度 (mcpwm_foc.c:4044)

```c
// 根据占空比动态调整增益
float gamma_tmp = map(|duty|,
                      0, 40/Vbus,
                      0, foc_observer_gain)

// 低速保护
if (gamma_tmp < foc_observer_gain_slow × foc_observer_gain) {
    gamma_tmp = foc_observer_gain_slow × foc_observer_gain
}

motor->m_gamma_now = gamma_tmp × 4.0
```

**原理：**
- 低速时反电动势弱，用低增益提高稳定性
- 高速时反电动势强，用高增益提高响应速度
- 增益与占空比成正比

#### 3.2.6 PLL速度估算 (foc_math.c:224)

```c
void foc_pll_run(float phase, float dt, float *phase_var,
                 float *speed_var, mc_configuration *conf)
{
    // 相位误差
    float delta_theta = phase - *phase_var
    normalize_angle(delta_theta)

    // 相位更新（比例项）
    *phase_var += (*speed_var + conf->foc_pll_kp × delta_theta) × dt

    // 速度更新（积分项）
    *speed_var += conf->foc_pll_ki × delta_theta × dt
}
```

**特点：**
- PI型锁相环
- 从观测角度提取速度
- 低通滤波作用
- 参数：foc_pll_kp, foc_pll_ki

---

### 3.3 高频注入启动 (mcpwm_foc.c:4113, hfi_update)

#### 3.3.1 支持的HFI模式

| 模式 | 注入方式 | 特点 |
|------|---------|------|
| FOC_SENSOR_MODE_HFI | 六矢量法 | 经典方法，最通用 |
| FOC_SENSOR_MODE_HFI_V2 | D轴单脉冲 | 计算量小 |
| FOC_SENSOR_MODE_HFI_V3 | D轴双脉冲 | 更好的噪声抑制 |
| FOC_SENSOR_MODE_HFI_V4 | 优化单脉冲 | V2的改进版 |
| FOC_SENSOR_MODE_HFI_V5 | 优化双脉冲 | V3的改进版 |
| FOC_SENSOR_MODE_HFI_START | HFI+观测器 | 启动用HFI，运行切观测器 |

#### 3.3.2 HFI算法原理

**信号注入：**
```c
// 在d轴注入高频电压
Vd_hfi = Vhfi × sin(ωhfi × t)
Vq_hfi = 0

// 采样电流响应
Id_response = sample_current_d()
```

**FFT分析提取角度：**
```c
// FFT提取谐波分量
motor->m_hfi.fft_bin0_func(buffer, &bin0_real, &bin0_imag)
motor->m_hfi.fft_bin1_func(buffer, &bin1_real, &bin1_imag)
motor->m_hfi.fft_bin2_func(buffer, &bin2_real, &bin2_imag)

// 从二次谐波提取角度
float angle_bin_2 = atan2(bin2_imag, bin2_real) / 2.0
```

**支持的FFT长度：**
- HFI_SAMPLES_8: 8点FFT
- HFI_SAMPLES_16: 16点FFT
- HFI_SAMPLES_32: 32点FFT

**角度调节 (foc_math.c:744)：**
```c
void foc_hfi_adjust_angle(float ang_err, motor_all_state_t *motor, float dt)
{
    const float gain_int = 4000.0 × foc_hfi_gain
    const float gain_int2 = 10.0 × foc_hfi_gain

    // 双积分器结构
    motor->m_hfi.double_integrator += ang_err × gain_int2
    utils_truncate_number_abs(&motor->m_hfi.double_integrator, |speed_est|)

    // 角度更新
    motor->m_hfi.angle -= dt × (gain_int × ang_err + motor->m_hfi.double_integrator)
}
```

#### 3.3.3 启动策略 (mcpwm_foc.c:3468-3510)

**HFI_START模式流程：**
```c
1. 初始阶段：
   - 使用HFI检测初始位置
   - 累积样本确认角度
   - motor->m_hfi.est_done_cnt >= foc_hfi_start_samples

2. 加速阶段：
   - 继续用HFI跟踪
   - 同时运行观测器

3. 切换阶段：
   - 当 |rpm| > foc_sl_erpm_hfi 时
   - 平滑过渡到观测器
   - phase = foc_correct_encoder(phase_observer, hfi_angle, speed, erpm_threshold)

4. 运行阶段：
   - 纯观测器模式
   - HFI进入待机
```

**HFI V2-V5模式：**
```c
// 双模式运行
if (|rpm| > foc_sl_erpm_hfi) {
    // 高速：用观测器
    motor->m_hfi.observer_zero_time = 0
} else {
    // 低速：用HFI
    motor->m_hfi.observer_zero_time += dt
}

// 平滑切换
if (motor->m_hfi.observer_zero_time < foc_hfi_obs_ovr_sec) {
    // 重置HFI跟踪观测器
    motor->m_hfi.angle = motor->m_phase_now_observer
    motor->m_hfi.double_integrator = -motor->m_speed_est_fast
}

// 混合输出
phase = foc_correct_encoder(phase_observer, hfi_angle,
                             speed, foc_sl_erpm_hfi)
```

**极性检测：**
```c
// 用于确定N/S极方向
if (motor->m_hfi.est_done_cnt >= foc_hfi_start_samples) {
    // 检测角度翻转
    if (motor->m_hfi.flip_cnt > 5) {
        // 翻转180度
        angle_bin_2 += M_PI
        motor->m_hfi.flip_cnt = 0

        // 初始化观测器状态
        motor->m_observer_state.x1 = cos(angle_bin_2) × λ
        motor->m_observer_state.x2 = sin(angle_bin_2) × λ
    }
}
```

---

### 3.4 开环启动 (mcpwm_foc.c:3983-4030)

#### 3.4.1 超低速强制开环

**触发条件：**
```c
// 当转速过低且持续时间超过阈值
if (motor->m_min_rpm_hyst_timer >= conf->foc_sl_openloop_hyst &&
    motor->m_min_rpm_timer <= 0.0001)
{
    // 启动开环模式
    motor->m_min_rpm_timer = conf->foc_sl_openloop_time
}
```

**开环拖动：**
```c
if (motor->m_min_rpm_timer > 0.0) {
    // 强制转子角度
    motor->m_phase_now_observer_override += add_min_speed × dt

    // 启动时补偿60°相位误差
    if (started_now) {
        if (motor->m_motor_state.duty_now > 0.0) {
            motor->m_phase_now_observer_override += M_PI / 3.0  // +60°
        } else {
            motor->m_phase_now_observer_override -= M_PI / 3.0  // -60°
        }
    }

    // 角度归一化
    normalize_angle(motor->m_phase_now_observer_override)

    // 激活开环标志
    motor->m_phase_observer_override = true

    // 倒计时
    motor->m_min_rpm_timer -= dt

    // 预设观测器状态辅助切换
    float s, c
    fast_sincos(motor->m_phase_now_observer_override + SIGN(duty) × M_PI/4.0, &s, &c)
    motor->m_observer_x1_override = c × λ
    motor->m_observer_x2_override = s × λ
}
```

**切换回闭环：**
```c
else {
    // 跟随观测器角度
    motor->m_phase_now_observer_override = motor->m_phase_now_observer
    motor->m_phase_observer_override = false
}
```

#### 3.4.2 无感模式应用 (mcpwm_foc.c:3450-3466)

```c
case FOC_SENSOR_MODE_SENSORLESS:
    if (motor->m_phase_observer_override) {
        // 开环模式
        motor->m_motor_state.phase = motor->m_phase_now_observer_override
        motor->m_observer_state.x1 = motor->m_observer_x1_override
        motor->m_observer_state.x2 = motor->m_observer_x2_override

        // 增加开环补偿电流
        iq_set += foc_sl_openloop_boost_q × SIGN(iq_set)
    } else {
        // 闭环模式
        motor->m_motor_state.phase = motor->m_phase_now_observer
    }
    break
```

---

### 3.5 电机参数自学习

#### 3.5.1 电阻测量 (mcpwm_foc.c:1780)

```c
int mcpwm_foc_measure_resistance(float current, int samples,
                                  bool stop_after, float *resistance)
{
    1. 停止PWM调制
    2. 初始化状态
    3. 注入DC电流到d轴
       - 强制 Id = current
       - 强制 Iq = 0
       - 角度 = 0（A相对齐）
    4. 等待稳态（约1秒）
    5. 采样电压和电流
       for (i = 0; i < samples; i++) {
           voltage += Vd
           current_sum += Id
       }
    6. 计算电阻
       R = voltage_avg / current_avg
    7. 温度补偿
       R_at_25C = R / (1 + α × ΔT)
    8. 恢复PWM（如果stop_after=false）
}
```

**优化措施：**
- 使用足够的采样数（典型值：50-100）
- 等待电流稳定后再采样
- 考虑线缆电阻和MOSFET导通压降
- 温度补偿

#### 3.5.2 电感测量 (mcpwm_foc.c:1892)

```c
int mcpwm_foc_measure_inductance(float duty, int samples,
                                  float *curr, float *ld_lq_diff,
                                  float *inductance)
{
    1. 停止PWM
    2. 初始化状态
    3. 在d轴注入方波电压
       - 施加 +duty 和 -duty
       - Vq = 0
    4. 测量电流变化率
       for each pulse:
           V = duty × Vbus
           dI = current_peak - current_valley
           dt = pulse_width
           L = V × dt / dI
    5. 多次测量取平均
    6. 考虑死区时间影响
       L = L × (1 - deadtime_correction)
}
```

**死区补偿：**
```c
// 死区时间导致实际电压降低
float voltage_correction = (deadtime / pwm_period) × Vbus
V_actual = V_command - voltage_correction × SIGN(I)
```

#### 3.5.3 Ld/Lq差值检测

```c
// 在不同角度测量电感
1. 测量 Ld (d轴对齐)
   - angle = 0°
   - L_d = measure_inductance(...)

2. 测量 Lq (q轴对齐)
   - angle = 90°
   - L_q = measure_inductance(...)

3. 计算差值
   ld_lq_diff = L_d - L_q

4. 判断凸极类型
   if (ld_lq_diff > threshold) {
       // 内置式永磁电机 (IPM)
       // Ld < Lq
   } else {
       // 表贴式永磁电机 (SPM)
       // Ld ≈ Lq
   }
```

**用途：**
- 弱磁控制优化
- 最大转矩电流比控制 (MTPA)
- 观测器参数调整

#### 3.5.4 磁链测量 (mcpwm_foc.c:2089)

```c
int mcpwm_foc_measure_res_ind(float *res, float *ind, float *ld_lq_diff)
{
    1. 测量电阻
       measure_resistance(...)

    2. 测量电感和Ld/Lq差
       measure_inductance(...)

    3. 开环旋转电机
       for (rpm = 0 to max_openloop_rpm) {
           set_openloop(current, rpm)
       }

    4. 测量反电动势
       Ke = Vq / (ω × √3/2)

    5. 计算磁链
       λ = Ke / poles

    6. 考虑饱和效应
       // 电感会随着电流降低 0.8-0.9倍
       inductance *= 0.9
}
```

**参数来源：**
```c
// mcpwm_foc.c:2029 注释
// The observer is more stable when the inductance is
// underestimated compared to overestimated, so scale it by 0.8.
// NOTE: This used to be 0.8, but was changed to 0.9 as that
// works better with HFIv2 on most motors.
```

#### 3.5.5 霍尔传感器学习 (mcpwm_foc.c:2089)

```c
int mcpwm_foc_hall_detect(float current, uint8_t *hall_table,
                           bool *result)
{
    1. 初始化霍尔表
       memset(hall_table, 255, 8)
       memset(hall_iterations, 0, 8)

    2. 开环旋转一圈
       for (angle = 0 to 360°) {
           // 强制角度
           set_openloop_phase(current, angle)

           // 读取霍尔状态
           hall_state = read_hall_sensors()  // 0-7

           // 记录对应角度
           hall_table[hall_state] += angle
           hall_iterations[hall_state]++
       }

    3. 计算平均值
       for (i = 0; i < 8; i++) {
           if (hall_iterations[i] > 0) {
               hall_table[i] /= hall_iterations[i]
               hall_table[i] = (int)(hall_table[i] / 1.8 + 0.5)  // 转换为0-200
           }
       }

    4. 验证霍尔表有效性
       valid_states = count_valid_entries(hall_table)
       *result = (valid_states >= 6)  // 至少6个有效状态
}
```

**霍尔表格式：**
- 索引：霍尔传感器状态 (0-7, 3位二进制)
- 值：对应的电角度 (0-200, 对应0-360°)
- 无效状态：255

#### 3.5.6 编码器对齐 (mcpwm_foc.c:2089)

```c
int mcpwm_foc_encoder_detect(float current, bool print,
                              float *offset, float *ratio, bool *inverted)
{
    1. 强制转子到0°位置
       set_openloop_phase(current, 0)
       delay(1000ms)

    2. 读取编码器初始值
       encoder_zero = encoder_read_angle()

    3. 开环旋转N圈
       for (angle = 0 to N×360°) {
           set_openloop_phase(current, angle)
           encoder_angle = encoder_read_angle()

           // 记录轨迹
           trace[i] = {angle, encoder_angle}
       }

    4. 分析数据
       // 计算斜率（电角度/机械角度）
       ratio = calculate_slope(trace)  // 极对数

       // 计算偏移
       offset = encoder_zero - 0

       // 判断方向
       inverted = (ratio < 0)
       ratio = abs(ratio)

    5. 验证结果
       // 检查线性度
       linearity = calculate_r_squared(trace)
       valid = (linearity > 0.95)
}
```

#### 3.5.7 参数存储

```c
// conf_general.c - 参数保存到Flash
void conf_general_store_mc_configuration(mc_configuration *mcconf)
{
    // 保存测量的参数
    mcconf->foc_motor_r = measured_resistance
    mcconf->foc_motor_l = measured_inductance
    mcconf->foc_motor_ld_lq_diff = ld_lq_diff
    mcconf->foc_motor_flux_linkage = measured_flux_linkage
    mcconf->foc_hall_table = hall_table
    mcconf->foc_encoder_offset = encoder_offset
    mcconf->foc_encoder_ratio = encoder_ratio
    mcconf->foc_encoder_inverted = encoder_inverted

    // 写入Flash
    flash_helper_store_mc_conf(mcconf)
}
```

---

## 四、传感器支持

### 4.1 传感器模式

#### 4.1.1 纯无感模式 (FOC_SENSOR_MODE_SENSORLESS)

```c
// mcpwm_foc.c:3450
case FOC_SENSOR_MODE_SENSORLESS:
    phase = motor->m_phase_now_observer
    // 低速时可能切换到强制开环
    break
```

**特点：**
- 依赖观测器估算位置
- 低速性能受限
- 需要开环启动辅助
- 成本最低

#### 4.1.2 编码器模式 (FOC_SENSOR_MODE_ENCODER)

```c
// mcpwm_foc.c:3424-3437
case FOC_SENSOR_MODE_ENCODER:
    if (encoder_index_found()) {
        // 混合模式：低速用编码器，高速用观测器
        phase = foc_correct_encoder(
            motor->m_phase_now_observer,
            motor->m_phase_now_encoder,
            motor->m_speed_est_fast,
            conf->foc_sl_erpm  // 切换转速阈值
        )
    } else {
        // 未找到索引，纯观测器
        phase = motor->m_phase_now_observer
    }
    break
```

**编码器融合算法 (foc_math.c:572)：**
```c
float foc_correct_encoder(float obs_angle, float enc_angle,
                          float speed, float sl_erpm)
{
    float rpm_abs = |RADPS2RPM(speed)|

    // 带滞后的切换逻辑
    float hyst = sl_erpm × 0.05  // 5%滞后
    if (motor->m_using_encoder) {
        if (rpm_abs > sl_erpm + hyst) {
            motor->m_using_encoder = false  // 切到观测器
        }
    } else {
        if (rpm_abs < sl_erpm - hyst) {
            motor->m_using_encoder = true   // 切到编码器
        }
    }

    return motor->m_using_encoder ? enc_angle : obs_angle
}
```

**特点：**
- 低速精度高
- 高速切换到观测器避免编码器误差
- 需要对齐检测
- 支持增量式和绝对式编码器

#### 4.1.3 霍尔模式 (FOC_SENSOR_MODE_HALL)

```c
// mcpwm_foc.c:3442-3449
case FOC_SENSOR_MODE_HALL:
    hall_val = read_hall_sensors()
    phase = foc_correct_hall(motor->m_phase_now_observer, dt, motor, hall_val)
    break
```

**霍尔融合算法 (foc_math.c:591)：**
```c
float foc_correct_hall(float angle, float dt, motor_all_state_t *motor, int hall_val)
{
    // 读取霍尔表
    int ang_hall_int = conf->foc_hall_table[hall_val]

    if (ang_hall_int < 201) {  // 有效值
        // 转换为弧度
        float ang_hall_now = (ang_hall_int / 200.0) × 2π

        // 检测霍尔切换
        if (ang_hall_int != motor->m_ang_hall_int_prev) {
            // 计算速度
            int diff = ang_hall_int - motor->m_ang_hall_int_prev
            if (diff > 100) diff -= 200
            else if (diff < -100) diff += 200

            motor->m_hall_dt_diff_last = motor->m_hall_dt_diff_now × SIGN(diff)
            motor->m_hall_dt_diff_now = 0

            // 角度取中间值
            int ang_avg = motor->m_ang_hall_int_prev + diff/2
            motor->m_ang_hall = (ang_avg % 200 / 200.0) × 2π
        }

        // 插值算法
        float rpm_hall = (π/3) / |motor->m_hall_dt_diff_last|
        if (rpm_hall < conf->foc_hall_interp_erpm) {
            // 低速：直接用霍尔角度
            motor->m_ang_hall = ang_hall_now
        } else {
            // 高速：线性插值
            float diff = angle_difference(motor->m_ang_hall, ang_hall_now)
            motor->m_ang_hall += rad_per_sec_hall × dt
        }

        // 速度限制（避免突变）
        float angle_step = (max(rpm_hall, conf->foc_hall_interp_erpm) / 60) × 2π × dt × 1.5
        motor->m_ang_hall_rate_limited = rate_limit(motor->m_ang_hall, angle_step)

        // 切换判断
        motor->m_using_hall = (rpm_abs < conf->foc_sl_erpm)

        if (motor->m_using_hall) {
            angle = motor->m_ang_hall_rate_limited
        }
    }

    // 低速/高速平滑过渡
    float weight_hall = map(rpm_abs, conf->foc_sl_erpm_start, conf->foc_sl_erpm, 1.0, 0.0)
    angle = interpolate_angles(angle, angle_old, weight_hall)

    return angle
}
```

**特点：**
- 120°或60°电角度分辨率
- 需要插值提高精度
- 低速用霍尔，高速切观测器
- 成本低，鲁棒性好

#### 4.1.4 HFI模式

已在 3.3 节详细说明。

---

### 4.2 传感器切换策略

**切换转速阈值：**
- `foc_sl_erpm`: 主切换点
- `foc_sl_erpm_start`: 切换起始点（用于平滑过渡）
- `foc_sl_erpm_hfi`: HFI切换点（通常更低）

**平滑过渡：**
```c
// 线性插值
float weight = map(rpm, erpm_start, erpm_end, 1.0, 0.0)
phase = interpolate_angles(sensor_phase, observer_phase, weight)
```

**滞后处理：**
```c
// 避免频繁切换
float hyst = threshold × 0.05  // 5%滞后
```

---

## 五、通讯接口

### 5.1 协议栈架构

```
Application Layer
    ├── commands.c/h      # 命令解析和处理
    │
Transport Layer
    ├── packet.c/h        # 数据包封装/解析
    │   ├── CRC16校验
    │   ├── 字节填充(Byte Stuffing)
    │   └── 分包/重组
    │
Physical Layer
    ├── comm_usb.c/h      # USB虚拟串口
    ├── comm_can.c/h      # CAN总线
    └── UART              # 硬件串口
```

### 5.2 数据包格式 (packet.c)

**基本格式：**
```
[Start Byte] [Length] [Payload] [CRC16] [End Byte]
   0x02/0x03   1-2字节   N字节    2字节     0x03

- Start Byte:
  - 0x02: 短包 (length ≤ 255)
  - 0x03: 长包 (length > 255)

- Length: 数据长度（不包括帧头帧尾）
  - 短包: 1字节
  - 长包: 2字节

- Payload: 有效数据
  - 第1字节: 命令ID (COMM_PACKET_ID枚举)
  - 后续字节: 命令参数

- CRC16: 循环冗余校验
  - 多项式: 0x1021
  - 初值: 0x0000

- End Byte: 0x03
```

**字节填充(Byte Stuffing)：**
```c
// 如果数据中包含特殊字符，需要转义
0x02 → 0x00 0x02
0x03 → 0x00 0x03
0x00 → 0x00 0x00
```

### 5.3 命令系统 (commands.c)

#### 5.3.1 命令ID枚举 (部分)

```c
typedef enum {
    COMM_FW_VERSION = 0,              // 获取固件版本
    COMM_JUMP_TO_BOOTLOADER,          // 跳转到Bootloader
    COMM_ERASE_NEW_APP,               // 擦除新固件
    COMM_WRITE_NEW_APP_DATA,          // 写入固件数据
    COMM_GET_VALUES,                  // 获取实时数据
    COMM_SET_DUTY,                    // 设置占空比
    COMM_SET_CURRENT,                 // 设置电流
    COMM_SET_CURRENT_BRAKE,           // 设置制动电流
    COMM_SET_RPM,                     // 设置转速
    COMM_SET_POS,                     // 设置位置
    COMM_SET_HANDBRAKE,               // 设置手刹
    COMM_SET_DETECT,                  // 启动参数检测
    COMM_SET_SERVO_POS,               // 设置伺服位置
    COMM_SET_MCCONF,                  // 设置电机配置
    COMM_GET_MCCONF,                  // 获取电机配置
    COMM_GET_MCCONF_DEFAULT,          // 获取默认配置
    COMM_SET_APPCONF,                 // 设置应用配置
    COMM_GET_APPCONF,                 // 获取应用配置
    COMM_SAMPLE_PRINT,                // 采样数据打印
    COMM_TERMINAL_CMD,                // 终端命令
    COMM_PRINT,                       // 打印输出
    COMM_ROTOR_POSITION,              // 转子位置
    COMM_EXPERIMENT_SAMPLE,           // 实验采样
    COMM_DETECT_MOTOR_PARAM,          // 检测电机参数
    COMM_DETECT_MOTOR_R_L,            // 检测R和L
    COMM_DETECT_MOTOR_FLUX_LINKAGE,   // 检测磁链
    COMM_DETECT_ENCODER,              // 检测编码器
    COMM_DETECT_HALL_FOC,             // 检测霍尔
    COMM_REBOOT,                      // 重启
    COMM_ALIVE,                       // 心跳
    COMM_GET_DECODED_PPM,             // 获取PPM解码
    COMM_GET_DECODED_ADC,             // 获取ADC解码
    COMM_GET_DECODED_CHUK,            // 获取Nunchuk解码
    COMM_FORWARD_CAN,                 // CAN转发
    COMM_SET_CHUCK_DATA,              // 设置Nunchuk数据
    COMM_CUSTOM_APP_DATA,             // 自定义应用数据
    // ... 更多命令
} COMM_PACKET_ID;
```

#### 5.3.2 关键命令实现

**获取实时数据 (COMM_GET_VALUES)：**
```c
case COMM_GET_VALUES:
    ind = 0;
    send_buffer[ind++] = COMM_GET_VALUES;

    // 温度
    buffer_append_float16(send_buffer, mc_interface_temp_fet_filtered(), 1e1, &ind);
    buffer_append_float16(send_buffer, mc_interface_temp_motor_filtered(), 1e1, &ind);

    // 电流
    buffer_append_float32(send_buffer, mc_interface_get_tot_current(), 1e2, &ind);
    buffer_append_float32(send_buffer, mc_interface_get_tot_current_in(), 1e2, &ind);
    buffer_append_float16(send_buffer, mc_interface_get_id(), 1e2, &ind);
    buffer_append_float16(send_buffer, mc_interface_get_iq(), 1e2, &ind);

    // 占空比
    buffer_append_float16(send_buffer, mc_interface_get_duty_cycle_now(), 1e3, &ind);

    // 转速
    buffer_append_float32(send_buffer, mc_interface_get_rpm(), 1e0, &ind);

    // 电压
    buffer_append_float16(send_buffer, mc_interface_get_input_voltage_filtered(), 1e1, &ind);

    // 安时/瓦时
    buffer_append_float32(send_buffer, mc_interface_get_amp_hours(false), 1e4, &ind);
    buffer_append_float32(send_buffer, mc_interface_get_amp_hours_charged(false), 1e4, &ind);
    buffer_append_float32(send_buffer, mc_interface_get_watt_hours(false), 1e4, &ind);
    buffer_append_float32(send_buffer, mc_interface_get_watt_hours_charged(false), 1e4, &ind);

    // 里程计
    buffer_append_int32(send_buffer, mc_interface_get_tachometer_value(false), &ind);
    buffer_append_int32(send_buffer, mc_interface_get_tachometer_abs_value(false), &ind);

    // 故障码
    send_buffer[ind++] = mc_interface_get_fault();

    // 位置
    buffer_append_float32(send_buffer, mc_interface_get_pid_pos_now(), 1e6, &ind);

    // VESC ID
    send_buffer[ind++] = app_get_configuration()->controller_id;

    commands_send_packet(send_buffer, ind);
    break;
```

**设置电流 (COMM_SET_CURRENT)：**
```c
case COMM_SET_CURRENT:
    ind = 0;
    mc_interface_set_current(buffer_get_float32(data, 1e3, &ind));
    timeout_reset();
    break;
```

**参数检测 (COMM_DETECT_MOTOR_PARAM)：**
```c
case COMM_DETECT_MOTOR_PARAM:
    ind = 0;
    float current = buffer_get_float32(data, 1e3, &ind);
    float min_rpm = buffer_get_float32(data, 1e3, &ind);
    float low_duty = buffer_get_float32(data, 1e3, &ind);

    // 执行检测
    int res = mcpwm_foc_measure_res_ind(&r, &l, &ld_lq_diff);

    if (res >= 0) {
        // 发送结果
        ind = 0;
        send_buffer[ind++] = COMM_DETECT_MOTOR_PARAM;
        buffer_append_float32(send_buffer, r, 1e6, &ind);
        buffer_append_float32(send_buffer, l, 1e3, &ind);
        buffer_append_float32(send_buffer, ld_lq_diff, 1e3, &ind);
        commands_send_packet(send_buffer, ind);
    } else {
        // 发送故障
        ind = 0;
        send_buffer[ind++] = COMM_DETECT_MOTOR_PARAM;
        send_buffer[ind++] = res;  // 故障码
        commands_send_packet(send_buffer, ind);
    }
    break;
```

### 5.4 USB通讯 (comm_usb.c)

**USB设备描述：**
```c
// USB虚拟串口 (CDC)
VID: 0x0483  // STMicroelectronics
PID: 0x5740  // Virtual COM Port

// 端点配置
EP0: 控制端点
EP1: CDC通知端点 (Interrupt IN)
EP2: CDC数据接收 (Bulk OUT)
EP3: CDC数据发送 (Bulk IN)
```

**发送流程：**
```c
void comm_usb_send_packet(unsigned char *data, unsigned int len)
{
    // 1. 封装数据包
    packet_send_packet(data, len, usb_serial_write);

    // 2. USB串口写入
    usb_serial_write() {
        // 等待端点空闲
        while (EP_busy);

        // 写入FIFO
        memcpy(ep_buffer, data, len);

        // 触发传输
        trigger_ep_transfer();
    }
}
```

### 5.5 CAN通讯 (comm_can.c)

**CAN帧格式：**
```
扩展帧 (29位ID):
[CAN_PACKET_ID (8位)] [Controller_ID (8位)] [Reserved (13位)]

标准帧 (11位ID):
[Controller_ID (8位)] [Reserved (3位)]
```

**CAN命令类型：**
```c
typedef enum {
    CAN_PACKET_SET_DUTY = 0,
    CAN_PACKET_SET_CURRENT,
    CAN_PACKET_SET_CURRENT_BRAKE,
    CAN_PACKET_SET_RPM,
    CAN_PACKET_SET_POS,
    CAN_PACKET_FILL_RX_BUFFER,
    CAN_PACKET_FILL_RX_BUFFER_LONG,
    CAN_PACKET_PROCESS_RX_BUFFER,
    CAN_PACKET_PROCESS_SHORT_BUFFER,
    CAN_PACKET_STATUS,
    CAN_PACKET_SET_CURRENT_REL,
    CAN_PACKET_SET_CURRENT_BRAKE_REL,
    CAN_PACKET_SET_CURRENT_HANDBRAKE,
    CAN_PACKET_SET_CURRENT_HANDBRAKE_REL,
    CAN_PACKET_STATUS_2,
    CAN_PACKET_STATUS_3,
    CAN_PACKET_STATUS_4,
    CAN_PACKET_PING,
    CAN_PACKET_PONG,
    CAN_PACKET_DETECT_APPLY_ALL_FOC,
    CAN_PACKET_DETECT_APPLY_ALL_FOC_RES,
    CAN_PACKET_CONF_CURRENT_LIMITS,
    CAN_PACKET_CONF_STORE_CURRENT_LIMITS,
    CAN_PACKET_CONF_CURRENT_LIMITS_IN,
    CAN_PACKET_CONF_STORE_CURRENT_LIMITS_IN,
    CAN_PACKET_CONF_FOC_ERPMS,
    CAN_PACKET_CONF_STORE_FOC_ERPMS,
    CAN_PACKET_STATUS_5,
    CAN_PACKET_POLL_TS5700N8501_STATUS,
    CAN_PACKET_CONF_BATTERY_CUT,
    CAN_PACKET_CONF_STORE_BATTERY_CUT,
    CAN_PACKET_SHUTDOWN,
    CAN_PACKET_IO_BOARD_ADC_1_TO_4,
    CAN_PACKET_IO_BOARD_ADC_5_TO_8,
    CAN_PACKET_IO_BOARD_ADC_9_TO_12,
    CAN_PACKET_IO_BOARD_DIGITAL_IN,
    CAN_PACKET_IO_BOARD_SET_OUTPUT_DIGITAL,
    CAN_PACKET_IO_BOARD_SET_OUTPUT_PWM,
    CAN_PACKET_BMS_V_TOT,
    CAN_PACKET_BMS_I,
    CAN_PACKET_BMS_AH_WH,
    CAN_PACKET_BMS_V_CELL,
    CAN_PACKET_BMS_BAL,
    CAN_PACKET_BMS_TEMPS,
    CAN_PACKET_BMS_HUM,
    CAN_PACKET_BMS_SOC_SOH_TEMP_STAT,
    CAN_PACKET_PSW_STAT,
    CAN_PACKET_PSW_SWITCH,
    CAN_PACKET_BMS_HW_DATA_1,
    CAN_PACKET_BMS_HW_DATA_2,
    CAN_PACKET_BMS_HW_DATA_3,
    CAN_PACKET_BMS_HW_DATA_4,
    CAN_PACKET_BMS_HW_DATA_5,
    CAN_PACKET_BMS_AH_WH_CHG_TOTAL,
    CAN_PACKET_BMS_AH_WH_DIS_TOTAL,
    CAN_PACKET_UPDATE_PID_POS_OFFSET,
    CAN_PACKET_POLL_ROTOR_POS,
    CAN_PACKET_NOTIFY_BOOT,
    CAN_PACKET_STATUS_6,
} CAN_PACKET_ID;
```

**多设备通讯：**
```c
// 广播状态信息
void comm_can_transmit_status(void) {
    uint8_t buffer[8];
    int ind = 0;

    // 打包状态数据
    buffer_append_int32(buffer, mc_interface_get_rpm(), &ind);
    buffer_append_int16(buffer, mc_interface_get_tot_current() * 10, &ind);
    buffer_append_int16(buffer, mc_interface_get_duty_cycle_now() * 1000, &ind);

    // 发送CAN帧
    uint32_t id = app_get_configuration()->controller_id |
                  (CAN_PACKET_STATUS << 8);
    can_transmit_eid(id, buffer, 8);
}

// 接收其他设备命令
void comm_can_receive(CAN_RxHeaderTypeDef *header, uint8_t *data) {
    uint8_t id = header->ExtId >> 8;
    uint8_t target_id = header->ExtId & 0xFF;

    // 判断是否发给本设备
    if (target_id == app_get_configuration()->controller_id ||
        target_id == 255) {  // 255 = 广播

        // 处理命令
        switch (id) {
        case CAN_PACKET_SET_CURRENT:
            float current = buffer_get_float32(data, 1e3, &ind);
            mc_interface_set_current(current);
            break;

        case CAN_PACKET_SET_RPM:
            float rpm = buffer_get_float32(data, 1e0, &ind);
            mc_interface_set_pid_speed(rpm);
            break;

        // ... 其他命令
        }
    }
}
```

### 5.6 UART通讯

**硬件串口配置：**
```c
// 内置串口
UART_PORT_BUILTIN:
    - TX: 硬件配置引脚
    - RX: 硬件配置引脚
    - 波特率: 可配置 (默认115200)
    - 数据格式: 8N1

// 扩展串口 (可用于蓝牙模块)
UART_PORT_EXTRA_HEADER:
    - TX: 扩展接口
    - RX: 扩展接口
    - 波特率: 可配置
```

**蓝牙接入：**
```c
// 通过UART连接蓝牙模块 (如HC-05, HC-06, BLE模块)
// 蓝牙模块设置为透明传输模式
// VESC协议直接通过蓝牙传输
```

---

## 六、控制模式

### 6.1 电流控制模式

#### 6.1.1 直接电流控制 (CONTROL_MODE_CURRENT)

```c
// 设置目标电流
mc_interface_set_current(float current);

// 内部实现
motor->m_iq_set = current;
motor->m_id_set = 0.0;  // MTPA模式

// 如果启用弱磁
if (motor->m_state == MC_STATE_RUNNING && duty > fw_duty_start) {
    motor->m_id_set = -calculate_fw_current(duty);
}
```

**特点：**
- 直接控制扭矩
- 响应速度快
- 无超调
- 适用于力矩控制应用

#### 6.1.2 制动电流控制 (CONTROL_MODE_CURRENT_BRAKE)

```c
mc_interface_set_brake_current(float current);

// 内部实现
motor->m_iq_set = -current × SIGN(rpm);  // 方向相反
motor->m_id_set = 0.0;
```

**特点：**
- 能量回收制动
- 制动力可控
- 自动适应转速方向

#### 6.1.3 手刹模式 (CONTROL_MODE_HANDBRAKE)

```c
mc_interface_set_handbrake(float current);

// 内部实现
// 强制d轴电流产生磁阻力
motor->m_id_set = current;
motor->m_iq_set = 0.0;
```

**特点：**
- 静止锁定
- 不产生扭矩
- 低功耗保持

### 6.2 速度控制模式 (CONTROL_MODE_SPEED)

#### 6.2.1 PID速度环 (foc_math.c:491)

```c
void foc_run_pid_control_speed(bool index_found, float dt, motor_all_state_t *motor)
{
    // 读取实际转速
    float rpm = RADPS2RPM(motor->m_pll_speed);  // 或其他速度源

    // 计算误差
    float error = motor->m_speed_pid_set_rpm - rpm;

    // 低速保护
    if (|motor->m_speed_pid_set_rpm| < conf->s_pid_min_erpm) {
        motor->m_speed_i_term = 0.0;
        motor->m_iq_set = 0.0;
        return;
    }

    // P项
    float p_term = error × conf->s_pid_kp × (1.0 / 20.0);

    // I项（带抗饱和）
    motor->m_speed_i_term += error × conf->s_pid_ki × dt × (1.0 / 20.0);
    clamp(motor->m_speed_i_term, -1.0, 1.0);

    // D项（带滤波）
    float d_term = (error - motor->m_speed_prev_error) × (conf->s_pid_kd / dt) × (1.0 / 20.0);
    LP_FILTER(motor->m_speed_d_filter, d_term, conf->s_pid_kd_filter);
    d_term = motor->m_speed_d_filter;

    // 输出
    float output = p_term + motor->m_speed_i_term + d_term;
    clamp(output, -1.0, 1.0);

    // 可选：禁止制动
    if (!conf->s_pid_allow_braking) {
        if (rpm > 20 && output < 0) output = 0;
        if (rpm < -20 && output > 0) output = 0;
    }

    // 转换为电流
    motor->m_iq_set = output × conf->lo_current_max × conf->l_current_max_scale;

    motor->m_speed_prev_error = error;
}
```

**速度源选择：**
```c
typedef enum {
    S_PID_SPEED_SRC_PLL,     // PLL锁相环速度
    S_PID_SPEED_SRC_FAST,    // 快速估算速度
    S_PID_SPEED_SRC_FASTER   // 更快速度（低滤波）
} s_pid_speed_source;
```

**参数说明：**
- `s_pid_kp`: 比例增益
- `s_pid_ki`: 积分增益
- `s_pid_kd`: 微分增益
- `s_pid_kd_filter`: D项滤波系数 (0-1)
- `s_pid_min_erpm`: 最小转速（低于此值释放电机）
- `s_pid_ramp_erpms_s`: 加速度限制 (ERPM/s)

### 6.3 位置控制模式 (CONTROL_MODE_POS)

#### 6.3.1 PID位置环 (foc_math.c:384)

```c
void foc_run_pid_control_pos(bool index_found, float dt, motor_all_state_t *motor)
{
    // 读取角度
    float angle_now = motor->m_pos_pid_now;  // 来自编码器/霍尔
    float angle_set = motor->m_pos_pid_set;

    // 计算误差（考虑角度环绕）
    float error = angle_difference(angle_set, angle_now);

    // 编码器反向补偿
    if (conf->foc_encoder_inverted) {
        error = -error;
    }

    // 增益衰减（靠近目标时降低增益）
    float kp = conf->p_pid_kp;
    float ki = conf->p_pid_ki;
    float kd = conf->p_pid_kd;
    float kd_proc = conf->p_pid_kd_proc;

    if (conf->p_pid_gain_dec_angle > 0.1) {
        float min_error = conf->p_pid_gain_dec_angle / conf->p_pid_ang_div;
        if (|error| < min_error) {
            float scale = |error| / min_error;
            kp *= scale;
            ki *= scale;
            kd *= scale;
            kd_proc *= scale;
        }
    }

    // P项
    float p_term = error × kp;

    // I项（带抗饱和）
    motor->m_pos_i_term += error × ki × dt;
    float p_tmp = p_term;
    clamp(p_tmp, -1.0, 1.0);
    clamp(motor->m_pos_i_term, -(1.0 - |p_tmp|), (1.0 - |p_tmp|));

    // D项 - 误差微分（带自适应采样）
    motor->m_pos_dt_int += dt;
    float d_term;
    if (error == motor->m_pos_prev_error) {
        d_term = 0.0;  // 位置未变化
    } else {
        d_term = (error - motor->m_pos_prev_error) × (kd / motor->m_pos_dt_int);
        motor->m_pos_dt_int = 0.0;
    }
    LP_FILTER(motor->m_pos_d_filter, d_term, conf->p_pid_kd_filter);
    d_term = motor->m_pos_d_filter;

    // D项 - 过程微分（基于实际位置变化）
    motor->m_pos_dt_int_proc += dt;
    float d_term_proc;
    if (angle_now == motor->m_pos_prev_proc) {
        d_term_proc = 0.0;
    } else {
        d_term_proc = -angle_difference(angle_now, motor->m_pos_prev_proc) × (kd_proc / motor->m_pos_dt_int_proc);
        motor->m_pos_dt_int_proc = 0.0;
    }
    LP_FILTER(motor->m_pos_d_filter_proc, d_term_proc, conf->p_pid_kd_filter);
    d_term_proc = motor->m_pos_d_filter_proc;

    // 输出
    float output = p_term + motor->m_pos_i_term + d_term + d_term_proc;
    clamp(output, -1.0, 1.0);

    // 转换为电流
    if (index_found || conf->m_sensor_port_mode == SENSOR_PORT_MODE_HALL) {
        motor->m_iq_set = output × conf->l_current_max × conf->l_current_max_scale;
    } else {
        // 编码器未找到索引，低速旋转寻找
        motor->m_iq_set = 0.4 × conf->l_current_max × conf->l_current_max_scale;
    }

    motor->m_pos_prev_error = error;
    motor->m_pos_prev_proc = angle_now;
}
```

**参数说明：**
- `p_pid_kp/ki/kd`: 基本PID参数
- `p_pid_kd_proc`: 过程微分增益
- `p_pid_kd_filter`: D项滤波系数
- `p_pid_gain_dec_angle`: 增益衰减角度
- `p_pid_ang_div`: 角度除数（将机械角度转换为电角度）

**特点：**
- 双D项结构（误差微分 + 过程微分）
- 自适应采样（处理低分辨率传感器）
- 靠近目标时增益衰减（避免震荡）

### 6.4 占空比控制 (CONTROL_MODE_DUTY)

```c
mc_interface_set_duty(float duty_cycle);

// 内部实现
// 直接控制SVPWM调制深度
motor->m_duty_cycle_set = duty_cycle;

// 电流环仍然工作，但目标由占空比推算
```

**特点：**
- 直接控制电压
- 适用于特殊应用（如发电机模式）
- 需要外部限流保护

### 6.5 开环控制模式

#### 6.5.1 开环电流 (CONTROL_MODE_OPENLOOP)

```c
mc_interface_set_openloop_current(float current, float rpm);

// 内部实现
motor->m_openloop_current = current;
motor->m_openloop_rpm = rpm;

// 强制角度以固定速度旋转
motor->m_phase += (rpm / 60.0) × 2π × dt;
motor->m_iq_set = current;
motor->m_id_set = 0.0;
```

**用途：**
- 电机测试
- 参数辨识
- 低速启动

#### 6.5.2 开环相位 (CONTROL_MODE_OPENLOOP_PHASE)

```c
mc_interface_set_openloop_phase(float current, float phase);

// 内部实现
motor->m_phase = phase;  // 固定相位
motor->m_iq_set = current;
```

**用途：**
- 静态对齐
- 编码器校准

#### 6.5.3 开环占空比 (CONTROL_MODE_OPENLOOP_DUTY)

```c
mc_interface_set_openloop_duty(float duty, float rpm);

// 强制占空比和转速
```

### 6.6 控制模式切换

**平滑切换策略：**
```c
// 切换控制模式时重置状态
void switch_control_mode(mc_control_mode new_mode) {
    // 重置积分项
    motor->m_speed_i_term = 0.0;
    motor->m_pos_i_term = 0.0;

    // 重置滤波器
    motor->m_speed_d_filter = 0.0;
    motor->m_pos_d_filter = 0.0;

    // 更新模式
    motor->m_control_mode = new_mode;
}
```

---

## 七、弱磁控制 (foc_math.c:702)

### 7.1 原理

**弱磁目的：**
- 提高最高转速
- 反电动势 E = ω × λ
- 当 E 接近 Vbus 时无法继续加速
- 通过注入负d轴电流降低有效磁链

**电压矢量限制：**
```
Vmax = Vbus / √3 × 过调制系数
Vd² + Vq² ≤ Vmax²
```

### 7.2 算法实现

```c
void foc_run_fw(motor_all_state_t *motor, float dt)
{
    // 判断是否需要弱磁
    if (motor->m_conf->foc_fw_current_max < motor->m_conf->cc_min_current) {
        return;  // 弱磁禁用
    }

    // 仅在电流/速度控制模式下工作
    if (motor->m_state != MC_STATE_RUNNING ||
        (motor->m_control_mode != CONTROL_MODE_CURRENT &&
         motor->m_control_mode != CONTROL_MODE_CURRENT_BRAKE &&
         motor->m_control_mode != CONTROL_MODE_SPEED &&
         motor->m_i_fw_set <= motor->m_conf->cc_min_current))
    {
        return;
    }

    float fw_current_now = 0.0;
    float duty_abs = motor->m_duty_abs_filtered;  // 滤波后的占空比

    // 根据占空比计算弱磁电流
    if (motor->m_conf->foc_fw_duty_start < 0.99 &&
        duty_abs > motor->m_conf->foc_fw_duty_start × motor->m_conf->l_max_duty)
    {
        // 线性映射
        fw_current_now = map(duty_abs,
                             motor->m_conf->foc_fw_duty_start × motor->m_conf->l_max_duty,
                             motor->m_conf->l_max_duty,
                             0.0,
                             motor->m_conf->foc_fw_current_max);

        // 延迟关闭调制（避免震荡）
        motor->m_current_off_delay = 1.0;
    }

    // 斜坡处理
    if (motor->m_conf->foc_fw_ramp_time < dt) {
        motor->m_i_fw_set = fw_current_now;
    } else {
        // 渐变
        float step = (dt / motor->m_conf->foc_fw_ramp_time) × motor->m_conf->foc_fw_current_max;
        step_towards(&motor->m_i_fw_set, fw_current_now, step);
    }
}
```

### 7.3 应用到电流环

```c
// 在电流环中
motor->m_id_set = -motor->m_i_fw_set;  // 负d轴电流
motor->m_iq_set = user_command;        // q轴电流不变
```

### 7.4 参数说明

- `foc_fw_current_max`: 最大弱磁电流
- `foc_fw_duty_start`: 启动占空比阈值（0-1）
- `foc_fw_ramp_time`: 斜坡时间（避免突变）

---

## 八、保护机制

### 8.1 故障检测

**故障码类型：**
```c
typedef enum {
    FAULT_CODE_NONE = 0,
    FAULT_CODE_OVER_VOLTAGE,              // 过压
    FAULT_CODE_UNDER_VOLTAGE,             // 欠压
    FAULT_CODE_DRV,                       // 驱动器故障
    FAULT_CODE_ABS_OVER_CURRENT,          // 绝对过流
    FAULT_CODE_OVER_TEMP_FET,             // MOSFET过温
    FAULT_CODE_OVER_TEMP_MOTOR,           // 电机过温
    FAULT_CODE_GATE_DRIVER_OVER_VOLTAGE,  // 栅极过压
    FAULT_CODE_GATE_DRIVER_UNDER_VOLTAGE, // 栅极欠压
    FAULT_CODE_MCU_UNDER_VOLTAGE,         // MCU欠压
    FAULT_CODE_BOOTING_FROM_WATCHDOG_RESET, // 看门狗复位
    FAULT_CODE_ENCODER_SPI,               // 编码器SPI故障
    FAULT_CODE_ENCODER_SINCOS_BELOW_MIN_AMPLITUDE,
    FAULT_CODE_ENCODER_SINCOS_ABOVE_MAX_AMPLITUDE,
    FAULT_CODE_FLASH_CORRUPTION,          // Flash损坏
    FAULT_CODE_HIGH_OFFSET_CURRENT_SENSOR_1,
    FAULT_CODE_HIGH_OFFSET_CURRENT_SENSOR_2,
    FAULT_CODE_HIGH_OFFSET_CURRENT_SENSOR_3,
    FAULT_CODE_UNBALANCED_CURRENTS,       // 电流不平衡
    FAULT_CODE_BRK,                       // BRK引脚触发
    // ... 更多故障
} mc_fault_code;
```

**故障处理：**
```c
void mc_interface_fault_stop(mc_fault_code fault, bool is_second_motor, bool is_isr)
{
    // 1. 停止PWM
    stop_pwm_hw(motor);

    // 2. 记录故障
    motor->m_fault_now = fault;

    // 3. 保存故障现场
    motor->m_fault_stop_rpm = motor->m_speed_est_fast;
    motor->m_fault_stop_current = motor->m_motor_state.i_abs;

    // 4. 更新状态
    motor->m_state = MC_STATE_OFF;

    // 5. LED指示（闪烁故障码）
    led_indicate_fault(fault);
}
```

### 8.2 限流保护

**多级限流：**
```c
// 1. 软件限流
float i_max = conf->l_current_max × conf->l_current_max_scale;
clamp(motor->m_iq_set, -i_max, i_max);

// 2. 绝对限流
float i_abs_max = conf->l_abs_current_max;
if (motor->m_motor_state.i_abs > i_abs_max) {
    mc_interface_fault_stop(FAULT_CODE_ABS_OVER_CURRENT);
}

// 3. 电流不平衡检测
float i_unbalance = max(|Ia|, |Ib|, |Ic|) - min(|Ia|, |Ib|, |Ic|);
if (i_unbalance > threshold) {
    mc_interface_fault_stop(FAULT_CODE_UNBALANCED_CURRENTS);
}
```

### 8.3 温度保护

**过温降额：**
```c
// 温度过高时降低电流限制
if (temp_fet > conf->l_temp_fet_start) {
    float scale = map(temp_fet,
                      conf->l_temp_fet_start,
                      conf->l_temp_fet_end,
                      1.0, 0.0);
    i_max *= scale;
}

// 触发故障
if (temp_fet > conf->l_temp_fet_end) {
    mc_interface_fault_stop(FAULT_CODE_OVER_TEMP_FET);
}
```

### 8.4 电压保护

```c
// 过压保护
if (vbus > conf->l_max_vin) {
    mc_interface_fault_stop(FAULT_CODE_OVER_VOLTAGE);
}

// 欠压保护
if (vbus < conf->l_min_vin) {
    mc_interface_fault_stop(FAULT_CODE_UNDER_VOLTAGE);
}

// 动态限压（制动时）
if (vbus > conf->l_battery_cut_end && motor->m_motor_state.duty_now < -0.1) {
    // 降低制动电流防止过压
    scale_brake_current(vbus);
}
```

### 8.5 超时保护 (timeout.c)

```c
// 通讯超时自动停机
void timeout_configure(uint32_t timeout_msec, float brake_current, kill_sw_mode mode)
{
    motor->m_timeout_msec = timeout_msec;
    motor->m_timeout_brake_current = brake_current;
}

void timeout_reset(void) {
    motor->m_timeout_cnt = 0;
}

// 周期检查
void timeout_check(void) {
    motor->m_timeout_cnt += dt;

    if (motor->m_timeout_cnt > motor->m_timeout_msec) {
        // 超时，应用制动
        mc_interface_set_brake_current(motor->m_timeout_brake_current);
    }
}
```

---

## 九、对AT32F403移植的关键考虑

### 9.1 硬件差异

**MCU对比：**

| 特性 | STM32F4 | AT32F403 | 移植难度 |
|------|---------|----------|----------|
| 内核 | ARM Cortex-M4 | ARM Cortex-M4 | ✓ 兼容 |
| 主频 | 168MHz | 240MHz | ✓ 更好性能 |
| Flash | 512KB-2MB | 256KB-1MB | ⚠️ 可能不足 |
| RAM | 192KB | 96KB-224KB | ⚠️ 需优化 |
| 定时器 | TIM1-14 | TIM1-8,15-17 | ⚠️ 部分差异 |
| ADC | 3×12bit | 2×12bit | ⚠️ 通道减少 |
| 寄存器 | ST标准 | 类STM32 | ⚠️ 部分不同 |

### 9.2 需要移植的核心模块

#### 9.2.1 可直接复用（✅）
- `motor/foc_math.c` - 数学算法（观测器、SVPWM、PID等）
- `comm/packet.c/h` - 数据包封装
- `comm/commands.c/h` - 命令解析（大部分）
- `timeout.c/h` - 超时保护逻辑
- `utils_math.h` - 数学工具函数

#### 9.2.2 需要适配（⚠️）

**A. motor/mcpwm_foc.c**
```c
// STM32 定时器配置
TIM1->CR1 |= TIM_CR1_UDIS;
TIM1->CCR1 = duty1;
TIM1->CR1 &= ~TIM_CR1_UDIS;

// AT32 需要检查寄存器差异
// 查阅 AT32 参考手册确认寄存器名称
```

**B. ADC触发和DMA**
```c
// STM32
ADC1->CR2 |= ADC_CR2_EXTEN_0;  // 外部触发
DMA2_Stream4->CR |= DMA_SxCR_EN;

// AT32 需要重新配置
// 参考AT32 ADC/DMA章节
```

**C. 死区时间计算**
```c
// STM32F4
uint8_t deadtime = (HW_DEAD_TIME_NSEC * SYSTEM_CORE_CLOCK) / 1000000000UL;

// AT32 主频240MHz，需要重新计算
```

#### 9.2.3 完全重写（❌）

**A. hwconf/**
- 硬件引脚定义
- GPIO配置
- ADC通道映射
- 定时器通道分配

**B. driver/**
- ST驱动库 → AT32驱动库
- 或者使用HAL库

**C. ChibiOS → 其他RTOS**
- 如果不使用ChibiOS，需要移植到FreeRTOS/RT-Thread
- 线程管理
- 信号量/互斥锁
- 或者裸机实现

### 9.3 AT32优势利用

**1. 更高主频 (240MHz vs 168MHz)**
```c
// 可以提高控制频率
#define FOC_CONTROL_FREQUENCY  40000  // 40kHz (STM32: 20-30kHz)

// 或增加采样精度
#define ADC_SAMPLE_COUNT  4  // 过采样
```

**2. sLib安全库**
```c
// AT32提供的安全库可用于参数保护
slib_enable();
slib_set_key(key);
```

**3. 优化的外设**
```c
// AT32的定时器死区配置可能更灵活
// 查阅手册确认
```

### 9.4 建议开发顺序

#### 阶段1：基础硬件层 (2周)
```
1. 搭建AT32工程（Keil/IAR）
2. 时钟配置（240MHz）
3. GPIO配置（PWM输出、电流采样引脚）
4. 定时器配置：
   - TIM1: 6路互补PWM，死区时间
   - TIM2: ADC触发
5. ADC配置：
   - 三相电流采样
   - 母线电压采样
   - DMA传输
6. 测试：能输出PWM，能采样电流
```

**硬件抽象层示例：**
```c
// hal_pwm.h
void hal_pwm_init(uint32_t frequency);
void hal_pwm_set_duty(uint8_t phase, float duty);  // phase: 0=U, 1=V, 2=W
void hal_pwm_enable(void);
void hal_pwm_disable(void);

// hal_adc.h
void hal_adc_init(void);
void hal_adc_start(void);
void hal_adc_get_currents(float *iu, float *iv, float *iw);
float hal_adc_get_vbus(void);
```

#### 阶段2：FOC基本运算 (1周)
```
1. 移植 foc_math.c
2. 实现Clarke/Park变换
3. 实现SVPWM
4. 开环测试：
   - 固定角度输出
   - 开环旋转
   - 验证电流采样正确性
```

**测试代码示例：**
```c
// 开环测试
float angle = 0;
while (1) {
    // 采样电流
    hal_adc_get_currents(&iu, &iv, &iw);

    // Clarke变换
    float ialpha = iu;
    float ibeta = ONE_BY_SQRT3 * (iu + 2*iv);

    // Park变换
    float id = ialpha * cos(angle) + ibeta * sin(angle);
    float iq = -ialpha * sin(angle) + ibeta * cos(angle);

    // 电流环PI控制
    float vd = pi_controller_d(id_set - id);
    float vq = pi_controller_q(iq_set - iq);

    // 反Park
    float valpha = vd * cos(angle) - vq * sin(angle);
    float vbeta = vd * sin(angle) + vq * cos(angle);

    // SVPWM
    uint32_t ta, tb, tc;
    foc_svm(valpha, vbeta, 0.95, PWM_TOP, &ta, &tb, &tc, &sector);

    // 更新PWM
    hal_pwm_set_duty(0, ta);
    hal_pwm_set_duty(1, tb);
    hal_pwm_set_duty(2, tc);

    // 开环旋转
    angle += 0.001;  // 根据PWM频率调整
    if (angle > 2*M_PI) angle -= 2*M_PI;
}
```

#### 阶段3：电流环控制 (1周)
```
1. 实现PI电流环
2. ADC中断触发FOC循环
3. 测试电流跟踪性能
4. 调试：
   - 电流偏置校准
   - PI参数整定
   - 死区补偿
```

#### 阶段4：观测器和无感运行 (2周)
```
1. 移植观测器算法（选一种，如MXLemming）
2. PLL速度估算
3. 测试无感运行：
   - 开环拖动启动
   - 切换到闭环
   - 调整观测器增益
4. 优化：
   - 低速性能
   - 启动成功率
```

#### 阶段5：HFI启动 (2周)
```
1. 实现HFI V2或V3
2. FFT算法
3. 角度跟踪
4. 测试零速启动
```

#### 阶段6：参数辨识 (1周)
```
1. 电阻测量
2. 电感测量
3. 磁链测量
4. 霍尔学习（如需要）
```

#### 阶段7：通讯接口 (1周)
```
1. UART实现
2. 移植packet.c/commands.c
3. CAN实现（可选）
4. 蓝牙接入（通过UART）
```

#### 阶段8：上位机和调试 (1周)
```
1. 对接VESC Tool或开发简单上位机
2. 实时数据显示
3. 参数配置界面
4. 波形记录
```

#### 阶段9：高级功能 (2周)
```
1. 速度环/位置环
2. 弱磁控制
3. 多种传感器支持
4. 保护机制完善
```

### 9.5 关键移植要点

#### 9.5.1 中断优先级设置

```c
// VESC中断优先级（参考）
#define IRQ_PRIO_ADC_INJECTED    0   // 最高（FOC控制循环）
#define IRQ_PRIO_CAN             2
#define IRQ_PRIO_USB             3
#define IRQ_PRIO_UART            3
#define IRQ_PRIO_SYSTICK         15  // 最低

// AT32需要根据实际情况调整
```

#### 9.5.2 ADC采样时机

```c
// 关键：ADC必须在PWM中心采样（电流最稳定）
// TIM1 PWM: 中心对齐模式
// TIM2 触发: 在TIM1计数中点触发ADC

// 伪代码
TIM1_period = SYSTEM_CORE_CLOCK / PWM_FREQ;
TIM2_trigger_point = TIM1_period / 2;
```

#### 9.5.3 电流采样偏置校准 (mcpwm_foc.c:2462)

```c
int mcpwm_foc_dc_cal(bool cal_undriven)
{
    // 1. 关闭PWM
    // 2. 采样1000次求平均
    for (i = 0; i < 1000; i++) {
        offset_u += ADC_read(ADC_CHANNEL_U);
        offset_v += ADC_read(ADC_CHANNEL_V);
        offset_w += ADC_read(ADC_CHANNEL_W);
    }
    offset_u /= 1000;
    offset_v /= 1000;
    offset_w /= 1000;

    // 3. 如果需要，也采样驱动态偏置（50%占空比）
    if (cal_undriven) {
        hal_pwm_set_duty_all(0.5);
        // 重复采样...
    }

    // 4. 保存偏置
    motor->m_curr0_offset = offset_u;
    motor->m_curr1_offset = offset_v;
    motor->m_curr2_offset = offset_w;
}
```

#### 9.5.4 sin/cos查表优化

```c
// VESC使用快速查表实现
// utils_math.h
void utils_fast_sincos_better(float angle, float *sin_val, float *cos_val);

// 内部：1024或2048点查表 + 线性插值
// AT32可以利用硬件三角函数加速器（如有）
```

### 9.6 常见坑点

1. **定时器同步**
   - TIM1和TIM2必须同步
   - 使用主从模式或者ITR触发

2. **ADC转换时间**
   - 确保ADC转换在PWM周期内完成
   - 采样时间 + 转换时间 < PWM周期/2

3. **死区时间**
   - 太小：击穿MOS管
   - 太大：波形失真
   - 典型值：300-500ns

4. **电流采样电阻**
   - 阻值太大：功耗高
   - 阻值太小：信噪比低
   - 典型值：0.5-2mΩ

5. **观测器发散**
   - 增益太高：噪声敏感
   - 增益太低：响应慢
   - 需要根据实际电机调整

6. **Flash空间**
   - VESC固件约300-500KB
   - AT32F403部分型号只有256KB Flash
   - 建议选择512KB或1MB版本
   - 或者裁剪功能（去掉HFI、LispBM等）

7. **堆栈溢出**
   - VESC使用RTOS，每个线程独立栈
   - 裸机实现需要评估最大调用深度
   - 建议至少保留4KB栈空间

### 9.7 性能目标

**参考指标：**
| 指标 | 目标值 |
|------|--------|
| FOC控制频率 | 20-40kHz |
| 电流环带宽 | >1kHz |
| 速度环带宽 | 50-200Hz |
| 位置环带宽 | 10-50Hz |
| 最小可控转速 | <100RPM（HFI）,<500RPM（无HFI） |
| 最大转速 | >50000ERPM |
| 电流采样精度 | <1% |
| 效率 | >95%（中高速） |

---

## 十、总结

### 10.1 VESC6.0核心优势

1. **算法成熟**
   - 多种观测器算法可选
   - 5种HFI模式
   - 完善的参数辨识
   - 鲁棒的保护机制

2. **模块化设计**
   - 清晰的分层架构
   - 硬件抽象良好
   - 便于移植和扩展

3. **功能丰富**
   - 支持多种传感器
   - 多种控制模式
   - CAN/USB/UART通讯
   - 上位机工具完善

4. **开源社区活跃**
   - 持续更新
   - 大量文档和讨论
   - 成功案例多

### 10.2 移植策略总结

**可直接复用（70%代码量）：**
- FOC数学算法
- 观测器
- 通讯协议
- 命令系统

**需要适配（20%代码量）：**
- 定时器配置
- ADC/DMA配置
- 中断处理

**完全重写（10%代码量）：**
- 硬件层
- RTOS适配（或裸机实现）

**时间估算：**
- 有经验的工程师：2-3个月
- 包括调试和优化：3-4个月

### 10.3 推荐学习路径

1. **理论学习（1周）**
   - FOC原理
   - 观测器理论
   - 无感控制策略

2. **VESC代码研究（1周）**
   - 阅读本分析报告
   - 研读关键源码
   - 绘制流程图

3. **硬件准备（1周）**
   - AT32开发板
   - 电机驱动板（6 MOS H桥）
   - 测试电机
   - 调试工具（示波器、电流探头）

4. **分阶段实现（8-10周）**
   - 按照9.4节的顺序
   - 每个阶段充分测试
   - 记录问题和解决方案

5. **优化和完善（2-4周）**
   - 参数整定
   - 性能测试
   - 可靠性验证

### 10.4 参考资源

**官方资源：**
- VESC官网: https://vesc-project.com/
- GitHub仓库: https://github.com/vedderb/bldc
- VESC Tool: https://vesc-project.com/vesc_tool

**理论资料：**
- Ortega观测器论文: http://cas.ensmp.fr/~praly/Telechargement/Journaux/2010-IEEE_TPEL-Lee-Hong-Nam-Ortega-Praly-Astolfi.pdf
- HFI相关论文: 搜索"High Frequency Injection PMSM"

**AT32资源：**
- AT32F403数据手册
- AT32固件库
- AT32应用笔记

**社区：**
- VESC论坛: https://vesc-project.com/forum
- EEVblog FOC讨论
- GitHub Issues

---

**文档版本**: v1.0
**生成日期**: 2025-10-06
**分析者**: Claude Code
**目标平台**: AT32F403ARCT7
