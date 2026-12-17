# 赛博鱼缸 · 赛博圣诞树

一块 ESP32 驱动 240×240 的 ST7789 小屏，画面经一块 25.4 mm 胶合立方棱镜反射，内容就悬浮在玻璃方块里。佩珀尔幻象（Pepper's ghost）的老把戏，只是把实物从舞台换成了屏幕。

同一个固件里有两个画面，随时切换、不用重启：

| 模式 | 是什么 |
|---|---|
| 🐟 **鱼缸**（`TANK`） | 一缸会游的热带鱼，加上虾蟹、海天使、水母和偶尔来串门的海马、章鱼 |
| 🎄 **圣诞树**（`TREE`） | 几千个光点组成的 3D 螺旋树，从地面长出来后慢慢旋转，带彩灯、星星、礼物盒、雪和烟花 |

支持两块板子，编译时按芯片自动切换配置：

| 板子 | 屏 | 说明 |
|---|---|---|
| ESP32-C3 SuperMini | 1.54" ST7789，240×240 | 自己接线，见 [硬件：C3 SuperMini](#c3-supermini) |
| 晶渔 v2（ESP32-S3） | 1.3" 7 针 ST7789，240×240 | 沿用厂商原接线，见 [硬件：晶渔 v2](#晶渔-v2esp32-s3) |

基于 [mochimochi-man/Aquarium_Espresso_C3](https://github.com/mochimochi-man/Aquarium_Espresso_C3)（MIT）改造，上游原始文档在 [`docs/upstream/README.md`](docs/upstream/README.md)。

**目录**

- [🐟 鱼缸](#-鱼缸)
- [🎄 圣诞树](#-圣诞树)
- [切换模式](#切换模式)
- [硬件与烧录](#硬件与烧录)
- [可能遇到的问题](#可能遇到的问题)

---

## 🐟 鱼缸

纯黑底上的一缸鱼：每次开机按固定的几个"位置"随机抽鱼种，鱼会成群巡游、互相避让；水草带里常驻虾和蟹，海天使和水母各走各的，海马和章鱼隔一阵来串个门。

![鱼种](docs/images/fish_sheet.png)

### 住户

| 谁 | 说明 |
|---|---|
| **鱼**（12 种照片抠图 + 3 种手绘） | 霓虹、5 个品系孔雀、小丑鳅、河豚、月光、斑马、火鳞、EBI 幼鱼；手绘的小丑鱼 `CLO`、斗鱼 `BET`、蓝曼龙 `GOU`。C3 16 条，S3 11 条 |
| **虾和蟹**（极火虾 ×2、迷你蟹 ×1） | 不游泳，贴着水草走，不占鱼的位子 |
| **海天使**（Clione，40 px，8 帧） | 按翅拍节奏贴位图；只在 C3 上显示 |
| **水母** | 伞按相位一收一放，每次收缩抬一点，从下层升到水面附近 |
| **海马、章鱼**（稀客） | 隔 90~240 秒来一只，在中层待 45~110 秒再游走，两者永不同框 |
| **造景** | 礁石、珊瑚、两只海葵 |

![虾蟹](docs/images/critters.png) ![稀客](docs/images/visitors.png)

### 串口命令（115200）

接上 USB，`pio device monitor` 或任意串口工具：

| 命令 | 作用 |
|---|---|
| `SET 1 GPY` | 第 1 号位放孔雀鱼，重启后生效 |
| `SET ALL NEO GPY GPY CLO BET` | 五个位一次设完 |
| `SHOW` | 看当前配置（含访客那一行） |
| `RESET` | 全部回到随机 |
| `HELP` | 列出所有鱼种代码 |
| `VIS SEA` | 立刻叫一只海马来（`VIS OCT` 章鱼、`VIS JEL` 水母，`VIS OFF` 送走，`VIS` 随机） |
| `REBOOT` | 重启 |

虾和蟹不占位置，跟着固件一起来。海马、章鱼和水母不进编制——它们按自己的节奏来去，`VIS` 只是帮你跳过等待。鱼群设置存在 NVS 里。

### 相对上游的三处改动（为棱镜观看）

| 改动 | 位置 | 原因 |
|---|---|---|
| 画布 320×240 → **240×240** | `gfx.h`、`sim.h`、`lgfx_setup.h` | 方形屏 + 方棱镜；`setRotation(1)` 改为 `0` |
| 删掉 7 张水草背景照片（~1MB）→ **纯黑底** | `gfx.cpp` `fbBackdrop()`、删除 `bg565.cpp` | 照片会让整块屏发光，棱镜里变成一块亮板，鱼失去悬浮感 |
| 最外圈 10 px **强制黑**（仅 C3） | `.ino` `maskBorder()` | 屏 27.72 mm 比棱镜 25.4 mm 宽，露出的 1.16 mm 边缘会直接漏光 |

顺带：删掉背景图后 flash 占用大幅下降，4MB 板子从"刚好"变成宽裕。

### 后来改的美术

| 改动 | 位置 | 原因 |
|---|---|---|
| **删掉 6 种灰调的鱼**（黑裙、鼠鱼、大和藻虾、银燕、玻璃猫、帆鳍玛丽） | `fish_art.cpp`、`rig.cpp`、`sim.cpp` | 24px 下它们的照片抠图在纯黑底上只剩灰糊，看不出是鱼 |
| **加一只海天使**（Clione limacina，40px，8 帧） | `clione.cpp`、`clione_art.h`、`tools/make_clione.py` | 它不是鱼，没有脊骨也没有尾鳍，走不了条带渲染，所以单独一条路径：按翅拍时钟贴 8 帧位图 |
| **加三条手绘鱼**（小丑鱼、斗鱼、蓝曼龙） | `rig.cpp`、`critter_fish_art.h`、`tools/make_critters.py` | 原项目的鱼是照片抠图，但原图早就不在仓库里了，新物种只能自己画；三条各补一种坦克里没有的东西：白条纹、大尾扇、冷色身体 |
| **加虾和蟹**（极火虾 ×2、迷你蟹 ×1） | `critters.cpp`、`critter_art.h`、`tools/make_critters.py` | 水草带此前是空的。两个都不游泳，也走不了条带渲染，所以单独贴图；画在水草之后、鱼之前 |
| **加海马和章鱼两只稀客**（海马 18×28、章鱼 24×23，各 2 帧） | `visitors.cpp`、`visitor_art.h`、`tools/make_visitors.py` | 都不进鱼群：不占位子、不进抽取池 |
| **缸底的造景**（礁石、珊瑚、两只海葵） | `scenery.cpp` | 从 `plantsDraw` 内部调用——那是唯一能放的地方：它每帧 memset 整条带，画在外面的会被下一帧抹掉。放进去还白拿一层正确遮挡：草画在礁石之后，床长在礁石前面 |

<details>
<summary>美术细节</summary>

**海天使**的素材来自 [mochimochi-man/Aquarium_Clione_ESP32](https://github.com/mochimochi-man/Aquarium_Clione_ESP32)（MIT）：8 帧 96×96，`make_clione.py` 按覆盖率精确面积平均降到 40×40（颜色按 alpha 加权，否则边缘发黑），alpha 乘 2.2 —— 原素材翅膀只有 3~10（满分 32），在黑底上根本看不见。绘制顺序在背景水草之后、所有鱼之前，每帧只碰 ~340 个不透明像素。

尺寸改过一次：先做 48px，上机后在一缸 24~32px 的鱼旁边像个手掌大的东西，遂降到 40px。降采样因此从硬编码的 2×2 换成通用的面积平均（96→40 不是整数比），flash 也从 54KB 降到 37.5KB。

![海天使尺寸对比](docs/images/clione_scale.png)

**手绘的那五种**走的是另一条路：`make_critters.py` 用 Pillow 在 10 倍画布上画矢量形状，再按 alpha 加权盒式降到实际尺寸 —— 跟照片 sprite 落在同一档柔度里。它们在 24px 上能读出来靠的是剪影和一个主色，所以挑物种时优先挑"轮廓不一样"的，而不是挑"好看"的。三条鱼进的是原来那五个位置的抽取池（`sim.cpp` 的 `MATE8` / `G9` / `MID7`），所以每缸的组合更多样，但鱼的总数不变（C3 每帧的预算就那么多）。

**海马和章鱼是稀客，不是居民**：状态机是「走开（90~240 秒）→ 进场 → 停留（45~110 秒）→ 离开」，一次只有一只，所以这一缸能容下两只这么大的动物而不显拥挤。海马竖着慢漂（4.5~6 px/s），靠下层；章鱼会「喷水冲刺」——每 4.5~10 秒加速 3.2 倍、持续 0.55 秒，冲刺时腕的动画也跟着快一倍。

两者都走不了条带渲染：那个渲染器要求一条从吻到尾的轴、一道沿轴传播的波。海马是竖直的、尾巴卷在身下；章鱼是七条腕从一个毂上散开。硬塞进去只会得到一条躺着戴道具的鱼。所以都是两帧位图直接贴，绘制顺序在虾蟹之后、鱼之前——它们又大又浅，鱼从前面过是对的。

**水母**也不巡航：伞的宽高由一个相位驱动，伞缘三瓣、五条短触手、三条半透明口腕。它不走位图——烘焙成帧等于用 flash 换掉平滑。

</details>

### 鱼之间的避让

`sim.cpp` 的 `stepSeparation` 一直在，但判据是个圆：半径 `(W_a+W_b)*0.45`。鱼在屏幕上是 24 宽 13 高，圆判据让它同时犯两个错——沿缸长方向两条鱼可以插进对方一半，垂直方向却在还没碰到时就弹开，正好和眼睛期待的相反。改成按两个半体归一化的椭圆（横向 0.56、纵向 0.9），沿椭圆法线推：平齐的一对会滑开，而不是一条骑到另一条身上。

120 对鱼每帧一次 `sqrtf`，在 160 MHz 上可以忽略；远处的一对算完平方和就被丢掉了。

---

## 🎄 圣诞树

一棵由几千个光点组成的树从地面螺旋长出来（约 5 秒），然后一直慢慢转。所有点用加色混合画在纯黑底上，放进棱镜里像一棵悬空的光树。

- **树身**：圆锥面上的绿色粒子（S3 5600 个，C3 4000 个）
- **彩灯**：两串绕树的彩灯，会闪
- **星星**：树顶一颗，带十字光芒
- **礼物盒**：树下五个，立体的
- **雪**：背景一直在下
- **烟花**：两边轮流放，位置随机、大小随机（半径 20–43 像素），不重叠、不盖住星星

**配色**：多彩 `MULTI`、冰蓝 `ICE`、金色 `GOLD`。默认每 15 秒自动换一次，换的时候 2 秒渐变；每轮转回多彩时，树先沉回地面再重新长出来。

**帧率**：S3 约 21 fps。

### 串口命令

| 命令 | 作用 |
|---|---|
| `THEME AUTO` | 自动换色（默认） |
| `THEME MULTI` / `ICE` / `GOLD` | 固定一种配色，自动换色关掉 |
| `THEME` | 当前配色 |

配色和是否自动换色都存在 NVS 里，断电重启后保持。

### 代码与设计

- `tree.cpp` / `tree.h` —— 画树：粒子、灯、星、礼物、雪、烟花、配色渐变
- 设计文档：[`docs/design/specs/2026-12-16-christmas-tree-design.md`](docs/design/specs/2026-12-16-christmas-tree-design.md)
- 实现计划：[`docs/design/plans/2026-12-16-christmas-tree.md`](docs/design/plans/2026-12-16-christmas-tree.md)

---

## 切换模式

| 方式 | 操作 |
|---|---|
| 串口 | `MODE TREE` / `MODE TANK` 切换，`MODE` 查看当前模式 |
| BOOT 键（GPIO0，晶渔 v2 板载） | **按住 1 秒**：鱼缸 ⇄ 圣诞树；圣诞树模式下**短按**：换下一套配色并固定 |

切换即时生效。切到圣诞树时鱼缸模拟暂停，切回来接着原来的状态继续。当前模式存在 NVS 里，断电重启后保持。按键消抖和长短按判断在 `mode_ctl.h`。

> C3 SuperMini 的 BOOT 键在 GPIO9，不是 GPIO0，所以 C3 上请用串口切换。

---

## 硬件与烧录

### C3 SuperMini

#### 硬件清单

| 件 | 规格 | 备注 |
|---|---|---|
| 主控 | ESP32-C3 SuperMini | 4MB Flash，无 PSRAM |
| 屏 | 1.54" ST7789，240×240，SPI | 显示区 27.72 × 27.72 mm |
| 棱镜 | 25.4 mm 胶合四棱镜（1 英寸立方） | 50/50 分光膜效果最好 |
| 线材 | 杜邦线 6 根 | SuperMini 没有自动下载电路 |

#### 接线

| ST7789 | SuperMini |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCLK | **GPIO6** |
| MOSI (SDA) | **GPIO7** |
| DC | **GPIO4** |
| CS | **GPIO5** |
| RST | 3V3 |
| BLK | 3V3（不接则黑屏） |

避开 GPIO9（BOOT 键）与 GPIO18/19（USB）。引脚要改的话，在 `platformio.ini` 的 `build_flags` 里改 `-DPIN_TFT_*` 即可。

#### 编译

不用在本地装工具链。推到 GitHub 后 Actions 自动编译，产物在 Actions → 最新一次 run → Artifacts：

- **`merged.bin`** —— 单文件，烧到 `0x0`
- `bootloader.bin` / `partitions.bin` / `firmware.bin` —— 分文件，见下方偏移

仓库里 [`artifacts/c3/`](artifacts/c3/) 也放了一份现成的。本地编译：

```bash
pio run -e esp32c3
```

#### 烧录

**方式一：合并镜像（推荐）**

flash_download_tool 选 ESP32-C3，把 `merged.bin` 拖进去，地址填 `0x0`，Download。

**方式二：命令行**

```bash
esptool.py --chip esp32c3 -p /dev/tty.usbmodem* -b 460800 \
  write_flash 0x0 bootloader.bin 0x8000 partitions.bin 0x10000 firmware.bin
```

SuperMini 没有自动下载电路，如果报 `Failed to connect`：**按住 BOOT → 插 USB → 松开**，进下载模式再刷。

#### 组装

1. 屏平放，**发光面朝上**
2. 棱镜以 45° 胶合面朝向观察者，坐在屏上，只盖住中间 25.4 mm
3. 棱镜以外露出的屏沿必须挡黑（固件已把最外 10 px 强制画黑，外壳再压一道边更稳）
4. 观察者从 45° 斜上方看，画面悬浮在方块内

亮环境和暗环境差别很大。若棱镜是普通胶合（无分光膜），反射率只有 8~10%，需要关灯；棱镜背面贴黑绒布能提高对比。

### 晶渔 v2（ESP32-S3）

晶渔桌面电子鱼缸第二版：ESP32-S3FH4R2（内置 4 MB Flash 和 2 MB PSRAM），外接 1.3" 7 针 ST7789 屏。**不用改接线**，直接沿用厂商原来的接法：

| 屏 | S3 |
|---|---|
| SCK | GPIO12 |
| SDA | GPIO11 |
| RES | GPIO8 |
| DC | GPIO9 |
| BLK | GPIO7 |

7 针屏没有 CS 脚，所以 SPI 用 mode 3。

和 C3 版相比的不同：

- 鱼放大 1.7 倍（`FISH_SCALE`，在 `sim.h`）
- 去掉了 10 px 黑边，因为 1.3" 屏本身就比棱镜窄
- 不显示海天使（`SHOW_CLIONE`）
- 鱼从 16 条减到 11 条，每次开机仍按原来的方式随机分配鱼种
- 板载 BOOT 键可以切换模式和配色

#### 编译

Arduino CLI，esp32 核心 4.0.0，LovyanGFX 1.3.1：

```bash
arduino-cli compile -b "esp32:esp32:esp32s3:FlashSize=4M,PSRAM=enabled,PartitionScheme=min_spiffs,CDCOnBoot=cdc,USBMode=hwcdc,CPUFreq=240,FlashMode=dio" firmware
```

#### 烧录

现成固件在 [`artifacts/s3/`](artifacts/s3/)，校验值见 `SHA256SUMS`。板子自带 USB 串口，插上就能刷，不用按 BOOT。

> **刷之前先备份整片 Flash**：`esptool read-flash 0 0x400000 backup.bin`。原厂固件、账号绑定和 Wi-Fi 配置都在里面，想恢复时把它写回 `0x0` 即可。

第一次从原厂固件换过来时，写整个镜像（引导、分区表、程序）：

```bash
esptool --chip esp32s3 -p COM3 write-flash 0x0 artifacts/s3/merged.bin
```

`merged.bin` 中间的空隙填的是 0xFF，正好盖住 NVS（0x9000–0xE000），所以写它会清空 Wi-Fi 配置和已保存的模式。

已经刷过这个固件、只是升级时，只写程序区，保存的设置（NVS）不动：

```bash
esptool --chip esp32s3 -p COM3 write-flash 0x10000 artifacts/s3/firmware.bin
```

分区表和厂商固件一样（min_spiffs，双 OTA）。

---

## 目录结构

```
firmware/            固件源码（C3 和 S3 共用，按芯片自动切换）
  firmware.ino       入口：串口命令、模式切换、主循环
  tree.cpp           圣诞树
  mode_ctl.h         模式、BOOT 键长短按
  sim.cpp rig.cpp …  鱼缸：鱼群模拟、条带渲染、各种生物
tools/               生成 *_art.h 的 Python 脚本（Pillow）
artifacts/c3/        C3 SuperMini 现成固件
artifacts/s3/        晶渔 v2 现成固件
docs/images/         README 用的图
docs/design/         圣诞树的设计文档和实现计划
docs/upstream/       上游原始 README（中 / 英 / 日）
platformio.ini       C3 的 PlatformIO 配置（CI 用它编译）
```

## 可能遇到的问题

**画面偏移、底部有一条残影** —— 部分 240×240 的 ST7789 面板有 80 行显存偏移。改 `lgfx_setup.h`：

```cpp
cfg.offset_y = 80;   // 或 0 / 80，试出来为止
```

**颜色反了（红蓝对调）** —— `cfg.rgb_order = true;`

**全白或全黑** —— 先查 BLK 有没有接 3V3，再查 USB 线是不是只能供电。

## 许可

上游为 MIT，本改造同样 MIT。原作者：mochimochi-man（X: @MochimochimanEX）。
