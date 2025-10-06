# Keil MDK-ARM 工程配置指南

## 1. 前提条件

### 软件要求
- **Keil MDK-ARM v5.x** 或更高版本
- **AT32F403 Pack包** - 从雅特力官网下载并安装
  - 访问：https://www.arterytek.com/cn/support/index.jsp
  - 下载：AT32F403_407_DFP.x.x.x.pack
  - 双击安装到Keil

### 硬件要求
- AT32F403开发板或自制板
- J-Link / ST-Link 调试器
- USB线缆

---

## 2. 创建Keil工程

### 2.1 新建工程

1. 打开Keil MDK
2. **Project → New µVision Project**
3. 选择工程路径：`C:\FOC\AT32F403_FOC\Project\`
4. 工程名称：`AT32F403_FOC`
5. 保存为：`AT32F403_FOC.uvprojx`

### 2.2 选择器件

1. 在器件选择对话框中：
2. 厂商：**ArteryTek**
3. 器件：**AT32F403ARCT7**
   - Flash: 256KB
   - RAM: 96KB
   - Cortex-M4F 240MHz
4. 点击 **OK**

### 2.3 添加启动文件

弹出"Manage Run-Time Environment"对话框：
1. 展开 **Device** → **Startup**
2. 勾选 **Startup** (会自动添加启动文件)
3. **不要**勾选其他CMSIS组件（我们使用自己的）
4. 点击 **OK**

**注意**：如果Pack包中的启动文件与我们的不同，删除自动添加的，使用我们自己的`startup_at32f403arct7.s`

---

## 3. 添加源文件到工程

### 3.1 创建分组

在Project窗口右键 **Target 1**，选择 **Manage Project Items**：

创建以下分组（Groups）：

```
📁 Application
📁 System
📁 BSP
📁 HAL
📁 Algorithm
📁 Control
📁 Config
📁 Startup
```

### 3.2 添加文件到分组

#### **Application** 分组
- `Application/main.c`

#### **System** 分组
- `System/system_at32f403.c`
- `System/at32f403_it.c`

#### **BSP** 分组
- `BSP/bsp_pwm.c`
- `BSP/bsp_adc.c`
- `BSP/bsp_timer.c`
- `BSP/bsp_gpio.c`
- `BSP/bsp_usart.c`

#### **HAL** 分组
- `HAL/hal_pwm.c`
- `HAL/hal_adc.c`
- `HAL/hal_timer.c`

#### **Algorithm** 分组
- `Algorithm/foc_math.c`

#### **Control** 分组
- `Control/current_loop.c`

#### **Config** 分组
- `Config/board_config.h` (仅需添加到包含路径，不需要编译)
- `Config/foc_config.h`

#### **Startup** 分组
- `Project/startup_at32f403arct7.s`

---

## 4. 配置编译选项

### 4.1 C/C++ 编译器选项

右键 **Target 1** → **Options for Target** → **C/C++** 标签页：

#### **Optimization** (优化)
- Level: `-O2` (Optimize for Speed)
- 勾选：Time, Small

#### **Define** (宏定义)
```c
AT32F403ARCT7
USE_STDPERIPH_DRIVER
ARM_MATH_CM4
__FPU_PRESENT=1
__FPU_USED=1
```

#### **Include Paths** (包含路径)
点击 `...` 按钮，添加以下路径：
```
..\Application
..\System
..\BSP
..\HAL
..\Algorithm
..\Control
..\Config
..\Libraries\AT32F403_Firmware_Library\drivers\inc
..\Libraries\AT32F403_Firmware_Library\cmsis\cm4\core_support
..\Libraries\AT32F403_Firmware_Library\cmsis\cm4\device_support
```

#### **Misc Controls** (其他控制)
```
--c99 --gnu -Wno-packed -Wno-missing-variable-declarations -Wno-missing-prototypes -Wno-missing-noreturn -Wno-sign-conversion -Wno-nonportable-include-path -Wno-reserved-id-macro -Wno-unused-macros -Wno-documentation-unknown-command -Wno-documentation -Wno-license-management -Wno-parentheses-equality -Wno-reserved-identifier
```

#### **Code Generation**
- 勾选：**Use MicroLIB** (使用微库，节省代码空间)

### 4.2 Assembler 汇编器选项

**Assembler** 标签页：

#### **Define**
```
AT32F403ARCT7
```

#### **Include Paths**
```
..\Libraries\AT32F403_Firmware_Library\cmsis\cm4\device_support
```

### 4.3 Linker 链接器选项

**Linker** 标签页：

#### **Use Memory Layout from Target Dialog**
- 取消勾选

#### **Scatter File**
```
..\Project\AT32F403xC.sct
```

#### **Misc Controls**
```
--diag_suppress=L6329
```

---

## 5. 配置调试器

### 5.1 Debug 调试选项

**Debug** 标签页：

#### **Use**
- 选择：**J-Link / J-Trace Cortex** (如果使用J-Link)
- 或选择：**ST-Link Debugger** (如果使用ST-Link)

#### **Settings** 按钮
- **Flash Download** 标签页：
  - 勾选：**Reset and Run**
  - 勾选：**Erase Full Chip**

### 5.2 J-Link Settings (如果使用J-Link)

点击 **Settings** 按钮：

#### **Debug** 标签页
- Port: **SW** (Serial Wire)
- Max Clock: **10 MHz**

#### **Flash Download** 标签页
- 勾选：**Reset and Run**
- Programming Algorithm: 自动检测 **AT32F403 256KB Flash**

---

## 6. 添加AT32固件库

### 6.1 下载固件库

1. 访问雅特力官网
2. 下载：**AT32F403_407 Firmware Library**
3. 解压到：`C:\FOC\AT32F403_FOC\Libraries\`

### 6.2 目录结构

```
Libraries/
└── AT32F403_Firmware_Library/
    ├── cmsis/
    │   └── cm4/
    │       ├── core_support/       (CMSIS核心文件)
    │       └── device_support/     (AT32器件支持)
    ├── drivers/
    │   ├── inc/                    (外设驱动头文件)
    │   └── src/                    (外设驱动源文件)
    └── utilities/
```

### 6.3 添加必要的外设驱动

在 **BSP** 分组中添加以下文件：

```
Libraries/AT32F403_Firmware_Library/drivers/src/at32f403_crm.c
Libraries/AT32F403_Firmware_Library/drivers/src/at32f403_gpio.c
Libraries/AT32F403_Firmware_Library/drivers/src/at32f403_tmr.c
Libraries/AT32F403_Firmware_Library/drivers/src/at32f403_adc.c
Libraries/AT32F403_Firmware_Library/drivers/src/at32f403_dma.c
Libraries/AT32F403_Firmware_Library/drivers/src/at32f403_usart.c
Libraries/AT32F403_Firmware_Library/drivers/src/at32f403_flash.c
Libraries/AT32F403_Firmware_Library/drivers/src/at32f403_misc.c
```

---

## 7. 编译工程

### 7.1 首次编译

1. 点击 **Build** 图标 (F7)
2. 检查输出窗口是否有错误

### 7.2 常见编译错误及解决

#### 错误1：找不到 `at32f403_periph.h`
**解决**：检查包含路径是否正确添加

#### 错误2：`undefined reference to 'xxx'`
**解决**：检查对应的外设驱动源文件是否添加到工程

#### 错误3：Stack/Heap overflow
**解决**：修改 `startup_at32f403arct7.s` 中的 Stack_Size 和 Heap_Size

#### 错误4：链接错误
**解决**：检查分散加载文件 `AT32F403xC.sct` 是否正确配置

### 7.3 编译输出

成功编译后应该看到：

```
Build target 'Target 1'
compiling main.c...
compiling foc_math.c...
...
linking...
Program Size: Code=xxxxx RO-data=xxxx RW-data=xxx ZI-data=xxxx
"AT32F403_FOC.axf" - 0 Error(s), 0 Warning(s).
Build Time Elapsed:  00:00:xx
```

---

## 8. 下载和调试

### 8.1 连接硬件

1. 连接调试器到AT32开发板的SWD接口：
   - **SWDIO** → PA13
   - **SWCLK** → PA14
   - **GND** → GND
   - **VCC** → 3.3V

2. 连接USART1串口（用于printf调试）：
   - **TX** → PA9
   - **RX** → PA10

3. 上电

### 8.2 下载程序

1. 点击 **Download** 图标 (F8)
2. 观察输出窗口，确认下载成功

### 8.3 启动调试

1. 点击 **Debug** 图标 (Ctrl+F5)
2. 进入调试模式
3. 点击 **Run** (F5) 运行程序

### 8.4 查看串口输出

1. 打开串口终端（如PuTTY、SecureCRT）
2. 配置：115200-8-N-1
3. 连接到USART1对应的COM口
4. 应该看到启动信息：

```
*************************************************
*  AT32F403 FOC Motor Controller v1.0.0        *
*  Build: Oct 06 2025 16:30:00                 *
*************************************************

[INFO] FOC math library initialized
[INFO] Calibrating ADC offset...
[INFO] ADC calibration done
[INFO] Current loop controller initialized
[INFO] System initialized successfully
[INFO] Current mode: OPENLOOP

[DEBUG] VBus: 12.00V, Temp: 25.5C, RPM: 0
```

---

## 9. 性能优化建议

### 9.1 编译器优化

- **Release配置**：使用 `-O3` 优化
- **Debug配置**：使用 `-O0` 或 `-O1`

### 9.2 代码优化

#### 关键中断函数
对于FOC控制中断（30kHz），确保：
```c
__attribute__((optimize("O3")))
void motor_control_task(void) {
    // 高性能代码
}
```

#### 内联函数
对于频繁调用的小函数：
```c
__attribute__((always_inline))
static inline float fast_calc(float x) {
    return x * x;
}
```

### 9.3 FPU使用

确保FPU已启用：
```c
// 在system_at32f403.c的SystemInit()中
#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
    SCB->CPACR |= ((3UL << 10*2) | (3UL << 11*2));
#endif
```

---

## 10. 故障排除

### 10.1 无法连接调试器

**问题**：Keil提示"No target connected"

**解决方案**：
1. 检查SWD连接是否正确
2. 检查目标板是否上电
3. 尝试降低调试器时钟频率（1MHz）
4. 检查SWDIO/SWCLK引脚是否被重映射

### 10.2 程序下载后不运行

**问题**：下载成功，但程序不执行

**解决方案**：
1. 检查是否勾选"Reset and Run"
2. 检查时钟配置是否正确
3. 检查启动文件中的Reset_Handler是否正确跳转到main

### 10.3 Stack Overflow

**问题**：程序运行一段时间后崩溃

**解决方案**：
1. 增大Stack_Size（在startup文件中）
2. 检查递归调用
3. 减少局部变量使用
4. 使用动态内存分配

### 10.4 编译速度慢

**解决方案**：
1. 使用SSD硬盘
2. 添加工程到杀毒软件白名单
3. 减少不必要的包含文件

---

## 11. 工程备份和版本控制

### 11.1 Git配置

创建 `.gitignore` 文件：

```gitignore
# Keil outputs
*.uvguix.*
*.bak
*.o
*.d
*.crf
*.lst
*.map
*.axf
*.lnp
*.hex
*.bin

# Build directories
build/
Listings/
Objects/
DebugConfig/
RTE/
```

### 11.2 推荐的版本控制

```bash
git init
git add .
git commit -m "Initial Keil project setup"
```

---

## 12. 进阶配置

### 12.1 自定义编译符号

在 **C/C++** → **Preprocessor Symbols** → **Define** 中添加：

```c
// 调试模式
DEBUG=1
USE_FULL_ASSERT

// 性能分析
ENABLE_PROFILING=1

// 功能开关
ENABLE_CAN=1
ENABLE_BLUETOOTH=1
```

### 12.2 多配置管理

创建多个Build配置：
- **Debug**: 调试版本（优化-O0，带调试信息）
- **Release**: 发布版本（优化-O3，无调试信息）
- **Test**: 测试版本（带测试代码）

---

## 13. 相关文档

- **AT32F403 Reference Manual**: `shouceEN.pdf`
- **VESC架构分析**: `VESC6.0架构分析报告.md`
- **项目开发规划**: `项目开发规划.md`
- **项目README**: `README.md`

---

## 14. 技术支持

### 官方支持
- **雅特力官网**: https://www.arterytek.com
- **技术论坛**: https://www.arterytek.com/cn/support/forum.jsp
- **邮箱**: support@arterytek.com

### 项目支持
- **GitHub Issues**: (待创建)
- **开发文档**: `Docs/` 目录

---

**最后更新**: 2025-10-06
**版本**: v1.0.0
