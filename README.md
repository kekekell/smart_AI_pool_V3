# 基于 STM32H7 的工业蓄水池多模态 AI 智能监测系统

> 项目代号：`smart_AI_pool_V3`

以 STM32H750 为核心控制器，面向工业蓄水池场景的多模态智能监测平台。系统集成多源水质传感、AI 视觉识别、边缘智能预测性维护、TouchGFX 本地交互、语音交互以及云端 DeepSeek 辅助决策，基于 FreeRTOS 构建多任务实时架构。2026年全国大学生嵌入式芯片与系统竞赛国赛获奖项目。

> **说明**：当前仓库仅包含 STM32H750 端相关代码，ESP32 及服务器端代码暂未包含在本仓库中。

![系统实物展示](docs/images/hardware_product.jpg)

## 项目简介

针对传统工业蓄水池监测数据维度单一、实时性差等痛点，本系统以 STM32H750（ARM Cortex-M7）为主控，基于 FreeRTOS 构建多任务实时架构，融合以下能力：

- **多源感知**：温度、TDS、pH、浊度、水位、流速、流体姿态等多路传感器实时采集
- **AI 视觉识别**：OV2640 摄像头采集水面图像，本地离线推理识别漂浮物与水面异常
- **边缘智能**：NanoEdge AI 在线学习设备运行特征，实现预测性维护
- **智能控制**：多源指令归一化仲裁，驱动 10 路执行器
- **本地交互**：TouchGFX 六界面触摸 GUI + 语音播报 + LED/蜂鸣器报警
- **云端协同**：DeepSeek API 智能问答与辅助决策（ESP32/服务器端代码暂未包含在本仓库）

## 主要特性

| 特性 | 说明 |
| --- | --- |
| 多源感知 | ADC 多通道扫描 + 1-Wire + 定时器脉冲计数 + I2C + DCMI |
| AI 视觉识别 | 基于 MobileNet 迁移学习 + TFLite INT8 量化 + ST AI Runtime 离线推理 |
| AI 模型训练 | TensorFlow 迁移学习、数据增强、混淆矩阵评估、模型量化与部署 |
| AI 预测性维护 | NanoEdge AI 基于 MPU6050 三轴加速度进行流体状态分类 |
| 双层 AI 协同 | 边缘 4 分类推理控泵 + 云端 DeepSeek 辅助决策 |
| 多任务实时调度 | FreeRTOS 9 个并发任务、15 个消息队列、5 个信号量 |
| TouchGFX GUI | 6 个交互界面，DMA2D 硬件加速，30 FPS 流畅显示 |
| 多通道交互 | 触摸屏、语音模块（UART4）、串口指令（USART1） |

## 系统架构

系统整体划分为感知层、处理层、控制层和交互层：

- **感知层**
  - 浊度传感器 → ADC1 CH0
  - TDS 探头 → ADC1 CH1
  - pH 探头 → ADC1 CH4
  - 水位传感器 → ADC1 CH5
  - DS18B20 数字温度传感器 → 1-Wire
  - YF-S401 流量传感器 → TIM2 外部时钟脉冲计数
  - MPU6050 六轴姿态传感器 → I2C1
  - OV2640 摄像头 → DCMI 8-bit 并行接口 + DMA
- **处理层**：STM32H750 + FreeRTOS
  - `SensorTask03`：ADC 定时采样与多传感器数据聚合
  - `OV2640Task`：摄像头帧捕获、图像预处理与 AI 推理
  - `defaultTask`：TouchGFX GUI 主事件循环
  - `ControlTask`：多源控制指令仲裁与执行器驱动
  - `ai_Task`：USART1 DMA 串口数据解析与协议处理
  - `LogTask`：SD 卡日志记录与配置存取（FatFs）
  - `SPITask`：SPI2 DMA 图像帧转发
- **控制层**：10 路 GPIO 输出经 MOS 管功率驱动，控制紫外消毒灯、水循环泵、曝气增氧泵、絮凝剂投药泵、pH 调节泵、反冲洗阀、消毒系统、泄压阀、自动喂食器及蜂鸣器报警；支持触摸、AI、语音三类指令源统一仲裁
- **交互层**：7 寸 800×480 TFT 触摸屏（TouchGFX）、语音模块、LED 状态指示与蜂鸣器报警

## AI 能力

### 本地视觉推理

**训练与部署流程**

1. **数据集构建**：采集蓄水池水面图像，构建 4 分类数据集 `clean`（清洁）/ `black`（黑水）/ `foam`（泡沫）/ `something`（异物）
2. **预处理与数据增强**：图像中心裁剪并缩放至 128×128；使用随机运动模糊、高斯模糊、Gamma 对比度、饱和度、亮度、水平翻转、仿射变换等增强手段扩充样本
3. **迁移学习训练**：基于 TensorFlow 与 ST 官方迁移学习脚本 `TransferLearningAddedQuantTest.ipynb`，采用 MobileNet 主干网络进行训练
4. **模型评估**：通过训练/验证准确率与损失曲线、混淆矩阵评估模型性能
5. **模型量化**：采用 TensorFlow Lite INT8 量化（量化感知训练），压缩模型体积并加速推理
6. **嵌入式部署**：借助 ST Edge AI / STM32Cube.AI 将量化模型转换为 C 代码，集成到 ST AI Runtime

**网络与运行时参数**

- 网络节点数 45，MACC 约 1,342,020 次
- 输入：`128×128×3` RGB888；输出：4 分类
- 权重约 219,584 字节，激活张量约 102,656 字节（32 字节对齐，分配至 `RAM_D2` 的 `.ai_activations` 段）
- 推理前将摄像头 800×480 RGB565 原始帧中心裁剪 480×480，再缩放为 128×128 并逐像素转换为 RGB888
- 输出反量化：scale = 0.00390625（1/256），zero_point = 0，取最大置信度对应类别
- 应用层接口：`AI_Init()` / `AI_Run()` / `AI_GetResult()`
- 推理结果经 `AIViewdataHandle` 队列驱动 GUI 更新与控制决策

| 数据集样例（4 分类） | 数据增强示例 |
| --- | --- |
| ![数据集样例](docs/images/ai_dataset.jpg) | ![数据增强示例](docs/images/ai_augmentation.jpg) |
| ![训练与验证曲线](docs/images/ai_training_curves.jpg) | ![混淆矩阵](docs/images/ai_confusion_matrix.jpg) |

| 模型参数与结构 | ST Edge AI 优化结果 |
| --- | --- |
| ![模型参数与结构](docs/images/ai_model_config.png) | ![ST Edge AI 优化结果](docs/images/ai_stedge_optimize.png) |

![本地视觉 AI 识别结果](docs/images/result_vision.jpg)

### 边缘智能（NanoEdge AI）

**训练流程**

1. 通过 MPU6050 采集三轴加速度数据，按流体状态标注为 3 类
2. 在 NanoEdge AI Studio 中自动搜索并训练最优分类库，评估 Quality Index、Balanced Accuracy、RAM/Flash 占用与混淆矩阵
3. 导出 `libneai.a` 与 `NanoEdgeAI.h` 集成到 STM32 工程，在端侧完成推理

**模型与接口**

- 输入：MPU6050 三轴加速度信号
- 输出：流体状态 3 分类（水体正常 / 轻微晃动 / 剧烈晃动）
- 训练结果：Quality Index 95.3、Balanced Accuracy 96.8%、RAM 0.4 KB、Flash 67.6 KB
- 核心接口：`neai_classification_init()`、`neai_classification()`、`neai_get_id()`、`neai_get_class_name()` 等
- 用于设备运行状态在线学习与预测性维护

| NanoEdge AI Studio 训练结果 | 边缘 AI 流体状态识别 |
| --- | --- |
| ![NanoEdge AI 训练结果](docs/images/neai_training.png) | ![边缘 AI 流体状态识别](docs/images/result_edge_ai.jpg) |

### 云端 DeepSeek 协同

> 注：以下为系统云端协同方案设计，ESP32 及服务器端代码暂未包含在本仓库中。

- 架构：STM32H750 ↔ ESP32 ↔ Python 服务器 ↔ DeepSeek API
- 触发方式：语音触发、网页触发、TouchGFX 预设问题触发
- 功能：结合传感器实时数据与 AI 视觉结果进行水质分析、设备评估与维护建议生成
- 通信安全：`WiFiClientSecure` TLS 加密 + Bearer Token 认证

![云端 AI 分析结果](docs/images/result_cloud_ai.jpg)

## 性能指标

| 指标 | 参数 |
| --- | --- |
| 传感器数据刷新周期 | ≤ 200 ms |
| AI 图像识别准确率 | ≥ 95% |
| 本地显示刷新率 | 30 FPS |
| 系统连续稳定运行时间 | ≥ 72 h |
| 报警响应时间 | ≤ 500 ms |
| AI 识别平均推理时间 | 70 ms |

## 硬件资源

- 主控：STM32H750 核心板
- 底板：自主设计双层 PCB 扩展板
- 显示：7 寸 TFT 显示屏（800×480，RGB 接口）
- 摄像头：OV2640（DCMI 8-bit + DMA 双缓冲）
- 存储：SD 卡（4-bit 模式，FatFs 文件系统）
- 协议：BSP 帧协议（帧头 `AA 55`，帧尾 `FB`）

| 整机外观 | 扩展板 PCB |
| --- | --- |
| ![整机外观](docs/images/hardware_case.jpg) | ![扩展板 PCB 版图](docs/images/hardware_pcb.png) |
| ![报警指示板](docs/images/hardware_alarm_board.jpg) | ![系统实物](docs/images/hardware_product.jpg) |

## 软件界面

TouchGFX 共设计 6 个交互界面：

| 界面 | 功能 |
| --- | --- |
| `start_screen` | 启动页 |
| `main_screen` | 主页仪表盘（传感器数值、阈值比较、告警状态、AI 结果） |
| `data_screen` | 历史数据分页浏览与异常快照 |
| `control_screen` | 10 路执行器手动控制 |
| `setting_screen` | 5 路传感器阈值上下限配置 |
| `ai_analysis_screen` | DeepSeek 云端分析结果展示与预设问题触发 |

### TouchGFX 界面设计

| 主页仪表盘 | AI 分析页 |
| --- | --- |
| ![主页仪表盘](docs/images/touchgfx_main.png) | ![AI 分析页](docs/images/touchgfx_ai.png) |

![手动控制页](docs/images/touchgfx_control.png)

### 实机显示

![传感器数据显示](docs/images/lcd_sensor.jpg)

## 目录结构

| 目录 | 说明 |
| --- | --- |
| `Core/` | 主程序与 HAL 初始化代码 |
| `AI_contorl/` | AI 控制逻辑、视觉推理模型与 ST AI Runtime 代码 |
| `HARDWORK/` | 传感器/外设驱动与业务功能模块 |
| `lcd/` | LCD 驱动与显示相关代码 |
| `TouchGFX/` | TouchGFX 界面工程（gui / generated / assets / target） |
| `Middlewares/` | ST / Third_Party 中间件（TouchGFX、FreeRTOS 等） |
| `Drivers/` | STM32 HAL 与 CMSIS 驱动 |
| `cmake/` | CMake 构建配置 |
| `libneai_project-2026-07-06-20-13_5/` | NanoEdge AI 模型库与文档 |

## 开发环境

- VS Code + CMake + ARM GCC 工具链
- STM32CubeMX 工程文件：`smart_AI_pool_V3.ioc`
- TouchGFX Designer
- ST Edge AI / ST AI Runtime
- NanoEdge AI Studio

## 构建

使用 CMake Presets 进行配置与构建：

```bash
cmake --preset <preset>
cmake --build --preset <preset>
```

## 可扩展方向

- 硬件预留多种标准通信接口，可灵活接入更多传感器、摄像头与执行设备
- 基于 FreeRTOS 的模块化架构便于移植与新增任务
- AI 模型支持在线更新，可针对不同工业场景重新部署视觉识别与智能分析算法

## 许可证

本项目基于 [MIT License](LICENSE) 开源。
