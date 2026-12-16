# smart_AI_pool_V3

基于 STM32H750 的智能泳池控制系统（TouchGFX GUI + NanoEdge AI）。

## 功能概述

- STM32H750 主控（STM32H750B-DK）
- TouchGFX 图形界面
- NanoEdge AI 边缘智能（模型位于 `AI_contorl/`、`libneai_project-2026-07-06-20-13_5/`）
- FreeRTOS 实时操作系统
- 预留 ESP 通信/物联网扩展

## 目录结构

| 目录 | 说明 |
| --- | --- |
| `Core/` | 主程序与 HAL 初始化代码 |
| `AI_contorl/` | AI 控制逻辑与量化模型 |
| `HARDWORK/` | 业务功能模块 |
| `lcd/` | LCD 驱动与显示相关代码 |
| `TouchGFX/` | TouchGFX 界面工程（gui / generated / assets / target） |
| `Middlewares/` | ST / Third_Party 中间件（TouchGFX、FreeRTOS 等） |
| `Drivers/` | STM32 HAL 与 CMSIS 驱动 |
| `cmake/` | CMake 构建配置 |
| `libneai_project-2026-07-06-20-13_5/` | NanoEdge AI 库与文档 |

## 开发环境

- STM32CubeIDE / VS Code + CMake
- STM32CubeMX 工程文件：`smart_AI_pool_V3.ioc`
- ARM GCC 工具链
- TouchGFX Designer

## 构建

使用 CMake Presets 进行配置与构建：

```bash
cmake --preset <preset>
cmake --build --preset <preset>
```

## 许可证

本项目基于 [MIT License](LICENSE) 开源。
