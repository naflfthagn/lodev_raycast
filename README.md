# raycast-engine

一个**零依赖**的 Wolfenstein 3D 式软件渲染引擎：C++17 核心 + 纯标准库 Python 工具链。
它是《射线投射引擎完全手册》（`handbook.md`）的参考实现，并把手册中的
数值测试向量变成了可执行的回归测试。

![corridor](out/01_corridor.png)

---

## 特性

| 模块 | 实现 | 手册对应 |
|---|---|---|
| 逐列 DDA 墙投射 | 整数网格步进、垂直距离、纹理镜像 | 第 1 部分 §5–§7 |
| 地板/天花板投射 | 逐行反投影、`posZ/p`、上下独立计算 | 第 2 部分 §2–§5 |
| 精灵 | 逆相机矩阵、深度排序、1D ZBuffer、黑色键控、缩放/悬浮 | 第 3 部分 §2–§7 |
| 门 | 薄墙 + 状态机 + 纹理随开合滑动 | 第 4 部分 §5 |
| 垂直视角 | pitch（屏幕平移）/ jump（`h·jump/d`） | 第 4 部分 §2 |
| 雾 | 按深度线性混合 | 第 4 部分 §10 |
| 小地图 | 实时俯视叠加层 | — |
| 场景文件 | 文本描述地图 / 门 / 精灵 / 雾 | — |
| 确定性 | 同一输入逐字节可复现 | — |

## 快速开始

```powershell
# 编译（g++ 15.2 测试通过）
cd engine
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc src/main.cpp -o build/raycast.exe
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc tests/golden.cpp -o build/golden.exe

# 跑数值验收测试（1129 条断言）
.\build\golden.exe

# 渲染一张图
.\build\raycast.exe --scene scenes\demo.scene --out out\shot.ppm --pos 9.5,15.4 --yaw -90

# PPM -> PNG（纯标准库）
python tools\ppm2png.py out\shot.ppm out\shot.png

# 动画：96 帧 -> GIF
.\build\raycast.exe --scene scenes\demo.scene --anim out\frames --frames 96 --fps 24 --w 320 --h 240
python tools\make_gif.py --fps 24 out\demo.gif out\frames
```

或者用 `build.ps1`（Windows 默认禁止运行脚本，需要绕过执行策略）：

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

## 玩：交互模式（WASD + 鼠标视角）

双击 **`run_game.cmd`**，或手动：

```powershell
g++ -std=c++17 -O2 -Isrc src/game.cpp -o build/game.exe -lgdi32 -luser32
.\build\game.exe
```

| 操作 | 功能 |
|---|---|
| `W` / `S` | 前进 / 后退 |
| `A` / `D` | 向左 / 向右**平移**（strafe，不是转身） |
| 鼠标 | 水平转身 + 上下看（pitch） |
| 空格 | 开关面前的门 |
| `Shift` | 加速 |
| `M` | 小地图开关 |
| `Esc` | 退出 |

> 靠近门时标题栏会提示 `[Space] open door`；门开合需要约 1.2 秒，开到一定程度才能通过。

实现要点：

- **Win32 窗口 + DIB**：引擎渲染到 `fb`，每帧转 BGRA 后 `SetDIBitsToDevice` 上屏；无 SDL/OpenGL 依赖。
- **鼠标视角**：捕获鼠标并隐藏光标，每帧取相对窗口中心的增量 → `yaw` / `pitch`，然后回中。失焦自动释放。
- **碰撞**：玩家是半径 0.22 的方框，x/y 分轴判定，因此可以贴墙滑动；门在开启到 85% 前仍然阻挡。
- **门**：格内可开合线段，与离线渲染器共用 `engine.hpp` 的同一套求交代码。
- **帧率**：`QueryPerformanceCounter` 计时，上限 120 FPS，标题栏实时显示。

![interactive](out/selftest.png)

## 命令行

```
--scene <file>      场景文件（默认 scenes/demo.scene）
--out <file.ppm>    单帧输出
--w <n> --h <n>     分辨率（默认 640x480）
--pos x,y           相机位置
--yaw <deg>         朝向（0 = +x，90 = +y，-90 = 北）
--pitch <px>        抬头/低头（屏幕像素偏移）
--jump <units>      相机高度（正 = 上升）
--time <s>          门动画时间
--fov <planeLen>    相机平面长度（默认 0.66 ≈ 66.8°）
--minimap           叠加小地图
--bench <n>         基准测试
--anim <dir>        渲染动画帧
--frames <n> --fps <f>
```

## 场景格式

```
size 20 20
map
<20 行 × 20 个整数：0 = 空地，1..8 = 墙纹理编号>
end
door 9 9 h          # 门：x y 朝向（h = 面板沿 x 滑动）
openTime 1.2
sprite 9.5 14.8 0 0.30 -0.80   # 精灵：x y 纹理 缩放 竖直偏移(负=上)
fog 5 18 12 13 20              # 雾：起点 终点 R G B
```

## 目录结构

```
engine/
├─ src/
│  ├─ engine.hpp     核心：Vec2/相机/地图/门/DDA/投影/渲染器/小地图
│  ├─ textures.hpp   程序化纹理（砖/石/木/金属/地板/天花板/灯/桶/柱/箱）
│  ├─ scene_io.hpp   场景文件解析（CLI 与游戏共用）
│  ├─ main.cpp       离线渲染：CLI、基准、动画帧
│  └─ game.cpp       交互模式：Win32 窗口、WASD、鼠标视角、开门
├─ tests/golden.cpp  手册测试向量 + 相机不变量 + 确定性检查
├─ scenes/demo.scene 20×20 走廊-门-大厅 + 东侧房间（两扇门）
├─ tools/
│  ├─ ppm2png.py     PPM→PNG、放大、拼图
│  └─ make_gif.py    GIF89a 编码器（有界字典 LZW + 有序抖动）
├─ run.cmd           一键：编译 + 测试 + 渲染一张图
├─ run_game.cmd      一键：编译并启动交互模式
└─ out/              渲染结果（PNG / GIF）
```

## 验收

`golden.exe` 直接把手册里的手算向量写成断言：

| 来源 | 断言内容 |
|---|---|
| 手册 P1 §12 | 4 组墙投射：`side`、`perpWallDist`、`lineHeight`、`texX`（含 45° 对角与镜像） |
| 手册 P2 §9 | 行距离表（241/360/479 行）、地平线跳过、两组地板采样点与纹素坐标 |
| 手册 P3 §10 | 3 组精灵投影：`b/a`、`screenX`、`size`、中心 `texX`、背后剔除 |
| 不变量 | 360° 旋转后 `|dir|=1`、`dir·plane=0`、`|plane|=0.66` |
| 确定性 | 同一场景渲染两次逐字节相同 |

结果：**1129 条断言全部通过**。

## 性能

`--bench`（旋转相机，单线程，-O2）：

| 分辨率 | 每帧 | FPS |
|---|---|---|
| 320×240 | 0.36 ms | 2769 |
| 640×480 | 1.33 ms | 750 |
| 1280×720 | 4.07 ms | 245 |

## 已知限制

- 无 mipmap：掠射角处纹理会走样（见 `REPORT.md` 的案例分析）。
- 1D ZBuffer：只支持竖直的墙与精灵；精灵倾斜或需要透明墙排序时要换 2D。
- 门只渲染单面面板（没有厚度侧边）。
- 地图墙高恒为 1，不支持台阶/斜墙（属第 4 部分扩展，未实现）。

## 相关文档

- 完整推导与测试向量：[`handbook.md`](handbook.md)
- 设计取舍与实测数据：[`REPORT.md`](REPORT.md)
