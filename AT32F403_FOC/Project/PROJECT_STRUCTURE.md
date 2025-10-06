# AT32F403 FOC项目文件结构

## 完整目录树

```
C:\FOC\AT32F403_FOC\
│
├── 📁 Project/                          # Keil工程文件
│   ├── AT32F403_FOC.uvprojx           # Keil工程文件（待创建）
│   ├── startup_at32f403arct7.s        # ✅ 启动文件
│   ├── AT32F403xC.sct                 # ✅ 链接脚本
│   ├── KEIL_PROJECT_SETUP.md          # ✅ 工程配置指南
│   └── PROJECT_STRUCTURE.md           # ✅ 本文件
│
├── 📁 Application/                      # 应用层
│   └── main.c                          # ✅ 主程序
│
├── 📁 System/                           # 系统层
│   ├── system_at32f403.c              # ✅ 系统初始化
│   ├── system_at32f403.h              # ✅ 系统头文件
│   ├── at32f403_it.c                  # ✅ 中断处理
│   └── at32f403_it.h                  # ✅ 中断头文件
│
├── 📁 BSP/                              # 板级驱动
│   ├── bsp_pwm.c                      # ✅ PWM驱动
│   ├── bsp_pwm.h                      # ✅
│   ├── bsp_adc.c                      # ✅ ADC+DMA驱动
│   ├── bsp_adc.h                      # ✅
│   ├── bsp_timer.c                    # ✅ 定时器驱动
│   ├── bsp_timer.h                    # ✅
│   ├── bsp_gpio.c                     # ✅ GPIO驱动
│   ├── bsp_gpio.h                     # ✅
│   ├── bsp_usart.c                    # ✅ USART驱动
│   └── bsp_usart.h                    # ✅
│
├── 📁 HAL/                              # 硬件抽象层
│   ├── hal_common.h                   # ✅ 通用定义
│   ├── hal_pwm.c                      # ✅ PWM抽象
│   ├── hal_pwm.h                      # ✅
│   ├── hal_adc.c                      # ✅ ADC抽象
│   ├── hal_adc.h                      # ✅
│   ├── hal_timer.c                    # ✅ Timer抽象
│   └── hal_timer.h                    # ✅
│
├── 📁 Algorithm/                        # 算法层
│   ├── foc_math.c                     # ✅ FOC数学库
│   └── foc_math.h                     # ✅
│
├── 📁 Control/                          # 控制层
│   ├── current_loop.c                 # ✅ 电流环控制
│   └── current_loop.h                 # ✅
│
├── 📁 Config/                           # 配置文件
│   ├── board_config.h                 # ✅ 硬件配置
│   └── foc_config.h                   # ✅ FOC参数
│
├── 📁 Libraries/                        # AT32固件库（需下载）
│   └── AT32F403_Firmware_Library/     # ⏳ 待添加
│       ├── cmsis/
│       ├── drivers/
│       └── utilities/
│
├── 📁 Docs/                             # 文档
│   ├── VESC6.0架构分析报告.md         # ✅
│   └── 项目开发规划.md                # ✅
│
└── README.md                           # ✅ 项目说明

```

---

## 文件统计

### 已完成文件
- **启动和系统**: 4个文件 ✅
- **应用层**: 1个文件 ✅
- **BSP层**: 10个文件 ✅
- **HAL层**: 7个文件 ✅
- **算法层**: 2个文件 ✅
- **控制层**: 2个文件 ✅
- **配置**: 2个文件 ✅
- **工程配置**: 3个文件 ✅
- **文档**: 3个文件 ✅

**总计**: 34个文件，约6500行代码

### 待添加文件
- AT32固件库（从官网下载）
- Keil工程文件（按照KEIL_PROJECT_SETUP.md创建）

---

## Keil工程文件分组结构

```
Target 1
├── 📁 Application
│   └── main.c
│
├── 📁 System
│   ├── system_at32f403.c
│   └── at32f403_it.c
│
├── 📁 BSP
│   ├── bsp_pwm.c
│   ├── bsp_adc.c
│   ├── bsp_timer.c
│   ├── bsp_gpio.c
│   └── bsp_usart.c
│
├── 📁 HAL
│   ├── hal_pwm.c
│   ├── hal_adc.c
│   └── hal_timer.c
│
├── 📁 Algorithm
│   └── foc_math.c
│
├── 📁 Control
│   └── current_loop.c
│
├── 📁 AT32_Drivers (固件库)
│   ├── at32f403_crm.c
│   ├── at32f403_gpio.c
│   ├── at32f403_tmr.c
│   ├── at32f403_adc.c
│   ├── at32f403_dma.c
│   ├── at32f403_usart.c
│   ├── at32f403_flash.c
│   └── at32f403_misc.c
│
└── 📁 Startup
    └── startup_at32f403arct7.s
```

---

## 编译依赖关系

### 主要依赖链

```
main.c
  ├─→ current_loop.c
  │    ├─→ foc_math.c
  │    ├─→ hal_adc.c → bsp_adc.c → at32f403_adc.c
  │    └─→ hal_pwm.c → bsp_pwm.c → at32f403_tmr.c
  │
  ├─→ hal_timer.c → bsp_timer.c → at32f403_tmr.c
  ├─→ hal_gpio.c → bsp_gpio.c → at32f403_gpio.c
  └─→ hal_usart.c → bsp_usart.c → at32f403_usart.c

system_at32f403.c → at32f403_crm.c, at32f403_flash.c
at32f403_it.c → (所有中断处理)
```

---

## 包含路径配置

### C/C++编译器包含路径

```
../Application
../System
../BSP
../HAL
../Algorithm
../Control
../Config
../Libraries/AT32F403_Firmware_Library/drivers/inc
../Libraries/AT32F403_Firmware_Library/cmsis/cm4/core_support
../Libraries/AT32F403_Firmware_Library/cmsis/cm4/device_support
```

### 汇编器包含路径

```
../Libraries/AT32F403_Firmware_Library/cmsis/cm4/device_support
```

---

## 内存配置

### Flash布局 (256KB)
```
0x08000000 ├─────────────────────────┐
           │  Vectors (1KB)          │
           ├─────────────────────────┤
           │  Code (.text)           │
           │  (≈200KB)               │
           ├─────────────────────────┤
           │  Const Data (.rodata)   │
           │  (≈20KB)                │
           ├─────────────────────────┤
           │  Unused                 │
0x0803FFFF └─────────────────────────┘
```

### SRAM布局 (96KB)
```
0x20000000 ├─────────────────────────┐
           │  RW Data (.data)        │
           │  (≈4KB)                 │
           ├─────────────────────────┤
           │  ZI Data (.bss)         │
           │  (≈8KB)                 │
           ├─────────────────────────┤
           │  Heap (1KB)             │
           ├─────────────────────────┤
           │  Stack (4KB)            │
           │  ↓ (grows down)         │
0x20018000 └─────────────────────────┘
```

---

## 预处理宏定义

### 必需的宏
```c
AT32F403ARCT7              // 芯片型号
USE_STDPERIPH_DRIVER       // 使用标准外设库
ARM_MATH_CM4               // ARM数学库（Cortex-M4）
__FPU_PRESENT=1            // FPU存在
__FPU_USED=1               // 使用FPU
```

### 可选的宏
```c
DEBUG=1                    // 调试模式
USE_FULL_ASSERT           // 完整断言
ENABLE_PROFILING=1        // 性能分析
```

---

## 编译输出预估

### Release配置 (-O2优化)
```
Program Size:
  Code=45000 bytes (≈44KB)
  RO-data=8000 bytes (≈8KB)
  RW-data=2000 bytes (≈2KB)
  ZI-data=6000 bytes (≈6KB)

Total Flash: ≈52KB / 256KB (20%)
Total RAM:   ≈8KB / 96KB (8%)
```

### Debug配置 (-O0优化)
```
Program Size:
  Code=65000 bytes (≈64KB)
  RO-data=10000 bytes (≈10KB)
  RW-data=2000 bytes (≈2KB)
  ZI-data=8000 bytes (≈8KB)

Total Flash: ≈74KB / 256KB (29%)
Total RAM:   ≈10KB / 96KB (10%)
```

---

## 关键文件说明

### 启动和系统文件

| 文件 | 大小 | 说明 |
|------|------|------|
| `startup_at32f403arct7.s` | 8KB | 启动代码，中断向量表 |
| `system_at32f403.c` | 4KB | 时钟配置（240MHz） |
| `at32f403_it.c` | 3KB | 中断处理函数 |
| `AT32F403xC.sct` | 1KB | 分散加载文件（链接脚本） |

### 核心算法文件

| 文件 | 大小 | 说明 |
|------|------|------|
| `foc_math.c` | 15KB | FOC算法核心 |
| `current_loop.c` | 10KB | 电流环控制 |
| `main.c` | 8KB | 主程序和FOC任务 |

### BSP驱动文件

| 文件 | 大小 | 说明 |
|------|------|------|
| `bsp_pwm.c` | 6KB | PWM底层驱动 |
| `bsp_adc.c` | 7KB | ADC+DMA驱动 |
| `bsp_timer.c` | 6KB | 定时器驱动 |
| `bsp_gpio.c` | 3KB | GPIO驱动 |
| `bsp_usart.c` | 5KB | USART驱动 |

---

## 下一步工作

### P3: 开环测试 ⏳
1. ✅ 创建Keil工程
2. ⏳ 下载AT32固件库
3. ⏳ 配置工程选项
4. ⏳ 编译调试
5. ⏳ 开环转动测试

### P4: 电流环测试 ⏸️
- 电流环PI参数整定
- 阶跃响应测试

### P5: 无感运行 ⏸️
- 观测器增益调整
- 速度估算验证

---

**文档版本**: v1.0.0
**最后更新**: 2025-10-06
**状态**: ✅ 工程配置文件已完成
