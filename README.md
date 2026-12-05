# T2CAN Universal · 微雪 ESP32-S3-CAN-2CH 移植版

> ⚠️ **仅供研究 / 台架测试**
>
> 本项目直接向特斯拉车辆控制器发送 CAN 帧，不是物理方向盘操作。请勿在公共道路或任何可能危及人身财产的场景使用。
> 接线、配置、测试与当地法规合规由使用者自行负责。

基于 [`06066060606060/t2can-universal-unlock`](https://github.com/06066060606060/t2can-universal-unlock) v3.30.3（GPL-3.0）移植到**微雪 Waveshare ESP32-S3-CAN-2CH** 双路 CAN 板，并合入上游 `prerealease` 分支的灯光控制模块与新版控制台页面。

**预编译固件**：[Releases · v3.30.3](https://github.com/jianqiang1235/T2CAN-Waveshare-ESP32S3-CAN-2CH/releases/tag/v3.30.3) —— 含整片镜像（`0x0`）和应用镜像（`0x50000`），附 SHA-256 / MD5 与中文刷机说明。不想自己编译的，直接下那个。

---

## 1. 硬件

| 项 | 规格 |
|---|---|
| 主控 | ESP32-S3R8（8MB OPI PSRAM / 16MB Flash，XM25QH128DHIQT） |
| CAN 通道 1 | 芯片内置 TWAI + 板载隔离收发器，TX=GPIO15 / RX=GPIO16 |
| CAN 通道 2 | XL2515QF20（MCP2515 全兼容，SPI），CS=17 / INT=18 / SCLK=21 / MOSI=41 / MISO=42 |
| 晶振 | XL2515 外部 16MHz（板上 U9，官方原理图标注 16MHZ） |
| 复位 | XL2515 的 RESET 由板上 RC 固定，未引 GPIO，固件走 SPI 软复位 |
| 供电 | DC 7–36V 或 Type-C 5V |
| 终端电阻 | H3 管 CAN_1、H4 管 CAN_2，出厂断开 |

> 与原版 LilyGO T-2CAN 的差异：SPI 从 12/11/13 换到 21/42/41，CS 从 10 换到 17，TWAI 从 GPIO7/6 换到 15/16，**无硬复位脚**。

## 2. 通道与逻辑总线

这是最容易接错的地方：

| 板上丝印 | 芯片 | 固件里的名字 | Body + Chassis 拓扑（profile 2/3/4/5） | Party + VH 拓扑（profile 1/6） |
|---|---|---|---|---|
| CAN_1 端子（CANH_0 / CANL_0） | ESP32-S3 TWAI | **CAN B** | 底盘 Chassis | 车身 VH |
| CAN_2 端子（CANH_1 / CANL_1） | XL2515（SPI） | **CAN A** | 车身 Body | 车身 Party |

`CAN A` 固定承载 Body / Party（车身）那一路，`CAN B` 在 Body + Chassis 拓扑下承载 Chassis（底盘），在 Model Y L 的 Party + VH 拓扑下承载 VH（车身）。VH = Vehicle、CH = Chassis，两者是**角色名而非固定通道**，按 profile 查表分配，接反了固件不会自动纠正。拓扑见第 4 节。

## 3. 接线（特斯拉 X179）

> 下表按 **Body + Chassis** 拓扑（profile 2/3/4/5）编排。若车辆是 Model Y L（profile 1，Party + VH），Cav 9/10 这对车身 VH 线要改接 **CAN_1 · CANH_0 / CANL_0**——固件在 YL profile 下是从 CAN B 读 VH 的，照下表接会一路收不到帧。

| 引脚 | 线色 | 用途 | 接到 | 固件通道 |
|---|---|---|---|---|
| Cav 9 | BN/WH 棕/白 | 车身 CANH（VH H） | CAN_2 · CANH_1 | CAN A |
| Cav 10 | BN 棕 | 车身 CANL（VH L） | CAN_2 · CANL_1 | CAN A |
| Cav 13 | DKGN/WH 深绿/白 | 底盘 CANH（CH H） | CAN_1 · CANH_0 | CAN B |
| Cav 14 | GN 绿 | 底盘 CANL（CH L） | CAN_1 · CANL_0 | CAN B |
| Cav 20 | — | 车身地 | **不接**（会破坏隔离） | — |

> 辨认规律：带白条纹的是 H，纯色的是 L；棕白/棕 = 车身 VH，深绿白/绿 = 底盘 CH。

> **实车实测（优先于上表）**：按上表 H→H、L→L 直连时，CAN A / CAN B 双路均无帧；把**每个端子的两根线对调**后，双路恢复正常收发。判定为微雪 ESP32-S3-CAN-2CH 面板上的 L/H 标注与端子实际引脚相反（面板标 `L H`，实际为 `H L`），CAN_1 与 CAN_2 两个端子一致。接线时以“对调后能通”的那一组为准；如后续换板，请先在台架上复核极性再装车。

- 只取 4 根线，其余脚悬空
- 端子 SUMITOMO 8100-3623（0.64×0.64），配 0.35 mm² / AWG22 线；连接器本体 1849225-02-A（蓝色）
- H3 / H4 的 120R 跳线保持断开，只有板子挂在总线物理末端时才接通一个
- 不要带电插拔 X179

接线图见 `docs/wiring-modelY-legacy.png`（矢量源 `.svg`）。

## 4. 车型与拓扑

| profile | 名称 | 默认拓扑 | 默认转向信号 |
|---|---|---|---|
| 1 | Model Y L | Party + VH | STALK |
| 2 | Model Y Juniper | Body + Chassis | STALK |
| 3 | Model Y Legacy | Body + Chassis | STALK |
| 4 | Model 3 Highland | Body + Chassis | UNSET（需手选） |
| 5 | Model 3 Legacy | Body + Chassis | STALK |
| 6 | Model S/X MCU2 HW3 | Party + VH | STALK |

切换接口：

```
POST /api/profile/select?profile=3&topology=2
GET  /api/profile/status
```

改车型会重启，车型配置是启动边界，运行中不会热切换。

## 5. 编译

需要 arduino-cli + esp32 core 3.3.12。

```powershell
$env:ARDUINO_DIRECTORIES_DATA='D:\arduino15'
$env:ARDUINO_DIRECTORIES_USER='D:\arduino-user'

arduino-cli compile `
  --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=custom,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,DFUOnBoot=default,MSCOnBoot=default,DebugLevel=none,EraseFlash=none,EventsCore=1,LoopCore=1,JTAGAdapter=default,UploadMode=default" `
  --build-path "D:\_build\t2can" `
  ".\T2CAN-Waveshare-ESP32S3-CAN-2CH"
```

**`--build-path` 必须是纯 ASCII 路径**，否则在中文用户名下会链接失败。

依赖库：`autowp-mcp2515` 1.3.1（Arduino 库管理器直接装）。

修改页面后需要重新生成 `index_html.h`：

```
python tools/pack_index_html.py
```

## 6. 刷机

分区表 `partitions.csv`：

| 分区 | 偏移 | 大小 |
|---|---|---|
| nvs | 0x9000 | 0x40000 |
| otadata | 0x49000 | 0x2000 |
| app0 | 0x50000 | 0x300000 |
| app1 | 0x350000 | 0x300000 |
| ffat | 0x650000 | 0x9A0000 |
| coredump | 0xFF0000 | 0x10000 |

```powershell
# 仅更新应用，保留 NVS（设置 / BLE 配对都留着）
esptool --chip esp32s3 -p COM9 -b 460800 write_flash 0x50000 .\T2CAN-Waveshare-ESP32S3-CAN-2CH.ino.bin

# 整片重刷，会清 NVS
esptool --chip esp32s3 -p COM9 -b 460800 write_flash 0x0 <16MB 合并镜像>.bin
```

也可以把编译产物直接 POST 到 `http://192.168.4.1/update` 做 OTA。

## 7. 主要接口

| 接口 | 说明 |
|---|---|
| `GET /` 或 `GET /v5` | 控制台页面（`/v5` 用于绕过浏览器缓存） |
| `GET /api/system/stats` | 运行状态：堆、CAN 收发计数、溢出、busoff |
| `GET /api/profile/status` | 当前车型 / 拓扑 / `canA` `canB` 角色 |
| `GET /api/features/status` | 功能开关总览 |
| `GET /api/system/cana-tx.csv` | CAN A 发送 trace |
| `GET /api/system/canb-tx.csv` | CAN B 发送 trace |

灯光模块：

```
GET  /api/lighting/stats
POST /api/lighting/update?apForcedHighBeam=1
POST /api/lighting/update?highBeamStrobe=1
POST /api/lighting/update?rearFogStrobe=1
POST /api/lighting/update?dynamicBrakeMode=2
```

`stalkSupported=false` 时前三个会被 409 拒绝——它们是拨杆手势类功能，无拨杆车型用不了。

## 8. 已验证 / 未验证

**已验证（实车）**

- 两路 CAN 同时收发：CAN A 238 万帧、CAN B 264 万帧，无丢帧异常
- 车型识别、功能开关、OTA、断线重连

**已验证（台架）**

- 页面与接口全量 41 个 GET 全 200；页面与源码逐字节一致
- 蓝牙总开关 5 轮开/关 45–124ms / 59–100ms，状态正确翻转，重启后保持
- 8 路并发开/关全部 200；60 秒 6 路轮询 1081 次请求 0 失败
- 灯光模块：接口读写、参数校验（400/409）、NVS 持久化

**未验证**

- 灯光模块的实际灯效（需要车身总线有帧，或第二节点灌帧）
- 动态刹车灯在真实刹车工况下的表现

## 9. 已知限制

1. **XL2515 接收溢出**：实车 264 万帧里，EFLG 的 RX0OVR 几乎每秒都被置起，累计记录 1293 次。这个数字是"每秒检到一次溢出标志"，不是丢失帧数——固件在 1 Hz 状态检查里读 EFLG、计数、清标志，中间丢多少帧没法从计数反推。原因是纯轮询收发：`arduino-mcp2515` 只有 RXB0/RXB1 两格缓冲（rollover 已在库的 `reset()` 里打开），CAN 任务只要让出 CPU 超过约 1 ms，500 kbps 上的突发就会把两格填满。真要压下去得改成 INT 引脚中断喂大缓冲队列（板子上 `INT=GPIO18` 是通的，固件没接），不是改一行的事。
2. **灯光模块的总线归属是查表**，不是流量探测：`lightingBodyBus()` 依据车型 + 拓扑返回固定值，接反了不会自动纠正
3. **灯光模块的拨杆功能只对有拨杆车型有效**（Model 3 Highland 无拨杆，只有动态刹车灯可用）
4. **堆余量约 40KB**（开启照明任务 4KB 栈后），比不含照明版本少约 5KB
5. 灯光模块从上游 `prerealease`（v3.30.5）移植，`parkTxBlock` 一层做了兼容降级：直接调驱动发送，不经过驻车封锁门

## 10. 与上游的差异

详细改动清单见 [`docs/CHANGES-zh.md`](docs/CHANGES-zh.md)。

核心差异：

- `pin_config.h` 按微雪板重写（引脚 / 晶振 / 软复位 / 中断脚）
- 分区表改为 NVS 256KB
- 修复上游控制台的蓝牙总开关作用域 bug（`applyS3xyMaster is not defined`）
- 新增 `/v5` 路由别名、`onNotFound` 处理、蓝牙链路串口日志
- 移植 `lighting/` 模块（4 个文件，4,640 行）与对应的页面面板
- 页面改为中文控制台

## 11. 许可证

本项目遵循 **GNU General Public License v3.0**，见 [`LICENSE`](LICENSE)。

原始项目版权归 [`06066060606060/t2can-universal-unlock`](https://github.com/06066060606060/t2can-universal-unlock) 作者所有。本仓库为其衍生作品，保留原始许可证，并在 `docs/CHANGES-zh.md` 中列明所有修改。分发本项目的二进制时同样需要提供对应源码。

上游 README 原文保留在 [`README.upstream.md`](README.upstream.md)。

## 12. 致谢

- 上游固件：[06066060606060/t2can-universal-unlock](https://github.com/06066060606060/t2can-universal-unlock)
- 硬件资料：[waveshareteam/ESP32-S3-CAN-2CH](https://github.com/waveshareteam/ESP32-S3-CAN-2CH)
- MCP2515 驱动：[autowp/arduino-mcp2515](https://github.com/autowp/arduino-mcp2515)

---

## English summary

Port of [t2can-universal-unlock](https://github.com/06066060606060/t2can-universal-unlock) v3.30.3 (GPL-3.0) to the Waveshare ESP32-S3-CAN-2CH dual-CAN board. Channel 1 is the ESP32-S3 internal TWAI (firmware `CAN B`, chassis), channel 2 is an XL2515 over SPI at 16 MHz (firmware `CAN A`, body/party; no hard reset line, SPI soft reset only). The lighting module from the upstream `prerealease` branch is included with a compatibility shim for the missing park-TX gate.

Research and bench testing only. Do not use on public roads.
