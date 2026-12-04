# 改动清单（相对上游 v3.30.3）

上游基准：`06066060606060/t2can-universal-unlock` @ `7463e08`（main，GPL-3.0）
本仓库在此基础上做了硬件移植、缺陷修复与功能合并。以下按文件列出全部修改。

---

## 1. 硬件移植

### `pin_config.h`（重写）

原版针对 LilyGO T-2CAN，本仓库改为微雪 ESP32-S3-CAN-2CH：

| 项 | 上游（LilyGO） | 本仓库（微雪） |
|---|---|---|
| TWAI TX / RX | GPIO7 / GPIO6 | **GPIO15 / GPIO16** |
| MCP2515 CS | GPIO10 | **GPIO17** |
| SPI SCLK / MOSI / MISO | 12 / 11 / 13 | **21 / 41 / 42** |
| MCP2515 硬复位 | 有 | **无**（`MCP2515_HAS_HARD_RESET 0`，SPI 软复位） |
| 晶振 | 8MHz | **16MHz**（`MCP2515_OSC_MHZ 16`） |
| 断引脚 | — | GPIO18 设为输入上拉，固件纯轮询 |

SPI 时钟：`MCP_SPI_HZ = 10000000`。

### `partitions.csv`（重写）

| 分区 | 上游 | 本仓库 |
|---|---|---|
| nvs | 0x9000 / 0x5000 | **0x9000 / 0x40000**（256KB） |
| app0 | 0x10000 | **0x50000** |
| app1 | 0x310000 | **0x350000** |
| ffat | 0x610000 | **0x650000** |

移植上游 `prerealease` 时出现过分区不兼容：上游那个 `H784` 包的 nvs 只有 20KB、app0 在 0x10000，两者不能互刷 app 段。

---

## 2. 缺陷修复

### `zh-CN/dashboard_source_zh-CN.html` — 蓝牙总开关点击无效

**现象**：在「无线连接」面板点蓝牙总开关，页面报 `Promise错误: applyS3xyMaster is not defined`，请求一个字节都没发出，随后 1–2.5 秒一次的轮询把开关画回服务器状态，表现为"点了没反应 / 自己弹回"。

**根因**：页面有两个蓝牙开关（设置列表 `s3xyFeatureToggle`、无线连接面板 `s3MasterToggle`），共用同一处理函数。`applyS3xyMaster` 定义在靠后的 script 块（IIFE 作用域内），而 `s3MasterToggle.onchange` 的绑定写在靠前的另一个 script 块，裸引用直接 `ReferenceError`。源码里 `window.__applyS3xyMaster` 的导出其实早就存在（上游 L2274），只是绑定处没用它。

**修复**：绑定改为走全局导出。

```js
$('s3MasterToggle').onchange = async e => {
  const v = e.target.checked;
  if (typeof window.__applyS3xyMaster === 'function') await window.__applyS3xyMaster(v);
  else window.__uiErr('内部错误: S3XY 处理函数未加载');
};
```

同时给 `renderDevices` 里的开关回写加了乐观锁守卫，避免用户点击与轮询回写打架。

### `web_api.h` — 诊断与 404 处理

- 新增 `onNotFound`：`/api/*` 未匹配路由返回 JSON 404 并打印 `[WEB] 404 METHOD uri`
- 新增路由别名 `/v5` → `httpRoot`，用于绕过浏览器缓存
- `httpFeatureS3xy` 出入口 printf（`[WEB] /api/features/s3xy arg=N`）
- `httpS3xyBluetoothEnable/Disable` 入口 printf（`BT-ENABLE entry` / `BT-DISABLE entry`）

### `s3xy_ble.h` / `.ino` — 蓝牙开关持久化异步化

开关的内存状态先翻转，NVS 写入交给独立的 `s3xyPersistWorkerTask`，避免 flash 锁阻塞 HTTP 响应。实测开 31–45ms、关 59–100ms。

---

## 3. 功能合并：灯光模块

来源：上游 `prerealease` 分支 `5894ed5`（v3.30.5），新增 `lighting/` 目录：

| 文件 | 行数 | 作用 |
|---|---|---|
| `lighting_reference_pure.h` | 1,740 | 纯逻辑：AP 远光跑光、频闪状态机、帧模板、动态刹车 |
| `lighting_runtime.h` | 236 | 运行时：NVS、任务、发送、统计 |
| `lighting_strobe.h` | 101 | 频闪时序 |
| `lighting_web.h` | 29 | `httpLightingStats` / `httpLightingUpdate` |

集成点（共 4 处）：

| 文件 | 改动 |
|---|---|
| `.ino` | `#include "lighting/lighting_runtime.h"`、`lightingSettingsLoad()`、`xTaskCreatePinnedToCore(lightingTask,"lighting",4096,...)` |
| `can_runtime.h` | 车身路、底盘路各一行 `lightingObservePhysical(...)` |
| `web_api.h` | include + 两条路由 `/api/lighting/stats`、`/api/lighting/update` |
| 页面 | 列表入口「灯光功能」+ `panelLighting` 面板 + `fetchLighting/renderLighting/updateLighting` + 800ms 轮询分支 |

### 兼容层：parkTxBlock

上游 v3.30.5 的 `lightingTransmitLocked()` 通过 `parkTxMcpSend()` / `parkTxTwaiTransmit()` 发送，这两个函数属于 v3.30.5 新增的驻车封锁模块 `park_tx_block.h`，v3.30.3 里不存在。

本仓库在 `.ino` 里加了一层降级实现：

```cpp
static esp_err_t parkTxTwaiTransmit(const twai_message_t *msg, TickType_t wait, bool restoreSource=false){
  (void)restoreSource; if(!msg) return ESP_ERR_INVALID_ARG; return twai_transmit(msg, wait);
}
static MCP2515::ERROR parkTxMcpSend(const struct can_frame *msg, bool restoreSource=false){
  (void)restoreSource; if(!msg || (msg->can_id & CAN_ERR_FLAG) != 0u) return MCP2515::ERROR_FAIL;
  return Can_A.sendMessage(msg);
}
```

**必须直接调驱动**，不能转发给 `canTxMcpSend()`：`lightingTransmitLocked()` 调用时已持有 `canTxBarrierMutex`，再进公共包装会重复拿信号量直接死锁。代价是少了"驻车时封锁照明 TX"这一层保护，其余逻辑不变。

---

## 4. 页面

- 界面语言：英文 → 中文（`zh-CN/dashboard_source_zh-CN.html`）
- 新增顶部诊断条 `#errBar` + `window.onerror` / `unhandledrejection` 钩子，平时隐藏
- 新增「灯光功能」面板（四项：AP 强制远光、远光频闪、后雾灯频闪、动态刹车灯）
- 页面对 `s3MasterToggle`、`applyFeatures`、`renderDevices` 的回写都加了守卫

页面改动后必须重新生成 `index_html.h`：

```
python tools/pack_index_html.py
```

当前页面：raw 401,971 字节 / gzip 99,390 字节。

---

## 5. 构建

- `.ino` 重命名为 `T2CAN-Waveshare-ESP32S3-CAN-2CH.ino`，与仓库目录同名，可直接被 arduino-cli 打开
- `--build-path` 必须纯 ASCII，中文用户名下否则链接失败
- 编译产物 1,602,064 字节（含灯光模块），分区余量约 1.55MB

---

## 6. 已知未修

| 问题 | 现状 | 说明 |
|---|---|---|
| XL2515 接收溢出 | 实车 264 万帧共记录 1293 次，全在 RXB0 | 明细：`arduino-mcp2515` 的 `reset()` 已经写了 `RXB0CTRL_BUKT`，rollover 本来是开的，所以不是"少配一位"。真实原因是纯轮询 + 两格缓冲：1 Hz 状态检查里读 EFLG、计数、`clearRXnOVR()`，因此这 1293 是"每秒检到一次"，不等于丢失帧数。要压到 0 需接 INT（GPIO18）做中断驱动的大缓冲队列，属结构性改动，本轮未动 |
| 灯光总线归属 | 查表决定，非流量探测 | `lightingBodyBus()` 依据车型 + 拓扑返回固定值；接反不会自动纠正，需人工对调端子 |
| Highland 无拨杆 | `stalkSupported=false` | AP 强制远光、远近光频闪、后雾灯频闪在 Model 3 Highland 上会被 409 拒绝 |
| 灯光实际灯效 | 未验证 | 需要车身总线有帧或第二节点灌帧才能测 |

---

## 7. 许可证声明

上游为 GNU GPL v3.0。本仓库作为衍生作品：

- 完整保留上游 `LICENSE` 与版权声明
- 本文件完整列明相对上游的所有修改
- 上游 README 原文保留为 `README.upstream.md`
- 若分发二进制，需同时提供本仓库源码
