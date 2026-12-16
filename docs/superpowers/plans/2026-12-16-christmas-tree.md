# 赛博圣诞树模式 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 在鱼缸固件中加入一个 3D 粒子圣诞树模式，可以和鱼缸即时互相切换。

**Architecture:** 新增独立模块 `tree.cpp`，直接绘制到现有的 `FB`（240×240，大端 RGB565），由 `.ino` 的 `loop()` 按当前模式决定调用鱼缸还是圣诞树的绘制和更新，推屏仍走 `pusher()`。模式和配色存在 NVS 的 `aqesp` 命名空间。电脑上用 `D:\cyber\preview_host` 做测试和 GIF 预览。

**Tech Stack:** Arduino-ESP32 4.0.0、LovyanGFX 1.3.1、arduino-cli；电脑端用 zig c++（`python -m ziglang c++`）和 Pillow。

**Spec:** `docs/superpowers/specs/2026-12-16-christmas-tree-design.md`

## Global Constraints

- 画布为 240×240。FB 永远是屏幕字节序：写入用 `px_add()` 和 `px_blend()`（gfx.h），或者自己做 `sw16()`。
- 圣诞树每帧必须**整屏重画**：先清黑，再画全部内容，然后调用 `fbDirtyAll()`，让切回鱼缸时背景能完整恢复。
- 树约 12 秒转一圈；进入圣诞树模式后，生长动画约 5 秒。
- 配色有三套，代码分别为 `MULTI`、`ICE`、`GOLD`。
- 串口命令：`MODE TREE`、`MODE TANK`、`MODE`、`THEME`、`THEME <MULTI|ICE|GOLD>`。
- BOOT 键是 GPIO0，用 `INPUT_PULLUP`，低电平表示按下。短按（短于 600 ms）换配色，只在圣诞树模式下有效；长按（1000 ms 以上）切换模式。
- NVS 使用命名空间 `aqesp`，键名为 `mode`（uint8，0 是鱼缸，1 是圣诞树）和 `theme`（uint8）。
- C3 构建必须编译通过，而且默认模式是鱼缸，行为和现在一样。
- 目标帧率：S3 上不低于 20 fps。

## Review Focus

1. **切换的瞬间**：从圣诞树切回鱼缸后，画面上不能残留树的像素，背景要完全恢复（`fbDirtyAll`）。测试是 Task 2 的 `test_switch_back_clean`。
2. **非法命令**：`THEME PURPLE`、`MODE FOO` 这类命令要打印 `ERROR` 并保持当前状态，不能崩溃。测试是 Task 2 的 `test_bad_commands`。
3. **NVS 里的值越界**：比如 `theme=7`，这时要回退成 `MULTI`；`mode` 不是 0 或 1 时，回退成鱼缸。测试是 Task 2 的 `test_nvs_clamp`。
4. **背景必须保持黑**：圣诞树的四个角（10×10 区域）必须是纯黑，雪花除外，而且只有雪花的那一帧也几乎是黑的。测试是 Task 1 的 `test_corners_dark`。
5. **按住不放**：长按 BOOT 键只能切换一次，不能每帧都切。在 Task 2 用逻辑函数测试，测试名是 `test_long_press_once`。

---

### Task 1: 圣诞树模块 `tree.cpp`

**Files:**
- Create: `Aquarium_Espresso_C3/tree.h`, `Aquarium_Espresso_C3/tree.cpp`
- Test: `D:\cyber\preview_host\tree_test.cpp`（不进仓库）, `D:\cyber\preview_host\tree_main.cpp`（生成 GIF）

**Interfaces:**
- Consumes: `FB`, `FB_W`, `FB_H`, `px_add(x,y,r5,g6,b5)`, `px_blend(x,y,c565,a32)`, `fbDirtyAll()`, `rgb565()`（gfx.h）；`fsin/fcos`（fastmath.h，需要先调用 `fastMathInit()`）；`esp_random()`
- Produces（tree.h）：
  ```cpp
  enum : uint8_t { TT_MULTI = 0, TT_ICE = 1, TT_GOLD = 2, TT_COUNT = 3 };
  void        treeInit();                    // 生成粒子，只调用一次
  void        treeStart();                   // 从头播放生长动画
  void        treeStep(float dt);
  void        treeDraw();                    // 清黑整屏，画一帧，然后 fbDirtyAll()
  void        treeSetTheme(uint8_t t);       // t >= TT_COUNT 时改为 TT_MULTI
  uint8_t     treeTheme();
  const char* treeThemeName(uint8_t t);      // "MULTI" / "ICE" / "GOLD"
  int         treeThemeParse(const char* s); // 不区分大小写，无法识别时返回 -1
  float       treeGrowth();                  // 0..1，生长进度
  ```

- [ ] **Step 1: 写测试 `tree_test.cpp`**（用 host shim，一个 main 加若干 `CHECK` 宏）
  - `test_theme_parse`：`treeThemeParse("ice")==TT_ICE`，`("GOLD")==TT_GOLD`，`("purple")==-1`；`treeSetTheme(7)` 之后 `treeTheme()==TT_MULTI`
  - `test_growth`：`treeStart()` 后 `treeGrowth()==0`；`treeStep(2.5f)` 后进度在 0.3 到 0.7 之间；累计 6 秒后等于 1
  - `test_draws_something`：长成后 `treeDraw()`，非黑像素数在 1500 以上
  - `test_corners_dark`：长成后，四个角 10×10 区域内平均亮度不超过 3（按 8 位通道算）
  - `test_star_top`：长成后，在 y < 60、x 在 100 到 140 之间的区域里，最亮的像素 R、G、B 都在 200 以上

- [ ] **Step 2: 编译测试，确认失败**（还没有 `tree.cpp`，链接报错）
  Run: `python -m ziglang c++ -std=gnu++17 -Iinclude -Isrc tree_test.cpp src/tree.cpp src/fastmath.cpp src/gfx.cpp -o tree_test.exe`
  Expected: 失败，提示 `tree.cpp` 不存在或 tree 的函数未定义

- [ ] **Step 3: 实现 `tree.cpp`**
  - 粒子用静态数组 `struct P { float a, h, r; uint8_t kind, ci; float tw; }`，在 `treeInit` 里用 `esp_random` 生成：
    - 树身约 2500 个：高度 h 在 0 到 1 之间，偏向底部；半径 r 等于 (1−h)×R0，再加抖动。
    - 灯串 3 圈，每圈约 50 颗：沿 `a = h·5·2π + 偏移` 的螺旋分布。
    - 挂球约 40 个。
    - 雪花约 60 片，单独存一个数组，在 `treeStep` 里下落，落到底后回到顶部。
  - 投影：树绕 y 轴转 `yaw = t·2π/12`，屏幕坐标 `x = 120 + r·cos(a+yaw)·S`，`y = 底部 − h·高度 − 透视`；深度 `z = r·sin(a+yaw)`，用来算亮度，近亮远暗，亮度从 0.35 到 1.0。
  - 生长：`g = treeGrowth()`。只画 `h ≤ g` 的粒子；当 `g < 0.25` 时把高度压扁（乘以 g/0.25），画面就像地面上的光环在慢慢升起。树顶的星在 `g > 0.95` 后淡入。
  - 绘制：`px_add` 做加色混合。灯泡画成 3×3 的十字光晕，挂球画成 2×2，星画成中心亮点加 4 条渐暗的光芒，树底画一个椭圆形的弱光晕。
  - 配色：
    - `MULTI`：绿色树身，灯为红、绿、蓝、黄。
    - `ICE`：青白色树身，灯为白和浅蓝。
    - `GOLD`：黄绿色树身，灯为金和橙，再加一圈暖色地面光晕。
    - 灯的闪烁 `tw` 用 `fsin` 计算。

- [ ] **Step 4: 运行测试，确认通过**
  Run: 用 Step 2 的命令编译后运行 `./tree_test.exe`
  Expected: `ALL PASS`

- [ ] **Step 5: 生成 GIF 预览**：`tree_main.cpp` 依次输出 0 到 8 秒生长、8 到 14 秒 `MULTI`、14 到 18 秒 `ICE`、18 到 22 秒 `GOLD` 的画面，再用 `to_gif.py` 转成 GIF，发给用户确认效果。

- [ ] **Step 6: Commit** `feat: 圣诞树粒子模块（tree.cpp）`

### Task 2: 模式切换（串口、BOOT 键、NVS）

**Files:**
- Create: `Aquarium_Espresso_C3/mode_ctl.h`（纯逻辑，可以在电脑上测试）
- Modify: `Aquarium_Espresso_C3/Aquarium_Espresso_C3.ino`（`runCommand`、`setup`、`loop`、`showHelp`）
- Test: `D:\cyber\preview_host\mode_test.cpp`

**Interfaces:**
- Consumes: Task 1 的 tree.h 全部接口
- Produces（mode_ctl.h，header-only）：
  ```cpp
  enum : uint8_t { MODE_TANK = 0, MODE_TREE = 1 };
  inline uint8_t clampMode(uint8_t m);     // 不是 0 或 1 时返回 MODE_TANK
  inline uint8_t clampTheme(uint8_t t);    // t >= TT_COUNT 时返回 TT_MULTI
  struct ButtonFSM {                       // BOOT 键消抖和长短按判断
    // 每帧调用一次：pressed 表示当前按键状态，now 为毫秒；
    // 返回 0 表示没有事件，1 表示短按（松开时触发），2 表示长按（按住满 1000 ms 时触发一次）
    uint8_t update(bool pressed, uint32_t now);
  };
  ```

- [ ] **Step 1: 写测试 `mode_test.cpp`**
  - `test_nvs_clamp`：`clampMode(5)==MODE_TANK`，`clampMode(1)==MODE_TREE`，`clampTheme(7)==TT_MULTI`
  - `test_short_press`：按下 200 ms 再松开，只返回一次 1，其他时刻都是 0
  - `test_long_press_once`：持续按住 3000 ms，每 10 ms 调用一次，只在约 1000 ms 时返回一次 2，松开时不再返回 1
  - `test_bounce`：间隔不到 30 ms 的抖动不产生任何事件

- [ ] **Step 2: 运行测试，确认失败**（`mode_ctl.h` 还不存在）

- [ ] **Step 3: 实现 `mode_ctl.h`**。消抖阈值 30 ms；短按要求按下时长在 30 到 600 ms 之间。

- [ ] **Step 4: 运行测试，确认通过**

- [ ] **Step 5: 接入 `.ino`**
  - 全局变量 `static uint8_t gMode`。
  - `setup()`：
    - `treeInit()`；
    - 从 NVS 读 `mode` 和 `theme`，分别经过 `clampMode` 和 `clampTheme` 处理；
    - `pinMode(0, INPUT_PULLUP)`；
    - 如果读到的是圣诞树模式，调用 `treeStart()`。
  - `loop()`：
    - **鱼缸模式**：沿用现有流程。
    - **圣诞树模式**：等待 `semDone` → `treeDraw()` → `maskBorder()` → 给出 `semFrame` → `pollConsole()`、`treeStep(dt)`。这个模式下跳过鱼缸的 `renderBack` 和 `stepSim`。
  - 模式切换统一走 `setMode(m)`：
    - 进入圣诞树模式时调用 `treeStart()`；
    - 切回鱼缸时调用 `fbDirtyAll()`；
    - 两种情况都把新模式写进 NVS。
  - `runCommand()` 新增命令：
    - `MODE TREE` 和 `MODE TANK`：分别回复 `MODE TREE OK` 和 `MODE TANK OK`；
    - `MODE`：回复 `MODE TREE` 或 `MODE TANK`；
    - `THEME` 或 `THEME <name>`：回复 `THEME <NAME> OK`；
    - 无法识别的参数：回复 `ERROR: …`，状态保持不变。
  - BOOT 键事件：
    - 短按：在圣诞树模式下切到下一套配色，并存进 NVS；
    - 长按：切换模式。
  - `showHelp()` 里补上新命令的说明。
  - 开机横幅改成按芯片输出 `ESP32-S3` 或 `ESP32-C3`。

- [ ] **Step 6: 测试 `test_switch_back_clean`**：在 preview_host 的 `host_main.cpp` 里按"鱼缸 → 圣诞树 3 秒 → 鱼缸"的顺序运行，切回鱼缸后的第 2 帧，树干区域（x 在 110 到 130、y 在 150 到 200 之间）不能残留亮绿色像素（G 大于 150 且 R 小于 80）。

- [ ] **Step 7: Commit** `feat: 鱼缸 / 圣诞树模式切换（串口、BOOT 键、NVS）`

### Task 3: 实机验证

- [ ] **Step 1:** 分别编译 S3（FQBN 和 README 中的一致）和 C3，两者都不能报错。
- [ ] **Step 2:** 刷入 S3 固件，然后用 `verify-flash 0x10000` 校验。
- [ ] **Step 3:** 通过串口依次发送 `MODE TREE`、`THEME ICE`、`THEME PURPLE`、`MODE`，再重启，最后发 `MODE`。
  Expected: 依次得到 `MODE TREE OK`、`THEME ICE OK`、`ERROR…`、`MODE TREE`；重启后仍然是 `MODE TREE`。
- [ ] **Step 4:** 打开 `PERF_LOG`，临时构建一次，确认圣诞树模式下不低于 20 fps，然后关闭 `PERF_LOG`。
- [ ] **Step 5:** 请用户看屏幕确认效果，并试一下 BOOT 键。
- [ ] **Step 6:** 更新 `artifacts/s3/` 和 README，commit，推送到 `jingyu` 远程。推送前先问用户。
