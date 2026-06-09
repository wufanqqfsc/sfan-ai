# ESP32-S3 AI FengShui Compass - 项目进度

---

## 环境配置

### ESP-IDF 安装信息

| 项目 | 值 |
|------|-----|
| **IDF_PATH** | `/Users/sfan/.espressif/v5.5.4/esp-idf` |
| **ESP-IDF 版本** | v5.5.4 (`v5.5.4-dirty`, commit: `73550728`) |
| **激活脚本** | `~/.espressif/v5.5.4/esp-idf/export.sh` |
| **Python 环境** | `~/.espressif/python_env/idf5.5_py3.14_env` (Python 3.14.5) |
| **idf.py 路径** | `/Users/sfan/.espressif/v5.5.4/esp-idf/tools/idf.py` |

### 工具链

| 工具 | 版本 | 路径 |
|------|------|------|
| **Xtensa GCC** | crosstool-NG esp-14.2.0_20260121 (GCC 14.2.0) | `~/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/` |
| **CMake** | 4.2.0 | `/opt/homebrew/bin/cmake` |
| **Ninja** | (系统安装) | |
| **esptool.py** | 5.3.0 | Python env |
| **idf-component-manager** | (pip) | Python env |
| **Python** | 3.14.5 | Homebrew |

### 目标硬件

| 项目 | 值 |
|------|-----|
| **芯片** | ESP32-S3 (Xtensa LX7 dual-core, 240 MHz) |
| **Flash** | 4 MB, DIO, 80 MHz |
| **PSRAM** | 8 MB (叠封 SPIRAM, `CONFIG_SPIRAM=y`) |
| **SRAM** | 512 KB |
| **Partition** | Single App (`0x10000` 起) |

### 关键 sdkconfig 配置

```bash
# 目标
CONFIG_IDF_TARGET="esp32s3"
CONFIG_IDF_TARGET_ARCH_XTENSA=y

# Flash / PSRAM
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y
CONFIG_ESPTOOLPY_FLASHFREQ_80M=y
CONFIG_ESPTOOLPY_FLASHMODE_DIO=y
CONFIG_SPIRAM=y
CONFIG_SPIRAM_USE_MEMMAP=y
CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y

# LVGL 字体
CONFIG_LV_FONT_MONTSERRAT_14=y
CONFIG_LV_FONT_MONTSERRAT_16=y
CONFIG_LV_FONT_MONTSERRAT_24=y
CONFIG_LV_FONT_MONTSERRAT_28=y
CONFIG_LV_FONT_MONTSERRAT_32=y

# 系统
CONFIG_FREERTOS_HZ=1000
CONFIG_LOG_DEFAULT_LEVEL_INFO=y
CONFIG_CONSOLE_UART_NUM=0
CONFIG_CONSOLE_UART_BAUDRATE=115200
```

### 编译环境变量

```bash
export IDF_PATH=/Users/sfan/.espressif/v5.5.4/esp-idf
source $IDF_PATH/export.sh
idf.py build
```

---

## 当前状态

- **固件**: `build/sfan_ai.bin` (543 KB), partition 剩余 48%
- **编译状态**: ✅ 通过

---

## 本次代码改动

### 罗盘界面 (compass_ui.c) - 完全重写
- **Canvas 360×360**：金色圆环 + 刻度线（每 5°/10°/30°）+ 八卦八宫分割线
- **旋转指针**：红色三角形，每次角度更新时清除内圆并重绘
- **文字标签**：角度 / 方位(中文大字) / 八卦+五行
- **Buffer**：使用 `heap_caps_malloc(MALLOC_CAP_SPIRAM)` 放入 PSRAM

### 主程序 (app_main.c) - 精简重构
- 调用 `lv_port_disp_init()` 复用现有初始化
- Demo 角度模拟（50ms 递增 0.5°）
- 串口命令：`v` 切换罗盘/语音界面，`demo` 开关模拟

### 其他修复
- `voice_ui.c`：移除 emoji `🎤` → `MIC`
- `sdkconfig.defaults`：追加字体 + PSRAM 配置

---

## 烧录

```bash
idf.py flash monitor -p /dev/cu.usbmodem1101
```

## 串口命令

| 命令 | 功能 |
|------|------|
| `v` | 切换罗盘 / 语音界面 |
| `demo` | 开关 Demo 模拟模式 |
| `help` | 显示帮助 |

---

*更新: 2026-06-08*
