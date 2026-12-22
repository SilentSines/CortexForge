# CortexForge

CortexForge 是基于 CMake 的 Cortex-M 多平台嵌入式工程框架。每个平台分别提供 ARMCLANG 和 GCC 构建预设。平台目录负责启动文件、芯片驱动、HAL 和链接脚本，公共 USB 模块使用 TinyUSB 0.21.0。

[快速开始](#快速开始) · [USB 模块](#usb-模块) · [构建脚本](#构建脚本) · [添加新平台](#添加新平台)

## 目录结构

```
CortexForge/
├── CMakeLists.txt                 # 生成可执行文件与 flash 目标
├── CMakePresets.json              # 按芯片和编译器组合定义预设
├── cmake/
│   ├── toolchain-armclang.cmake   # ARMCLANG 工具链定义
│   └── toolchain-gcc.cmake        # GCC 工具链定义
├── .vscode/
│   ├── c_cpp_properties.json.in   # IntelliSense 配置模板
│   ├── resume.cfg                 # GDB 断开时恢复目标运行
│   ├── launch.json.in             # 调试配置模板（CMake 自动生成 launch.json）
│   ├── tasks.json.in              # 任务配置模板（CMake 自动生成 tasks.json）
│   └── settings.json.in           # OpenOCD 路径设置模板（CMake 自动生成 settings.json）
├── scripts/
│   ├── build-armclang.bat         # Windows / ARMCLANG 一键编译
│   ├── build-gcc.bat              # Windows / GCC 一键编译
│   ├── build-gcc.sh               # Linux / GCC 一键编译
│   ├── flash.bat / flash.sh       # 构建并烧录
│   └── clean.bat / clean.sh       # 清理构建目录和生成的配置
├── main.c                         # 应用入口
│
├── platform/                      # 平台层（按芯片隔离）
│   ├── cmsis/                     # ARM CMSIS 核心头文件（纯头文件，所有平台共享）
│   ├── template/                  # 新平台目录模板
│   ├── stm32f103/
│   ├── stm32f429/
│   ├── stm32l451/
│   └── at32f403a/                 # AT32F403A 平台
│       ├── CMakeLists.txt         # MCU_FLAGS / LINK_FLAGS / PROJECT_DEFINES（按编译器分支）
│       ├── AT32F403Axx.svd        # SVD 文件
│       ├── startup/               # 启动代码 + 中断服务 + 系统时钟
│       │   ├── sources.cmake      # 按编译器选启动文件
│       │   ├── ARM/               # armasm 语法启动文件（ARMCLANG 用）
│       │   │   └── startup_at32f403a_407.s
│       │   ├── GCC/               # GNU 语法启动文件 + syscalls + sysmem（GCC 用）
│       │   │   ├── startup_at32f403a_407.s
│       │   │   ├── syscalls.c
│       │   │   └── sysmem.c
│       │   ├── system_at32f403a_407.c   # 共用
│       │   └── at32f403a_407_int.c      # 共用
│       ├── vendor/                # 芯片厂商标准库
│       │   └── sources.cmake
│       ├── hal/                   # HAL 封装（gpio/uart/spi/dma/...）
│       │   ├── usb.c/h            # USB 硬件初始化及中断向量映射（可选）
│       │   └── sources.cmake
│       └── linker/
│           ├── armclang.sct       # ARMCLANG 分散加载文件
│           └── gcc.ld             # GCC 链接脚本
│
├── bsp/                           # 板级支持（led/btn/oled/tft/...）
│   └── sources.cmake
│
├── usb/                           # 平台提供 hal/usb.c 时启用
│   ├── tinyusb/                   # 固定版本的 TinyUSB 源码和许可证
│   ├── device/                    # 设备入口、自定义类、描述符和收发
│   │   ├── cdc/                   # cdc_class、cdc_desc、cdc_io
│   │   ├── usb_device.c/h         # 设备初始化、中断入口与主循环处理
│   │   ├── usb_device_conf.h      # 产品信息及设备类选择
│   │   └── sources.cmake
│   ├── host/                      # 主机入口和任务处理
│   │   ├── usb_host.c/h
│   │   └── sources.cmake
│   ├── usb_port.c/h               # 公共时基和端口管理
│   ├── tusb_config.h              # TinyUSB 公共配置
│   ├── CMakeLists.txt
│   └── sources.cmake
│
└── utils/                         # 轻量框架（平台无关）
    ├── task_manager.c/h           # 协作式任务调度
    ├── msg_manager.c/h            # 发布-订阅消息总线
    ├── page_manager.c/h           # 页面栈状态机
    ├── rand.c/h
    └── sources.cmake
```

## 环境要求

| 工具 | 说明 |
|------|------|
| Keil MDK / ARMCLANG 6 | 商业编译器（armclang / armasm / armlink / fromelf），仅 Windows |
| GNU Arm Embedded Toolchain | 开源编译器（arm-none-eabi-gcc），Windows / Linux 均可 |
| CMake 3.25 或更高版本 | 顶层工程声明最低 3.21，但仓库使用的 [预设格式第 6 版](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html#format) 需要 3.25 或更高版本 |
| Ninja | 构建后端（CMakePresets 指定） |
| OpenOCD | 烧录与调试时需要，平台默认使用 CMSIS-DAP |

### 跨平台支持

| 操作系统 | ARMCLANG | GCC | 说明 |
|----------|----------|-----|------|
| Windows | 可用（需 Keil 安装） | 可用 | 工具链需指定绝对路径 |
| Linux | 不可用 | 可用 | 工具链通过 PATH 查找，无需绝对路径 |

Linux 下无需设置 `GCC_BIN`。将包含 `arm-none-eabi-gcc`、`arm-none-eabi-objcopy` 和 `arm-none-eabi-size` 的工具链目录加入 `PATH`。

## 双工具链支持

工程按 C 编译器类型设置编译选项和输出格式。以下以 AT32F403A 为例。

| 编译器 | preset 名 | 输出目录 | 输出后缀 | 全局宏 |
|--------|-----------|----------|----------|--------|
| ARMCLANG | `at32f403a-armclang` | `.build/at32f403a-armclang` | `.axf` | `ARM` |
| GCC | `at32f403a-gcc` | `.build/at32f403a-gcc` | `.elf` | `GCC` |

代码中可通过 `#ifdef ARM` / `#ifdef GCC` 区分编译器。

### 编译器差异处理

| 项目 | ARMCLANG | GCC |
|------|----------|-----|
| MCU 标志 | `--target=arm-arm-none-eabi` | 无需 target |
| 链接器 | armlink + scatter file (.sct) | gcc + linker script (.ld) |
| 汇编器 | armasm.exe（armasm 语法） | arm-none-eabi-gcc（GNU 语法） |
| 启动文件 | `startup/ARM/startup_at32f403a_407.s` | `startup/GCC/startup_at32f403a_407.s` |
| 系统调用 | 不需要 | `syscalls.c` + `sysmem.c` |
| `USE_MICROLIB=ON` | `--library_type=microlib` | `--specs=nano.specs` |
| `USE_MICROLIB=OFF` | 使用默认 C 库 | `--specs=nosys.specs` |
| 镜像转换 | `fromelf --i32combined` | `objcopy -Oihex` |
| 链接器选项 | `--cpu` / `--scatter` / `--entry` | `-T` / `-Wl,--gc-sections` / `-Wl,-Map` |

## 快速开始

### 命令行

在工程根目录运行 `cmake --list-presets=all` 查看全部配置和构建预设。下列两组命令任选一组。切换到 STM32F103 时，将预设名中的 `at32f403a` 换成 `stm32f103`。

```powershell
# ARMCLANG
cmake --preset at32f403a-armclang
cmake --build --preset at32f403a-armclang

# GCC
cmake --preset at32f403a-gcc
cmake --build --preset at32f403a-gcc
```

不同预设使用独立的构建目录，切换预设可以保留已有目录。若同一预设的编译器安装路径发生变化，可用 `cmake --fresh --preset at32f403a-gcc` 重新配置该预设，并按需传入新的工具路径。

构建产物位于 `.build/<预设名>/output/`。

| 文件 | 说明 |
|------|------|
| `Project.axf` / `Project.elf` | ELF 调试镜像 |
| `Project.hex` | Intel HEX 烧录文件 |
| `Project.bin` | 二进制烧录文件 |
| `Project.map` | 链接映射表 |

### VS Code

使用 **Cortex-Debug** 调试时，需要可用的 OpenOCD、Arm GDB 和调试器。先运行目标平台的 `cmake --preset <预设名>` 生成 VS Code 配置。

| 快捷键 | 动作 | 说明 |
|--------|------|------|
| `Ctrl+Shift+B` | 编译 | 调用 `cmake --build` |
| `F5` | 硬件调试 | 加载调试符号，**不自动烧录** |
| `F6` | 烧录 | 先编译再 OpenOCD 烧录（需手动配置 keybinding，见下方） |

> 如需用 F6 执行烧录任务，可在 VS Code 的 `keybindings.json` 数组中加入以下绑定。
> ```json
> { "key": "f6", "command": "workbench.action.tasks.runTask", "args": "flash_openocd" }
> ```

调试模板将 `loadFiles` 设为空数组，`symbolFiles` 指向当前预设的 ELF 或 AXF 文件。首次调试或固件更新后，先执行 `flash_openocd` 任务或下方的烧录命令。板上固件与本地符号一致时可直接按 F5。

CMake 配置时会在 `.vscode/` 下生成 `launch.json`、`tasks.json`、`settings.json` 和 `c_cpp_properties.json`。这些文件共用同一目录，切换平台或编译器后请重新运行目标预设的配置命令。需要长期保留的改动应写入对应的 `.in` 模板。

### 命令行烧录

`flash` 目标会先构建对应预设，再用 OpenOCD 烧录并校验 `Project.hex`。请选用与已配置的工程一致的预设。

```powershell
# ARMCLANG
cmake --build --preset at32f403a-armclang --target flash

# GCC
cmake --build --preset at32f403a-gcc --target flash
```

## 配置选项

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `PLATFORM` | （无，必填） | 目标平台，对应 `platform/` 下的目录名 |
| `USE_MICROLIB` | `ON` | ARMCLANG 使用 microlib，GCC 使用 nano.specs |
| `ARMCLANG_BIN` | `D:/Keil_v5/ARM/ARMCLANG/Bin`（仅 Win） | ARMCLANG 可执行文件目录 |
| `GCC_BIN` | `D:/Arm-None-EABI/bin`（仅 Win） | GCC 可执行文件目录，Linux 走 PATH |
| `OPENOCD_SCRIPTS_DIR` | `D:/OpenOCD/scripts`（Win）/ 空（Linux） | OpenOCD 脚本目录，Linux 用内置路径 |
| `OPENOCD_EXECUTABLE` | Windows 默认 `D:/OpenOCD/bin-windows_x86/openocd.exe`，Linux 默认 `openocd` | OpenOCD 可执行文件 |

例如，使用 ARMCLANG 默认 C 库时可关闭 microlib。

```powershell
cmake --preset at32f403a-armclang -DUSE_MICROLIB=OFF
```

[顶层 CMakeLists.txt](CMakeLists.txt) 每次配置都会清除 `PROJECT_OPT_LEVEL` 缓存并设为 `0`，因此 C 源文件使用 `-O0`。命令行传入的 `-DPROJECT_OPT_LEVEL` 会被覆盖。

## 构建脚本

从工程根目录运行下列脚本。构建和烧录脚本在对应的构建目录不存在时自动执行预设配置，目录已存在时会直接构建。

| 脚本 | 平台 / 编译器 | 用法 |
|------|---------------|------|
| `build-armclang.bat` | Windows / ARMCLANG | `.\scripts\build-armclang.bat at32f403a` |
| `build-gcc.bat` | Windows / GCC | `.\scripts\build-gcc.bat at32f403a` |
| `build-gcc.sh` | Linux / GCC | `bash scripts/build-gcc.sh at32f403a` |
| `flash.bat` | Windows，默认 ARMCLANG | `.\scripts\flash.bat at32f403a gcc` |
| `flash.sh` | Linux，默认 GCC | `bash scripts/flash.sh at32f403a` |
| `clean.bat` | Windows | `.\scripts\clean.bat` |
| `clean.sh` | Linux | `bash scripts/clean.sh` |

**清理脚本会删除所有平台的构建产物。** 它会移除整个 `.build/` 目录和 `.vscode/` 下由 CMake 生成的四个 JSON 文件。重新配置目标预设可恢复 VS Code 配置，固件需要重新构建。

## 添加新平台

可从 [platform/template](platform/template) 建立新平台，或参考已有的 [STM32F103 配置](platform/stm32f103/CMakeLists.txt)。模板只提供目录和构建配置骨架，需补齐芯片对应的启动文件、驱动和 HAL 实现。

### 1. 创建平台目录

```
platform/stm32f103/
├── CMakeLists.txt         # 编译参数、链接参数、调试配置与 USB 端口角色
├── STM32F103xx.svd
├── startup/
│   ├── sources.cmake      # 按编译器选启动文件
│   ├── ARM/               # armasm 语法启动文件
│   └── GCC/               # GNU 语法启动文件 + syscalls.c + sysmem.c
├── vendor/
│   ├── sources.cmake      # 列标准库文件
│   └── ...
├── hal/
│   ├── usb.c              # 选配，提供 USB 硬件初始化
│   ├── usb.h              # 选配，声明硬件接口、VID 和中断向量映射
│   └── sources.cmake
└── linker/
    ├── armclang.sct       # ARMCLANG 分散加载文件
    └── gcc.ld             # GCC 链接脚本
```

### 2. 修改 platform CMakeLists.txt

根据芯片内核和 FPU 选择编译选项，并核对启动文件名、Flash 和 RAM 布局、设备宏、OpenOCD 目标及板级引脚。

**编译标志（MCU_FLAGS）**

| 内核 | `-mcpu` | `-mfpu` | `-mfloat-abi` |
|------|---------|---------|---------------|
| M4 (带 FPU) | `cortex-m4` | `fpv4-sp-d16` | `hard` |
| M4 (无 FPU) | `cortex-m4` | - | - |
| M3 | `cortex-m3` | - | - |
| M0/M0+ | `cortex-m0` / `cortex-m0plus` | - | - |

> GCC 直接用上面的标志。ARMCLANG 需额外加 `--target=arm-arm-none-eabi`。

**ARMCLANG 链接参数 `--cpu`**

| 内核 | `--cpu` |
|------|---------|
| M4 (带 FPU) | `Cortex-M4.fp.sp` |
| M4 (无 FPU) | `Cortex-M4` |
| M3 | `Cortex-M3` |
| M0/M0+ | `Cortex-M0` |

**ARMCLANG 汇编参数 `--cpu`**

| 内核 | `--cpu` |
|------|---------|
| M4 (带 FPU) | `Cortex-M4.fp` |
| M4 (无 FPU) | `Cortex-M4` |
| M3 | `Cortex-M3` |
| M0/M0+ | `Cortex-M0` |

> GCC 链接参数由 `LINK_FLAGS` 指定。平台的 `startup` 目标通过 `COMPILE_LANGUAGE:C` 将 `MCU_FLAGS` 限定给 C 源文件。

**芯片相关配置**

| 配置项 | AT32F403A (示例) | STM32F103 (示例) |
|--------|-------------------|------------------|
| `PROJECT_DEFINES` | `AT32F403ACGT7 USE_STDPERIPH_DRIVER AT_START_F403A_V1` | `USE_HAL_DRIVER STM32F103xE` |
| `OPENOCD_TARGET` | `target/at32f403axx.cfg` | `target/stm32f1x.cfg` |
| `SVD_FILE` | `platform/at32f403a/AT32F403Axx.svd` | `platform/stm32f103/STM32F103xx.svd` |

### 3. 添加 CMakePresets 条目

在 [CMakePresets.json](CMakePresets.json) 中同时添加配置预设和同名构建预设。下面摘录 STM32F103 的 GCC 配置。为新平台添加预设时，将两个数组中的平台名一起替换。ARMCLANG 预设使用 `-armclang` 后缀和 `cmake/toolchain-armclang.cmake`。

```json
{
    "version": 6,
    "configurePresets": [
        {
            "name": "stm32f103-gcc",
            "displayName": "STM32F103 (GCC)",
            "generator": "Ninja",
            "binaryDir": "${sourceDir}/.build/stm32f103-gcc",
            "toolchainFile": "${sourceDir}/cmake/toolchain-gcc.cmake",
            "cacheVariables": { "PLATFORM": "stm32f103" }
        }
    ],
    "buildPresets": [
        { "name": "stm32f103-gcc", "configurePreset": "stm32f103-gcc" }
    ]
}
```

### 4. 编译

```powershell
cmake --preset stm32f103-gcc
cmake --build --preset stm32f103-gcc
```

## USB 模块

### 物理端口配置

各平台的 `CMakeLists.txt` 在配置时检查 `hal/usb.c`。文件缺失时跳过 USB 模块。新增或移除该文件后要重新运行 `cmake --preset <预设名>`。仅 Host 或无 USB 的应用应移除对 CDC 头文件和接口的依赖。

STM32F103 的平台配置如下。

```cmake
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/hal/usb.c")
    target_sources(hal PRIVATE hal/usb.c)
    set(USB_MCU OPT_MCU_STM32F1 PARENT_SCOPE)
    set(USB_DRIVER FSDEV PARENT_SCOPE)
    set(USB_PORT0 DEVICE PARENT_SCOPE)
endif()
```

在平台文件中设置 `USB_PORT0` 和 `USB_PORT1`。每个端口可选 `DEVICE`、`HOST` 或 `NONE`，省略时默认为 `NONE`。启用 USB 时至少配置一个端口，每个角色最多使用一个端口。[USB 构建配置](usb/CMakeLists.txt) 按角色选择源文件，并向相关目标传入 `CFG_TUSB_RHPORT0_MODE` 和 `CFG_TUSB_RHPORT1_MODE`。

| 平台 | USB_PORT0 | USB_PORT1 | 当前状态 |
|---|---|---|---|
| [AT32F403A](platform/at32f403a/hal/usb.c) | DEVICE | NONE | FSDEV，仅支持端口 0 设备模式 |
| [STM32F103](platform/stm32f103/hal/usb.c) | DEVICE | NONE | FSDEV，仅支持端口 0 设备模式 |
| [STM32F429](platform/stm32f429/CMakeLists.txt) | DEVICE（OTG_FS） | HOST（OTG_HS） | 已预设 DWC2，尚缺 `hal/usb.c`，未启用 |
| [STM32L451](platform/stm32l451/CMakeLists.txt) | NONE | NONE | 未启用，当前配置会拒绝为该芯片添加 `hal/usb.c` |

当前 [TinyUSB 配置](usb/tusb_config.h) 和 [端口初始化](usb/usb_port.c) 均使用全速模式。STM32F429 的 OTG_HS 表示控制器名称。接入双口时，平台需配置时钟、引脚和 Host 的 VBUS 供电，两个控制器的中断分别调用 `tusb_int_handler(0, true)` 和 `tusb_int_handler(1, true)`。

AT32F403A 和 STM32F103 共用 [TinyUSB 0.21.0](usb/tinyusb/README.md) 的 FSDEV 驱动。AT32F403A 还使用芯片外设库配置 512 字节包缓冲区和 D+ 上拉。STM32F103 依赖板上的 D+ 上拉。

这两个平台在 `hal/usb.h` 中用 `USB_HP_IRQ_HANDLER` 和 `USB_LP_IRQ_HANDLER` 映射启动文件中的中断向量。[usb_device.c](usb/device/usb_device.c) 按已定义的宏生成中断入口，并将中断交给 TinyUSB 的设备端口。AT32F403A 还定义了 `USB_WAKEUP_IRQ_HANDLER`，唤醒时先调用 HAL 的 `usb_clear_wakeup_flag()` 清除标志。

### 初始化与主循环

| 角色 | 初始化 | 主循环 | 关闭 | HAL 角色参数 |
|---|---|---|---|---|
| [Device](usb/device/usb_device.h) | `usbd_init()` | `usbd_monitor()` | `usbd_deinit()` | `USB_ROLE_DEVICE` |
| [Host](usb/host/usb_host.h) | `usbh_init()` | `usbh_monitor()` | `usbh_deinit()` | `USB_ROLE_HOST` |

[usb_port.c](usb/usb_port.c) 将 TinyUSB 的角色转换为 `hal/usb.h` 定义的 `usb_role_t`。每个端口启动时先调用平台的 `usb_init(port, role)`，关闭对应协议栈成功后再调用 `usb_deinit(port, role)`。双控制器平台需在 HAL 中管理共享时钟，关闭一个端口时保留另一个端口需要的资源。双口同时启用时，主循环要调用两个角色的处理函数。

Host 目前提供核心栈和任务入口，尚未接入具体主机类。

### CDC 虚拟串口

AT32F403A 和 STM32F103 默认启用 CDC。用 USB 连接电脑后，在串口工具中打开对应的虚拟串口即可收发数据。

应用中包含 `usb_device.h`，在 `hal_init()` 后调用一次 `usbd_init()`。在主循环中持续调用 `usbd_monitor()`，并用以下代码回显收到的字节。

```c
uint8_t data;
if (usbd_cdc_recv_byte(&data))
    usbd_cdc_send_byte(data);
```

批量收发可用 [`usbd_cdc_recv()` 和 `usbd_cdc_send()`](usb/device/cdc/cdc_io.h)。工程使用自定义 CDC 类，在 [usb_device_conf.h](usb/device/usb_device_conf.h) 中选择 `USBD_USE_CDC`，TinyUSB 的 `CFG_TUD_CDC` 保持为 `0`。

## sources.cmake 约定

各模块在 `sources.cmake` 中显式列出源文件，由对应的 `CMakeLists.txt` 引入。平台通过 `target_sources()` 单独加入 `hal/usb.c`，公共端口文件 `usb/usb_port.c` 直接加入 `usb` 目标。

| sources.cmake 位置 | 变量名 | 编译为 |
|---------------------|--------|--------|
| `platform/xxx/vendor/sources.cmake` | `VENDOR_SOURCE` | `vendor` OBJECT 库 |
| `platform/xxx/startup/sources.cmake` | `STARTUP_SOURCE` + `STARTUP_ASM` | `startup` OBJECT 库 |
| `platform/xxx/hal/sources.cmake` | `HAL_SOURCE` | `hal` OBJECT 库 |
| `usb/sources.cmake` | `TINYUSB_SOURCE` | `tinyusb` OBJECT 库（条件） |
| `bsp/sources.cmake` | `BSP_SOURCE` | `bsp` OBJECT 库 |
| `usb/device/sources.cmake` | `USB_DEVICE_SOURCE` | `usb` OBJECT 库（Device） |
| `usb/host/sources.cmake` | `USB_HOST_SOURCE` | `usb` OBJECT 库（Host） |
| `utils/sources.cmake` | `UTILS_SOURCE` | `utils` OBJECT 库 |

源文件列表可按以下格式编写。

```cmake
set(XXX_SOURCE
    ${CMAKE_CURRENT_LIST_DIR}/module/module.c
    ${CMAKE_CURRENT_LIST_DIR}/other/other.c
)
```

`startup/sources.cmake` 按编译器选择启动文件。两套工具链共用系统初始化和中断处理代码，GCC 额外加入 `syscalls.c` 和 `sysmem.c`。

```cmake
set(STARTUP_SOURCE
    ${CMAKE_CURRENT_LIST_DIR}/system_at32f403a_407.c
    ${CMAKE_CURRENT_LIST_DIR}/at32f403a_407_int.c
)
if(COMPILER_TYPE STREQUAL "GCC")
    set(STARTUP_ASM ${CMAKE_CURRENT_LIST_DIR}/GCC/startup_at32f403a_407.s)
    list(APPEND STARTUP_SOURCE
        ${CMAKE_CURRENT_LIST_DIR}/GCC/syscalls.c
        ${CMAKE_CURRENT_LIST_DIR}/GCC/sysmem.c
    )
else()
    set(STARTUP_ASM ${CMAKE_CURRENT_LIST_DIR}/ARM/startup_at32f403a_407.s)
endif()
```

## Include 路径

顶层 `CMakeLists.txt` 通过 `include_directories()` 为所有子目录提供以下路径。

| 路径 | 覆盖头文件 |
|------|-----------|
| `platform/cmsis/` | ARM CMSIS 核心头（core_cm4.h 等） |
| `platform/xxx/startup/` | 设备头（at32f403a_407.h 等） |
| `platform/xxx/vendor/inc/` | 厂商标准库头 |
| `platform/xxx/hal/` | HAL 封装头 |
| `bsp/` | BSP 头（bsp.h / led.h 等） |
| `utils/` | 框架头（task_manager.h 等） |

USB 启用时，`usb/CMakeLists.txt` 为对应目标添加 `usb/` 和 `usb/tinyusb/src/`，按角色添加 `usb/device/` 和 `usb/host/` 头文件路径。

## 工具链

### ARMCLANG (`cmake/toolchain-armclang.cmake`)

| 变量 | 工具 | 用途 |
|------|------|------|
| `CMAKE_C_COMPILER` | armclang.exe | C 编译 |
| `CMAKE_ASM_COMPILER` | armasm.exe | 汇编编译 |
| `CMAKE_LINKER` | armlink.exe | 链接 |
| `CMAKE_OBJCOPY` | fromelf.exe | 镜像转换（hex/bin 生成） |

### GCC (`cmake/toolchain-gcc.cmake`)

下表列出 Windows 下的工具名。Linux 下使用同名命令，省略 `.exe` 后缀。

| 变量 | 工具 | 用途 |
|------|------|------|
| `CMAKE_C_COMPILER` | arm-none-eabi-gcc.exe | C 编译 |
| `CMAKE_ASM_COMPILER` | arm-none-eabi-gcc.exe | 汇编编译 |
| `CMAKE_LINKER` | arm-none-eabi-gcc.exe | 链接 |
| `CMAKE_OBJCOPY` | arm-none-eabi-objcopy.exe | 镜像转换 |
| `CMAKE_SIZE` | arm-none-eabi-size.exe | 尺寸报告 |
