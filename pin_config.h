/*
 * @Description: Waveshare ESP32-S3-CAN-2CH pin map (adapted from LilyGO T-2CAN)
 * @Author: LILYGO_L (original) / adapted for ESP32-S3-CAN-2CH
 *
 * 板卡结构（微雪官方引脚表）：
 *   - CAN 通道 1：ESP32-S3 内置 TWAI 控制器 + 板载隔离收发器
 *                 TX = GPIO15, RX = GPIO16
 *   - CAN 通道 2：XL2515QF20（MCP2515 全兼容，SPI）+ 板载隔离收发器
 *                 CS = GPIO17, INT = GPIO18, SCLK = GPIO21, MOSI = GPIO41, MISO = GPIO42
 *   - 120R 终端电阻由跳线帽控制，默认断开（作为总线中间节点时保持断开）
 *
 * 与原 LilyGO T-2CAN 的差异：
 *   1. SPI 从 12/11/13 换到 21/42/41，CS 从 10 换到 17
 *   2. TWAI 从 GPIO7/6 换到 GPIO15/16
 *   3. XL2515 的 RESET 引脚在板上由 RC 上电复位固定，未引出 GPIO，
 *      因此只能使用 SPI 软复位（MCP2515_HAS_HARD_RESET 0）
 *   4. XL2515 外部晶振为 16MHz（官方原理图 U9 OSC1/OSC2 标注 16MHZ）
 */
#pragma once

// ═══ CAN B / ESP32-S3 TWAI（Body+Chassis 拓扑=CH 底盘；Model YL=Party+VH 的 VH；板端 CAN_1）═══
#define CAN_TX 15
#define CAN_RX 16

// ═══ 共用 SPI 总线（XL2515 独占）═══
#define SPI_SCLK 21
#define SPI_MOSI 41
#define SPI_MISO 42

// ═══ CAN A / XL2515（Body 或 Party 车身总线；板端 CAN_2 / CANH_1·CANL_1）═══
#define MCP2515_CS 17
#define MCP2515_SCLK SPI_SCLK
#define MCP2515_MOSI SPI_MOSI
#define MCP2515_MISO SPI_MISO
// XL2515 中断脚（板上 GPIO18）。固件全程轮询，不注册中断，仅设为输入上拉
#define XL2515_INT_PIN 18

// 板上未引出 XL2515 RESET，改为 SPI 软复位
#define MCP2515_HAS_HARD_RESET 0

// XL2515QF20 外部晶振频率：官方原理图（U9）标注 16MHZ，与本值必须一致
#define MCP2515_OSC_MHZ 16
