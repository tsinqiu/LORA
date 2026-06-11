# LORA 实验一核心代码

本仓库保留 STM32WL LoRa 实验一的核心源码与工程配置，包含：

- `Demo*` 参考实验的 `BSP/`、`Core/`、`.ioc` 与 Keil 工程配置。
- `task1_*`、`task2_*`、`task3_*` 的主要业务代码，如 `main.c`、`task.c`、协议头、LoRa/OLED BSP 等。
- `tmp/task3_protocol_test.c`，用于在主机端验证 task3 温度/光照帧协议。

未纳入内容：

- STM32 HAL/CMSIS 驱动库 `Drivers/`
- Keil 编译产物，如 `.o`、`.axf`、`.hex`、`.map`
- PDF 手册和临时可执行文件

如需重新编译，需要在本地工程中补齐对应 STM32 驱动库或使用原始 Keil 工程目录中的驱动环境。
