# AT32F403 FOC Motor Controller

基于AT32F403ARCT7的无霍尔传感器FOC直流无刷电机驱动器

## 项目概述

本项目是一个完整的FOC电机控制固件，具备以下特性：
- 无感控制（观测器 + HFI启动）
- 自动参数学习
- 多通讯接口（CAN、USART、蓝牙）
- 上位机调试支持
- 参考VESC6.0开源架构

## 项目状态

**当前版本**: v1.0.0
**开发阶段**: ✅ **代码完成，等待硬件测试**

### ✅ 已完成（100%）
- [x] 项目目录结构
- [x] 基础配置文件（board_config.h + foc_config.h）
- [x] HAL层接口定义和实现（PWM/ADC/Timer/GPIO/USART）
- [x] FOC数学库完整实现（Clarke/Park/SVPWM/观测器/PLL）
- [x] 主程序完整实现（FOC控制任务30kHz）
- [x] 电流环控制（Id/Iq双环PI + 解耦）
- [x] 速度环控制（PI + 梯形加减速）
- [x] 电机测试模式（开环测试/参数辨识）
- [x] Keil工程配置文件（启动文件/链接脚本/配置文档）
- [x] AT32兼容层（临时，待替换为官方库）

### ⏳ 待硬件测试
- [ ] 首次编译（添加AT32官方固件库后）
- [ ] 硬件连接测试
- [ ] 开环转动测试
- [ ] 电流环整定
- [ ] 无感运行测试

### 🚀 后续优化
- [ ] HFI高频注入启动
- [ ] 完整参数辨识
- [ ] CAN通讯协议
- [ ] 上位机调试工具
- [ ] 参数保存Flash
- [ ] 高级控制功能

## 目录结构

```
AT32F403_FOC/
├── Application/            # 应用层
│   ├── main.c             # 主程序
│   ├── app_init.h/c       # 应用初始化
│   └── ...
├── Config/                # 配置文件
│   ├── board_config.h     # 硬件配置
│   ├── foc_config.h       # FOC配置
│   └── ...
├── HAL/                   # 硬件抽象层
│   ├── hal_common.h       # 通用定义
│   ├── hal_pwm.h          # PWM接口
│   ├── hal_adc.h          # ADC接口
│   └── ...
├── BSP/                   # 板级支持包
│   ├── bsp_pwm.h/c        # PWM驱动
│   ├── bsp_adc.h/c        # ADC驱动
│   └── ...
├── Algorithm/             # 算法层
│   ├── foc_math.h/c       # FOC数学库
│   ├── observer.h/c       # 观测器
│   ├── hfi.h/c            # 高频注入
│   └── ...
├── Control/               # 控制层
│   ├── current_loop.h/c   # 电流环
│   ├── speed_loop.h/c     # 速度环
│   └── ...
├── Motor/                 # 电机控制
│   ├── motor_control.h/c  # 电机控制
│   ├── motor_detection.h/c # 参数辨识
│   └── ...
├── Communication/         # 通讯层
│   ├── protocol/          # 协议
│   ├── comm_usart.h/c     # USART
│   ├── comm_can.h/c       # CAN
│   └── ...
├── Utils/                 # 工具库
│   ├── ring_buffer.h/c    # 环形缓冲
│   ├── crc.h/c            # CRC校验
│   └── ...
└── Docs/                  # 文档
    ├── VESC6.0架构分析报告.md
    ├── 项目开发规划.md
    └── ...
```

## 技术规格

### 硬件参数
- MCU: AT32F403ARCT7
- 主频: 240MHz
- 控制频率: 30kHz
- 最大电流: 60A
- 母线电压: 12-50V
- PWM频率: 20-40kHz可配置

### 控制特性
- FOC矢量控制
- 无感运行（观测器）
- HFI零速启动
- 自动参数学习
- 弱磁控制
- 多种控制模式（电流/速度/位置/占空比）

### 通讯接口
- CAN 2.0B (500kbps)
- USART (115200bps)
- 蓝牙 (通过USART)

## 快速开始

### 硬件准备
1. AT32F403开发板
2. 三相MOSFET驱动板（6 MOS H桥）
3. 测试电机（三相无刷）
4. 电源（12V-50V）
5. J-Link或ST-Link调试器

### 软件准备
1. Keil MDK-ARM 5.x
2. AT32 Pack包
3. Git（版本管理）

### 编译步骤
1. 打开Keil工程：`Project/MDK-ARM/AT32F403_FOC.uvprojx`
2. 配置硬件参数：`Config/board_config.h`
3. 编译：Build (F7)
4. 下载：Download (F8)

### 首次调试
1. 连接调试串口（USART1, 115200bps）
2. 上电，观察串口输出
3. 进行ADC偏置校准
4. 测试PWM输出（示波器）
5. 测试电流采样

## 配置说明

### 硬件配置 (board_config.h)
```c
// PWM频率
#define PWM_FREQUENCY           30000       // 30kHz

// PWM引脚定义
#define PWM_U_HIGH_PORT         GPIOA
#define PWM_U_HIGH_PIN          GPIO_PINS_8

// ADC通道定义
#define ADC_CURRENT_U_CHANNEL   0

// 电流采样参数
#define CURRENT_SHUNT_RES       0.001f      // 1mΩ
#define CURRENT_AMP_GAIN        20.0f       // 运放增益

// ...更多配置...
```

### FOC配置 (foc_config.h)
```c
// 电流环PI参数
#define CURRENT_LOOP_KP_D       0.1f
#define CURRENT_LOOP_KI_D       50.0f

// 观测器类型
#define OBSERVER_TYPE           OBSERVER_TYPE_MXLEMMING

// 观测器增益
#define OBSERVER_GAIN           1000.0f

// ...更多配置...
```

## 开发路线图

参见: [项目开发规划](../Docs/项目开发规划.md)

### 阶段P0: 环境准备 (第1周) ✅
- [x] 项目结构搭建
- [x] 配置文件
- [x] 接口定义

### 阶段P1: 基础HAL层 (第2-3周) 🔄
- [ ] 系统时钟配置
- [ ] GPIO驱动
- [ ] Timer驱动

### 阶段P2: PWM和ADC (第4-5周)
- [ ] PWM驱动实现
- [ ] ADC驱动实现
- [ ] 同步触发测试

### 阶段P3: FOC基础算法 (第6周)
- [ ] FOC数学库实现
- [ ] 开环控制测试

### 阶段P4: 电流环控制 (第7周)
- [ ] PI控制器
- [ ] 电流环闭环

### 阶段P5-P10: ...
详见开发规划文档

## 参考文档

### 内部文档
- [VESC6.0架构分析报告](../Docs/VESC6.0架构分析报告.md)
- [项目开发规划](../Docs/项目开发规划.md)

### 芯片手册
- AT32F403_Reference_Manual_CN_V2.04.pdf
- AT32F403_Datasheet_CN_V2.05.pdf

### 理论资料
- Ortega观测器论文: http://cas.ensmp.fr/...
- VESC固件: https://github.com/vedderb/bldc
- SimpleFOC: https://simplefoc.com/

## 注意事项

### 安全警告
⚠️ **警告**: 本系统涉及高压大电流，操作不当可能造成人身伤害或设备损坏！

使用前请确保：
1. 电源正确接线，有过流保护
2. 电机相序正确
3. 散热充分
4. 调试时使用低压小功率电机
5. 紧急情况能立即断电

### 调试建议
1. 先开环测试，验证PWM和电流采样正确
2. 再测试电流环，确保稳定
3. 最后测试观测器和无感运行
4. 每个阶段充分验证后再进入下一阶段

### 常见问题
参见: [常见问题FAQ](../Docs/项目开发规划.md#53-常见问题faq)

## 贡献指南

欢迎贡献代码和提出建议！

### 代码规范
- 遵循C语言编码规范
- 函数命名：小写下划线 `hal_pwm_init()`
- 变量命名：小写下划线 `motor_speed`
- 宏定义：大写下划线 `PWM_FREQUENCY`
- 每个函数必须有注释

### 提交流程
1. Fork本仓库
2. 创建功能分支 `git checkout -b feature/xxx`
3. 提交更改 `git commit -m 'feat: add xxx'`
4. 推送分支 `git push origin feature/xxx`
5. 创建Pull Request

## 许可证

本项目采用MIT许可证。

部分算法参考VESC开源固件（GPL v3），使用时请遵守相应许可。

## 联系方式

- Issues: https://github.com/xxx/AT32F403_FOC/issues
- Email: xxx@xxx.com

## 致谢

- VESC项目：提供了优秀的FOC算法参考
- SimpleFOC：提供了教学资源
- AT32社区：提供了技术支持

---

**项目状态**: 🚧 开发中
**最后更新**: 2025-10-06
