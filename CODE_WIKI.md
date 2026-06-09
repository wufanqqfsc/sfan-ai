# sfan_ai 项目 Code Wiki

## 项目概述

sfan_ai 是一个基于 ESP32-S3 微控制器的嵌入式项目，集成了 LVGL 图形库和 ST77916 LCD 驱动，实现了图形界面显示和屏幕截图功能。

### 项目信息
- **项目名称**: sfan_ai
- **目标芯片**: ESP32-S3
- **开发框架**: ESP-IDF
- **版本**: 1.0.0
- **开发设备**: Waveshare ESP32-S3-Touch-LCD-1.85B

---

## 项目架构

### 目录结构

```
sfan_ai/
├── main/                    # 主程序代码
│   ├── app_main.c          # 主程序入口
│   ├── lv_port_disp.c      # LVGL 显示驱动
│   ├── lv_port.h           # LVGL 端口头文件
│   ├── resource/           # 资源文件
│   │   └── compass.png     # 图片资源
│   ├── CMakeLists.txt      # 主模块 CMake 配置
│   └── idf_component.yml   # 组件依赖配置
├── components/             # 自定义组件
│   └── esp_lcd_st77916/    # ST77916 LCD 驱动组件
│       ├── include/
│       │   └── esp_lcd_st77916.h
│       ├── priv_include/
│       │   └── esp_lcd_st77916_interface.h
│       ├── esp_lcd_st77916.c
│       ├── esp_lcd_st77916_mipi.c
│       ├── esp_lcd_st77916_spi.c
│       └── CMakeLists.txt
├── build/                  # 编译输出目录
├── managed_components/     # 托管组件 (LVGL)
├── CMakeLists.txt          # 项目根 CMake 配置
├── sdkconfig               # ESP-IDF 配置
├── sdkconfig.defaults      # 默认配置
└── PROGRESS_SUMMARY.md     # 项目进度总结
```

### 系统架构图

```
┌─────────────────────────────────────────────────────────┐
│                      User Application                    │
│  ┌───────────────────────────────────────────────────┐  │
│  │              LVGL UI Layer                        │  │
│  │  (Widgets, Styles, Animations, Events)            │  │
│  └───────────────────────────────────────────────────┘  │
│                    ↑↓                                   │
│  ┌───────────────────────────────────────────────────┐  │
│  │           LVGL Porting Layer                      │  │
│  │  (lv_port_disp.c, lv_port.h)                      │  │
│  └───────────────────────────────────────────────────┘  │
│                    ↑↓                                   │
│  ┌───────────────────────────────────────────────────┐  │
│  │         ESP LCD Driver Layer                      │  │
│  │  (esp_lcd_st77916 component)                      │  │
│  └───────────────────────────────────────────────────┘  │
│                    ↑↓                                   │
│  ┌───────────────────────────────────────────────────┐  │
│  │         Hardware Abstraction Layer                │  │
│  │  (SPI, GPIO, DMA, FreeRTOS)                       │  │
│  └───────────────────────────────────────────────────┘  │
│                    ↑↓                                   │
│  ┌───────────────────────────────────────────────────┐  │
│  │              ESP32-S3 Hardware                     │  │
│  │  (CPU, Flash, SPI2, GPIOs, ST77916 LCD)           │  │
│  └───────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────┘
```

---

## 主要模块说明

### 1. 主程序模块 (app_main.c)

#### 职责
- 系统初始化入口
- 硬件配置 (LCD, GPIO, SPI)
- LVGL 初始化
- 主循环和任务管理
- 屏幕截图功能

#### 关键函数

##### `app_main(void)`
**功能**: 程序主入口，初始化所有系统组件

**流程**:
1. 初始化背光 GPIO
2. 配置并初始化 QSPI 总线
3. 创建 LCD 面板 IO 和面板实例
4. 初始化 LCD 面板
5. 初始化 LVGL 图形库
6. 配置显示驱动和缓冲区
7. 创建 LVGL 时钟任务
8. 创建屏幕截图任务
9. 创建简单 UI 界面
10. 进入主循环处理 LVGL 任务

**参数**: 无
**返回值**: 无

##### `disp_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)`
**功能**: LVGL 显示刷新回调函数，将绘制的缓冲区内容发送到 LCD

**参数**:
- `drv`: 显示驱动句柄
- `area`: 需要刷新的区域坐标
- `color_p`: 颜色数据指针

**返回值**: 无

##### `lv_tick_task(void *arg)`
**功能**: LVGL 时钟任务，定期调用 `lv_tick_inc()`

**参数**:
- `arg`: 任务参数 (未使用)

**返回值**: 无

##### `screenshot_task(void *arg)`
**功能**: 屏幕截图任务，支持定时自动上传和手动命令触发

**功能说明**:
- 设备启动2秒后自动发送首次截屏
- 每5秒自动发送一次截屏（可通过 `SCREENSHOT_INTERVAL_MS` 修改）
- 同时监听串口输入，手动发送 `screenshot` 命令可立即触发截屏
- 发送格式: `SCREENSHOT:WIDTHxHEIGHT:SIZE` + 原始 RGB565 数据 + `END`
- 分块读取 LCD 显存并发送

**参数**:
- `arg`: 任务参数 (未使用)

**返回值**: 无

#### 硬件引脚配置

| 功能 | 引脚号 |
|------|--------|
| CS   | 21     |
| PCLK | 40     |
| DATA0| 46     |
| DATA1| 45     |
| DATA2| 42     |
| DATA3| 41     |
| RST  | 3      |
| BL   | 5      |

#### 显示屏规格
- **分辨率**: 360x360
- **颜色格式**: RGB565 (16位)
- **接口**: QSPI (4线 SPI)
- **驱动芯片**: ST77916

### 2. LVGL 显示驱动模块 (lv_port_disp.c)

#### 职责
- LCD 硬件初始化
- LVGL 显示驱动注册
- 帧缓冲区读取 (截图功能)

#### 关键函数

##### `lv_port_disp_init(void)`
**功能**: 初始化 LVGL 显示端口

**流程**:
1. 配置背光 GPIO
2. 初始化 QSPI 总线
3. 创建 LCD 面板 IO
4. 配置并初始化 ST77916 面板
5. 初始化 LVGL 绘制缓冲区
6. 注册显示驱动

**参数**: 无
**返回值**: 无

##### `lv_port_disp_read_framebuffer(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint8_t *buffer)`
**功能**: 读取 LCD 帧缓冲区内容

**参数**:
- `x1, y1`: 起始坐标
- `x2, y2`: 结束坐标
- `buffer`: 数据存储缓冲区

**返回值**:
- `ESP_OK`: 成功
- `ESP_ERR_INVALID_ARG`: 参数错误

### 3. ST77916 LCD 驱动组件 (esp_lcd_st77916)

#### 职责
- 提供 ESP-IDF 兼容的 LCD 驱动
- 支持 QSPI 和 MIPI 接口
- 实现 LCD 面板操作 (重置、初始化、绘制等)

#### 主要文件
- `esp_lcd_st77916.c`: 核心驱动实现
- `esp_lcd_st77916_spi.c`: SPI 接口实现
- `esp_lcd_st77916_mipi.c`: MIPI 接口实现
- `include/esp_lcd_st77916.h`: 公共 API 头文件

---

## 依赖关系

### 依赖图

```
sfan_ai (main)
├── lvgl/lvgl (^8.3.11)  [托管组件]
├── esp_driver_gpio       [ESP-IDF 组件]
├── esp_driver_spi        [ESP-IDF 组件]
├── esp_lcd               [ESP-IDF 组件]
└── esp_lcd_st77916       [自定义组件]
```

### 组件依赖配置 (idf_component.yml)

```yaml
dependencies:
  idf:
    version: '>=4.1.0'
  lvgl/lvgl: ^8.3.11
```

### CMake 依赖 (main/CMakeLists.txt)

```cmake
idf_component_register(SRCS "app_main.c" "lv_port_disp.c"
                    INCLUDE_DIRS "." 
                    REQUIRES lvgl__lvgl 
                             esp_driver_gpio 
                             esp_driver_spi 
                             esp_lcd 
                             esp_lcd_st77916)
```

---

## 项目配置

### sdkconfig.defaults 主要配置

```
# 目标芯片
CONFIG_IDF_TARGET="esp32s3"

# 串口日志
CONFIG_LOG_DEFAULT_LEVEL_INFO=y
CONFIG_CONSOLE_UART_NUM=0
CONFIG_CONSOLE_UART_BAUDRATE=115200

# Flash 大小
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y

# FreeRTOS
CONFIG_FREERTOS_HZ=1000

# WiFi
CONFIG_ESP_WIFI_ENABLED=y
CONFIG_ESP_WIFI_STA_ENABLED=y
CONFIG_ESP_WIFI_SOFTAP_ENABLED=y
```

### LVGL 内存配置
- **缓冲区大小**: 2 x (360 x 10) 像素 = 7,200 像素
- **颜色格式**: RGB565 (2 字节/像素)
- **总缓冲区大小**: ~28.8 KB

---

## 编译和运行

### 环境要求
- ESP-IDF 4.1 或更高版本
- CMake 3.16 或更高版本
- Python 3.7+

### 编译命令

```bash
# 配置项目
idf.py set-target esp32s3

# 编译项目
idf.py build

# 烧录到设备
idf.py flash

# 监控串口输出
idf.py monitor

# 编译 + 烧录 + 监控
idf.py build flash monitor
```

### 屏幕截图功能使用

#### 方法 1: 自动定时上传（推荐）
设备每5秒自动发送截屏，主机端运行自动接收脚本：
```bash
# 创建截图保存目录
mkdir -p screenshots

# 运行自动接收脚本
python scripts/auto_screenshot_receiver.py /dev/cu.usbmodem1101 ./screenshots
```

脚本会自动:
- 监听串口数据
- 检测截屏头 `SCREENSHOT:WIDTHxHEIGHT:SIZE`
- 接收并保存RAW格式文件
- 转换为PNG文件
- 持续监听后续截屏

#### 方法 2: 手动命令触发
```bash
# 启动监控
idf.py monitor

# 在监控中输入命令
screenshot
```

#### 方法 3: 使用 Python 脚本（需要设备先发送数据）
```bash
python scripts/screenshot_uart1.py
```

#### 数据格式
```
SCREENSHOT:360x360:<数据大小>
<RGB565 原始数据>
END
```

---

## 运行时日志示例

系统正常启动时的日志输出：

```
I (303) sfan_ai: Starting minimal LVGL test
I (307) sfan_ai: Backlight ON
I (310) sfan_ai: SPI bus initialized
I (314) sfan_ai: Panel IO created
I (316) st77916: version: 1.0.0
I (319) st77916_spi: LCD panel create success, version: 1.0.0
I (324) sfan_ai: Panel created
I (607) sfan_ai: Display ON
I (607) sfan_ai: LVGL initialized
I (607) sfan_ai: Draw buffer initialized
I (611) sfan_ai: Display driver registered
I (612) sfan_ai: Tick task created
I (613) sfan_ai: Screenshot task started. Auto-capture every 5000 ms, or send 'screenshot' command
I (618) sfan_ai: Screenshot task created
I (623) sfan_ai: UI created
I (2620) sfan_ai: Sending initial screenshot...
I (2620) sfan_ai: Screenshot sent!
I (7620) sfan_ai: Auto screenshot triggered...
I (7620) sfan_ai: Screenshot sent!
```

---

## 关键设计说明

### 1. 双缓冲区设计
项目使用 LVGL 的双缓冲区机制：
- `buf1[360 * 10]`: 主缓冲区
- `buf2[360 * 10]`: 备用缓冲区
- 每个缓冲区大小: 10 行像素
- 优势: 提高刷新效率，减少闪烁

### 2. QSPI 接口
- 使用 SPI2 主机
- 4 线数据传输 (DATA0-DATA3)
- 支持高速时钟 (40 MHz)
- DMA 加速传输

### 3. 任务架构
- **LVGL 时钟任务**: 优先级 10，堆栈 1024 字节
- **截图任务**: 优先级 5，堆栈 2048 字节
- **主循环**: 处理 LVGL 任务，10ms 周期

---

## 扩展功能建议

1. **触摸屏支持**: 添加触摸输入驱动
2. **WiFi 连接**: 利用已启用的 WiFi 功能
3. **更多 UI 组件**: 添加按钮、滑块、图表等
4. **文件系统**: 支持从 Flash 或 SD 卡加载资源
5. **OTA 更新**: 添加空中升级功能

---

## 参考文档

- [ESP-IDF 编程指南](https://docs.espressif.com/projects/esp-idf/)
- [LVGL 官方文档](https://docs.lvgl.io/)
- [ST77916 数据手册](https://www.waveshare.com/wiki/ST77916)
- [Waveshare ESP32-S3-Touch-LCD-1.85B](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.85B)

---

## 维护者

项目维护者和贡献者信息

---

*文档最后更新: 2026-06-08*
