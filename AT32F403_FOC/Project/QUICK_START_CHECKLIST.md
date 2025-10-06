# AT32F403 FOC 快速启动检查清单

## ✅ 工程配置检查清单

使用此清单确保Keil工程配置正确。

---

## 第一步：软件准备

- [ ] 已安装 **Keil MDK-ARM v5.x** 或更高版本
- [ ] 已安装 **AT32F403_407_DFP Pack包**
  - 下载地址：https://www.arterytek.com/cn/support/index.jsp
  - 双击 `.pack` 文件安装
- [ ] 已下载 **AT32F403固件库**
  - 解压到 `Libraries/` 目录

---

## 第二步：创建工程

- [ ] 新建工程：`Project/AT32F403_FOC.uvprojx`
- [ ] 选择器件：**AT32F403ARCT7**
- [ ] 添加启动文件：`Project/startup_at32f403arct7.s`

---

## 第三步：添加源文件

### Application 分组
- [ ] `Application/main.c`

### System 分组
- [ ] `System/system_at32f403.c`
- [ ] `System/at32f403_it.c`

### BSP 分组
- [ ] `BSP/bsp_pwm.c`
- [ ] `BSP/bsp_adc.c`
- [ ] `BSP/bsp_timer.c`
- [ ] `BSP/bsp_gpio.c`
- [ ] `BSP/bsp_usart.c`

### HAL 分组
- [ ] `HAL/hal_pwm.c`
- [ ] `HAL/hal_adc.c`
- [ ] `HAL/hal_timer.c`

### Algorithm 分组
- [ ] `Algorithm/foc_math.c`

### Control 分组
- [ ] `Control/current_loop.c`

### AT32_Drivers 分组（固件库）
- [ ] `Libraries/.../at32f403_crm.c`
- [ ] `Libraries/.../at32f403_gpio.c`
- [ ] `Libraries/.../at32f403_tmr.c`
- [ ] `Libraries/.../at32f403_adc.c`
- [ ] `Libraries/.../at32f403_dma.c`
- [ ] `Libraries/.../at32f403_usart.c`
- [ ] `Libraries/.../at32f403_flash.c`
- [ ] `Libraries/.../at32f403_misc.c`

### Startup 分组
- [ ] `Project/startup_at32f403arct7.s`

---

## 第四步：配置C/C++选项

### Optimization（优化）
- [ ] Level: **-O2** (Optimize for Speed)

### Define（宏定义）
```
- [ ] AT32F403ARCT7
- [ ] USE_STDPERIPH_DRIVER
- [ ] ARM_MATH_CM4
- [ ] __FPU_PRESENT=1
- [ ] __FPU_USED=1
```

### Include Paths（包含路径）
```
- [ ] ../Application
- [ ] ../System
- [ ] ../BSP
- [ ] ../HAL
- [ ] ../Algorithm
- [ ] ../Control
- [ ] ../Config
- [ ] ../Libraries/AT32F403_Firmware_Library/drivers/inc
- [ ] ../Libraries/AT32F403_Firmware_Library/cmsis/cm4/core_support
- [ ] ../Libraries/AT32F403_Firmware_Library/cmsis/cm4/device_support
```

### Code Generation
- [ ] 勾选 **Use MicroLIB**

---

## 第五步：配置Linker选项

- [ ] 取消勾选 **Use Memory Layout from Target Dialog**
- [ ] Scatter File: `../Project/AT32F403xC.sct`
- [ ] Misc Controls: `--diag_suppress=L6329`

---

## 第六步：配置Debug选项

### 调试器选择
- [ ] 选择 **J-Link/J-Trace Cortex** 或 **ST-Link Debugger**

### Settings
- [ ] Port: **SW** (Serial Wire)
- [ ] Max Clock: **10 MHz**
- [ ] 勾选 **Reset and Run**
- [ ] 勾选 **Erase Full Chip**

---

## 第七步：编译测试

- [ ] 点击 **Build** (F7)
- [ ] 确认 **0 Error(s), 0 Warning(s)**
- [ ] 检查代码大小：应 < 60KB Flash, < 10KB RAM

### 预期输出
```
Build target 'Target 1'
compiling main.c...
compiling foc_math.c...
...
linking...
Program Size: Code=45000 RO-data=8000 RW-data=2000 ZI-data=6000
"AT32F403_FOC.axf" - 0 Error(s), 0 Warning(s).
Build Time Elapsed:  00:00:15
```

---

## 第八步：硬件连接

### SWD调试接口
- [ ] **SWDIO** → PA13
- [ ] **SWCLK** → PA14
- [ ] **GND** → GND
- [ ] **VCC** → 3.3V

### USART1串口（调试）
- [ ] **TX** → PA9
- [ ] **RX** → PA10
- [ ] **GND** → GND

### PWM输出（TIM1）
- [ ] **U_HIGH** → PA8
- [ ] **U_LOW** → PB13
- [ ] **V_HIGH** → PA9
- [ ] **V_LOW** → PB14
- [ ] **W_HIGH** → PA10
- [ ] **W_LOW** → PB15

### ADC输入
- [ ] **IU** → PA0 (ADC1_IN0)
- [ ] **IV** → PA1 (ADC1_IN1)
- [ ] **IW** → PA2 (ADC1_IN2)
- [ ] **VBUS** → PA3 (ADC1_IN3)

### LED指示
- [ ] **STATUS_LED** → PC13
- [ ] **ERROR_LED** → PC14

---

## 第九步：下载程序

- [ ] 点击 **Download** (F8)
- [ ] 确认下载成功
- [ ] 目标板复位

---

## 第十步：串口测试

### 串口配置
- [ ] 波特率：**115200**
- [ ] 数据位：**8**
- [ ] 停止位：**1**
- [ ] 校验位：**None**
- [ ] 流控：**None**

### 预期输出
```
- [ ] 看到启动Banner
- [ ] 看到 "FOC math library initialized"
- [ ] 看到 "ADC calibration done"
- [ ] 看到 "Current loop controller initialized"
- [ ] 看到 "System initialized successfully"
- [ ] 看到周期性的调试信息 "VBus: xx.xxV, Temp: xx.xC, RPM: 0"
```

---

## 第十一步：LED指示

- [ ] **STATUS_LED** 每500ms闪烁一次（表示系统运行正常）
- [ ] **ERROR_LED** 熄灭（无故障）

---

## 第十二步：开环测试准备

### 电机连接
- [ ] 确认电机相序正确（UVW）
- [ ] 电机霍尔线已断开（无感模式）
- [ ] 电机与负载分离（空载测试）

### 电源检查
- [ ] 母线电压：**12V ~ 24V**（首次测试建议低电压）
- [ ] 电流限制：**< 5A**（首次测试）
- [ ] 过流保护：已设置
- [ ] 急停开关：可用

### 安全检查
- [ ] 电机固定牢固
- [ ] 周围无障碍物
- [ ] 操作人员保持安全距离
- [ ] 已准备好随时断电

---

## 故障排除快速参考

### 编译错误

| 错误信息 | 解决方法 |
|---------|---------|
| `cannot open source input file "at32f403_periph.h"` | 检查包含路径 |
| `undefined reference to 'xxx'` | 添加对应的`.c`文件到工程 |
| `L6329W: Pattern xxx only partially matches` | 在Linker添加`--diag_suppress=L6329` |
| `Stack overflow` | 增大`Stack_Size`（在startup文件中） |

### 下载错误

| 错误信息 | 解决方法 |
|---------|---------|
| `No target connected` | 检查SWD连接，降低调试时钟 |
| `Flash download failed` | 检查芯片型号是否正确 |
| `Timeout waiting for target` | 按住RESET重试，或执行芯片解锁 |

### 运行错误

| 现象 | 解决方法 |
|------|---------|
| 串口无输出 | 检查USART引脚，检查波特率 |
| LED不闪烁 | 检查时钟配置，检查GPIO初始化 |
| 程序跑飞 | 检查Stack大小，检查中断优先级 |
| ADC值异常 | 检查ADC引脚，执行校准 |

---

## 完成标志

✅ 当满足以下所有条件时，工程配置成功：

1. **编译通过**：0错误0警告
2. **下载成功**：程序正常烧录到芯片
3. **串口输出正常**：看到完整的启动信息
4. **LED闪烁**：每500ms闪烁一次
5. **ADC工作**：能读取到母线电压值

---

## 下一阶段：开环测试

配置完成后，可以进入开环测试阶段：

1. 在main.c中启用开环模式
2. 设置目标转速（如100 RPM）
3. 逐步增加转速测试
4. 观察电流波形
5. 验证PWM输出

详见：`../Docs/开环测试指南.md`（待创建）

---

**检查清单版本**: v1.0.0
**最后更新**: 2025-10-06
**状态**: 准备就绪 🚀
