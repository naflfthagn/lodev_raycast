# 射线投射引擎完全手册

**从方格墙到门与传送门：一套可复现的规格、公式与参考实现**

> 整理自 Lode Vandevenne 的 *Raycasting* 系列四篇教程（2004–2020），补全了原文省略的推导、隐含的约定、边界条件与验收方法。
> 目标读者：任何需要**一次性读懂并复现**这套渲染技术的人或大模型。
>
> 版本 1.0 · 四个部分 · 附录六篇

---

## 本手册是什么

这四个部分对应四篇原文，但**不是翻译**：每一部分都把"照抄就能跑"当作验收标准，补上了：

- 原文跳过的推导（例如为什么垂直距离恰好等于射线参数）；
- 原文隐含的约定（例如地图下标顺序、旋转方向、镜像规则）；
- 原文没有的**精确数值测试向量**（可用来对拍实现）；
- 症状 → 根因的故障对照表；
- 与相邻部分的接口约定，使四部分能拼成一个引擎。

四部分的关系：

| 部分 | 内容 | 在引擎中的角色 |
|---|---|---|
| 第 1 部分 | 墙 | 核心：逐列 DDA + 投影 + 纹理 |
| 第 2 部分 | 地板与天花板 | 水平面：逐行反投影 |
| 第 3 部分 | 精灵 | 点状物体：逆矩阵投影 + 深度排序 |
| 第 4 部分 | 扩展 | 视角、薄墙、门、透明、雾、传送门…… |

前三部分各有一个**可直接编译**的完整程序（输出 PPM），第四部分给出的是**可实现的规格**（原文本身没有代码和公式）。

---

## 怎么读

**路线 A：从零实现一个可走的引擎**
第 1 部分 §0 → §7 打地基 → §10 伪代码 → §11 完整代码 → §12 测试向量验收 → 第 2 部分（地板）→ 第 3 部分（精灵）→ 第 4 部分 §2（视角）。

**路线 B：查公式**
直接看附录 C（公式总表），每个公式都标注了出处章节。

**路线 C：移植或排错**
每部分末尾都有"故障对照表"；附录 D 是合并后的实现检查清单。

**路线 D：教学 / 快速理解**
第 1 部分 §0（一页速记）+ §1（边界）+ §6.2（核心恒等式）约 15 分钟可读完，足以讲清整件事。

---

## 全书目录

> 编号在每部分内从 0 重新开始；交叉引用一律写作"第 N 部分 §X"。
> §0 是各部分的"一页速记"，可单独阅读。

### 第 1 部分　墙（Raycasting I）

```
0  一页速记（墙）
1  这是什么技术，边界在哪
2  世界模型与坐标约定
3  相机模型：dir 与 plane
4  每列一条射线
5  网格遍历：DDA
6  垂直距离与墙高
7  纹理映射
8  明暗与着色
9  主循环、输入、碰撞
10 完整伪代码
11 参考实现（C++，无外部依赖，输出 PPM）
12 验收测试向量
13 移植清单与故障对照表
14 参数速查
15 性能
16 衔接：地板与天花板
17 衔接：精灵
```

### 第 2 部分　地板与天花板（Raycasting II）

```
0  一页速记（地板）
1  问题定义与边界
2  行深度公式
3  逐行遍历
4  纹素坐标与格子
5  天花板
6  与墙的合成顺序
7  完整伪代码
8  参考实现（C++）
9  验收测试
10 性能与画质
11 备选方案：垂直版本
12 故障对照表
13 参数速查
14 与第 1 部分的对照
```

### 第 3 部分　精灵（Raycasting III）

```
0  一页速记（精灵）
1  边界与前提
2  相机空间：逆矩阵
3  屏幕位置与尺寸
4  深度与排序
5  逐条纹采样
6  遮挡：1D ZBuffer
7  透明与混合
8  完整伪代码
9  参考实现（C++）
10 验收测试向量
11 缩放、贴地、悬浮
12 定向精灵（8 向）
13 故障对照表
14 参数速查
15 出处与延伸
```

### 第 4 部分　扩展（Raycasting IV）

```
0  一页速记（扩展）
1  总览与建议实现顺序
2  垂直视角与位置：pitch / jump / roll
3  定向精灵（8 向）
4  薄墙
5  门
6  秘密推墙
7  其他墙形
8  透明墙与 Z-Buffer
9  动画纹理
10 雾
11 敌人
12 武器
13 传送门与镜子
14 碰撞检测
15 从 Raycasting 到 Raytracing
16 跨特性陷阱表
17 出处
```

### 附录

```
A  交叉索引（主题 → 位置）
B  统一术语表
C  公式总表
D  实现检查清单
E  对原教程的增补汇总
F  出处、许可与版本
```

---

## 记号与约定

全书共用一套符号。第一次出现在某部分时可能有局部说明，但含义始终如下：

| 记号 | 含义 | 单位/范围 | 首次出现 |
|---|---|---|---|
| `pos = (posX, posY)` | 相机/玩家位置 | 格 | 第 1 部分 §2.3 |
| `dir = (dirX, dirY)` | 视线方向，**单位向量** | — | 第 1 部分 §3.2 |
| `plane = (planeX, planeY)` | 相机平面（半宽向量），**⊥ dir** | — | 第 1 部分 §3.2 |
| `u` / `cameraX` | 屏幕列在相机平面上的参数 | [−1, 1] | 第 1 部分 §3.2 |
| `r = (rayDirX, rayDirY)` | 该列射线方向，**不归一化** | — | 第 1 部分 §4 |
| `t` | 射线参数；因 `dir·r = 1`，**t 即垂直距离** | 格 | 第 1 部分 §6.2 |
| `d` / `perpWallDist` | 墙的垂直距离 | 格 | 第 1 部分 §6 |
| `a` / `transformY` | 精灵的深度 | 格 | 第 3 部分 §2 |
| `b` / `transformX` | 精灵的横向偏移 | 格·深度 | 第 3 部分 §2 |
| `f_y` | 垂直焦距，取 `h` | 像素 | 第 1 部分 §6.3 |
| `h`, `w` | 屏幕高、宽 | 像素 | 第 1 部分 §1 |
| `p` | 行相对地平线的偏移 | 像素 | 第 2 部分 §2 |
| `pitch`, `jump` | 俯仰屏幕偏移、相机高度变化 | 像素 / 格 | 第 4 部分 §2 |
| `map[x][y]` | 地图格（**第一个下标是 x**） | 整数 | 第 1 部分 §2.1 |
| `texW`, `texH` | 纹理尺寸（通常 2 的幂） | 纹素 | 第 1 部分 §7 |
| `texX`, `texY` | 纹素坐标 | [0, texW/H) | 第 1 部分 §7 |
| `ZBuffer[x]` | 每列墙深度（1D 深度缓冲） | 格 | 第 3 部分 §6 |

**三条贯穿全书的不变量**：

1. `|dir| = 1`，`|plane| = 常数`，`dir · plane = 0`；
2. `dir · r = 1` ⟹ 射线参数即垂直距离（第 1 部分 §6.2）；
3. 世界坐标的 y 轴**向下**（与地图编辑器一致）。

> 颜色一律打包为 `0x00RRGGBB` 的 32 位整数。

---

# 第 1 部分　墙（Raycasting I）

> 本部分对应原文 *Raycasting*（lodev.org/cgtutor/raycasting.html，2004–2020）。它是全书的地基：坐标约定、相机模型、DDA、投影与纹理都在这里定下，后三部分只做增量。

## 0. 一页速记（只读这一段也能写出来）

输入：一个 `MX × MY` 的整型网格地图（0 = 可通行，>0 = 墙，值即纹理编号）、玩家位置 `pos`、朝向 `dir`、相机平面 `plane`、屏幕 `w × h`、若干 `texWidth × texHeight` 纹理。

输出：`w × h` 像素缓冲。**对屏幕每一列 `x` 只做一次二维计算**，把结果画成一条竖线。

```
对每个屏幕列 x:
    u        = 2*x/w - 1                 # 相机平面上的归一化横坐标，[-1, 1]
    r        = dir + plane * u           # 该列射线方向（不需要归一化）
    (mapX,mapY, side, t) = DDA(pos, r)   # 沿 r 走格子，找到第一个墙格
    d        = t                         # 垂直距离（不是欧氏距离！）
    lineH    = h / d                     # 墙的屏幕高度（世界墙高 = 1）
    y0       = max(0, h/2 - lineH/2)     # 墙顶，裁剪到屏幕内
    y1       = min(h, h/2 + lineH/2)     # 墙底，右开区间
    texX     = 命中点在墙面上的横向位置 → 纹理列（含镜像规则）
    对 y in [y0, y1):
        texY = 沿竖直方向线性采样的纹理行
        buffer[y][x] = tex[texNum][texY][texX]（side==1 时减半亮度）
```

必须记住的 6 个等式：

| 量 | 公式 | 说明 |
|---|---|---|
| 射线方向 | `r = dir + plane·(2x/w − 1)` | `dir` 单位长，`plane ⊥ dir` |
| 水平步长 | `Δx = 1/\|r.x\|`，`Δy = 1/\|r.y\|` | 是射线参数增量，不是欧氏长度 |
| 垂直距离 | `d = sideDist − Δ`（命中后） | 等价于命中处的射线参数 `t` |
| 墙高 | `lineH = h / d` | 焦距取 `h`，墙高 1 世界单位 |
| 纹理列 | `texX = fract(墙坐标) · texWidth` | 再按朝向做镜像 |
| 纹理行步长 | `step = texHeight / lineH` | 每屏幕像素前进的纹素 |

---

## 1. 这是什么技术，边界在哪

**一句话**：在二维方格地图上，从玩家位置向屏幕每一列发射一条射线，用网格遍历求出它撞到的第一堵墙，再按距离把墙画成一条竖直的、高度成反比的条纹。三维感完全来自"近大远小"，几何计算全部是二维的。

### 1.1 它能做什么

- 轴对齐、等高的墙面，正交网格地图
- 带纹理的墙（逐列采样）
- 每帧只需要 `w` 次射线求交，而不是 `w×h` 次
- 在 1992 年的 286 上实时运行；今天可在任何语言的几十行代码里跑满 60 FPS

### 1.2 它不能做什么（这些限制就是 Wolfenstein 3D 的样子）

| 限制 | 后果 |
|---|---|
| 所有墙高相同、格子等宽 | 没有台阶、没有高低差、不能跳、不能低头抬头 |
| 墙永远是竖直面，且与网格轴对齐 | 没有斜墙、没有曲面墙 |
| 相机水平、只有 yaw 一个旋转自由度 | 没有 pitch/roll，地平线永远在屏幕中央 |
| 墙是不透明的实心格 | 没有透明墙、没有门框厚度 |
| 只有一张 2D 网格 | 没有房间上下叠层（Doom 的 sector 才能做到） |

> 术语区分：**raycasting**（本手册）≠ **raytracing**（光线追踪）。前者是"每列一条 2D 射线 + 列高投影"的近似；后者是真正的三维求交 + 全局光照。名字像，原理和代价完全不同。

### 1.3 与"光线投射体渲染"的关系

同一个词在医学成像、体素渲染里也指"沿视线步进采样体数据"，与本手册无关。这里特指 **Wolfenstein 3D 式的网格 raycasting**。

---

## 2. 世界模型与坐标约定

### 2.1 地图

```c
int worldMap[mapWidth][mapHeight];   // 注意下标顺序：worldMap[mapX][mapY]
```

- 格子边长恒为 **1 个世界单位**；格子 `(i, j)` 覆盖 `x ∈ [i, i+1)`、`y ∈ [j, j+1)`。
- 值 `0` = 空；值 `k > 0` = 墙，使用纹理 `k−1`（因为纹理 0 要能用上）。
- 教程用 24×24 的内嵌地图，实际项目从文件加载。

> ⚠️ **下标顺序陷阱**：原文声明为 `worldMap[mapWidth][mapHeight]` 并用 `worldMap[mapX][mapY]` 访问，即**第一个下标是 x**。这不等同于常见的 `map[y][x]` 行主序。若你的语言/引擎用 `map[y][x]`，要么统一改索引，要么把地图转置——否则整个关卡会沿对角线镜像，而且因为地图多半不是对称的，你会得到"看起来能跑但布局不对"的诡异结果。

### 2.2 轴向

采用**屏幕习惯**：`x` 向右增大，`y` **向下**增大（地图编辑器的俯视图习惯）。

这一条决定了后面所有符号：旋转方向、"左右"键的正负号、纹理镜像规则，全部依赖它。若你改用数学惯例（`y` 向上），需要翻转所有角度符号，见 §3.4。

### 2.3 玩家状态

| 变量 | 类型 | 含义 |
|---|---|---|
| `posX, posY` | float | 玩家位置，单位 = 格子边长 |
| `dirX, dirY` | float | 视线方向，**单位向量** |
| `planeX, planeY` | float | 相机平面（半宽向量），**垂直于 dir** |
| `moveSpeed` | float | 每帧位移 = `frameTime * 5.0`（格/秒） |
| `rotSpeed` | float | 每帧转角 = `frameTime * 3.0`（弧度/秒） |

初始值（教程）：`pos = (22, 12)`（无贴图版）或 `(22, 11.5)`（贴图版）、`dir = (−1, 0)`、`plane = (0, 0.66)`。

---

## 3. 相机模型：dir 与 plane

### 3.1 为什么不用角度

用 `(pos, angle, fov)` 表示相机时，每列射线都要算一次 `angle + offset` 的三角函数。用**两个向量**表示相机则完全避开三角函数：所有列共用同一组 `dir`/`plane`，每列只做一次向量加法和一次标量乘。

### 3.2 定义

- `dir`：从眼睛指向屏幕中心的方向。长度只影响缩放，`|dir| = 1` 时最方便（下文默认）。
- `plane`：**屏幕右边缘相对屏幕中心的方向向量**。它垂直于 `dir`，长度决定水平视野。

屏幕坐标 `x ∈ [0, w)` 映射到相机平面上的参数：

```
u = 2x/w − 1        u ∈ [−1, +1)，左边缘 −1，中心 0，右边缘 ≈ +1
r = dir + plane·u   该列射线的方向（不必归一化）
```

几何图像：`pos` 是眼睛，`pos + dir` 是屏幕中心点，`pos + dir ± plane` 是屏幕左右边缘点；`r` 是从 `pos` 穿过屏幕第 `x` 列的那条射线。

俯视图（`u` 为屏幕列参数，从 −1 到 +1）：

```
        左边缘                屏幕中心                右边缘
   pos+dir−plane            pos+dir             pos+dir+plane
         ●─────────────────────●─────────────────────●
          \                   / \                   /
           \                 /   \                 /
            \               /     \               /
             \             /       \             /
              \           /         \           /
               \         /           \         /
                \       /             \       /
                 \     /               \     /
                  \   /                 \   /
                    ● pos  (眼睛)
          射线方向 r = dir + plane·u    （u = 2x/w − 1）
```

### 3.3 视野角 FOV

左右两条边缘射线的夹角，就是水平 FOV：

```
FOV = 2·atan( |plane| / |dir| )
```

| `plane` 与 `dir` 的长度比 | FOV | 效果 |
|---|---|---|
| 0.5 | 53.1° | 长焦、压缩感强 |
| **0.66** | **66.8°** | 教程默认，FPS 常用 |
| 1.0 | 90° | 经典宽视野 |
| 1.73 | 120° | 鱼眼感开始明显 |

> 原文说"0.66 对应 66°"，是取整说法；精确值是 **66.85°**（`2·atan(0.66)`）。

**像素纵横比**：屏幕水平焦距 `f_x = (w/2)/|plane|`（像素/世界单位），垂直焦距 `f_y = h`（见 §6.3）。要让像素是正方形，需 `f_x = f_y`，即

```
|plane| = w / (2h)          # 640×480 → 0.6667
```

这正是 640×480 下取 0.66 的原因。换分辨率时若沿用 0.66，画面会轻微横向拉伸（640×480 下只有 1%，可忽略；640×240 下就明显了）。

### 3.4 旋转

旋转相机 = 同时旋转 `dir` 和 `plane`（两者是刚体）：

```
R(a) = [ cos a, −sin a ]
       [ sin a,  cos a ]

dir'   = R(a)·dir
plane' = R(a)·plane
```

代码（注意必须用**旧值**算新值，所以先存 `oldDirX` / `oldPlaneX`）：

```c
double oldDirX = dirX;
dirX = dirX*cos(a) - dirY*sin(a);
dirY = oldDirX*sin(a) + dirY*cos(a);
double oldPlaneX = planeX;
planeX = planeX*cos(a) - planeY*sin(a);
planeY = oldPlaneX*sin(a) + planeY*cos(a);
```

符号约定（`y` 向下）：**右转用 `a = −rotSpeed`，左转用 `a = +rotSpeed`**。验证：`dir=(−1,0)`、`plane=(0,0.66)` 右转 90° 后得 `dir=(0,1)`、`plane=(0.66,0)`，仍满足 `dir⊥plane`、长度不变。

若你要改成 `y` 向上的数学坐标系，把两处 `a` 的符号互换即可，其余公式不变。

### 3.5 必须始终成立的不变量

1. `|dir| = 1`
2. `|plane| = 常数`（通常 0.66）
3. `dir · plane = 0`

旋转矩阵同时作用于两者，因此这三条自动保持。**任何一条被破坏，画面就会出现剪切/拉伸**——这正是"只旋转了 dir 忘了 plane"时的典型症状（世界像被斜着拉扯）。若故意让 `plane` 不垂直，得到的是一幅"斜投影"画面（原文演示过，像世界被推歪）。

---

## 4. 每列一条射线

```c
for (int x = 0; x < w; x++) {
    double cameraX = 2.0 * x / w - 1.0;
    double rayDirX = dirX + planeX * cameraX;
    double rayDirY = dirY + planeY * cameraX;
    ...
}
```

要点：

- **每条射线的起点都是 `pos`**，方向不同。
- 射线方向**不做归一化**。归一化会多一次 `sqrt`，而 DDA 只需要方向的比值；由此带来的"距离缩放"问题由 §6 的 `perpWallDist` 自然吸收。
- `cameraX` 用像素左边界；若要更精确，用 `2*(x+0.5)/w − 1`（差半像素，视觉上无感）。

---

## 5. 网格遍历：DDA

### 5.1 为什么不能用"固定步长前进"

朴素做法是每步沿射线前进固定距离 `ε`，检查落点是否在墙里。问题是：**墙是零厚度的格子边界集合，固定步长可能整步跨过一格**（尤其当 `ε` 接近或大于 1，或射线几乎平行于墙时），于是穿墙而过。把 `ε` 减半只能降低概率，永远无法消除；`ε → 0` 则计算量爆炸。

### 5.2 正确做法：只在"格子边界"上停

把射线参数化为

```
P(t) = pos + t·r
```

格子边界出现在 `x = 整数` 和 `y = 整数` 处。射线每穿过一条边界，就必然进入相邻格子。于是算法变成：

- 维护"下一次穿过 x 边界"和"下一次穿过 y 边界"的 `t` 值；
- 每步取**较小的那个**，跨过去，并把该方向的下一次边界推后一个固定增量；
- 检查新格子是不是墙。

这样**每一步都恰好跨过一条边界，一个格子都不会被跳过**，步数等于射线穿过的格子数（最坏 `O(MX + MY)`），与格子大小无关。这就是 DDA（Digital Differential Analyzer）。

### 5.3 增量推导

设射线方向 `r = (rx, ry)`，`t` 为参数。

- 从当前点到**下一条 x = 整数**的边界：在 `t` 上需要走 `Δx = 1/|rx|`。
  因为 `x(t+Δx) − x(t) = rx·Δx = ±1`。
- 同理 `Δy = 1/|ry|`。

注意 `Δx`、`Δy` 是**参数 `t` 的增量**，不是欧氏距离。欧氏长度还要乘 `|r|`：

```
euclid = t · |r|,    |r| = sqrt(rx² + ry²)
```

原文给出的两个"更复杂"的公式

```
Δx = sqrt(1 + ry²/rx²) = |r| / |rx|
Δy = sqrt(1 + rx²/ry²) = |r| / |ry|
```

正是"参数增量 × |r|"，即真正的欧氏长度。**但用哪个都行**：DDA 只在比较 `sideDistX < sideDistY` 时用到它们，同乘一个正常数 `|r|` 不改变比较结果。教程因此省掉了 `|r|`，直接用 `1/|r.x|`。本书沿用这个简化版。

> 这也解释了 §6 里那个漂亮的结论：因为 `Δ` 被"缩放"了，`sideDist` 的数值恰好等于"沿 `dir` 方向的深度"。

### 5.4 初始化

```c
int mapX = (int)posX, mapY = (int)posY;

double deltaDistX = (rayDirX == 0) ? 1e30 : fabs(1 / rayDirX);
double deltaDistY = (rayDirY == 0) ? 1e30 : fabs(1 / rayDirY);

int stepX, stepY;
double sideDistX, sideDistY;

if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
else             { stepX = +1; sideDistX = (mapX + 1.0 - posX) * deltaDistX; }
if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
else             { stepY = +1; sideDistY = (mapY + 1.0 - posY) * deltaDistY; }
```

- `stepX/stepY ∈ {−1, +1}`：射线往哪个方向跨格子。
- `sideDistX` 的初值 = "从 `pos` 到第一条 x 边界"的那段参数距离。向下取整时用 `posX − mapX`，向上时用 `mapX + 1 − posX`，再乘 `Δx`。
- `rayDirX == 0` 时 `1/0 = ∞`。C/C++/Java/JS 的 IEEE-754 会得到 `Infinity`，参与比较没问题；**Python 会抛 `ZeroDivisionError`**，必须显式处理（用 `float('inf')` 或 `1e30`）。

### 5.5 主循环

```c
int hit = 0, side;
while (!hit) {
    if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
    else                       { sideDistY += deltaDistY; mapY += stepY; side = 1; }
    if (worldMap[mapX][mapY] > 0) hit = 1;
}
```

- `side = 0`：跨过的是 x 方向的边界，即命中一堵**竖直的墙**（法线沿 x 轴，East/West 面）。
- `side = 1`：跨过 y 边界，命中**水平的墙**（North/South 面，法线沿 y 轴）。
- 平局（`sideDistX == sideDistY`，即射线正好穿过网格角点）时走 `else` 分支（y 优先）。此时几何上确实命中角点，两种结果都"对"，只可能在 `texX` 上有 1 个纹素的差别。

### 5.6 边界条件（原文没有，但你必须加）

教程地图四周是封闭的墙，所以循环一定会终止。**真实项目里地图可能有开口**，射线会跑到数组外面。稳妥写法：

```c
while (!hit) {
    if (sideDistX < sideDistY) { ... mapX += stepX; side = 0; }
    else                       { ... mapY += stepY; side = 1; }

    if (mapX < 0 || mapX >= mapWidth || mapY < 0 || mapY >= mapHeight) {
        hit = 1;                 // 视为命中一堵"无限远的墙"
        // 可选：用天空色填充该列，或直接跳过绘制
    } else if (worldMap[mapX][mapY] > 0) {
        hit = 1;
    }
}
```

另外建议加一个最大步数保险（`MX + MY + 2` 已足够），防止浮点异常导致死循环。

---

## 6. 垂直距离与墙高

### 6.1 为什么不能用欧氏距离：鱼眼

如果直接用 `|P_hit − pos|` 作为距离，那么**视线边缘的墙会被算得更远**（斜着量），于是画得更矮。结果是一堵正对玩家的直墙，在屏幕上变成一条**中间高、两端低的弧线**——这就是鱼眼（fisheye）。

正确做法是取**命中点到相机平面的垂直距离**，也就是把命中点投影到视线方向上：

```
d = (P_hit − pos) · dir / |dir|
```

这样一堵正对相机的墙，所有列的 `d` 完全相同，画出来就是一条水平直线。玩家旋转时，墙面在屏幕上变成斜线，但**仍然是直线**——因为三维空间中的直线投影到平面后仍是直线，这是投影的固有性质，不需要额外处理。

> 注意原文的措辞：这里不是"先算欧氏距离再乘 cos 修正"，而是**从一开始就只算垂直距离**。没有额外的修正步骤。

### 6.2 关键恒等式：`d = t_hit`

这一步是整个算法最漂亮的地方，也是很多实现出错的地方。

```
r = dir + plane·u,   |dir| = 1,   dir·plane = 0
⟹ dir·r = |dir|² + u·(dir·plane) = 1
```

而 `P(t) = pos + t·r`，所以它在 `dir` 方向上的深度就是

```
(P(t) − pos)·dir = t·(r·dir) = t·1 = t
```

即：**射线参数 `t` 本身就等于垂直距离**。

而 DDA 的每一步恰好把 `sideDist` 推进一个 `Δ`，命中时 `sideDist` 指向的是"墙**后面**那条边界"，所以要回退一格：

```c
if (side == 0) perpWallDist = sideDistX - deltaDistX;
else           perpWallDist = sideDistY - deltaDistY;
```

这样得到的 `perpWallDist` 就是命中处的 `t`，也就是垂直距离。**不需要知道命中点的精确坐标**，也不需要 `sqrt`。

> 等价性证明（给怀疑者）：`sideDist` 在每次跨边界后等于"下一条边界"的 `t`。跨过第 k 条边界时，`sideDist` 从 `t_k` 变成 `t_k + Δ`，而实际命中位置是 `t_k`。减回 `Δ` 即得 `t_hit`。∎

### 6.3 屏幕高度

世界坐标中墙从 `y = 0`（地面）到 `y = 1`（天花板），眼睛在 `y = 0.5`。透视投影：

```
y_screen = h/2 − f_y · (Y_world − 0.5) / d
```

取 `f_y = h`（教程的隐含选择），则墙顶 `Y=1` 与墙底 `Y=0` 分别投影到 `h/2 ∓ h/(2d)`，于是

```
lineHeight = h / d
drawStart  = h/2 − lineHeight/2
drawEnd    = h/2 + lineHeight/2
```

- `d = 1`（一格外）时 `lineHeight = h`，正好铺满屏幕。
- `d = 2` 时半高，符合"近大远小"。
- 想做出"更高的墙"，把 `h` 换成 `2h` 即可（等价于调大 `f_y`）。

**裁剪**：`drawStart < 0` 时置 0，`drawEnd > h` 时置 `h`（按右开区间 `[drawStart, drawEnd)` 使用）。裁剪只影响"画哪些行"，不影响纹理坐标——纹理起始位置要用**裁剪后**的 `drawStart` 反算（见 §7.4，这是最容易错的一步）。

---

## 7. 纹理映射

### 7.1 选纹理

```c
int texNum = worldMap[mapX][mapY] - 1;
```

`map` 值为 `k` 时用纹理 `k−1`，因为 `0` 表示空地，而纹理数组从 0 开始。

### 7.2 命中点在墙面上的横坐标

命中点 = `pos + d·r`（因为 `t_hit = d`）。取"沿墙走"的那个坐标：

```c
double wallX;
if (side == 0) wallX = posY + perpWallDist * rayDirY;  // 命中竖直墙 → 看 y
else           wallX = posX + perpWallDist * rayDirX;  // 命中水平墙 → 看 x
wallX -= floor(wallX);                                  // 取小数部分 ∈ [0,1)
```

> 变量名叫 `wallX`，但当 `side==1` 时它其实是**世界坐标的 y**。它始终是"纹理的横坐标"，别被名字骗了。

### 7.3 纹理列与镜像

```c
int texX = (int)(wallX * texWidth);       // ∈ [0, texWidth-1]
if (side == 0 && rayDirX > 0) texX = texWidth - texX - 1;
if (side == 1 && rayDirY < 0) texX = texWidth - texX - 1;
```

镜像规则来自"同一堵墙从两侧看都要正着"：

| `side` | 射线方向 | 命中的是墙的哪一面 | 是否翻转 |
|---|---|---|---|
| 0（竖直墙） | `rayDirX > 0` | 墙的 −x 面（西面） | **翻转** |
| 0（竖直墙） | `rayDirX < 0` | 墙的 +x 面（东面） | 不翻转 |
| 1（水平墙） | `rayDirY > 0` | 墙的 −y 面（北面） | 不翻转 |
| 1（水平墙） | `rayDirY < 0` | 墙的 +y 面（南面） | **翻转** |

不翻转也能跑，但墙上的字/图案会在一半的面上镜像。

### 7.4 竖直方向的仿射采样

同一列内 `texX` 固定，只有 `texY` 在变。屏幕每往下一像素，纹理坐标前进 `texHeight/lineHeight`：

```c
double step   = (double)texHeight / lineHeight;
double texPos = (drawStart - h/2 + lineHeight/2) * step;

for (int y = drawStart; y < drawEnd; y++) {
    int texY = (int)texPos & (texHeight - 1);
    texPos += step;
    ...
}
```

**`texPos` 初值的来历**：墙顶在屏幕上的理论位置是 `h/2 − lineHeight/2`。若没有裁剪，`drawStart` 就等于它，初值为 0；一旦顶部被裁剪到 0，说明墙的上半部分在屏幕外，采样要**跳过**对应的一段纹理，跳过的量是 `(0 − (h/2 − lineHeight/2)) · step = (drawStart − h/2 + lineHeight/2) · step`。这就是上面那行代码。

> ⚠️ **顺序陷阱**：必须**先**把 `drawStart` 裁剪到 ≥ 0，**再**算 `texPos`。反过来会得到"墙贴脸时纹理错位/拉伸"的经典 bug。

**掩码 `& (texHeight − 1)`**：仅当 `texHeight` 是 2 的幂时等价于取模，作用是把浮点误差导致的 `texHeight` 轻微越界折回。若纹理高度不是 2 的幂，改用 `((texY % texHeight) + texHeight) % texHeight`。

### 7.5 为什么仿射插值是"正确"的

一般三维渲染里，纹理坐标必须做透视校正（每像素一次除法），否则近处纹理会被拉歪。但这里：

- 墙是**严格竖直**的平面，且相机水平；
- 同一条竖直条纹上，墙面上任意点到相机的**深度 `d` 相同**。

透视校正的除法因子在同一列内是常数，因此线性插值恰好等于精确解。**仿射映射在这里不是近似，而是精确的**。地板/天花板同理（第 2 部分 §3.2），因为它们也是水平面且深度沿扫描线恒定。

### 7.6 循环边界

原文的纹理循环是 `y < drawEnd`（**右开区间**），而未贴图版本的 `verLine(x, drawStart, drawEnd, color)` 是**闭区间**。这意味着贴图版本永远不会画 `y = h−1` 这一行——墙铺满全屏时底部会有一条 1 像素的黑线。自己实现时统一成 `[drawStart, drawEnd)` 即可，或把 `drawEnd` 加 1。

---

## 8. 明暗与着色

### 8.1 侧面变暗

只用一个纹理、不做光照，画面会"平"得看不出转角。教程的处理：命中 y 侧（`side == 1`）时把颜色整体减半。

```c
if (side == 1) color = (color >> 1) & 8355711;   // 0x7F7F7F
```

`8355711 = 0x7F7F7F`。直接 `>>1` 会让低字节的最低位窜进高字节的最高位，所以要 `& 0x7F7F7F` 把每个字节的最高位清零。结果：R、G、B 各自 `>>1`，等价于各通道除以 2 并向下取整。

### 8.2 颜色打包

纹理与缓冲都是 `0x00RRGGBB` 的 32 位整数：

```
color = (R << 16) | (G << 8) | B
R = (color >> 16) & 0xFF
G = (color >>  8) & 0xFF
B = (color      ) & 0xFF
```

教程的纹理生成代码用 `65536*k` 表示红色分量、`256*k` 表示绿色分量（例如 `65536*254` 是纯红、`256*xorcolor` 被注释为 "xor green"），也就是标准的 `0x00RRGGBB`。**移植时最容易出的错是通道顺序与显示 API 不一致**（有的 API 要 `0xAARRGGBB`，有的要 BGR），结果整张图偏蓝/偏红。

---

## 9. 主循环、输入、碰撞

### 9.1 帧循环

```
while (running):
    t0 = now()
    render_frame()
    present(buffer)
    clear(buffer)                 # 地板/天花板置黑
    frameTime = now() - t0        # 秒
    handle_input(frameTime)
```

### 9.2 帧率无关的速度

```c
double moveSpeed = frameTime * 5.0;   // 5 格/秒
double rotSpeed  = frameTime * 3.0;   // 3 弧度/秒
```

所有移动/旋转都乘 `frameTime`，这样在 30 FPS 和 144 FPS 下速度一致。

### 9.3 移动与碰撞

```c
// 前进
if (keyDown(UP)) {
    if (worldMap[(int)(posX + dirX*moveSpeed)][(int)posY] == 0) posX += dirX*moveSpeed;
    if (worldMap[(int)posX][(int)(posY + dirY*moveSpeed)] == 0) posY += dirY*moveSpeed;
}
```

要点：

- **x、y 分开判定**，这样贴着墙走时会沿墙"滑动"，而不是被完全卡死。
- 只检查一个点，没有玩家半径。想要"撞墙感"更好，检查 `pos ± dir*radius` 或玩家周围 4 个角（更彻底的做法见第 4 部分 §14）。
- `(int)` 是**向零截断**，只在坐标为正时等于 `floor`。若地图允许负坐标，改用 `floor`。
- 后退用 `−dir`；左右平移（strafe）用 `±plane`（记得先归一化 `plane`，否则平移速度会随 FOV 变化）。

---

## 10. 完整伪代码

语言无关，可直接照抄。`floor` 表示向下取整，`INF` 表示无穷大。

下标约定：伪代码沿用原文的 `map[mapX][mapY]`。若你的地图是常见的 `map[y][x]` 行主序，把这两处下标对调即可（但全篇要统一，别只改一半）。

```
function renderFrame(map, tex, pos, dir, plane, w, h):
    buffer = 全 0 的 w×h 数组

    for x in 0 .. w-1:
        # ---- 1. 相机与射线 ----
        u  = 2*x/w - 1
        rx = dir.x + plane.x * u
        ry = dir.y + plane.y * u

        # ---- 2. DDA 初始化 ----
        mapX = floor(pos.x);  mapY = floor(pos.y)
        dx = (rx == 0) ? INF : abs(1 / rx)
        dy = (ry == 0) ? INF : abs(1 / ry)

        if rx < 0: stepX = -1; sx = (pos.x - mapX) * dx
        else:      stepX = +1; sx = (mapX + 1 - pos.x) * dx
        if ry < 0: stepY = -1; sy = (pos.y - mapY) * dy
        else:      stepY = +1; sy = (mapY + 1 - pos.y) * dy

        # ---- 3. 步进 ----
        hit = false
        while not hit:
            if sx < sy: sx += dx; mapX += stepX; side = 0
            else:       sy += dy; mapY += stepY; side = 1

            if outOfBounds(mapX, mapY): hit = true; tile = BOUNDARY_TILE
            elif map[mapX][mapY] > 0:   hit = true; tile = map[mapX][mapY]

        # ---- 4. 距离与投影 ----
        d = (side == 0) ? (sx - dx) : (sy - dy)
        d = max(d, EPS)                       # 防止除零
        lineH = floor(h / d)
        y0 = max(0, h/2 - lineH/2)            # 裁剪顶部
        y1 = min(h, h/2 + lineH/2)            # 裁剪底部（右开区间）

        # ---- 5. 纹理横坐标 ----
        wallX = (side == 0) ? pos.y + d*ry : pos.x + d*rx
        wallX = wallX - floor(wallX)
        texX  = floor(wallX * texWidth)
        if side == 0 and rx > 0: texX = texWidth  - texX - 1
        if side == 1 and ry < 0: texX = texWidth  - texX - 1

        # ---- 6. 逐像素竖直采样 ----
        num   = tile - 1
        step  = texHeight / lineH
        tpos  = (y0 - h/2 + lineH/2) * step

        for y in y0 .. y1-1:
            texY = floor(tpos) mod texHeight
            tpos += step
            c = tex[num][texY][texX]
            if side == 1: c = darken(c)        # (c >> 1) & 0x7F7F7F
            buffer[y][x] = c

    return buffer
```

伪代码与原文的差异（都是修正，不是改写）：

1. 加了越界保护（§5.6）与 `d` 的下限，避免开放地图/贴脸时崩溃。
2. 用 `floor` 取代 C 的 `(int)`，对负坐标也正确。
3. 纹理 `mod` 用真正的取模，不再依赖 2 的幂。
4. 统一了 `[y0, y1)` 的区间约定。

---

## 11. 参考实现（C++，无外部依赖，输出 PPM）

原文用 SDL + QuickCG 显示。为了让实现**零依赖、可肉眼验证**，下面把它改写成"渲染一帧 → 写 PPM 文件"。核心射线循环与原文逐行对应，只去掉了 SDL 外壳。

```cpp
// raycaster.cpp
// 编译: g++ -O2 -std=c++17 raycaster.cpp -o raycaster
// 运行: ./raycaster  →  生成 raycaster.ppm (P6)
// 查看: 大多数图片查看器可直接打开; 或 magick raycaster.ppm raycaster.png

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

const int screenWidth  = 640;
const int screenHeight = 480;
const int texWidth     = 64;
const int texHeight    = 64;
const int mapWidth     = 24;
const int mapHeight    = 24;

// 注意: 第一个下标是 x (worldMap[mapX][mapY]), 与原文一致。
int worldMap[mapWidth][mapHeight] =
{
  {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,7,7,7,7,7,7,7},
  {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,7},
  {4,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7},
  {4,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7},
  {4,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,7},
  {4,0,4,0,0,0,0,5,5,5,5,5,5,5,5,5,7,7,0,7,7,7,7,7},
  {4,0,5,0,0,0,0,5,0,5,0,5,0,5,0,5,7,0,0,0,7,7,7,1},
  {4,0,6,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,0,0,0,8},
  {4,0,7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,1},
  {4,0,8,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,0,0,0,8},
  {4,0,0,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,7,7,7,1},
  {4,0,0,0,0,0,0,5,5,5,5,0,5,5,5,5,7,7,7,7,7,7,7,1},
  {6,6,6,6,6,6,6,6,6,6,6,0,6,6,6,6,6,6,6,6,6,6,6,6},
  {8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
  {6,6,6,6,6,6,0,6,6,6,6,0,6,6,6,6,6,6,6,6,6,6,6,6},
  {4,4,4,4,4,4,0,4,4,4,6,0,6,2,2,2,2,2,2,2,3,3,3,3},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,0,0,0,6,2,0,0,5,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,2,0,2,2},
  {4,0,6,0,6,0,0,0,0,4,6,0,0,0,0,0,5,0,0,0,0,0,0,2},
  {4,0,0,5,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,2,0,2,2},
  {4,0,6,0,6,0,0,0,0,4,6,0,6,2,0,0,5,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,0,0,0,2},
  {4,4,4,4,4,4,4,4,4,4,1,1,1,2,2,2,2,2,2,3,3,3,3,3}
};

int main()
{
  const double posX = 22.0, posY = 11.5;
  const double dirX = -1.0, dirY = 0.0;
  const double planeX = 0.0, planeY = 0.66;

  std::vector<uint32_t> buffer(screenWidth * screenHeight, 0);

  std::vector<uint32_t> texture[8];
  for (int i = 0; i < 8; ++i) texture[i].resize(texWidth * texHeight);

  // ---------- 生成纹理 (与教程一致) ----------
  for (int x = 0; x < texWidth; ++x)
    for (int y = 0; y < texHeight; ++y)
    {
      int xorcolor = (x * 256 / texWidth) ^ (y * 256 / texHeight);
      int ycolor   = y * 256 / texHeight;
      int xycolor  = y * 128 / texHeight + x * 128 / texWidth;
      texture[0][texWidth * y + x] = 65536u * 254u * (x != y && x != texWidth - y);
      texture[1][texWidth * y + x] = xycolor + 256 * xycolor + 65536 * xycolor;
      texture[2][texWidth * y + x] = 256 * xycolor + 65536 * xycolor;
      texture[3][texWidth * y + x] = xorcolor + 256 * xorcolor + 65536 * xorcolor;
      texture[4][texWidth * y + x] = 256 * xorcolor;
      texture[5][texWidth * y + x] = 65536u * 192u * (x % 16 && y % 16);
      texture[6][texWidth * y + x] = 65536u * ycolor;
      texture[7][texWidth * y + x] = 128 + 256 * 128 + 65536 * 128;
    }

  // ---------- 逐列投射 ----------
  for (int x = 0; x < screenWidth; ++x)
  {
    double cameraX = 2.0 * x / screenWidth - 1.0;
    double rayDirX = dirX + planeX * cameraX;
    double rayDirY = dirY + planeY * cameraX;

    int mapX = (int)posX;
    int mapY = (int)posY;

    // 若某个分量为 0, 用 1e30 代替 Infinity (Python 等语言必须这样处理)
    double deltaDistX = (rayDirX == 0) ? 1e30 : std::fabs(1.0 / rayDirX);
    double deltaDistY = (rayDirY == 0) ? 1e30 : std::fabs(1.0 / rayDirY);

    int stepX, stepY;
    double sideDistX, sideDistY;

    if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
    else             { stepX =  1; sideDistX = (mapX + 1.0 - posX) * deltaDistX; }
    if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
    else             { stepY =  1; sideDistY = (mapY + 1.0 - posY) * deltaDistY; }

    int hit = 0, side = 0;
    while (!hit)
    {
      if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
      else                       { sideDistY += deltaDistY; mapY += stepY; side = 1; }
      if (worldMap[mapX][mapY] > 0) hit = 1;
    }

    double perpWallDist = (side == 0) ? (sideDistX - deltaDistX)
                                      : (sideDistY - deltaDistY);

    int lineHeight = (int)(screenHeight / perpWallDist);

    int drawStart = -lineHeight / 2 + screenHeight / 2;
    if (drawStart < 0) drawStart = 0;
    int drawEnd = lineHeight / 2 + screenHeight / 2;
    if (drawEnd > screenHeight) drawEnd = screenHeight;   // 原文写作 h-1（会少画一行）

    int texNum = worldMap[mapX][mapY] - 1;

    double wallX = (side == 0) ? posY + perpWallDist * rayDirY
                               : posX + perpWallDist * rayDirX;
    wallX -= std::floor(wallX);

    int texX = (int)(wallX * texWidth);
    if (side == 0 && rayDirX > 0) texX = texWidth - texX - 1;
    if (side == 1 && rayDirY < 0) texX = texWidth - texX - 1;

    double step   = 1.0 * texHeight / lineHeight;
    double texPos = (drawStart - screenHeight / 2 + lineHeight / 2) * step;

    for (int y = drawStart; y < drawEnd; ++y)
    {
      int texY = (int)texPos & (texHeight - 1);   // 需要 texHeight 为 2 的幂
      texPos += step;
      uint32_t color = texture[texNum][texHeight * texY + texX];
      if (side == 1) color = (color >> 1) & 8355711;  // 0x7F7F7F
      buffer[y * screenWidth + x] = color;
    }
  }

  // ---------- 输出 PPM ----------
  FILE* f = std::fopen("raycaster.ppm", "wb");
  if (!f) return 1;
  std::fprintf(f, "P6\n%d %d\n255\n", screenWidth, screenHeight);
  for (int y = 0; y < screenHeight; ++y)
    for (int x = 0; x < screenWidth; ++x)
    {
      uint32_t c = buffer[y * screenWidth + x];
      unsigned char rgb[3] = {
        (unsigned char)((c >> 16) & 255),
        (unsigned char)((c >>  8) & 255),
        (unsigned char)( c        & 255)
      };
      std::fwrite(rgb, 1, 3, f);
    }
  std::fclose(f);
  return 0;
}
```

**关于整数除法**：`-lineHeight / 2` 在 C/C++ 里向零截断（`-321/2 == -160`），而数学上的 `floor` 是 `-161`。这个 1 像素差异不影响观感，但做逐像素对比测试时要固定同一套语义。

**关于溢出**：`perpWallDist` 极小时 `(int)(h/perpWallDist)` 会溢出成负数，导致 `drawEnd < 0`。稳健写法是先把 `lineHeight` 夹到 `2*h` 或改用 `int64_t`/浮点 `drawStart`。原文在第二部分有 `if (drawEnd < 0) drawEnd = h;` 的补丁。

---

## 12. 验收测试向量

实现完之后，用下面的"手工可算"用例逐项核对。**这些数值是精确的，不是近似**。

### 12.1 测试地图

5×5，只有外圈是墙（值 1），内部全空：

```
1 1 1 1 1
1 0 0 0 1
1 0 0 0 1
1 0 0 0 1
1 1 1 1 1
```

屏幕 `w = 640`，`h = 480`，纹理 `64×64`。以下都取**屏幕正中那一列** `x = 320`（此时 `u = 0`，`r = dir`）。

### 12.2 期望值

| # | pos | dir | plane | side | perpWallDist | lineHeight | drawStart | drawEnd | texX | texPos₀ |
|---|---|---|---|---|---|---|---|---|---|---|
| A | (2.5, 2.5) | (1, 0) | (0, 0.66) | 0 | **1.5** | **320** | 80 | 400 | **31** | 0 |
| B | (2.5, 2.5) | (0, 1) | (0.66, 0) | 1 | **1.5** | **320** | 80 | 400 | **32** | 0 |
| C | (2.5, 2.5) | (−1, 0) | (0, −0.66) | 0 | **1.5** | **320** | 80 | 400 | **32** | 0 |
| D | (2.5, 2.25) | (0.70711, 0.70711) | (0.70711, −0.70711) | 0 | **2.12132** | **226** | 127 | 353 | **15** | 0 |

### 12.3 逐项解释（也是自查清单）

**A**：`mapX=2`，`r=(1,0)` ⟹ `Δx=1, Δy=1e30`，`sideDistX = (2+1−2.5)·1 = 0.5`。DDA 走两步（`x=3` 空，`x=4` 墙），`sideDistX` 累到 `2.5`，故 `d = 2.5 − 1 = 1.5`。`lineHeight = 480/1.5 = 320`。`wallX = posY + d·ry = 2.5`，小数 `0.5`，`texX = 32`；`side==0 && rayDirX>0` ⟹ 镜像 ⟹ `31`。

**B**：镜像的 y 版本。`wallX = posX + d·rx = 2.5`，`texX = 32`，`side==1 && rayDirY>0` ⟹ 不镜像。

**C**：向 −x 看，`stepX=−1`，`sideDistX = (2.5−2)·1 = 0.5`，走两步到 `x=0`，`d=1.5`。`side==0 && rayDirX<0` ⟹ 不镜像。

**D**：`Δx=Δy=√2≈1.41421`；`sideDistX=(3−2.5)·√2=0.70711`，`sideDistY=(3−2.25)·√2=1.06066`。步序：x(→3) → y(→3) → x(→4，墙)。`d = 3.53553 − 1.41421 = 2.12132`。`lineHeight = int(480/2.12132) = 226`。`wallX = 2.25 + 2.12132×0.70711 = 3.75` ⟹ `texX = 48` ⟹ 镜像 `15`。

### 12.4 更强的性质检查（不依赖具体数字）

1. **无鱼眼**：地图 A 中 `dir=(1,0)`、`plane=(0,0.66)`，因为 `planeX = 0`，**所有列**的 `rayDirX ≡ 1`，所以每一列都应得到 `perpWallDist = 1.5`、`lineHeight = 320`。画出来是一块**上下边缘完全水平**的矩形。若你看到弧形边缘 ⟹ 你用了欧氏距离，或对 `r` 做了归一化。

2. **纹理接缝**：贴着墙（`pos` 距墙 0.05）缓慢横移，相邻列的 `texX` 变化应平滑，不应出现整列错位；墙与墙的接角处允许 1 纹素差。

3. **旋转守恒**：连续旋转 360°，`dir` 与 `plane` 应回到初值（误差 < 1e-9），且始终满足 `dir·plane = 0`、`|dir| = 1`、`|plane| = 0.66`。

4. **水平跨度**：左右边缘射线的夹角必须等于 `2·atan(|plane|/|dir|)`。取 `dir=(1,0)`、`plane=(0,1)`（FOV = 90°），则最左列的射线应在深度 `d` 处横向偏移 `−d`、最右列为 `+d`（即正好 45°）；若明显大于或小于 `d`，说明 `plane` 的长度或 `cameraX` 的映射错了。

5. **对称性**：在 A 的配置下，`x` 与 `w−1−x` 两列的 `perpWallDist` 必须相等（墙对称、`planeX=0`）。

6. **贴脸**：把 `pos` 移到距墙 0.01 处，`lineHeight` 应远超 `h`，且不崩溃、纹理不越界（靠 `drawStart` 裁剪 + 掩码）。

---

## 13. 移植清单与故障对照表

### 13.1 症状 → 根因

| 症状 | 根因 | 修复 |
|---|---|---|
| 墙面呈弧形（中间高两端低） | 用了欧氏距离 | 改用 `sideDist − Δ` 作为距离 |
| 画面像被斜着拉扯/剪切 | 只旋转了 `dir`，没旋转 `plane` | 两者必须一起转 |
| 旋转后墙越来越扁/越来越宽 | 每次旋转只改了一个分量，或用了新值算旧值 | 先存 `oldDirX` / `oldPlaneX` |
| 关卡布局沿对角线镜像 | `worldMap[x][y]` 与 `[y][x]` 混用 | 统一索引顺序 |
| 一半墙面上的纹理是镜像的 | 漏了 `texX` 翻转规则 | 按 §7.3 补两行 |
| 贴脸时纹理严重拉伸/错位 | 先算 `texPos` 后裁剪 `drawStart` | 交换顺序 |
| 墙底部有一条 1 像素黑线 | 原文用 `drawEnd = h−1` 且循环右开 | 用 `[y0, y1)` 且 `y1 = min(h, …)` |
| 远处出现横向条纹/抖动 | 纹理行列用了 `float` 且 `texPos` 累积误差 | 用 `double`，或整数 DDA |
| 纹理整体错乱 | `texWidth`/`texHeight` 不是 2 的幂却用了 `&` 掩码 | 改用取模 |
| 颜色偏蓝/偏红 | RGB 打包顺序与显示 API 不一致 | 统一为 `0xRRGGBB` 并检查通道 |
| 走进空地后崩溃/花屏 | 地图不封闭，`mapX/mapY` 越界 | 加边界检查（§5.6） |
| Python 报 `ZeroDivisionError` | `rayDirX == 0` 时 `1/0` | 用 `float('inf')` / `1e30` |
| Python 里负坐标取整错 | `int()` 向零截断 | 用 `math.floor` |
| 走太快/太慢，且随帧率变 | 没乘 `frameTime` | 所有位移/转角乘 `frameTime` |
| 贴墙时卡死不能滑动 | x、y 合并判定 | 分轴判定（§9.3） |
| 画面上下颠倒 | `texPos` 的符号/`step` 方向反了 | 从墙顶向下递增 |

### 13.2 实现自检清单（Definition of Done）

- [ ] 空地图 + 四周围墙能跑满窗口
- [ ] 正对墙时墙顶/底是水平直线（§12.4-1）
- [ ] 转身 360° 后不变量仍成立（§12.4-3）
- [ ] 四种面（E/W/N/S）纹理都不镜像（§12.2 的 A–D）
- [ ] 贴脸不崩、不越界
- [ ] 斜向看墙时，墙面是直的斜线而不是锯齿弧
- [ ] 帧时间归一化后，不同帧率速度一致
- [ ] 开放地图不越界（若支持）
- [ ] 帧率在目标分辨率下可接受（§15）

---

## 14. 参数速查

| 名称 | 含义 | 教程取值 | 单位/范围 | 约束 |
|---|---|---|---|---|
| `mapWidth`, `mapHeight` | 地图格数 | 24, 24 | 格 | 建议四周封闭 |
| `worldMap[x][y]` | 格子内容 | 0–8 | 整数 | 0 = 空，>0 = 墙 |
| `posX`, `posY` | 玩家位置 | 22, 12 | 格 | 应位于空格内 |
| `dirX`, `dirY` | 视线方向 | −1, 0 | 单位向量 | `dirX²+dirY² = 1` |
| `planeX`, `planeY` | 相机平面半宽向量 | 0, 0.66 | 向量 | `dir·plane = 0`，长度恒定 |
| `cameraX` / `u` | 屏幕列在相机平面上的参数 | — | [−1, 1] | 由 `x` 决定 |
| `deltaDistX/Y` | 跨一条边界的参数增量 | — | >0 | `1/\|r.x\|`，分量为 0 时取 ∞ |
| `sideDistX/Y` | 到下一侧边界的参数距离 | — | ≥0 | 单调递增 |
| `side` | 命中面朝向 | 0 或 1 | 0 = x 侧，1 = y 侧 | 决定亮度与镜像 |
| `perpWallDist` | 垂直距离 | — | >0 | 必须 > 0，否则除零 |
| `lineHeight` | 墙的屏幕高度 | — | 像素 | `h / d`，可能远超 `h` |
| `texNum` | 纹理编号 | — | `tile − 1` | 需在纹理数组范围内 |
| `wallX` | 命中点在墙面上的小数坐标 | — | [0, 1) | 由 `d` 反推 |
| `texX` | 纹理列 | — | [0, texWidth) | 镜像后仍需在范围内 |
| `step` | 每屏幕像素的纹理行增量 | — | >0 | `texHeight / lineHeight` |
| `texPos` | 当前纹理行（浮点） | — | 可越界 | 掩码/取模回到范围 |
| `moveSpeed` | 每帧位移 | `5·dt` | 格/秒 | |
| `rotSpeed` | 每帧转角 | `3·dt` | 弧度/秒 | |

---

## 15. 性能

### 15.1 复杂度

- 每帧：`w` 条射线，每条 `O(穿过的格子数)`，最坏 `O(MX + MY)`。
- 640×480、平均 8 格深度 → 约 5000 次 DDA 迭代 + 30 万像素写入。现代 CPU 上是**微秒级**的量级。

### 15.2 真正的瓶颈不是算法

原文明确指出两个瓶颈，都是**内存访问模式**问题：

1. **竖着写、横着存**：帧缓冲按扫描行存储，而射线是逐列写的。每次写 `buffer[y][x]` 都跳到下一行，缓存命中率极差——这是经典的 "worst case" 访问模式。4K 下这个损失可能超过几何计算本身。
   - 缓解：分块（一次处理 8–16 列）、按 tile 转置写、或把整个渲染器旋转 90°。
2. **软件 blit**：把整块缓冲拷到窗口。SDL 的 `SDL_UpdateTexture`/`SDL_RenderCopy` 比逐像素 `pset` 快几个数量级；现代项目直接用 GPU 上传纹理。

### 15.3 常见优化（按性价比排序）

| 优化 | 收益 | 代价 |
|---|---|---|
| 用整块缓冲 + 一次上传，别逐像素画 | 10×+ | 无 |
| 纹理按**列主序**存储（转置） | 明显改善纹理采样缓存 | 加载时转置一次 |
| 预计算每列的 `cameraX`、`rayDir` | 小 | 无 |
| 只在 `[drawStart, drawEnd)` 内采样 | 大（墙不占满屏时尤其明显） | 无 |
| 去掉内层循环的除法（用 `step` 累加） | 大 | 无（本书已用） |
| 整数化 `texPos`（16.16 定点） | 中 | 少量精度处理 |
| 多线程按列分块 | 接近线性 | 需要线程池 |
| GPU 化（每列一个 quad / compute shader） | 100×+ | 失去"纯软件"意义 |

### 15.4 何时不该用它

如果目标已经是"现代 3D"，直接用 GPU 光栅化或 raymarching。Raycasting 的价值在于：**极简、可在一屏代码内实现、确定性的像素级可控**，适合教学、复古风、嵌入式、以及作为"理解 3D 投影"的最小模型。

---

## 16. 衔接：地板与天花板

墙只解决了"竖直面"。地板与天花板是**水平面**，它们的等距线是水平的，所以必须**逐行**绘制，而不是逐列。

核心只有一个公式：

```
rowDistance = (0.5·h) / p        p = y − h/2
```

它的完整推导、纹理坐标、天花板对称性、以及两个原文没提的坑（半像素偏移、偶数高度下的 2 行覆盖缺口），见**第 2 部分**。那里还有一个独立的完整 C++ 程序，把本部分的墙与地板/天花板合成一帧。

## 17. 衔接：精灵

精灵是"永远面向相机的 2D 图"。它复用本部分的相机矩阵，只是方向相反：把世界位移乘**逆矩阵**，得到横向偏移 `b` 与深度 `a`，再按 `size = h/a` 缩放、按 `b/a` 定位。

它需要本部分在墙循环里顺手记下的 `ZBuffer[x] = perpWallDist` 来做遮挡。完整推导、排序规则、键控透明与可运行代码见**第 3 部分**。

---

# 第 2 部分　地板与天花板（Raycasting II）

> 对应原文 *Raycasting II: Floor and Ceiling*（lodev.org/cgtutor/raycasting2.html，2019）。承接第 1 部分：相机、投影、`f_y = h` 等约定全部不变，只是把"逐列"换成"逐行"。

## 0. 一页速记

前提（与第 1 部分一致）：世界是单位方格地图，相机由 `pos`、`dir`（单位向量）、`plane`（垂直 `dir`，长度决定 FOV）描述；墙高 1，眼睛在高度 `0.5`；屏幕 `w × h`，垂直焦距 `f_y = h`（即 `lineHeight = h / d`）。

```
对每一行 y（只取地平线以下 y > h/2）:
    p           = y - h/2                     # 该行在地平线下方多少像素
    rowDistance = (0.5*h) / p                 # 相机到这一行地板的水平距离（沿视线方向）
    step        = rowDistance * 2*|plane| / w # 每像素在世界里的横向位移
    floorPos    = pos + rowDistance * (dir - plane)   # 最左端的地板点

    对每个 x:
        cell   = floor(floorPos)              # 地板格坐标
        texel  = frac(floorPos) * texSize     # 格内纹素坐标
        buffer[y][x]        = 地板纹理[texel] * 0.5
        buffer[h-1-y][x]    = 天花板纹理[texel]      # 对称行，同一 texel
        floorPos += step
```

必须记住的 5 个等式：

| 量 | 公式 | 说明 |
|---|---|---|
| 行偏移 | `p = y − h/2` | 地平线以下为正；`p = 0` 必须跳过 |
| 行距离 | `rowDistance = (eyeHeight·h) / p` | `eyeHeight = 0.5` 时即 `h/(2p)` |
| 横向步长 | `Δ = rowDistance · 2·\|plane\| / w` | 世界单位/像素 |
| 左端点 | `pos + rowDistance·(dir − plane)` | 与墙的 `rayDir` 定义完全一致 |
| 天花板 | 行 `h−1−y`，同一 texel | 因为上下各 0.5，距离相同 |

---

## 1. 问题定义与边界

### 1.1 为什么不能像墙那样逐列画

墙的渲染是"每列一条射线"，因为一列上所有墙面的点**深度相同**，纹理坐标沿列线性变化。

地板是水平面。同一条**竖直**列上的地板点，深度从脚下（近）一直变到地平线（远），是 `1/y` 的关系，不是线性。若逐列画，就必须**每像素做一次除法**才能得到正确的纹理坐标（这就是 §11 的"垂直版本"）。

换成**逐行**就完全不同：同一行上所有地板点，到相机平面的垂直距离**完全相同**（这就是这一行的 `rowDistance`）。深度是常数，透视除法是常数，纹理坐标随 `x` **线性**变化。

> 一句话总结：**墙的等距线是竖直的，地板的等距线是水平的。** 所以墙逐列、地板逐行。

### 1.2 输入输出

| 输入 | 说明 |
|---|---|
| `pos`, `dir`, `plane` | 相机（同第 1 部分） |
| `w`, `h` | 屏幕尺寸 |
| `texW × texH` | 地板/天花板纹理（通常 2 的幂） |
| 每格纹理选择 | 常量、棋盘格、或另一张地图（§4.3） |

| 输出 | 说明 |
|---|---|
| 像素缓冲 | 地板填在 `y > h/2`，天花板填在 `y < h/2` |

### 1.3 边界与限制

- 地板与天花板都是**水平平面**，高度恒为 0 和 1，眼睛恒在 0.5。
- 不支持地板高度变化（台阶）、不支持倾斜地板、不支持"抬头/低头"（那会移动地平线，见第 4 部分 §2）。
- 每个像素只采样一次纹理 → 远处**没有 mipmap**，地平线附近会闪烁/摩尔纹（§10.3）。
- 与墙不同，地板通常**整屏绘制**（无法像墙那样只用少数列），所以是 O(w·h/2) 的工作量，成本比墙高。

> 原教程的地板/天花板是**同一套代码**：算出一个地板点，同时写地板行和它的对称行（天花板）。只有当上下高度对称（各 0.5）时才能这样复用；一般化公式见 §5.3。

---

## 2. 行深度公式

### 2.1 符号

沿用第 1 部分：`f_y = h` 是垂直方向焦距（像素/世界单位），世界高度 1 的墙在深度 `d` 处高 `h/d` 像素。眼睛高度 `0.5`。

### 2.2 相似三角形推导

看屏幕第 `y` 行：它在地平线（`y = h/2`）下方 `p = y − h/2` 像素处。

按小孔投影，屏幕偏移与世界高度偏移成线性关系：在深度 `d` 处，高度偏移 `Y` 会被投影成 `p = f_y·Y/d`。这一行的射线要落到地板，需要下降 `Y = 眼高 = 0.5`，代入就得到

```
p = f_y · 0.5 / d      ⟹      d = 0.5·f_y / p
```

下面的图给出同一个结论的几何直觉：射线在每前进 1 单位时下降 `p`（以像素为单位的高度），要下降 `posZ = 0.5·f_y` 才落地，于是比例不变。

```
侧视图（向右为前方，向上为高度；高度单位与 p 相同，都是"像素"）

 高度
 posZ ●────────────────────── 地平线（屏幕 y = h/2）
      │╲
      │ ╲   射线
      │  ╲
      │   ╲
    0 └────●────────────────── 地板
           ←──── d ────→

 射线在 1 单位内下降 p，要下降 posZ 才能碰到地板：
     1 / p = d / posZ      ⟹      d = posZ / p
```

其中 `posZ = 0.5·h` 是"眼睛高度换算成像素"的结果（见 §2.3）。

### 2.3 与投影公式的一致性（重要）

第 1 部分里墙的投影是：

```
y_screen = h/2 − f_y·(Y − 0.5) / d         （Y 是世界高度，0..1）
```

地板是 `Y = 0`，代入：

```
p = h/2 − y_screen = f_y · 0.5 / d
```

于是

```
d = 0.5·f_y / p
```

因为 `f_y = h`，所以 `posZ = 0.5·f_y = 0.5·h`。**`posZ` 不是世界坐标里的 z，而是"眼睛高度 × 焦距"的像素量。**

> ⚠️ 一致性约束：若你把墙的焦距改成 `f_y = 2h`（让墙看起来更高），那么地板必须同时用 `posZ = 0.5·2h = h`。否则地板和墙根的深度不一致，地板会在墙脚处"滑动"，看起来像墙浮在空中。

### 2.4 地平线与符号

`h = 480` 时：

| 行 `y` | `p` | `rowDistance` | 说明 |
|---|---|---|---|
| 240 | 0 | ∞ | **地平线，必须跳过** |
| 241 | 1 | 240.0 | 最远的一行地板 |
| 300 | 60 | 4.0 | |
| 360 | 120 | **2.0** | 测试用 |
| 420 | 180 | 1.333 | |
| 479 | 239 | 1.0042 | 屏幕最底行，几乎在脚下 |

- `p` 必须 **> 0**。`p = 0` 是除零；`p < 0` 是地平线以上（那是天花板的地盘）。
- 距离随 `p` 增大而**迅速减小**：屏幕下半部分被"近处"主导，远处只占地平线附近几行——这正是地板纹理在远处严重走样的原因。

---

## 3. 逐行遍历

### 3.1 左右端点

一行的最左端对应射线 `dir − plane`（屏幕 `u = −1`），最右端对应 `dir + plane`（`u = +1`）。这与第 1 部分的 `r = dir + plane·u` 完全一致，只是 `u` 现在由 `x` 决定：

```
rayDirX0 = dirX − planeX        // 左边缘
rayDirY0 = dirY − planeY
rayDirX1 = dirX + planeX        // 右边缘
rayDirY1 = dirY + planeY
```

这一行所有地板点都在同一深度 `rowDistance` 上，所以：

```
floorX(x) = posX + rowDistance·rayDirX0 + x·Δx
floorY(x) = posY + rowDistance·rayDirY0 + x·Δy
```

其中

```
Δx = rowDistance·(rayDirX1 − rayDirX0)/w = rowDistance·2·planeX/w
Δy = rowDistance·(rayDirY1 − rayDirY0)/w = rowDistance·2·planeY/w
```

> `rayDir0/1`、`Δx/Δy` 只依赖 `dir/plane` 与 `y`，与 `x` 无关，可以提到内层循环外——甚至整个屏幕只算一次 `rayDir0/1`。

### 3.2 为什么线性插值是精确的

一般三维渲染中，纹理坐标是"屏幕坐标的有理函数"，必须每像素做一次透视除法。这里的除法因子是

```
w_persp = 1 / depth
```

而**同一行内 `depth` 是常数**，所以 `w_persp` 是常数，纹理坐标 `(floorX, floorY)` 对 `x` 是**严格线性**的。仿射插值不是近似，而是精确解。

同理，第 1 部分里墙的竖直条纹也是精确的（列内深度常数）。这两处是同一个原理的两个方向。

### 3.3 累积误差

教程用增量写法 `floorX += Δx`（每像素一次加法），比 `posX + rowDistance*(rayDirX0 + Δx*x)`（每像素一次乘加）快，但会有浮点累积误差：

- 用 `double` 累加时，640 次加法的累积误差约 `1e-12` 个世界单位（远小于 1/64 个纹素），完全可忽略。
- 用 `float` 时单次舍入约 `1e-7`，640 次的累积可达 `1e-5`～`1e-4`，在 4K 分辨率或极长的一行上会表现为纹理接缝处的 1 纹素抖动。

建议：一律用 `double` 累加；若仍看到水平条纹/扭曲，改成 `base + Δ·x` 的乘加形式（每像素一次乘加，误差不累积）。

---

## 4. 纹素坐标与格子

### 4.1 格子坐标与小数部分

```c
int cellX = (int)floor(floorX);          // 所在地板格
int cellY = (int)floor(floorY);
int tx = (int)(texWidth  * (floorX - cellX)) & (texWidth  - 1);
int ty = (int)(texHeight * (floorY - cellY)) & (texHeight - 1);
```

- `cellX/cellY` 可以用来按格子选纹理（§4.3）。
- `floorX − cellX ∈ [0, 1)`，乘以纹理尺寸得到格内纹素。
- `& (texWidth−1)` 只是一种廉价的取模；**仅当纹理尺寸是 2 的幂时成立**。
- 用 `floor` 而不是 `(int)`：`(int)` 向零截断，坐标一旦为负（相机靠近地图原点或走出边界）就会算错格子和纹素。

### 4.2 为什么需要掩码

理论上 `frac = floorX − cellX ∈ [0,1)`，`tx` 不会越界。但有两种情况会让它错位或越界：

1. **用 `(int)` 代替 `floor` 求 `cell`**：坐标 `−0.5` 时 `(int)` 得 `0`，`frac` 变成 `−0.5`，`tx` 为负。
2. **`cellX` 与 `frac` 来自不同的计算路径**（例如格子由整数步进得出、小数由浮点算出），浮点误差可能让 `frac` 略微越过 0 或 1。

掩码 `& (texWidth−1)` / 取模是廉价的兜底，把这类边界情况折回合法范围。它无法修正"整体错位"，只能防止越界读——所以别指望它掩盖设计错误。

> 这也是"整行全黑/全白/单像素竖线"类 bug 的常见来源：`tx` 越界读到了内存里别的东西。

### 4.3 按格子选纹理

三种常见做法：

1. **常量**：整层用同一张纹理（教程默认，`floorTexture = 3`）。
2. **棋盘格**：`((int)floorX + (int)floorY) % 2` 选两张纹理之一。注意是**先取整再相加**，得到的是按格子的棋盘；若写成 `(int)(floorX + floorY) % 2`，得到的是**斜条纹**（因为把小数部分也加了进去）。这个区别在教程里专门演示过。
3. **独立地图**：再开一张 `floorMap[cellX][cellY]`（或把墙地图里的 `0` 改成负数/带纹理号），按格子查表。这是做"不同房间不同地板"的正确做法。

### 4.4 纹理缩放

想让纹理在每格重复 2×2 次，把纹素坐标乘 2 再取模；想放大 4 倍（纹理看起来更大），把坐标除以 4：

```c
// 放大 4 倍（每格只显示 1/4 纹理）
tx = (int)(floorX * texWidth / 4) % texWidth;
ty = (int)(floorY * texHeight / 4) % texHeight;
```

> 注意：这里必须用 `%` 而不是 `&`，因为 `floorX*texWidth/4` 可能超过 `texWidth`；而且负数取模在 C/C++ 里是负的，通用写法是 `((v % n) + n) % n`。

---

## 5. 天花板

### 5.1 对称性

眼睛在 0.5，地板在 0，天花板在 1——**上下各 0.5**。所以：

- 屏幕上第 `y` 行看到的地板点，与第 `h−1−y` 行看到的天花板点，到相机的水平距离**相同**；
- 因此两者的 `cellX/cellY` 与 `tx/ty` **完全相同**，只是写到不同的行、用不同的纹理。

```c
buffer[y][x]         = floorColor(tx, ty);       // 地板（可压暗）
buffer[h - 1 - y][x] = ceilColor(tx, ty);        // 天花板
```

这一份坐标两用的技巧，是整个算法省掉一半计算的关键。

### 5.2 镜像的精确性（半像素问题）

严格地说，"第 `y` 行的镜像"取决于你把像素当作**点**还是**格**：

| 约定 | `p` | 镜像行 | 是否精确 |
|---|---|---|---|
| 像素左上角（教程） | `y − h/2` | `h−1−y` | 差半像素；`y = h/2` 附近误差最大 |
| 像素中心（推荐） | `y + 0.5 − h/2` | `h−1−y` | **精确** |

用像素中心时，`y` 与 `h−1−y` 的 `p` 恰好互为相反数，`|rowDistance|` 完全相等。

用教程的写法时，例如 `h = 480`：

- `y = 241`（`p = 1`）→ `d = 240`
- 其镜像 `y = 238`（`p = −2`）→ `|d| = 120`

也就是说，**地平线附近的天花板纹理密度会与地板差一倍**。只影响地平线附近的少数几行，肉眼几乎看不出（那里本来就极度压缩），但如果你要做"地板/天花板对缝"的图案（例如网格线对齐），就会暴露。

还有一个**覆盖问题**（原文没有提）：配对 `(y, h−1−y)` 在离散的行上并不能覆盖全部行。

- `h` 为偶数（如 480）：地板行 `241…479` 映射到天花板行 `0…238`，**`239` 与 `240` 两行永远不会被写**。`240` 是地平线（本该跳过），`239` 是紧贴地平线上方的那一行（`p = −1`，本该是距离 240 的极远天花板）。
- `h` 为奇数：只留 `h/2` 一行（正是地平线），没有浪费。

原文的代码是把 `y` 从 0 迭代到 `h−1`、每行同时写 `y` 和 `h−1−y`，靠"后写覆盖"让每一行都拿到值——代价是每个像素算两遍，而且 `p = 0` 时会产生 `inf/NaN` 垃圾写入（好在随后被覆盖）。

**两种干净的修法**：

1. **像素中心约定**（推荐）：`p = y + 0.5 − h/2`，然后 `y` 从 `h/2` 循环到 `h−1`。此时 `y` 与 `h−1−y` 的 `p` 恰好互为相反数，距离精确相等，且两半正好覆盖全部 `h` 行、无缺口、无重复。
2. 保持教程约定，但把未写的 2 行用清屏色（远处的雾/黑）填充——因为它们是最远的一行，视觉上等价于"雾"。

> 结论：要么统一用像素中心（最省事、最正确），要么接受地平线附近的 1:2 距离误差和 2 行缺口。

### 5.3 一般化：眼睛不在正中间

若相机高度为 `z ∈ (0,1)`（蹲下、跳跃、不同层高），对称性被打破，必须分别算：

```
地板行（p > 0）:      d_floor = (z·h) / p
天花板行（p > 0）:    d_ceil  = ((1−z)·h) / p      # p 为该行在地平线上方的距离
```

此时不能再"一份坐标两用"，两行各自算一遍。这也解释了为什么 `posZ = 0.5h` 的硬编码等价于"眼睛在正中间"（跳跃的完整处理见第 4 部分 §2.4）。

---

## 6. 与墙的合成顺序

地板必须**先画**，墙**后画**（画家算法）：

```
1. 清屏
2. 画地板 + 天花板（覆盖整个屏幕）
3. 画墙（逐列覆盖）      ← 墙会盖掉它前面的地板/天花板
```

反过来的话，墙后面的地板会重新盖到墙上，出现"地板穿过墙"的错误。

代价：地板区域有相当一部分最终会被墙覆盖，白算了。优化思路：

- 先算墙，记录每列的 `drawStart/drawEnd`，再只填墙外的行——但地板是逐行的，需要按行维护"这一行是否被墙占用"，实现更复杂；
- 更常见的做法是接受浪费（现代 CPU 上这部分开销可以忽略），或者用 §11 的垂直版本与墙交错绘制。

---

## 7. 完整伪代码

```
function renderFloorCeiling(buffer, pos, dir, plane, w, h, texFloor, texCeil):
    posZ   = 0.5 * h
    rdx0 = dir.x - plane.x;  rdy0 = dir.y - plane.y      # 左边缘
    rdx1 = dir.x + plane.x;  rdy1 = dir.y + plane.y      # 右边缘

    for y in (h/2 + 1) .. (h-1):
        p = y - h/2
        rowDist = posZ / p

        stepX = rowDist * (rdx1 - rdx0) / w
        stepY = rowDist * (rdy1 - rdy0) / w

        fx = pos.x + rowDist * rdx0
        fy = pos.y + rowDist * rdy0

        for x in 0 .. w-1:
            cx = floor(fx);  cy = floor(fy)
            tx = floor(texW * (fx - cx)) mod texW
            ty = floor(texH * (fy - cy)) mod texH

            buffer[y][x]         = texFloor[ty][tx] * 0.5     # 地板压暗
            buffer[h-1-y][x]     = texCeil [ty][tx]           # 天花板

            fx += stepX
            fy += stepY
```

要点：

1. `y` 从 `h/2 + 1` 开始，**跳过地平线那一行**。
2. 内层只有 2 次加法 + 4 次取整/取模 + 2 次纹理查表，没有除法、没有 `sqrt`。
3. `h−1−y` 与 `y` 成对出现。注意**偶数 `h` 会留下 `h/2−1` 与 `h/2` 两行未写**（见 §5.2）；想彻底消除缺口就把 `p` 换成像素中心 `y + 0.5 − h/2` 并从 `h/2` 开始循环。
4. 地板压暗一半（`>>1`）是纯美术选择，与墙的侧面变暗同理。
5. 内层循环里**没有除法**——这是逐行方案相对逐列方案的核心优势。

---

## 8. 参考实现（C++，输出 PPM）

一个**完整可运行**的单帧渲染器：墙 + 地板 + 天花板，无外部依赖。

```cpp
// raycaster_floor.cpp
// 编译: g++ -O2 -std=c++17 raycaster_floor.cpp -o raycaster_floor
// 运行: ./raycaster_floor   →  raycaster_floor.ppm

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

const int screenWidth  = 640;
const int screenHeight = 480;
const int texWidth     = 64;
const int texHeight    = 64;
const int mapWidth     = 24;
const int mapHeight    = 24;

// 注意: 第一个下标是 x
int worldMap[mapWidth][mapHeight] =
{
  {8,8,8,8,8,8,8,8,8,8,8,4,4,6,4,4,6,4,6,4,4,4,6,4},
  {8,0,0,0,0,0,0,0,0,0,8,4,0,0,0,0,0,0,0,0,0,0,0,4},
  {8,0,3,3,0,0,0,0,0,8,8,4,0,0,0,0,0,0,0,0,0,0,0,6},
  {8,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6},
  {8,0,3,3,0,0,0,0,0,8,8,4,0,0,0,0,0,0,0,0,0,0,0,4},
  {8,0,0,0,0,0,0,0,0,0,8,4,0,0,0,0,0,6,6,6,0,6,4,6},
  {8,8,8,8,0,8,8,8,8,8,8,4,4,4,4,4,4,6,0,0,0,0,0,6},
  {7,7,7,7,0,7,7,7,7,0,8,0,8,0,8,0,8,4,0,4,0,6,0,6},
  {7,7,0,0,0,0,0,0,7,8,0,8,0,8,0,8,8,6,0,0,0,0,0,6},
  {7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,6,0,0,0,0,0,4},
  {7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,6,0,6,0,6,0,6},
  {7,7,0,0,0,0,0,0,7,8,0,8,0,8,0,8,8,6,4,6,0,6,6,6},
  {7,7,7,7,0,7,7,7,7,8,8,4,0,6,8,4,8,3,3,3,0,3,3,3},
  {2,2,2,2,0,2,2,2,2,4,6,4,0,0,6,0,6,3,0,0,0,0,0,3},
  {2,2,0,0,0,0,0,2,2,4,0,0,0,0,0,0,4,3,0,0,0,0,0,3},
  {2,0,0,0,0,0,0,0,2,4,0,0,0,0,0,0,4,3,0,0,0,0,0,3},
  {1,0,0,0,0,0,0,0,1,4,4,4,4,4,6,0,6,3,3,0,0,0,3,3},
  {2,0,0,0,0,0,0,0,2,2,2,1,2,2,2,6,6,0,0,5,0,5,0,5},
  {2,2,0,0,0,0,0,2,2,2,0,0,0,2,2,0,5,0,5,0,0,0,5,5},
  {2,0,0,0,0,0,0,0,2,0,0,0,0,0,2,5,0,5,0,5,0,5,0,5},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5},
  {2,0,0,0,0,0,0,0,2,0,0,0,0,0,2,5,0,5,0,5,0,5,0,5},
  {2,2,0,0,0,0,0,2,2,2,0,0,0,2,2,0,5,0,5,0,0,0,5,5},
  {2,2,2,2,1,2,2,2,2,2,2,1,2,2,2,5,5,5,5,5,5,5,5,5}
};

int main()
{
  const double posX = 22.0, posY = 11.5;
  const double dirX = -1.0, dirY = 0.0;
  const double planeX = 0.0, planeY = 0.66;

  std::vector<uint32_t> buffer(screenWidth * screenHeight, 0);

  // 用程序生成 8 张纹理，避免依赖图片文件
  std::vector<uint32_t> texture[8];
  for (int i = 0; i < 8; ++i) texture[i].resize(texWidth * texHeight);

  for (int x = 0; x < texWidth; ++x)
    for (int y = 0; y < texHeight; ++y)
    {
      int xorcolor = (x * 256 / texWidth) ^ (y * 256 / texHeight);
      int ycolor   = y * 256 / texHeight;
      int xycolor  = y * 128 / texHeight + x * 128 / texWidth;
      texture[0][texWidth*y + x] = 65536u * 254u * (x != y && x != texWidth - y);
      texture[1][texWidth*y + x] = xycolor + 256*xycolor + 65536*xycolor;
      texture[2][texWidth*y + x] = 256*xycolor + 65536*xycolor;
      texture[3][texWidth*y + x] = xorcolor + 256*xorcolor + 65536*xorcolor;
      texture[4][texWidth*y + x] = 256*xorcolor;
      texture[5][texWidth*y + x] = 65536u * 192u * (x % 16 && y % 16);
      texture[6][texWidth*y + x] = 65536u * ycolor;
      texture[7][texWidth*y + x] = 128 + 256*128 + 65536*128;
    }

  const int floorTexture   = 3;
  const int ceilingTexture = 6;

  // ---------------- 1. 地板 + 天花板（逐行） ----------------
  {
    const double posZ = 0.5 * screenHeight;
    const double rayDirX0 = dirX - planeX, rayDirY0 = dirY - planeY;
    const double rayDirX1 = dirX + planeX, rayDirY1 = dirY + planeY;

    // 注意: 这种写法会留下 y = h/2-1 与 h/2 两行未写(§5.2), 它们保持清屏色。
    // 想彻底消除缺口: 改成 double p = y + 0.5 - screenHeight/2.0, 并从 y = h/2 开始循环。
    for (int y = screenHeight / 2 + 1; y < screenHeight; ++y)
    {
      const int p = y - screenHeight / 2;
      const double rowDistance = posZ / p;

      const double stepX = rowDistance * (rayDirX1 - rayDirX0) / screenWidth;
      const double stepY = rowDistance * (rayDirY1 - rayDirY0) / screenWidth;

      double floorX = posX + rowDistance * rayDirX0;
      double floorY = posY + rowDistance * rayDirY0;

      for (int x = 0; x < screenWidth; ++x)
      {
        const int cellX = (int)std::floor(floorX);
        const int cellY = (int)std::floor(floorY);
        const int tx = (int)(texWidth  * (floorX - cellX)) & (texWidth  - 1);
        const int ty = (int)(texHeight * (floorY - cellY)) & (texHeight - 1);

        floorX += stepX;
        floorY += stepY;

        uint32_t cFloor = texture[floorTexture][texWidth * ty + tx];
        uint32_t cCeil  = texture[ceilingTexture][texWidth * ty + tx];

        buffer[y * screenWidth + x] = (cFloor >> 1) & 8355711;              // 压暗
        buffer[(screenHeight - 1 - y) * screenWidth + x] = cCeil;
      }
    }
  }

  // ---------------- 2. 墙（逐列，覆盖上去） ----------------
  for (int x = 0; x < screenWidth; ++x)
  {
    const double cameraX = 2.0 * x / screenWidth - 1.0;
    const double rayDirX = dirX + planeX * cameraX;
    const double rayDirY = dirY + planeY * cameraX;

    int mapX = (int)posX, mapY = (int)posY;

    const double deltaDistX = (rayDirX == 0) ? 1e30 : std::fabs(1.0 / rayDirX);
    const double deltaDistY = (rayDirY == 0) ? 1e30 : std::fabs(1.0 / rayDirY);

    int stepX, stepY;
    double sideDistX, sideDistY;
    if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
    else             { stepX =  1; sideDistX = (mapX + 1.0 - posX) * deltaDistX; }
    if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
    else             { stepY =  1; sideDistY = (mapY + 1.0 - posY) * deltaDistY; }

    int hit = 0, side = 0;
    while (!hit)
    {
      if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
      else                       { sideDistY += deltaDistY; mapY += stepY; side = 1; }
      if (worldMap[mapX][mapY] > 0) hit = 1;
    }

    const double perpWallDist = (side == 0) ? (sideDistX - deltaDistX)
                                            : (sideDistY - deltaDistY);

    const int lineHeight = (int)(screenHeight / perpWallDist);
    int drawStart = -lineHeight / 2 + screenHeight / 2;
    if (drawStart < 0) drawStart = 0;
    int drawEnd = lineHeight / 2 + screenHeight / 2;
    if (drawEnd > screenHeight) drawEnd = screenHeight;

    const int texNum = worldMap[mapX][mapY] - 1;

    double wallX = (side == 0) ? posY + perpWallDist * rayDirY
                               : posX + perpWallDist * rayDirX;
    wallX -= std::floor(wallX);

    int texX = (int)(wallX * texWidth);
    if (side == 0 && rayDirX > 0) texX = texWidth - texX - 1;
    if (side == 1 && rayDirY < 0) texX = texWidth - texX - 1;

    const double step   = 1.0 * texHeight / lineHeight;
    double texPos = (drawStart - screenHeight / 2 + lineHeight / 2) * step;

    for (int y = drawStart; y < drawEnd; ++y)
    {
      const int texY = (int)texPos & (texHeight - 1);
      texPos += step;
      uint32_t color = texture[texNum][texHeight * texY + texX];
      if (side == 1) color = (color >> 1) & 8355711;
      buffer[y * screenWidth + x] = color;
    }
  }

  // ---------------- 3. 输出 ----------------
  FILE* f = std::fopen("raycaster_floor.ppm", "wb");
  if (!f) return 1;
  std::fprintf(f, "P6\n%d %d\n255\n", screenWidth, screenHeight);
  for (int y = 0; y < screenHeight; ++y)
    for (int x = 0; x < screenWidth; ++x)
    {
      const uint32_t c = buffer[y * screenWidth + x];
      unsigned char rgb[3] = {
        (unsigned char)((c >> 16) & 255),
        (unsigned char)((c >>  8) & 255),
        (unsigned char)( c        & 255)
      };
      std::fwrite(rgb, 1, 3, f);
    }
  std::fclose(f);
  return 0;
}
```

说明：

- 地板循环里 `p` 用 `int`、`rowDistance` 用 `double`，所以 `posZ / p` 是浮点除法；`p` 从 1 开始，不会除零。
- 想改成"像素中心"版本，把 `const int p = y - screenHeight/2;` 换成 `const double p = y + 0.5 - screenHeight/2.0;`（此时 `rowDistance` 也变 `double`）。
- 纹理用 `& (texWidth-1)`，要求 2 的幂；改成 `%` 即可支持任意尺寸。
- 这是单帧渲染；要动画就把相机参数提到循环外并每帧重画。

---

## 9. 验收测试

### 9.1 环境

`w = 640`，`h = 480`，`pos = (2.5, 2.5)`，纹理 `64×64`，`posZ = 240`。

### 9.2 行距离（先验证这一个表）

| `y` | `p` | `rowDistance` |
|---|---|---|
| 240 | 0 | **跳过**（∞） |
| 241 | 1 | 240.0 |
| 300 | 60 | 4.0 |
| 360 | 120 | **2.0** |
| 420 | 180 | 1.33333 |
| 479 | 239 | 1.004184 |

任何一个对不上，先别往下测——问题一定在 `p` 或 `posZ`。

### 9.3 用例 A：轴对齐相机

`dir = (1, 0)`，`plane = (0, 0.66)`，取 `y = 360`（`rowDistance = 2`）。

此时 `rayDirX0 = rayDirX1 = 1`，所以 **`floorX` 恒为 4.5**，只有 `floorY` 随 `x` 变化：

```
stepX = 2·(0)/640      = 0
stepY = 2·(1.32)/640   = 0.004125
floorY(x) = 1.18 + 0.004125·x
```

| # | `x` | `floorX` | `floorY` | `cell` | `tx` | `ty` |
|---|---|---|---|---|---|---|
| A1 | 0 | 4.5 | 1.18 | (4, 1) | 32 | 11 |
| A2 | 160 | 4.5 | 1.84 | (4, 1) | 32 | 53 |
| A3 | 320 | 4.5 | 2.5 | (4, 2) | 32 | 32 ⚠ |
| A4 | 639 | 4.5 | 3.815875 | (4, 3) | 32 | 52 |

> ⚠ A3 的 `ty` 恰好落在纹理中线（`0.5×64`），浮点误差可能给出 31 或 32，属正常。**验收时用 A1/A2/A4，不要用正好落在 0.5 边界的样本。**

### 9.4 用例 B：45° 相机

`dir = (0.70711, 0.70711)`，`plane = (0.70711, −0.70711)`（互相垂直，长度 1 ⟹ FOV = 90°），仍取 `y = 360`，`rowDistance = 2`。

```
rayDir0 = dir − plane = (0, 1.41421)
rayDir1 = dir + plane = (1.41421, 0)
floorX0 = 2.5,  floorY0 = 5.32843
stepX = +0.0044194,  stepY = −0.0044194
```

| # | `x` | `floorX` | `floorY` | `cell` | `tx` | `ty` |
|---|---|---|---|---|---|---|
| B1 | 0 | 2.5 | 5.32843 | (2, 5) | 32 | 21 |
| B2 | 320 | 3.91421 | 3.91421 | (3, 3) | 58 | 58 |

**B2 是一个非常好的自检点**：屏幕正中那一列看到的必然是"正前方 `rowDistance` 处"的地板点，即 `pos + rowDistance·dir = (3.91421, 3.91421)`。任何实现都应对上。

### 9.5 图像级检查（不依赖具体数值）

1. **地平线**：`y = 240` 那一行不应有地板；地板区域从 241 开始。若出现一条刺眼的分界线，通常是没跳过 `p = 0` 或用了 `p < 0`。
2. **世界锁定**：原地转身，地板纹理应当**固定在世界里**（像一个真实的地面），而不是跟着屏幕滑动/旋转。若它跟着转，说明你把屏幕坐标当成了世界坐标。
3. **墙脚对齐**：走到墙边，地板与墙的交线应始终贴在墙的底边。若地板"浮起来"或"陷下去"，说明 `posZ` 与墙用的 `f_y` 不一致（§2.3）。
4. **近处放大**：`y = 479` 处地板距离约 1.0，一个 64×64 纹理铺满一格，屏幕上一格宽约 `2·|plane|·1 = 1.32` 世界单位 ≈ 640 像素，故每纹素约 `640/(1.32×64) ≈ 7.6` 像素——近处纹理应明显呈"马赛克放大"状。
5. **中心对称**：同一列上下对称的两个像素（`y` 与 `h−1−y`）应取到同一组 `tx/ty`（打印出来比对）。
6. **接缝**：缓慢向前走，格与格的边界处纹理应连续（同一张纹理时不应出现 1 像素错位）。

---

## 10. 性能与画质

### 10.1 成本

- 每帧 `w·h/2` 个像素，每个像素 2 次查表 + 4 次取整 + 2 次加法。640×480 下约 15 万像素/帧。
- 比墙贵：墙只处理 `[drawStart, drawEnd)` 内的像素，地板是**整屏**。

### 10.2 为什么逐行反而快

两个层面的原因：

1. **算法层面**：逐行把"每像素一次透视除法"降为"每行两次除法"。
2. **硬件层面**：帧缓冲按扫描行存储，逐行写是**连续内存**，逐列写是跨行跳跃（墙的写法，缓存最坏情况）。两者在同一个渲染器里互补：地板逐行（缓存友好）、墙逐列（缓存不友好但量小）。

### 10.3 画质问题：没有 mipmap

远处一行地板可能只覆盖极小的世界面积，但代码仍只采样一个纹素 → 严重走样（摩尔纹、闪烁，尤其在缓慢移动时）。

工程上的缓解手段（按代价排序）：

| 手段 | 效果 | 代价 |
|---|---|---|
| 距离雾/黑场（远处淡出） | 掩盖最严重的区域 | 极低 |
| 限制绘制距离（`d > D` 时用雾色） | 同上 | 极低 |
| 预生成 1/2、1/4 分辨率的纹理，按 `rowDistance` 选 | 明显改善 | 低 |
| 每像素 2×2 或 4×4 超采样 | 好 | 高 |
| 完整 mipmap + 三线性 | 最好 | 高（要算 LOD） |

雾的实现见第 4 部分 §10。

### 10.4 可以做的优化

- `rayDir0/1`、`posZ` 提到循环外（示例代码已做）。
- `rowDistance` 只依赖 `y`，可以预计算成 `h/2` 项的查找表。
- `step` 可以预计算为 `rowDistance × 2·plane/w`，每行只需一次乘法。
- 整数化：把 `floorX/floorY` 改成 16.16 定点，用移位取整（老式做法）。
- 多线程按行分块：行与行完全独立，天然无锁。
- 跳过被墙完全遮挡的行段：需要先知道墙的覆盖范围，属于"墙优先"的架构，见 §6。

---

## 11. 备选方案：垂直版本

### 11.1 什么时候用

如果渲染器已经"逐列"处理（墙在同一个 `x` 循环里画），那么顺势在同一列里把地板也画掉，可以：

- 省掉一次全屏遍历；
- 只画墙**外面**的地板，不做无用功；
- 不必维护整屏缓冲（可以逐列输出）。

代价是每像素一次除法（透视校正），比逐行版慢，但换来更好的缓存局部性（列内连续写也还行）。

### 11.2 公式

在同一列内，第 `y` 行的地板点距离为

```
currentDist = h / (2y − h)          // 等价于 posZ / p，p = y − h/2
```

它在"玩家位置"和"墙脚位置"之间做线性插值：

```
weight = currentDist / distWall     // distPlayer = 0
currentFloorX = weight·floorXWall + (1 − weight)·posX
currentFloorY = weight·floorYWall + (1 − weight)·posY
```

其中 `floorXWall/floorYWall` 是"墙脚"在世界中的位置，由命中面决定（`wallX` 来自墙的纹理计算）：

| 命中情形 | `floorXWall` | `floorYWall` |
|---|---|---|
| `side == 0 && rayDirX > 0` | `mapX` | `mapY + wallX` |
| `side == 0 && rayDirX < 0` | `mapX + 1` | `mapY + wallX` |
| `side == 1 && rayDirY > 0` | `mapX + wallX` | `mapY` |
| 其余（`side == 1 && rayDirY < 0`） | `mapX + wallX` | `mapY + 1` |

### 11.3 代码骨架

```c
// 紧跟在该列的墙绘制之后
double floorXWall, floorYWall;
if      (side == 0 && rayDirX > 0) { floorXWall = mapX;       floorYWall = mapY + wallX; }
else if (side == 0 && rayDirX < 0) { floorXWall = mapX + 1.0; floorYWall = mapY + wallX; }
else if (side == 1 && rayDirY > 0) { floorXWall = mapX + wallX; floorYWall = mapY; }
else                               { floorXWall = mapX + wallX; floorYWall = mapY + 1.0; }

for (int y = drawEnd + 1; y < screenHeight; ++y)
{
    double currentDist = (double)screenHeight / (2.0 * y - screenHeight);
    double weight      = currentDist / perpWallDist;     // distPlayer = 0

    double fx = weight * floorXWall + (1.0 - weight) * posX;
    double fy = weight * floorYWall + (1.0 - weight) * posY;

    int tx = (int)(fx * texWidth)  % texWidth;     // 负数时 C 的 % 仍为负, 需修正
    int ty = (int)(fy * texHeight) % texHeight;

    buffer[y][x]                  = (texture[3][texWidth*ty + tx] >> 1) & 8355711;
    buffer[screenHeight-1-y][x]   =  texture[6][texWidth*ty + tx];
}
```

> 这个写法的天花板只覆盖"与墙下方各行对称"的那些行。若墙不在屏幕上垂直居中（例如很远的矮墙），墙顶上方紧邻的若干行不会被填充，需要额外补画或依赖清屏色。这是垂直版本相对逐行版本的另一个缺点。

### 11.4 两个版本的取舍

| | 逐行（推荐） | 逐列 |
|---|---|---|
| 每像素运算 | 2 加法 + 取整 | 1 除法 + 2 乘加 |
| 纹理映射 | 仿射（精确） | 需要透视校正 |
| 缓存 | 好（顺序写） | 一般 |
| 与墙的配合 | 先地板后墙（有浪费） | 紧接墙后，无浪费 |
| 复杂度 | 低 | 中（要处理 4 种命中面） |

> 结论：**新项目一律用逐行版**。逐列版只在"必须逐列输出/内存极受限/要与墙共用循环"时才有价值。

---

## 12. 故障对照表

| 症状 | 根因 | 修复 |
|---|---|---|
| 崩溃 / `inf` / `nan` | 没跳过 `p = 0` 的地平线行 | `y` 从 `h/2 + 1` 开始 |
| 地板上半屏、天花板下半屏 | 行号或符号写反 | 地板 `y > h/2`，天花板 `h−1−y` |
| 地板出现在地平线以上 | `p` 用了 `h/2 − y` | `p = y − h/2` |
| 地板"跟着屏幕转" | 用了屏幕坐标而非世界坐标 | 用 `pos + rowDistance·rayDir` |
| 地板与墙脚错位 | `posZ ≠ 0.5·f_y` | 让 `posZ = eyeHeight·f_y` |
| 整行全黑/全白 | `tx/ty` 越界（= −1 或 = texW） | 加 `&`/`%`，用 `floor` 不用 `(int)` |
| 远处地板扭动/条纹 | 浮点累加误差 | 用 `double`，或改成 `base + Δ·x` |
| 负坐标处地板错位 | `(int)` 向零截断 | 改 `floor` |
| 地板盖住了墙 | 绘制顺序反了 | 先地板，后墙 |
| 纹理尺寸非 2 的幂时错乱 | `&` 掩码失效 | 改 `%` |
| 天花板与地板差一行 | 用了 `h−y` 而非 `h−1−y` | 统一镜像约定 |
| 地平线附近闪烁/摩尔纹 | 无 mipmap、无雾 | 加距离雾或预过滤纹理 |
| 纹理在一个方向上被拉伸 | `step` 少乘/多乘了 `2` | 检查 `2·\|plane\|/w` |
| 地板纹理"斜着流" | `stepX/stepY` 用了 `rayDir1−rayDir0` 之外的东西 | 严格按 §3.1 |

---

## 13. 参数速查

| 名称 | 含义 | 取值 | 单位 | 约束 |
|---|---|---|---|---|
| `posZ` | 眼睛高度 × 焦距 | `0.5·h` | 像素 | 必须与墙的 `f_y` 一致 |
| `p` | 行相对地平线的偏移 | `1 … h/2−1` | 像素 | 必须 > 0 |
| `rowDistance` | 该行地板的水平距离 | `posZ/p` | 世界单位 | 随 `p` 反比 |
| `rayDirX0/Y0` | 左边缘射线 | `dir − plane` | 向量 | 不归一化 |
| `rayDirX1/Y1` | 右边缘射线 | `dir + plane` | 向量 | 不归一化 |
| `stepX/stepY` | 每像素的世界位移 | `rowDistance·2·plane/w` | 世界单位/像素 | |
| `floorX/floorY` | 当前地板点 | — | 世界坐标 | 可超出地图 |
| `cellX/cellY` | 地板格 | `floor(floorX)` | 格 | 用于选纹理 |
| `tx/ty` | 格内纹素 | `[0, texW)` | 纹素 | 必须掩码/取模 |
| `currentDist` | 垂直版的逐像素距离 | `h/(2y−h)` | 世界单位 | 等价于 `posZ/p` |

---

## 14. 与第 1 部分的对照

| 概念 | 墙（第 1 部分） | 地板/天花板（本部分） |
|---|---|---|
| 等距线方向 | 竖直（逐列） | 水平（逐行） |
| 距离公式 | `d = sideDist − Δ`（DDA） | `d = posZ/p`（相似三角形） |
| 纹理插值 | 列内线性 | 行内线性 |
| 除法次数 | 每列 0–2 次 | 每行 2 次 |
| 深度缓冲 | 每列一个值（`ZBuffer[x]`） | 无（由绘制顺序保证） |
| 与墙的合成 | 后画（覆盖） | 先画（被覆盖） |

---

# 第 3 部分　精灵（Raycasting III）

> 对应原文 *Raycasting III: Sprites*（lodev.org/cgtutor/raycasting3.html）。承接第 1、2 部分：相机矩阵、`f_y = h`、`ZBuffer` 全部沿用，只是把"沿射线求交"换成"把点投影到屏幕"。

## 0. 一页速记

前提：相机 `pos` / `dir`（单位向量）/ `plane`（⊥ `dir`，长度决定 FOV）；屏幕 `w × h`，`f_y = h`；墙绘制时每列存下 `ZBuffer[x] = perpWallDist`。

对每个精灵（世界坐标 `s`，纹理 `tex`）：

```
d = s − pos                                   # 相对位移
det = planeX·dirY − dirX·planeY               # 相机矩阵行列式
b = ( dirY·d.x − dirX·d.y) / det              # 横向（相机 x）
a = (−planeY·d.x + planeX·d.y) / det          # 深度（必须 > 0）

screenX = (w/2)·(1 + b/a)
size    = h / a                               # 精灵高（世界高 1）= 宽
top     = h/2 − size/2 ; bottom = h/2 + size/2
left    = screenX − size/2 ; right = screenX + size/2   # 全部裁剪到屏幕

对每条竖条纹 x ∈ [left, right):
    texX = (x − left)/size · texWidth
    若 a < ZBuffer[x]:                        # 墙更近就跳过
        对 y ∈ [top, bottom):
            texY = (y − top)/size · texHeight
            若 tex[texY][texX] 不是纯黑: buffer[y][x] = 它
```

必须记住的 4 个等式：

| 量 | 公式 | 说明 |
|---|---|---|
| 逆变换 | `M⁻¹ = 1/det · [[dirY, −dirX], [−planeY, planeX]]` | `det = planeX·dirY − dirX·planeY` |
| 屏幕横坐标 | `screenX = (w/2)(1 + b/a)` | `b/a` 就是该处的 `cameraX` |
| 尺寸 | `size = h/a` | 与墙的 `lineHeight = h/d` 同一个 `f_y` |
| 遮挡 | `a < ZBuffer[x]` | 1D：每列只有一个墙深度 |

---

## 1. 边界与前提

### 1.1 精灵是什么

一张 2D 图，**永远正对相机**，不做旋转（roll 除外）。它的三维感完全来自"越远越小"。Wolfenstein 3D 的敌人、灯、桶、柱子都是这么画的。

### 1.2 它和墙的区别

| | 墙 | 精灵 |
|---|---|---|
| 几何 | 网格边界，DDA 求交 | 世界坐标里的一个点 + 固定尺寸的图 |
| 绘制方式 | 逐列，列内深度恒定 | 逐列，**列内深度也恒定**（精灵垂直放置） |
| 遮挡 | 天然由 DDA 顺序保证 | 需要 ZBuffer + 排序 |
| 透明 | 无 | 有（黑色键控或 alpha） |
| 旋转 | 由射线方向决定 | 永远面向相机 |

精灵的深度在整个精灵范围内是常数 `a`（它是一块垂直于视线的平面），所以：

- 纹理坐标沿 x、沿 y 都是线性的，**不需要透视校正**；
- 一个精灵只需要一个深度值，但它跨越多列，所以 ZBuffer 要按**列**存。

### 1.3 前提

- 墙的渲染循环里已经算出 `perpWallDist`，并写入 `ZBuffer[x]`。这是精灵遮挡的唯一依据。
- 精灵用世界坐标（浮点），可以不在格子中心。
- 尺寸默认"世界高度 1"，与墙同高；更小/更大见 §11。

---

## 2. 相机空间：逆矩阵

### 2.1 相机矩阵

第 1 部分里，屏幕第 `x` 列的射线是

```
r = dir + plane·u      (u = 2x/w − 1)
```

从 `pos` 出发、沿 `r` 走 `t`，落点相对 `pos` 的位移是

```
W = t·r = (t·u)·plane + t·dir
```

也就是说：**世界位移 = 横向系数 × plane + 深度系数 × dir**。写成矩阵：

```
M = [ planeX  dirX ]        W = M · [u·t]
    [ planeY  dirY ]                [ t  ]
```

这就是"相机矩阵"。它把相机空间坐标 `(b, a)`（`b` = 横向，`a` = 深度）映射到世界位移。

### 2.2 逆矩阵

要把世界位移 `W` 变回 `(b, a)`，求 `M⁻¹`。2×2 矩阵的逆：

```
M⁻¹ = 1/det · [ dirY   −dirX ]
              [ −planeY  planeX ]        det = planeX·dirY − dirX·planeY
```

于是

```c
double invDet = 1.0 / (planeX * dirY - dirX * planeY);

double transformX = invDet * ( dirY   * spriteX - dirX   * spriteY);  // b
double transformY = invDet * (-planeY * spriteX + planeX * spriteY);  // a（深度）
```

### 2.3 为什么用矩阵而不是 atan2

用 `atan2` + 距离也能算，但：

- 矩阵法一次乘加就同时得到**横向偏移和深度**，深度正是后面要用的 `a`；
- 它自动处理任意 FOV（`|plane|` 任意）与任意朝向，不需要区分象限；
- 它与射线的 `dir + plane·u` 定义完全同源，不会出现"精灵和墙的透视对不上"。

**验证**：`b` 的物理意义是"该精灵在屏幕上的 `cameraX` 乘以深度"。因为 `cameraX = b/a`，代回屏幕公式即可。

### 2.4 行列式为 0 的情况

`det = 0` 意味着 `plane` 与 `dir` 平行（相机矩阵退化），此时 FOV = 180° 或 0°，画面本身已经无意义。正常参数下 `det = ±|plane|·|dir|`（因为两者垂直），例如 `dir=(−1,0)`、`plane=(0,0.66)` 时 `det = 0·0 − (−1)·0.66 = 0.66`。

> 注意 `det` 的符号随朝向变化（转 180° 会变号）。`transformY > 0` 才是"在相机前方"，这个判断对两种符号都成立，因为 `b、a` 是同时乘 `1/det` 的。

---

## 3. 屏幕位置与尺寸

### 3.1 横坐标

在深度 `a` 处，横向偏移 `b` 对应的 `cameraX` 是 `b/a`（因为 `cameraX` 的定义就是"深度 1 处的横向坐标"）。屏幕映射：

```
cameraX = b / a
x_screen = (w/2)·(1 + cameraX) = (w/2)·(1 + b/a)
```

```c
int spriteScreenX = (int)((w / 2.0) * (1.0 + transformX / transformY));
```

### 3.2 尺寸

墙的投影已经建立了 `f_y = h`、世界高度 1 在深度 `a` 处占 `h/a` 像素。精灵默认也是世界高度 1：

```c
int spriteHeight = abs((int)(h / transformY));
int spriteWidth  = abs((int)(h / transformY));   // 正方形精灵
```

若纹理不是正方形（例如 64×32），宽度应乘上 `texWidth/texHeight` 的比例，否则会被拉扁。

### 3.3 四条边与裁剪

```c
int drawStartY = -spriteHeight / 2 + h / 2;
if (drawStartY < 0) drawStartY = 0;
int drawEndY = spriteHeight / 2 + h / 2;
if (drawEndY > h) drawEndY = h;

int drawStartX = -spriteWidth / 2 + spriteScreenX;
if (drawStartX < 0) drawStartX = 0;
int drawEndX = spriteWidth / 2 + spriteScreenX;
if (drawEndX > w) drawEndX = w;
```

用 `[start, end)` 的右开区间，且上界夹到 `h` / `w`（而不是 `h−1`），这样 `drawEnd − drawStart` 正好等于尺寸，不会少画一行。

---

## 4. 深度与排序

### 4.1 为什么必须从远到近画

精灵之间没有深度测试（ZBuffer 只记录墙）。如果先画近的，再画远的，远的会盖住近的。

所以：

1. 计算每个精灵到玩家的**距离平方**（不用开方）；
2. 按距离**从大到小**排序；
3. 依次绘制，近的自然覆盖远的。

```c
for (int i = 0; i < numSprites; i++) {
    spriteOrder[i] = i;
    spriteDistance[i] = (posX-sprite[i].x)*(posX-sprite[i].x)
                      + (posY-sprite[i].y)*(posY-sprite[i].y);
}
sortSprites(spriteOrder, spriteDistance, numSprites);   // 远端在前
```

排序用**欧氏距离**（平方）即可；**绘制时的遮挡用 `transformY`（垂直距离）**。两者不要混用：排序只需要相对顺序，垂直距离才是与 ZBuffer 可比的量。

> 排序的键也可以用 `transformY`，效果一样且更一致；用距离平方只是省一次变换。

### 4.2 为什么不更新 ZBuffer

因为已经按深度排好序，每个像素**最后一次写入**一定来自最近的精灵。所以画精灵时不需要回写 ZBuffer。

要支持"精灵与透明墙交错"或"半透明叠加"，就必须换成排序合并或 2D ZBuffer，见第 4 部分 §8。

### 4.3 排序的稳定性

距离相同的两个精灵（例如并排的柱子），排序结果取决于排序算法是否稳定。视觉上无所谓（它们深度相同），但如果一个有透明像素，顺序会影响叠加效果。需要确定性时，用 `(distance, index)` 作为复合键。

---

## 5. 逐条纹采样

### 5.1 纹理横坐标

条纹 `x` 在精灵矩形内的偏移是 `x − drawStartX_ideal`，其中理想左边界是 `screenX − size/2`。归一化后乘纹理宽：

```c
int texX = (int)(256 * (stripe - (-spriteWidth/2 + spriteScreenX))
                 * texWidth / spriteWidth) / 256;
```

`×256 /256` 是**定点小技巧**：等价于 `floor(偏移比例 × texWidth)`，但全程整数运算，避免每像素一次浮点除法。现代编译器下直接写浮点也一样快，保留它是为了与原文一致。

### 5.2 纹理纵坐标

```c
int d = y*256 - h*128 + spriteHeight*128;      // = 256·(y − (h/2 − size/2))
int texY = ((d * texHeight) / spriteHeight) / 256;
```

化简就是

```
texY = floor( (y − top) / size × texHeight )
```

`128` 的来源：`h/2` 与 `size/2` 都带 0.5，乘 256 后是 `128`，所以用 `h*128` 和 `size*128`。

### 5.3 越界

`texX` 由整数除法得出，理论上在 `[0, texWidth)`；但 `stripe` 跨出精灵范围时（裁剪后一般不会）可能越界。稳妥做法：

```c
if (texX < 0) texX = 0;
if (texX >= texWidth) texX = texWidth - 1;
```

`texY` 同理。原教程依赖循环范围正确，没有做这层保护。

### 5.4 坐标方向

`y` 向下增大，`texY` 也从 0 增到 `texHeight`，纹理不会上下颠倒。如果发现精灵倒立，检查你的纹理加载是否按行优先、以及 `d` 的符号。

### 5.5 性能注记

精灵循环会遍历**整个矩形**，包括完全透明的像素。一个小灯泡（64×64 里只有 20×20 有效）也要做 4096 次查表。

常见优化：

- 给每个纹理预计算**不透明包围盒**（`minX/maxX/minY/maxY`），只遍历这部分；
- 预先剔除屏幕外的精灵（`right < 0 || left >= w`）；
- 排序只在精灵数量变化时做，而不是每帧；
- 若精灵很多，用空间划分（网格桶）只取视锥附近的。

---

## 6. 遮挡：1D ZBuffer

### 6.1 写入

在墙的逐列循环结束处：

```c
ZBuffer[x] = perpWallDist;
```

`perpWallDist` 是**垂直距离**（到相机平面的距离），与 `transformY` 同一量纲。这就是为什么精灵的遮挡判断可以直接比较两者。

### 6.2 判断

```c
if (transformY > 0                        // 在相机前方
    && stripe >= 0 && stripe < w          // 在屏幕内
    && transformY < ZBuffer[stripe])      // 比这一列的墙更近
{
    ... 绘制 ...
}
```

三个条件缺一不可：

1. `transformY > 0`：深度为负表示在背后，投影会翻转成"镜像的精灵"；
2. `stripe` 范围：裁剪后一般满足，但 `screenX` 可能远离屏幕；
3. `transformY < ZBuffer`：严格小于；相等时（精灵正好贴在墙上）通常选择不画，避免 z-fighting。

### 6.3 为什么是 1D 就够

因为精灵是**竖直的平面**：在整个精灵矩形内，深度都是 `a`。而墙的一列也只有一个深度。两者都只需要"每列一个值"，所以 1D 足够。

反例：如果精灵可以倾斜（例如躺在地上的尸体、斜插的旗杆），同一列内深度会变化，1D 就不够了——那时需要 2D ZBuffer（第 4 部分 §8.4）。

---

## 7. 透明与混合

### 7.1 黑色键控（chroma key）

```c
if ((color & 0x00FFFFFF) != 0) buffer[y][stripe] = color;
```

把**纯黑**当作透明色。这是最古老、最省事的 alpha：纹理里留黑边即可。

缺点：精灵内部真正的黑色也会被"抠掉"。解决方法是改用 32 位带 alpha 的纹理（`0xAARRGGBB`），按 alpha 混合。

### 7.2 半透明

```c
// 50% 混合
dst = ((dst >> 1) & 0x7F7F7F) + ((src >> 1) & 0x7F7F7F);
```

逐通道取平均。注意先各自 `>>1` 再相加，否则会溢出到相邻字节。更一般的 alpha：

```
out = src·α + dst·(1−α)      （逐通道，α ∈ [0,1]）
```

### 7.3 什么时候不能用键控

如果精灵要和半透明叠加、或者要被雾影响（见第 4 部分 §10），键控就不够了——需要每像素 alpha。键控只回答"画不画"，不回答"混多少"。

---

## 8. 完整伪代码

```
function drawSprites(buffer, ZBuffer, pos, dir, plane, sprites, w, h):
    # 1. 排序：远 → 近
    order = sort(sprites, key = |sprite.pos - pos|², descending)

    for s in order:
        # 2. 变换到相机空间
        dx = s.x - pos.x;  dy = s.y - pos.y
        det = plane.x*dir.y - dir.x*plane.y
        b = ( dir.y*dx - dir.x*dy) / det
        a = (-plane.y*dx + plane.x*dy) / det
        if a <= 0: continue                       # 在背后

        # 3. 投影
        screenX = (w/2) * (1 + b/a)
        size    = h / a
        top     = h/2 - size/2;  bottom = h/2 + size/2
        left    = screenX - size/2;  right = screenX + size/2

        x0 = max(0, floor(left));   x1 = min(w, ceil(right))
        y0 = max(0, floor(top));    y1 = min(h, ceil(bottom))

        # 4. 逐条纹
        for x in x0 .. x1-1:
            if a >= ZBuffer[x]: continue
            u = (x - left) / size                    # [0,1]
            tx = floor(u * texWidth)
            for y in y0 .. y1-1:
                v  = (y - top) / size
                ty = floor(v * texHeight)
                c  = s.tex[ty][tx]
                if c is not transparent: buffer[y][x] = c
```

注意伪代码用浮点直接算 `u/v`；C++ 版用定点是为了速度，两者等价。

---

## 9. 参考实现（C++）

墙 + 地板 + 精灵，单帧，输出 PPM。与第 2 部分的 `raycaster_floor.cpp` 相比只多了三处：`ZBuffer`、`Sprite` 数组、`drawSprites`。

```cpp
// raycaster_sprites.cpp
// 编译: g++ -O2 -std=c++17 raycaster_sprites.cpp -o raycaster_sprites
// 运行: ./raycaster_sprites  →  raycaster_sprites.ppm

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <algorithm>

const int screenWidth  = 640;
const int screenHeight = 480;
const int texWidth     = 64;
const int texHeight    = 64;
const int mapWidth     = 24;
const int mapHeight    = 24;

int worldMap[mapWidth][mapHeight] =
{
  {8,8,8,8,8,8,8,8,8,8,8,4,4,6,4,4,6,4,6,4,4,4,6,4},
  {8,0,0,0,0,0,0,0,0,0,8,4,0,0,0,0,0,0,0,0,0,0,0,4},
  {8,0,3,3,0,0,0,0,0,8,8,4,0,0,0,0,0,0,0,0,0,0,0,6},
  {8,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6},
  {8,0,3,3,0,0,0,0,0,8,8,4,0,0,0,0,0,0,0,0,0,0,0,4},
  {8,0,0,0,0,0,0,0,0,0,8,4,0,0,0,0,0,6,6,6,0,6,4,6},
  {8,8,8,8,0,8,8,8,8,8,8,4,4,4,4,4,4,6,0,0,0,0,0,6},
  {7,7,7,7,0,7,7,7,7,0,8,0,8,0,8,0,8,4,0,4,0,6,0,6},
  {7,7,0,0,0,0,0,0,7,8,0,8,0,8,0,8,8,6,0,0,0,0,0,6},
  {7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,6,0,0,0,0,0,4},
  {7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,6,0,6,0,6,0,6},
  {7,7,0,0,0,0,0,0,7,8,0,8,0,8,0,8,8,6,4,6,0,6,6,6},
  {7,7,7,7,0,7,7,7,7,8,8,4,0,6,8,4,8,3,3,3,0,3,3,3},
  {2,2,2,2,0,2,2,2,2,4,6,4,0,0,6,0,6,3,0,0,0,0,0,3},
  {2,2,0,0,0,0,0,2,2,4,0,0,0,0,0,0,4,3,0,0,0,0,0,3},
  {2,0,0,0,0,0,0,0,2,4,0,0,0,0,0,0,4,3,0,0,0,0,0,3},
  {1,0,0,0,0,0,0,0,1,4,4,4,4,4,6,0,6,3,3,0,0,0,3,3},
  {2,0,0,0,0,0,0,0,2,2,2,1,2,2,2,6,6,0,0,5,0,5,0,5},
  {2,2,0,0,0,0,0,2,2,2,0,0,0,2,2,0,5,0,5,0,0,0,5,5},
  {2,0,0,0,0,0,0,0,2,0,0,0,0,0,2,5,0,5,0,5,0,5,0,5},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5},
  {2,0,0,0,0,0,0,0,2,0,0,0,0,0,2,5,0,5,0,5,0,5,0,5},
  {2,2,0,0,0,0,0,2,2,2,0,0,0,2,2,0,5,0,5,0,0,0,5,5},
  {2,2,2,2,1,2,2,2,2,2,2,1,2,2,2,5,5,5,5,5,5,5,5,5}
};

struct Sprite { double x, y; int texture; };

// 三个放在空地上的精灵（坐标取格子中心 .5 是习惯，但任意浮点都行）
const int numSprites = 3;
Sprite sprite[numSprites] = {
  {20.5, 11.5, 8},   // 正前方
  {19.5,  4.5, 9},
  {10.5, 10.5, 10}
};

int main()
{
  const double posX = 22.0, posY = 11.5;
  const double dirX = -1.0, dirY = 0.0;
  const double planeX = 0.0, planeY = 0.66;

  std::vector<uint32_t> buffer(screenWidth * screenHeight, 0);
  std::vector<double>   ZBuffer(screenWidth, 1e30);

  std::vector<uint32_t> texture[11];                 // 8 墙 + 3 精灵
  for (int i = 0; i < 11; ++i) texture[i].resize(texWidth * texHeight);

  for (int x = 0; x < texWidth; ++x)
    for (int y = 0; y < texHeight; ++y)
    {
      int xorcolor = (x * 256 / texWidth) ^ (y * 256 / texHeight);
      int ycolor   = y * 256 / texHeight;
      int xycolor  = y * 128 / texHeight + x * 128 / texWidth;
      texture[0][texWidth*y + x] = 65536u * 254u * (x != y && x != texWidth - y);
      texture[1][texWidth*y + x] = xycolor + 256*xycolor + 65536*xycolor;
      texture[2][texWidth*y + x] = 256*xycolor + 65536*xycolor;
      texture[3][texWidth*y + x] = xorcolor + 256*xorcolor + 65536*xorcolor;
      texture[4][texWidth*y + x] = 256*xorcolor;
      texture[5][texWidth*y + x] = 65536u * 192u * (x % 16 && y % 16);
      texture[6][texWidth*y + x] = 65536u * ycolor;
      texture[7][texWidth*y + x] = 128 + 256*128 + 65536*128;

      // 精灵 8: 实心圆（圆外为黑，键控透明）
      double dx = x - texWidth/2.0 + 0.5, dy = y - texHeight/2.0 + 0.5;
      texture[8][texWidth*y + x] = (dx*dx + dy*dy < (texWidth*0.45)*(texWidth*0.45))
                                   ? (65536u*220u + 256u*40u + 40u) : 0u;
      // 精灵 9: 竖条（柱子）
      texture[9][texWidth*y + x] = (x > texWidth/2 - 8 && x < texWidth/2 + 8)
                                   ? (65536u*200u + 256u*180u + 120u) : 0u;
      // 精灵 10: 棋盘方块
      texture[10][texWidth*y + x] = ((x/8 + y/8) % 2)
                                   ? (65536u*80u + 256u*200u + 120u) : 0u;
    }

  // ---------------- 1. 地板 + 天花板 ----------------
  {
    const double posZ = 0.5 * screenHeight;
    const double rdx0 = dirX - planeX, rdy0 = dirY - planeY;
    const double rdx1 = dirX + planeX, rdy1 = dirY + planeY;

    for (int y = screenHeight/2 + 1; y < screenHeight; ++y)
    {
      const int p = y - screenHeight/2;
      const double rowDistance = posZ / p;
      const double stepX = rowDistance * (rdx1 - rdx0) / screenWidth;
      const double stepY = rowDistance * (rdy1 - rdy0) / screenWidth;

      double fx = posX + rowDistance * rdx0;
      double fy = posY + rowDistance * rdy0;

      for (int x = 0; x < screenWidth; ++x)
      {
        const int cellX = (int)std::floor(fx);
        const int cellY = (int)std::floor(fy);
        const int tx = (int)(texWidth  * (fx - cellX)) & (texWidth  - 1);
        const int ty = (int)(texHeight * (fy - cellY)) & (texHeight - 1);
        fx += stepX;
        fy += stepY;

        buffer[y * screenWidth + x] =
            (texture[3][texWidth*ty + tx] >> 1) & 8355711;
        buffer[(screenHeight - 1 - y) * screenWidth + x] =
            texture[6][texWidth*ty + tx];
      }
    }
  }

  // ---------------- 2. 墙 + ZBuffer ----------------
  for (int x = 0; x < screenWidth; ++x)
  {
    const double cameraX = 2.0 * x / screenWidth - 1.0;
    const double rayDirX = dirX + planeX * cameraX;
    const double rayDirY = dirY + planeY * cameraX;

    int mapX = (int)posX, mapY = (int)posY;
    const double deltaDistX = (rayDirX == 0) ? 1e30 : std::fabs(1.0 / rayDirX);
    const double deltaDistY = (rayDirY == 0) ? 1e30 : std::fabs(1.0 / rayDirY);

    int stepX, stepY;
    double sideDistX, sideDistY;
    if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
    else             { stepX =  1; sideDistX = (mapX + 1.0 - posX) * deltaDistX; }
    if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
    else             { stepY =  1; sideDistY = (mapY + 1.0 - posY) * deltaDistY; }

    int hit = 0, side = 0;
    while (!hit)
    {
      if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
      else                       { sideDistY += deltaDistY; mapY += stepY; side = 1; }
      if (worldMap[mapX][mapY] > 0) hit = 1;
    }

    const double perpWallDist = (side == 0) ? (sideDistX - deltaDistX)
                                            : (sideDistY - deltaDistY);
    ZBuffer[x] = perpWallDist;

    const int lineHeight = (int)(screenHeight / perpWallDist);
    int drawStart = -lineHeight / 2 + screenHeight / 2;
    if (drawStart < 0) drawStart = 0;
    int drawEnd = lineHeight / 2 + screenHeight / 2;
    if (drawEnd > screenHeight) drawEnd = screenHeight;

    const int texNum = worldMap[mapX][mapY] - 1;
    double wallX = (side == 0) ? posY + perpWallDist * rayDirY
                               : posX + perpWallDist * rayDirX;
    wallX -= std::floor(wallX);

    int texX = (int)(wallX * texWidth);
    if (side == 0 && rayDirX > 0) texX = texWidth - texX - 1;
    if (side == 1 && rayDirY < 0) texX = texWidth - texX - 1;

    const double step = 1.0 * texHeight / lineHeight;
    double texPos = (drawStart - screenHeight / 2 + lineHeight / 2) * step;
    for (int y = drawStart; y < drawEnd; ++y)
    {
      const int texY = (int)texPos & (texHeight - 1);
      texPos += step;
      uint32_t color = texture[texNum][texHeight * texY + texX];
      if (side == 1) color = (color >> 1) & 8355711;
      buffer[y * screenWidth + x] = color;
    }
  }

  // ---------------- 3. 精灵 ----------------
  int    order[numSprites];
  double dist[numSprites];
  for (int i = 0; i < numSprites; ++i)
  {
    order[i] = i;
    dist[i] = (posX - sprite[i].x) * (posX - sprite[i].x)
            + (posY - sprite[i].y) * (posY - sprite[i].y);
  }
  // 从远到近
  std::sort(order, order + numSprites, [&](int a, int b) { return dist[a] > dist[b]; });

  const double invDet = 1.0 / (planeX * dirY - dirX * planeY);

  for (int i = 0; i < numSprites; ++i)
  {
    const Sprite& s = sprite[order[i]];
    const double spriteX = s.x - posX;
    const double spriteY = s.y - posY;

    const double transformX = invDet * ( dirY * spriteX - dirX * spriteY);
    const double transformY = invDet * (-planeY * spriteX + planeX * spriteY);
    if (transformY <= 0) continue;                       // 背后

    const int spriteScreenX = (int)((screenWidth / 2.0) * (1.0 + transformX / transformY));
    const int spriteHeight  = (int)std::fabs(screenHeight / transformY);
    const int spriteWidth   = spriteHeight;
    if (spriteHeight <= 0) continue;                     // 太远，小于 1 像素

    int drawStartY = -spriteHeight / 2 + screenHeight / 2;
    if (drawStartY < 0) drawStartY = 0;
    int drawEndY = spriteHeight / 2 + screenHeight / 2;
    if (drawEndY > screenHeight) drawEndY = screenHeight;

    int drawStartX = -spriteWidth / 2 + spriteScreenX;
    if (drawStartX < 0) drawStartX = 0;
    int drawEndX = spriteWidth / 2 + spriteScreenX;
    if (drawEndX > screenWidth) drawEndX = screenWidth;

    for (int stripe = drawStartX; stripe < drawEndX; ++stripe)
    {
      if (transformY >= ZBuffer[stripe]) continue;

      const int texX = (int)(256.0 * (stripe - (-spriteWidth / 2 + spriteScreenX))
                             * texWidth / spriteWidth) / 256;
      if (texX < 0 || texX >= texWidth) continue;

      for (int y = drawStartY; y < drawEndY; ++y)
      {
        const int d = y * 256 - screenHeight * 128 + spriteHeight * 128;
        const int texY = ((d * texHeight) / spriteHeight) / 256;
        if (texY < 0 || texY >= texHeight) continue;

        const uint32_t color = texture[s.texture][texWidth * texY + texX];
        if ((color & 0x00FFFFFF) != 0)                   // 黑色透明
          buffer[y * screenWidth + stripe] = color;
      }
    }
  }

  // ---------------- 4. 输出 ----------------
  FILE* f = std::fopen("raycaster_sprites.ppm", "wb");
  if (!f) return 1;
  std::fprintf(f, "P6\n%d %d\n255\n", screenWidth, screenHeight);
  for (int y = 0; y < screenHeight; ++y)
    for (int x = 0; x < screenWidth; ++x)
    {
      const uint32_t c = buffer[y * screenWidth + x];
      unsigned char rgb[3] = {
        (unsigned char)((c >> 16) & 255),
        (unsigned char)((c >>  8) & 255),
        (unsigned char)( c        & 255)
      };
      std::fwrite(rgb, 1, 3, f);
    }
  std::fclose(f);
  return 0;
}
```

几个实现细节：

- `ZBuffer` 在墙循环里写，精灵循环里读。初始化成 `1e30` 是为了"墙没有覆盖的列"也能正常画精灵（虽然这里墙覆盖全屏）。
- 精灵纹理 8/9/10 是程序生成的**带黑底**图，正好演示键控透明。
- `order` 的排序用 lambda 按距离降序；等距时顺序不保证，详见 §4.3。

---

## 10. 验收测试向量

### 10.1 环境

`w = 640`，`h = 480`，`pos = (22, 11.5)`，`dir = (−1, 0)`，`plane = (0, 0.66)`。
于是 `det = 0·0 − (−1)·0.66 = 0.66`，`invDet = 1.515152`。

### 10.2 期望值

| # | 精灵位置 | `b` (transformX) | `a` (transformY) | `screenX` | `size` | 屏幕矩形 | `texX`（中心条纹） |
|---|---|---|---|---|---|---|---|
| A | (20.5, 11.5) | 0 | **1.5** | **320** | **320** | x 160–480, y 80–400 | 32 |
| B | (21.0, 12.0) | 0.757576 | **1.0** | **562** | **480** | x 322–639, y 0–480 | 32 |
| C | (22.5, 11.5) | 0 | **−1.5** | — | — | **不绘制**（背后） | — |

### 10.3 逐项解释

**A**（正前方 1.5 格）：
`d = (−1.5, 0)`；`b = 1.515152·(0·(−1.5) − (−1)·0) = 0`；`a = 1.515152·(−0.66·(−1.5) + 0) = 1.5`。
`screenX = 320·(1+0) = 320`；`size = 480/1.5 = 320`；矩形 `[160,480]×[80,400]`；中心条纹 `x=320` 的 `texX = 32`。

**B**（斜前方）：
`d = (−1, 0.5)`；`b = 1.515152·(0 + 1·0.5) = 0.757576`；`a = 1.515152·(0.66·1 + 0) = 1.0`。
`screenX = 320·1.757576 = 562.42 → 562`；`size = 480`，所以 `drawStartX = 562−240 = 322`，`drawEndX = 802` 被裁到 640。
中心条纹 562 的 `texX = 32`（正好是精灵水平中心）。

**C**：`a = 1.515152·(0.66·0.5) = −0.5 < 0`，必须跳过。若没跳过，会出现一个左右镜像、位置错误的"幽灵"精灵。

### 10.4 性质检查

1. **大小与距离成反比**：把 A 的精灵移到 3 格外（`(19,11.5)`），`size` 应变成 160，矩形高度减半。
2. **水平居中**：精灵正好在视线正前方时 `b = 0`、`screenX = w/2`。
3. **屏幕移动的速度**：精灵沿垂直于视线的方向移动 1 格，`screenX` 的变化量应约为 `(w/2)·(1/a)`——越近移动越快（视差）。
4. **遮挡**：把 A 的精灵移到墙后（例如 `(17.5,11.5)`，中间隔着墙），应完全不可见。
5. **贴墙**：精灵紧贴墙面时（`a ≈ perpWallDist`），不应该闪烁——用严格小于号可避免 z-fighting。
6. **透明**：精灵纹理的黑色边框不应出现黑框；若出现，说明键控判断写错（例如用了 `!= 0` 而不是 `& 0xFFFFFF`，把 alpha 也算进去了）。
7. **排序**：放两个精灵在同一条视线上（一近一远），近的必须完整覆盖远的，而不是相反。

---

## 11. 缩放、贴地、悬浮

### 11.1 三个参数

| 参数 | 作用 | 典型值 |
|---|---|---|
| `uDiv` | 宽度除以它 | 1（原大）、2（半宽） |
| `vDiv` | 高度除以它 | 1、2 |
| `vMove` | 世界单位的高度偏移（正 = 向下） | 0（居中）、纹理高度的一半（贴地） |

```c
int vMoveScreen = (int)(vMove / transformY);        // 世界偏移 → 屏幕像素

int spriteHeight = (int)std::fabs(h / transformY) / vDiv;
int spriteWidth  = (int)std::fabs(h / transformY) / uDiv;

int drawStartY = -spriteHeight / 2 + h / 2 + vMoveScreen;
int drawEndY   =  spriteHeight / 2 + h / 2 + vMoveScreen;
```

### 11.2 为什么 `vMove` 要除以深度

`vMove` 是世界单位（比如"离地 0.5 米"），投影到屏幕上要除以深度、乘以焦距：

```
屏幕偏移 = vMove · f_y / a = vMove · h / a
```

代码里写成 `vMove / transformY`，等价于 `vMove` 已经以"像素/焦距"为单位。它与墙的 `jump / perpWallDist` 是同一个道理（第 4 部分 §2.3）。

### 11.3 贴地与悬浮

- 精灵默认"垂直居中"——即它的中心在视线高度（0.5）。
- 要让一个高 1 的精灵站在地上（底边在 y=1 的屏幕位置），需要下移 `0.5` 个世界单位：`vMove = 0.5`（若纹理高度是 64，则 `vMove = 32`，取决于单位约定）。
- 悬空的灯：`vMove = −0.2`（上移）。

> 注意 `vMove` 的正负号与你的屏幕 y 方向一致：y 向下为正，所以"向下移动"是正值。

### 11.4 每个精灵独立参数

把 `uDiv/vDiv/vMove` 放进 `Sprite` 结构体，就能让桶、灯、柱子各有各的尺寸和高度。这是 Wolfenstein 3D 的做法。

---

## 12. 定向精灵（8 向）

单个纹理的精灵无论从哪个方向看都是同一张脸。要做出"绕到背后偷袭"的效果，需要**每个方向一张图**，通常是 8 个方向：

```
θ = atan2(posY − s.y, posX − s.x)        # 从精灵指向玩家的角度
idx = round(θ / (2π/8)) mod 8            # 0..7
```

细节与坑（角度基准、敌人朝向、纹理顺序校准）在第 4 部分 §3 详述。

---

## 13. 故障对照表

| 症状 | 根因 | 修复 |
|---|---|---|
| 精灵完全不见 | `a <= 0` 判反了 / 被 ZBuffer 挡了 | 检查 `transformY > 0` 与 `< ZBuffer` |
| 精灵左右镜像 | 在背后仍绘制 | 加 `transformY > 0` |
| 精灵巨大/占满屏 | `a` 太小或用了欧氏距离 | 用垂直深度 `a`，别用 `sqrt` |
| 精灵位置偏移、不跟墙 | 逆矩阵 `det` 或符号错 | 逐项核对 §2.2 |
| 精灵随相机旋转而"滑" | 用了屏幕坐标而非世界坐标 | `d = s − pos` 必须在世界系 |
| 近处精灵遮住远处墙 | 没写 ZBuffer / 顺序错 | 先墙后精灵，墙循环里存 `perpWallDist` |
| 远处精灵盖住近处精灵 | 排序方向反了 | 从远到近（距离降序） |
| 精灵有黑框 | 键控判断错 | 用 `(c & 0xFFFFFF) != 0` |
| 精灵内部该黑的地方透明了 | 纯黑键控的固有缺陷 | 改用 alpha 通道 |
| 精灵上下颠倒 | 纹理行序反了 | 检查加载与 `texY` 方向 |
| 精灵被拉伸 | 宽高用了同一公式但纹理非正方形 | 宽度乘 `texW/texH` |
| 精灵边缘有 1 像素竖线 | `texX` 越界/裁剪差一 | 加范围检查，用 `[start,end)` |
| 贴墙时闪烁 | `<=` / `<` 边界 | 用严格小于，或加 epsilon |
| 转身后精灵突然消失 | `det` 变号导致 `a` 判据不稳 | 用 `transformY > 0`，不依赖 `det` 符号 |

---

## 14. 参数速查

| 名称 | 含义 | 取值 | 单位 | 约束 |
|---|---|---|---|---|
| `sprite.x/y` | 精灵世界坐标 | 浮点，可非 .5 | 格 | 通常在空地 |
| `sprite.texture` | 纹理下标 | 0..n−1 | — | 指向精灵纹理数组 |
| `det` | 相机矩阵行列式 | `±0.66` | — | 不能为 0 |
| `transformX` (b) | 横向偏移 | 任意 | 格·(深度) | |
| `transformY` (a) | 深度 | > 0 才可见 | 格 | 与 ZBuffer 同量纲 |
| `spriteScreenX` | 屏幕横坐标 | 可越界 | 像素 | 会被裁剪 |
| `spriteHeight/Width` | 屏幕尺寸 | `h/a` | 像素 | |
| `ZBuffer[x]` | 每列墙深度 | `perpWallDist` | 格 | 初始化 1e30 |
| `uDiv/vDiv` | 尺寸除数 | 1,2,4… | — | > 0 |
| `vMove` | 竖直偏移 | 世界单位 | 格 | 正 = 向下 |

---

## 15. 出处与延伸

- 原文：Lode Vandevenne, *Raycasting III: Sprites*，<https://lodev.org/cgtutor/raycasting3.html>
- 下一篇（扩展）：<https://lodev.org/cgtutor/raycasting4.html>
- 精灵的"永远面向相机"在这里是硬假设。打破它的两条路：**定向精灵**（每 45° 一张图，见第 4 部分 §3）与**多角度敌人**（再叠加自身朝向，见第 4 部分 §3.4）。

---

# 第 4 部分　扩展（Raycasting IV）

> 对应原文 *Raycasting IV: Directional Sprites, Doors, And More*（lodev.org/cgtutor/raycasting4.html，2017）。
>
> ⚠️ **重要前提**：原文自述"不包含示例代码、图片或公式，只给高层次描述"。因此本部分的性质与前三个部分不同——它把原文的**设计意图**补成了**可实现的数学与伪代码**。凡属补充推导的地方，文中会标注"（推导）"；凡属原文明确结论的地方，直接陈述。所有扩展都建立在同一个基础渲染器上（墙 + 地板 + 精灵），坐标系与前三个部分一致。

**一句话**：这一部分不是新算法，而是一组**正交的扩展**——它们各自只改基础渲染器的一小段：相机加一个屏幕平移、几何求交换成线段、深度测试换成 2D、颜色写入加一次混合。

---

## 0. 一页速记

| 特性 | 最小改动 | 核心公式 |
|---|---|---|
| 抬头/低头 | 墙、精灵的 `drawStart/drawEnd` 加 `pitch` | 地平线 `y_h = h/2 + pitch` |
| 跳/蹲 | 同上，但偏移随深度衰减 | `off = h·jump / d` |
| 定向精灵 | 按角度选纹理 | `idx = round(atan2(Δy,Δx)/(2π/8)) & 7` |
| 薄墙 | 格子内做**线段**求交，未命中就继续 DDA | `t = cross(A−P, D)/cross(R, D)` |
| 门 | 线段长度 `1 − timer`，纹理随 `timer` 平移 | `u = frac(s ± timer)` |
| 秘密墙 | 线段整个后移，到终点换格子 | `seg += timer·n` |
| 45° / 圆柱 | 换成斜线段 / 圆求交 | 圆：`t = (−b ± √(b²−4ac))/2a` |
| 透明墙 | 记录命中列表，反序绘制；或 2D ZBuffer | 按深度从远到近 |
| 动画纹理 | 纹理坐标加时间偏移 | `u' = frac(u + t·v)` |
| 雾 | 颜色与雾色混合 | `c' = (1−f)c + f·fog` |
| 传送门 | 射线在出口继续 | `P' = exit`，`R' = R`（镜子：`R' = R − 2(R·n)n`） |
| 碰撞 | 用同一条 DDA 走一遍 | 停在命中点前 `radius` 处 |

---

## 1. 总览与建议实现顺序

原文列出的扩展并非彼此独立，有些依赖前面的基础设施：

```
基础渲染器（墙 + 地板 + 精灵）
   │
   ├─ 1. 2D Z-Buffer ──────────────┐   （透明墙、传送门、半透明都依赖它或依赖排序）
   │                               │
   ├─ 2. 薄墙 ──┬─ 门 ── 秘密墙     │
   │            ├─ 栅栏 / 半墙      │
   │            └─ 45° / 圆柱       │
   │                               │
   ├─ 3. 精灵扩展：定向精灵 ── 敌人/武器
   │
   ├─ 4. 相机扩展：pitch / jump / roll
   │
   └─ 5. 画面效果：动画纹理、雾
```

**建议顺序**（每一步都能独立跑起来再进下一步）：

1. 先做 **2D ZBuffer**——它让后面所有"绘制顺序"问题消失。
2. 再做 **薄墙**——它是门、栅栏、推墙、斜坡的共同基础。
3. 然后 **门 / 秘密墙**（状态机 + 动画）。
4. 再 **定向精灵**（只改选纹理，改动最小）。
5. **pitch / jump** 最后做——它会同时影响墙、地板、精灵三处的投影，是最"全局"的改动。
6. 雾、动画纹理随时可加。

---

## 2. 垂直视角与位置：pitch / jump / roll

### 2.1 为什么不能真转相机

真正的抬头是把相机的朝向绕 x 轴旋转，那样墙的竖边会变成斜的（收敛到新的灭点）。但 raycasting 的根本假设是"每条竖条纹对应一个竖直平面"，墙的竖边**必须保持竖直**。

所以这里做的是**屏幕空间的整体平移**：不是转相机，而是把画面整体上下挪。原文称之为"不透视正确，但角度不大时足够可信"。

### 2.2 Pitch（抬头/低头）

```
drawStart += pitch
drawEnd   += pitch
y_horizon  = h/2 + pitch
```

- `pitch > 0` = 抬头（世界向下移，地平线下降到屏幕下方）。
- 地板/天花板：`p = y − y_horizon`，`rowDistance = posZ / p`。
- 天花板镜像行：`y' = 2·y_horizon − y`（不再关于 `h/2` 对称）。
- 精灵：`drawStartY += pitch`，`drawEndY += pitch`。

```c
// 墙
int drawStart = -lineHeight / 2 + screenHeight / 2 + pitch;
int drawEnd   =  lineHeight / 2 + screenHeight / 2 + pitch;
```

**约束**：`|pitch| < h/2`，否则地平线移出屏幕，地板或天花板会整片消失（数学上仍成立，只是没东西可画）。

**失真**：pitch 越大，墙的上下边越"不收敛"——近处墙顶与远处墙顶不会指向同一个灭点。一般控制在 ±h/6 以内看起来还可以。

> 记住：pitch 是**屏幕平移**，不是相机旋转。FOV、`dir`、`plane` 都不变。

### 2.3 Jump（相机高度变化）

设相机高度为 `z = 0.5 + jump`（`jump` 以世界单位计，正 = 上升）。墙的顶边世界高度 1、底边 0：

```
y_top    = h/2 − f_y·(1 − z)/d
y_bottom = h/2 − f_y·(0 − z)/d
```

两式相减仍是 `f_y/d`，所以**墙高不变，整面墙平移**：

```
offset = f_y·jump / d = h·jump / d
```

```c
int drawStart = -lineHeight/2 + h/2 + pitch + (int)(h * jump / perpWallDist);
int drawEnd   =  lineHeight/2 + h/2 + pitch + (int)(h * jump / perpWallDist);
```

原文写作 `jump / perpWallDist`，那是因为它的 `jump` 变量已经以**像素/焦距**为单位（`J = h·jump`）。两种写法等价：

| 单位 | 公式 |
|---|---|
| 世界单位 `j` | `off = h·j / d` |
| 像素单位 `J` | `off = J / d` |

> ⚠️ 量纲搞混是这里最常见的 bug：直接用 `jump/d` 而 `jump` 又是世界单位，墙的位移会小 `h` 倍（几乎看不出来），或者反过来大到离谱。

### 2.4 Jump 对地板/天花板的影响

相机高度变了，地板到眼睛的距离也变了：

```
posZ_floor = h·(0.5 + jump)
posZ_ceil  = h·(0.5 − jump)
```

于是

```
地板：  d = posZ_floor / p          （p 为地平线以下的偏移）
天花板：d = posZ_ceil  / p_up       （p_up 为地平线以上的偏移）
```

**关键后果**：上下不再对称，**不能再"一份纹理坐标写两行"**。必须分别计算。这也是 jump 比 pitch 更麻烦的原因（对比第 2 部分 §5.1）。

### 2.5 两者组合

```
屏幕偏移 = pitch + h·jump / d
```

对墙、精灵都是同一个式子；对地板/天花板则分别用各自的 `posZ`。伪代码：

```
function projectWall(d):
    off = pitch + h*jump/d
    lineH = h/d
    return (h/2 - lineH/2 + off, h/2 + lineH/2 + off)

function projectSprite(a):          # a = transformY
    size = h/a
    off  = pitch + h*jump/a
    return (h/2 - size/2 + off, h/2 + size/2 + off)

function floorRow(y):
    p = y - (h/2 + pitch)
    if p <= 0: return SKIP
    return h*(0.5+jump)/p

function ceilRow(y):
    p = (h/2 + pitch) - y
    if p <= 0: return SKIP
    return h*(0.5-jump)/p
```

### 2.6 Roll（翻滚）

原文只给了概念，没有实现。要点：

- 数学上，把屏幕坐标系绕中心旋转 `roll` 角即可；射线的计算完全不变，**只是每条"列"在屏幕上是斜的**。
- 90° 时退化为"水平扫描线"，容易实现。
- 其他角度会有**空洞**：斜着画竖线，像素网格覆盖不满。原文猜测"把线画粗、相邻线重叠"可行，但没有验证。

**建议**：除非有明确需求，不要做 roll。它破坏"每列一条连通竖线"的假设，后面所有按列的数据结构（ZBuffer、精灵条纹）都要重做。

---

## 3. 定向精灵（8 向）

### 3.1 原理

单纹理精灵无论从哪看都是同一张脸。给同一个物体准备 **8 张图**（每 45° 一张），绘制时按"观察方向"选一张，就有了体积感。

### 3.2 选图公式

```
Δx = posX − sprite.x
Δy = posY − sprite.y
θ  = atan2(Δy, Δx)                    # 从精灵指向玩家的角度
idx = round(θ / (2π/8)) & 7           # 0..7
```

```c
const double PI = 3.14159265358979323846;

double dx = posX - s.x, dy = posY - s.y;
double theta = std::atan2(dy, dx);                 // (−π, π]
int idx = (int)std::lround(theta / (PI / 4.0)) & 7;
```

`& 7` 处理 `round(π/(π/4)) = 4` 之类的边界，也对负角度有效（二进制补码下 `& 7` 等价于模 8）。

### 3.3 角度基准与校准

`atan2(dy, dx)` 的 0° 指向 **+x**。但美术资源里的"第 0 张"未必朝 +x。所以实际实现通常是：

```
idx = (round(θ / (π/4)) + textureOffset) & 7
```

`textureOffset` 由你在第一张图上试出来（转一圈看哪张"正面朝你"）。

> 原文写的是"take the atan2 of dx and dy"，即 `atan2(dx, dy)`——那是以 **+y** 为 0° 的约定。两种都能用，差别只是 `textureOffset` 不同。**关键是全场统一**。

### 3.4 敌人：还要减去自身朝向

静态物体（椅子、树）的 8 张图是**世界固定**的，只取决于玩家在它的哪个方位。

会转身的敌人则不同：你看到的是它的哪一面，取决于**它的朝向**与你相对它的方位之差：

```
θ_rel = θ_player_from_enemy − enemy.facing
idx   = (round(θ_rel / (π/4)) + offset) & 7
```

> 原文在"Enemies"一节明确点出这一点："the angle between player and enemy on the 2D map, and the looking direction of the enemy（注意玩家朝向无关）"。

### 3.5 坑

- **角度方向的 y 轴**：地图 y 向下，`atan2` 的正角在屏幕上是顺时针。若你的 8 张图按逆时针编号，整体会反。
- **8 张图的顺序**：必须与 `textureOffset` 一起校准，别只看一张对不对。
- **接缝跳变**：8 个方向意味着每 45° 跳一次；远看没问题，近看会觉得"咔哒"。想要平滑，可以在两张相邻图之间按角度做 alpha 混合（代价是 2 倍采样）。
- **镜像**：如果只画了 4 张，可以靠水平翻转凑 8 张，但要注意翻转后光照方向也会反。

---

## 4. 薄墙

### 4.1 与实心墙的区别

实心墙占满整个格子，射线进入格子就一定命中。薄墙只是格子内的一条**线段**：

```
+------+------+------+
|      |      |      |
|      |------|      |     ← 这条线是"墙"
|      |      |      |
+------+------+------+
```

射线进入这个格子后，**可能命中，也可能穿过去**。所以：

- 命中 → 结束 DDA，按普通墙绘制；
- 未命中 → 继续 DDA 到下一格。

### 4.2 线段求交（通用公式）

射线 `P + tR`，线段 `A + s(B−A)`，`s ∈ [0,1]`：

```
D = B − A
denom = cross(R, D) = R.x·D.y − R.y·D.x
t = cross(A − P, D) / denom
s = cross(A − P, R) / denom
```

有效条件：`denom ≠ 0`、`t > 0`、`0 ≤ s ≤ 1`。

```c
static inline double cross2(double ax, double ay, double bx, double by)
{ return ax*by - ay*bx; }

// 返回 1 表示命中，t 为射线参数（也就是垂直距离）
int raySegment(double px, double py, double rx, double ry,
               double ax, double ay, double bx, double by, double* tOut)
{
    double dx = bx - ax, dy = by - ay;
    double denom = cross2(rx, ry, dx, dy);
    if (std::fabs(denom) < 1e-12) return 0;

    double wx = ax - px, wy = ay - py;
    double t = cross2(wx, wy, dx, dy) / denom;
    double s = cross2(wx, wy, rx, ry) / denom;

    if (t <= 0.0 || s < 0.0 || s > 1.0) return 0;
    *tOut = t;
    return 1;
}
```

> **为什么 `t` 就是垂直距离**：第 1 部分 §6.2 证明过 `dir·r = 1`，所以沿射线走 `t` 的深度正好是 `t`。薄墙的 `t` 可以直接和 `ZBuffer` 比较，不需要额外换算。

### 4.3 轴对齐特化（更快，也更不容易错）

薄墙通常只有两种朝向，直接解一元方程即可：

```c
// 竖直薄墙：x = X0, y ∈ [Y0, Y1]
if (rayDirX != 0) {
    double t = (X0 - posX) / rayDirX;
    if (t > 0) {
        double hy = posY + t * rayDirY;
        if (hy >= Y0 && hy <= Y1) { /* 命中，距离 = t */ }
    }
}

// 水平薄墙：y = Y0, x ∈ [X0, X1]
if (rayDirY != 0) {
    double t = (Y0 - posY) / rayDirY;
    if (t > 0) {
        double hx = posX + t * rayDirX;
        if (hx >= X0 && hx <= X1) { /* 命中，距离 = t */ }
    }
}
```

### 4.4 在 DDA 中的位置

```
进入格子 (mapX, mapY) 后：
    若该格有薄墙:
        在"该格坐标系"里构造线段（用 offset 参数，默认 0.5 表示居中）
        求交；命中则记录 t、side、线段参数 s，结束
    若未命中:
        继续 DDA
```

**必须注意**：求交时线段的端点要限制在**当前格子内**（`[mapX, mapX+1] × [mapY, mapY+1]`），否则射线可能在很远的格子里"命中"一个不属于它的墙。

### 4.5 纹理坐标

```c
// 竖直薄墙（x = 常数、沿 y 延伸）：用命中点的 y
double u = hitY - floor(hitY);          // ∈ [0,1)

// 水平薄墙（y = 常数、沿 x 延伸）：用命中点的 x
double u = hitX - floor(hitX);

int texX = (int)(u * texWidth);
```

镜像规则与实心墙相同（按射线方向翻转），否则两侧纹理朝向不一致。

### 4.6 偏移与变体

薄墙不必在格子正中。给每个格子一个 `offset ∈ (0,1)`：

```
X0 = mapX + offset          // 竖直薄墙
Y0 = mapY + offset          // 水平薄墙
```

这样同一套代码就能做出"靠墙的护墙板""偏离中心的隔断"等效果。原文给了两种偏移的俯视图。

---

## 5. 门

### 5.1 几何：H 形

门比薄墙多了**厚度**：两条侧边（门框）+ 门面。俯视像一个 `H`：

```
+------+      +------+
|      |      |      |
|      |=----=|      |     ← 两条短竖线是门框的侧边，中间是门面
|      |      |      |
+------+      +------+
```

- **门面**：决定你看到什么（纹理、开合动画）。
- **侧边**：门打开时你能看到门的厚度；不做也不影响主体效果。
- 侧边需要单独求交，且只在门"半开"时可见。

### 5.2 状态机

两个数组（按格子索引）：

| 数组 | 类型 | 含义 |
|---|---|---|
| `doorState[x][y]` | int | 0 = 关，1 = 正在开，2 = 开，3 = 正在关，4 = 秘密墙，5–8 = 秘密墙推动方向 |
| `doorTimer[x][y]` | float | 0 = 全关，1 = 全开 |

按空格：

```
若玩家正前方的格子是门（state 0 或 2）：
    state = (state == 0) ? 1 : 3
```

每帧（所有门）：

```
if state == 1: timer += dt / openTime
if state == 3: timer -= dt / openTime

if timer <= 0: timer = 0; state = 0
if timer >= 1: timer = 1; state = 2
```

> `dt` 是秒，不是帧数——否则开门速度会随帧率变化。

### 5.3 绘制：滑动 + 纹理平移

门的可见线段长度随 `timer` 缩短：

```
L = 1 − timer
```

线段从**铰链端**开始，长度 `L`。纹理坐标要跟着平移，让纹理看起来"滑进墙里"：

```
u = frac(s + timer)        // s 是沿门洞的归一化位置 ∈ [0,1]
```

或（取决于铰链在哪一侧）

```
u = frac(s − timer)
```

```c
// 门洞从 hinge 到 hinge+1（沿 y 或 x）
double L = 1.0 - timer;
if (s <= L) {                       // 只画还露在外面的部分
    double u = s + timer;           // 纹理随门滑入
    int texX = (int)(u * texWidth) & (texWidth - 1);
    // ... 正常绘制这一条纹
}
```

**关键**：`timer = 1` 时 `L = 0`，门完全消失——此时这一格**不再做求交**，射线直接穿过去。否则你会看到一条零厚度的"幽灵门"。

### 5.4 门的碰撞

门开着才能过。判定条件可以是 `timer > 0.9`（或按你的门宽算实际间隙），否则把这一格当作实心。

> 原文没有细讲碰撞，但这是必须补的：只做渲染不做碰撞，玩家会撞在"空气"上。

### 5.5 多门与性能

- 每格一个 timer 是最简单的，内存是 `地图大小 × 8 字节`。
- Wolfenstein 3D 用的是"64 个 timer + 门指向 timer"，省内存但限 64 扇门。
- 每帧更新时可以只遍历"正在动"的门（维护一个活动列表），而不是全图扫描。

---

## 6. 秘密推墙

### 6.1 与门的区别

门是**横向**缩进；秘密墙是**整块向后**移动，而且移完之后这一格要变成空地。

```
推动前           推动中            推动后
+------+         +------+          +------+
|      |         |      |          |      |
|  ██  |         |  ██→ |          |      |  ← 这一格空了
|      |         |      |          |      |
+------+         +------+          +------+
```

### 6.2 状态与方向

复用门的两个数组：

- `state = 4`：秘密墙，尚未被推。
- `state = 5/6/7/8`：正在被推，数字表示推动方向（北/东/南/西）。
- `timer`：推动进度 0 → 1。

玩家按空格时，若前方格子 `state == 4`，根据玩家面向设置成 5–8，`state` 进入动画。

### 6.3 绘制

墙面向后移动 `timer` 个格子：

```
segPos = basePos − timer · n        （n 是面向玩家的法线）
```

也就是说，墙的线段不再是格子边界，而是**格子内部**（甚至已经移到下一格）。求交时用这条移动后的线段。

> 原文强调：Wolfenstein 3D 的做法是"只移动可见的那两个面"，因为一个格子里的墙实际上只画了朝向玩家的两面（背面根本不存在）。所以推墙时看起来像"两面墙在滑"，而不是一个立方体在滑。

### 6.4 完成时：搬格子

`timer` 到达 1 时：

```
1. 把当前格子设为空地（map = 0）
2. 计算"下一格" = 当前格 + 推动方向
3. 若下一格是空地：
       map[下一格] = 墙
       state[下一格] = 原来的 5–8
       timer[下一格] = 0
   否则：
       停止（墙卡住了）
```

这样就得到"墙一直往里滑，直到撞上别的墙"的效果——正是 Wolfenstein 3D 的暗门。

### 6.5 必须夹在墙中间

如果秘密墙是**独立**的（左右没有别的墙），推动时你会看到它变成一个"薄片"滑走，非常出戏。原文专门用俯视图解释了这一点，并建议把暗门放在两堵墙之间。

### 6.6 伪代码

```
每帧:
  for 每个 state ∈ {5,6,7,8} 的格子:
      timer += dt / pushTime
      if timer >= 1:
          map[cell] = 0
          next = cell + dirOf(state)
          if map[next] == 0:
              map[next] = wallId
              state[next] = state
              timer[next] = 0
          state[cell] = 0; timer[cell] = 0
```

---

## 7. 其他墙形

所有这些都沿用"线段求交 + 未命中就继续 DDA"的框架，只是线段的数量和形状不同。

### 7.1 半墙 / 小方块

线段更短（不占满格子）：

```
竖直：y ∈ [mapY + 0.25, mapY + 0.75]
水平：x ∈ [mapX + 0.25, mapX + 0.75]
```

俯视是小方块，第一人称看是"细柱子"。高度仍是满格（raycasting 不做高度变化）。

### 7.2 栅栏 / 缝隙

一条线段拆成多条小线段：

```
栅栏：x 方向每隔 0.25 放一段，共 3 段
缝隙：只在两端各留 0.15 的实体
```

逐段求交，全都没命中就穿过去。这样就有了**不需要 Z-Buffer 的透视墙**——因为缝隙本来就没画东西。

### 7.3 45° 斜墙

线段从格子角到格子角：

```
( mapX,       mapY      ) → ( mapX+1, mapY+1 )    // "\"
( mapX+1,     mapY      ) → ( mapX,   mapY+1 )    // "/"
```

求交公式不变。**额外问题**：明暗。原来只有"x 侧 / y 侧"两档亮度，现在斜墙需要**两档中间**的亮度：

```
shade = (side == x-side) ? 0.5 : 0.75     // 举例：介于两档之间
```

### 7.4 圆柱

线-圆求交：

```
|P + tR − C|² = r²
a = R·R
b = 2·R·(P − C)
c = |P − C|² − r²
t = (−b ± √(b² − 4ac)) / (2a)      取较小的正根
```

纹理坐标用**极角**：

```
u = (atan2(hitY − C.y, hitX − C.x) + π) / (2π)
```

明暗按法线（即 `hit − C` 的方向）连续变化，档位越多越平滑——原文说"the more the smoother"。

### 7.5 统一抽象

```c
struct Shape {
    int type;          // SEGMENT / CIRCLE / ...
    double ax, ay, bx, by, cx, cy, r;
};
// 每种 shape 提供一个 intersect(ray) -> t, u, normal
```

这样 DDA 循环只需要"遍历当前格子里的 shape 列表"，不必为每种形状写分支。

---

## 8. 透明墙与 Z-Buffer

### 8.1 问题

透明墙（玻璃、栏杆、火焰）不能"命中即停"——后面的东西还要画。于是需要记住沿途所有半透明/透明的命中。

### 8.2 方案 A：记录列表，反序绘制

```
射线前进时：
    命中透明薄墙 → 记下 (t, 格子, 面)
    命中毒墙     → 停止，记下 (t, 格子, 面)
绘制时：
    从最远的开始（列表反序）画到最近
```

代价：每条射线一个动态数组（可以用固定大小的小数组，上限比如 8 层）。

### 8.3 与精灵合并

精灵是**预先排序**的，透明墙是**逐列才知道**的。合并方法：两边都已经是"从远到近"，做一次**归并**（O(N)）即可。

```
i = 0 (精灵, 从远到近), j = 0 (透明墙, 从远到近)
while 还有元素:
    若 spriteDist[i] > wallDist[j]: 画精灵; i++
    否则:                          画透明墙; j++
```

### 8.4 方案 B：2D Z-Buffer

给每个**像素**存一个深度：

```c
std::vector<float> zbuf(w*h, 1e30f);      // 每帧清成 +∞

void put(int x, int y, double depth, uint32_t c) {
    if (depth < zbuf[y*w + x]) {
        zbuf[y*w + x] = (float)depth;
        buffer[y*w + x] = c;
    }
}
```

于是墙、精灵、透明墙可以**任意顺序**绘制，永远是最近的赢。

- 内存：`w·h·4` 字节（1080p 约 8 MB）。
- 缺点：**半透明不行**——它需要"混合"而不是"覆盖"，必须按顺序。
- 每帧必须清空。

> 原文："The 2D Z buffer is not easily compatible with the semi-translucency however... you can remember multiple distances... or make it unbounded (probably slower)."

### 8.5 选型

| 场景 | 方案 |
|---|---|
| 无透明、无精灵 | 不需要 ZBuffer |
| 只有精灵 | 1D ZBuffer + 排序 |
| 精灵 + 透明墙 | 1D + 归并，或 2D |
| 精灵 + 透明墙 + 半透明 | 排序列表（或每像素多层） |

---

## 9. 动画纹理

### 9.1 帧动画

```
frame = ((int)(time * fps)) % frameCount
```

- 用**时间**而不是帧计数，否则帧率一变动画速度就变。
- 同一纹理的多个帧可以连续存放，`frame` 只是偏移。

### 9.2 滚动（水、岩浆、传送带）

不改帧，改**纹理坐标**：

```
u' = frac(u + time * speedU)
v' = frac(v + time * speedV)
```

按正弦摆动则是 `u' = frac(u + A·sin(ω·t))`。

### 9.3 取模的坑

C/C++ 的 `%` 和 `fmod` 对负数返回负值：

```c
-1 % 64 == -1        // 不是 63！
```

正确写法：

```c
// 整数、纹理尺寸为 2 的幂
int u = (int)val & (texSize - 1);

// 浮点
double u = val - floor(val / texSize) * texSize;
```

> 原文特别指出这一点："you cannot easily use the % operator or fmod function of C/C++ as they behave wrongly for our purpose on negative numbers"。

---

## 10. 雾

### 10.1 线性雾

```
f = clamp((d − d0) / (d1 − d0), 0, 1)        // d0 起雾，d1 全雾
c' = (1 − f)·c + f·fogColor
```

```c
static inline uint32_t fog(uint32_t c, double f, uint32_t fogc) {
    int r = (int)((1-f)*((c>>16)&255) + f*((fogc>>16)&255));
    int g = (int)((1-f)*((c>>8)&255)  + f*((fogc>>8)&255));
    int b = (int)((1-f)*(c&255)       + f*(fogc&255));
    return (r<<16) | (g<<8) | b;
}
```

### 10.2 指数雾

更自然（远处衰减更快）：

```
f = 1 − exp(−d · density)
```

### 10.3 雾色

- 黑：夜晚、有限视距（还能掩盖远处的走样）。
- 白/灰：白天、晨雾。
- 绿：毒气。
- 红：火光。

### 10.4 局部雾

用一张 2D 地图存"每格雾浓度"，只在玩家所处的雾格生效。这不是体积雾（站在雾外仍能看穿雾区），但配上走廊遮挡已经够用。

### 10.5 副作用

雾会**掩盖**远处没有 mipmap 导致的摩尔纹——这是它除了氛围之外最实用的价值。建议把 `d1` 设在"纹理开始走样"的距离附近（第 2 部分 §10.3）。

---

## 11. 敌人

### 11.1 与精灵的区别

- 精灵放在格心，敌人可以站在任意浮点位置。
- 敌人需要移动、状态、血量、AI。
- 渲染路径**完全相同**：同样的逆矩阵、同样的 ZBuffer、同样的排序。

```c
struct Entity {
    double x, y;
    double vx, vy;
    int    texture;
    int    hp;
    int    state;       // idle / alert / dead ...
    double facing;      // 朝向，用于定向精灵
    int    frame;       // 动画帧
};
```

### 11.2 定向敌人的选图

见 §3.4：两个角度都要用——玩家相对敌人的方位角，减去敌人自身朝向。

### 11.3 AI 与状态机

原文明确说不展开（"This tutorial is about graphics"），但给出了必要清单：移动、若干状态（等待/警觉/死亡）、血量、受击反应。这些属于游戏逻辑，不影响渲染。

---

## 12. 武器

### 12.1 三类

| 类型 | 判定方式 | 例子 |
|---|---|---|
| 直接命中（hitscan） | 从相机中心发一条射线，取最近命中 | 手枪、步枪 |
| 投射物 | 生成一个实体，每帧移动并检测碰撞 | 火箭、火球 |
| 近战 | 角度 + 距离判定 | 刀、拳 |

### 12.2 Hitscan 的实现

复用渲染器的射线求交：

1. 沿屏幕**中心列**做一次 DDA，得到最近的墙距离 `d_wall`；
2. 遍历所有精灵，求 `transformY`（深度）；
3. 若某精灵 `transformY < d_wall` 且它落在瞄准锥内（通常是中心 1–2 列），则命中最近的它。

> 这要求把"射线求交"抽成独立函数，而不是写死在渲染循环里。原文明确建议这样做。

### 12.3 投射物

```
每帧：pos += vel * dt
若 pos 进入墙格 → 命中墙（爆炸/消失）
若与某实体距离 < 半径 → 命中实体
```

投射物本身也是精灵（通常带发光/透明），渲染路径不变。

### 12.4 近战

```
对每个敌人:
    dist = |enemy − pos|
    if dist < range:
        θ = atan2(enemy.y − pos.y, enemy.x − pos.x)
        if |angleDiff(θ, playerYaw)| < halfArc: 命中
```

长柄武器（长矛）要做射线检测，否则能隔墙捅人。

---

## 13. 传送门与镜子

### 13.1 传送门

射线打到传送门时**不停止**，而是从出口继续：

```
若命中传送门 P:
    新起点 = P.exitPos
    新方向 = R（可选：按传送门朝向旋转）
    继续 DDA
```

玩家走过去时同样传送。

**问题**：精灵的"按距离排序"失效了（距离不再是单调的深度）。解决：用 2D ZBuffer，或为每个传送门维护独立的排序列表。

### 13.2 镜子

反射方向：

```
R' = R − 2(R·n)·n        （n 是镜面法线，单位向量）
```

从命中点继续追踪。边界：递归深度要限制（2–3 次），否则两面镜子会无限递归。

### 13.3 视觉技巧

在传送门/镜子前放一张**半透明纹理**（边框、玻璃反光），能掩盖接缝和递归不足的问题。

---

## 14. 碰撞检测

### 14.1 原版的问题

基础版只检查"目标点是不是墙"：

```c
if (map[(int)newX][(int)newY] == 0) pos = newPos;
```

这有两个毛病：

- **角点穿透**：两个斜对角的墙只在角上相接，恰好沿对角线移动时能从缝里穿过去。
- **贴墙抖动**：正好卡在边界上时，一帧能进一帧不能。

### 14.2 用射线做碰撞

```
d_move = |target − pos|
n      = (target − pos) / d_move            // 单位移动方向
d_hit  = 沿 n 做 DDA 得到的第一堵墙距离
if d_hit >= d_move:  pos = target
else:                pos = pos + n·(d_hit − radius)
```

- `radius` 是玩家半径（0.1–0.3 格），让相机不会贴到墙面上。
- 用**同一条 DDA**（不是新的算法），只是把"渲染用的射线"换成"移动方向"。
- 对 x、y 分开做，还能保留"沿墙滑动"的手感。

### 14.3 伪代码

```
function move(dx, dy):
    // 先试 x
    if canMove(pos.x + dx, pos.y): pos.x += dx
    // 再试 y
    if canMove(pos.x, pos.y + dy): pos.y += dy

function canMove(nx, ny):
    d = dist(pos, (nx,ny))
    t = castRay(pos, normalize(nx-pos.x, ny-pos.y))   // 复用 DDA
    return t > d + radius
```

---

## 15. 从 Raycasting 到 Raytracing

原文用一节做概念收尾，要点：

| | Raycasting | Raytracing |
|---|---|---|
| 每条射线对应 | 1 个屏幕**列** | 1 个屏幕**像素** |
| 求交维度 | 2D | 3D |
| 场景表示 | 2D 网格 | 三角面 / 体素 / 解析形体 |
| 反射折射 | 不支持 | 天然支持 |
| 阴影 | 不支持 | 发射阴影射线 |
| 代价 | 每帧 w 条射线 | 每帧 w·h 条射线 × 递归深度 |

**最接近的过渡形式**是"体素 raytracing"：3D 网格，每个体素是带 6 面纹理的立方体，射线像 2D DDA 一样逐格前进（3D DDA / Amanatides-Woo）。命中后算立方体侧面的 2D 坐标取纹理——这正是 raycasting 的直接三维化。

真正的 raytracing 则用**物体列表** + 空间加速结构（BVH、网格、BSP），并对每个像素递归求反射/折射、向光源发射阴影射线。

---

## 16. 跨特性陷阱表

| 症状 | 可能原因 | 修复 |
|---|---|---|
| 抬头后地板错位 | 地板仍用 `h/2` 做地平线 | 用 `y_h = h/2 + pitch` |
| 跳跃后墙"浮起来" | `jump` 与世界单位混用 | 统一：`off = h·j/d` |
| 跳跃后地板不动 | 只改了墙，没改 `posZ` | `posZ = h·(0.5 ± jump)` |
| 抬头后精灵位置不变 | 精灵的 `drawStartY` 没加 pitch | 三处投影都要改 |
| 8 向精灵总反 45° | `atan2` 参数顺序或 offset 错 | 校准 `textureOffset` |
| 薄墙"从侧面看不见" | 只处理了一种朝向 | 同时处理竖直/水平线段 |
| 薄墙在错误的位置命中 | 线段端点超出当前格子 | 端点夹到格子内 |
| 门开着却走不过去 | 没做门碰撞 | `timer > 阈值` 才可通行 |
| 门开完还剩一条线 | `timer=1` 仍参与求交 | 完全打开时跳过该格 |
| 推墙卡住不动 | 下一格不是空地 | 检查地图/终止条件 |
| 透明墙后的东西不画 | 命中透明墙就停了 | 记录后继续 DDA |
| 2D ZBuffer 无效 | 忘了每帧清空 | 初始化为 +∞ |
| 半透明变成"最近覆盖" | 用了 2D ZBuffer | 改用排序 |
| 动画随帧率变快 | 用了帧计数 | 用时间 |
| 滚动纹理出现接缝 | 负数取模 | 用 `floor` 修正或 `&` |
| 雾让物体变黑而不是变白 | 雾色/混合公式写反 | `c' = (1−f)c + f·fog` |
| 传送门后精灵顺序错乱 | 距离排序失效 | 2D ZBuffer / 每门独立排序 |
| 镜子无限递归 | 没有深度限制 | 限制 2–3 次 |

---

## 17. 出处

- Lode Vandevenne, *Raycasting IV: Directional Sprites, Doors, And More*, Lode's Computer Graphics Tutorial, 2017.
  <https://lodev.org/cgtutor/raycasting4.html>
- 原文附带的 `raycaster_pitch.cpp` 是"pitch + jump"的完整实现（基于 `raycaster_floor.cpp` + `raycaster_sprites.cpp`）。

---

# 附录 A　交叉索引

> 用法：按"我想解决什么"查位置。`P1`=第 1 部分，`§` 为该部分内的节号。

## A.1 几何与相机

| 主题 | 位置 |
|---|---|
| 地图格子与坐标轴（y 向下） | P1 §2.1–2.2 |
| 玩家状态与初始值 | P1 §2.3 |
| `dir` / `plane` 的定义与直觉 | P1 §3.2 |
| FOV 与 `plane` 长度的关系 | P1 §3.3 |
| 像素纵横比、`plane = w/(2h)` | P1 §3.3 |
| 旋转相机（旋转矩阵、符号） | P1 §3.4 |
| 相机不变量（正交、单位长） | P1 §3.5 |
| 屏幕列 → 射线方向 | P1 §4 |
| 相机矩阵与逆矩阵 | P3 §2.1–2.2 |

## A.2 求交与深度

| 主题 | 位置 |
|---|---|
| 为什么固定步长会漏检 | P1 §5.1 |
| DDA 的原理与步数 | P1 §5.2 |
| `deltaDist` 的推导与缩放 | P1 §5.3 |
| `sideDist` 初始化、零分量处理 | P1 §5.4 |
| DDA 主循环、`side` 的含义 | P1 §5.5 |
| 开放地图的越界保护 | P1 §5.6 |
| 鱼眼成因 | P1 §6.1 |
| **`d = t_hit` 恒等式（核心）** | P1 §6.2 |
| 墙高公式 `lineHeight = h/d` | P1 §6.3 |
| 地板行距离 `posZ/p` | P2 §2.2 |
| 薄墙线段求交 | P4 §4.2–4.3 |
| 圆（柱子）求交 | P4 §7.4 |
| 射线碰撞检测 | P4 §14 |

## A.3 纹理与着色

| 主题 | 位置 |
|---|---|
| 纹理编号 `k−1` | P1 §7.1 |
| `wallX` 与命中点 | P1 §7.2 |
| 纹理镜像规则（四种面） | P1 §7.3 |
| 竖直仿射采样、`texPos` 初值 | P1 §7.4 |
| 为什么仿射是精确的 | P1 §7.5 / P2 §3.2 |
| 侧面变暗 `(c>>1)&0x7F7F7F` | P1 §8.1 |
| 颜色打包 `0xRRGGBB` | P1 §8.2 |
| 地板格子纹理 / 棋盘 / 斜条纹 | P2 §4.3 |
| 纹理缩放（重复/放大） | P2 §4.4 |
| 动画纹理（帧/滚动） | P4 §9 |
| 负数取模的坑 | P4 §9.3 |

## A.4 地板与天花板

| 主题 | 位置 |
|---|---|
| 为什么必须逐行 | P2 §1.1 |
| `rowDistance` 推导 | P2 §2.2 |
| `posZ = eyeHeight·f_y` 的一致性 | P2 §2.3 |
| 行端点与步长 | P2 §3.1 |
| 累积误差 | P2 §3.3 |
| 天花板对称性（一份 texel 两用） | P2 §5.1 |
| **半像素问题与 2 行缺口** | P2 §5.2 |
| 眼睛高度 ≠ 0.5 的一般化 | P2 §5.3 |
| 与墙的绘制顺序 | P2 §6 |
| 垂直版本（逐列） | P2 §11 |
| 无 mipmap 的走样与缓解 | P2 §10.3 |

## A.5 精灵

| 主题 | 位置 |
|---|---|
| 精灵与墙的本质区别 | P3 §1.2 |
| 逆矩阵求 `b`/`a` | P3 §2.2 |
| 为什么不用 `atan2` | P3 §2.3 |
| `screenX = (w/2)(1+b/a)` | P3 §3.1 |
| 尺寸 `h/a` | P3 §3.2 |
| 从远到近排序 | P3 §4.1 |
| 逐条纹 `texX` / 定点技巧 | P3 §5.1–5.2 |
| 1D ZBuffer 遮挡 | P3 §6 |
| 黑色键控 / 半透明 | P3 §7 |
| 缩放、贴地、悬浮 | P3 §11 |
| 8 向定向精灵 | P3 §12 / P4 §3 |

## A.6 视角与游戏性

| 主题 | 位置 |
|---|---|
| 抬头/低头（屏幕平移） | P4 §2.2 |
| 跳跃/蹲伏（`h·jump/d`） | P4 §2.3–2.4 |
| 翻滚（为何不推荐） | P4 §2.6 |
| 门（状态机 + 纹理滑动） | P4 §5 |
| 秘密推墙 | P4 §6 |
| 45° 墙与圆柱 | P4 §7.3–7.4 |
| 透明墙 + 2D ZBuffer | P4 §8 |
| 雾 | P4 §10 |
| 敌人与 AI 接口 | P4 §11 |
| 武器（hitscan/投射物/近战） | P4 §12 |
| 传送门与镜子 | P4 §13 |

---

# 附录 B　统一术语表

| 术语 | 含义 | 详见 |
|---|---|---|
| Raycasting | 逐屏幕列发射 2D 射线、按距离投影墙高的伪 3D 渲染 | P1 §1 |
| Raytracing | 逐像素发射 3D 射线、求真实交点的渲染 | P4 §15 |
| DDA | Digital Differential Analyzer，沿射线逐格步进 | P1 §5 |
| Camera plane | 垂直于视线的向量，长度决定 FOV | P1 §3.2 |
| `cameraX` / `u` | 屏幕列在相机平面上的归一化坐标 | P1 §3.2 |
| Perpendicular distance | 命中点到相机平面的垂直距离，用于消除鱼眼 | P1 §6.1 |
| Fisheye | 用欧氏距离导致的墙面弧形畸变 | P1 §6.1 |
| `perpWallDist` | 墙的垂直距离（= 射线参数 `t`） | P1 §6.2 |
| Affine texture mapping | 线性插值纹理坐标（此处因深度恒定而精确） | P1 §7.5 |
| Row distance | 某一行屏幕像素对应地板的水平距离 | P2 §2 |
| Mipmap | 多级纹理；本算法默认没有，远处会走样 | P2 §10.3 |
| Perspective-correct | 每像素除法修正；垂直版地板才需要 | P2 §11 |
| Sprite | 永远面向相机的 2D 图 | P3 §1 |
| 1D ZBuffer | 每列一个深度值，只够处理竖直的墙与精灵 | P3 §6 |
| Camera matrix | `[plane dir]`，把相机空间映射到世界位移 | P3 §2.1 |
| Depth (`a`) | 精灵的垂直深度，与 `perpWallDist` 同量纲 | P3 §2.2 |
| Chroma key | 用某个颜色（这里是纯黑）表示透明 | P3 §7.1 |
| Pitch | 屏幕整体上下平移，模拟抬头/低头（非透视正确） | P4 §2.2 |
| Jump | 相机高度变化，屏幕偏移 `h·jump/d` | P4 §2.3 |
| Roll | 画面绕视线旋转；会破坏逐列假设 | P4 §2.6 |
| Thin wall | 格子内的一条线段，未命中则射线继续 | P4 §4 |
| Door H-shape | 门面 + 两条侧边（门框）的 H 形几何 | P4 §5.1 |
| Secret push wall | 整块后移、到终点后把状态搬到下一格的暗门 | P4 §6 |
| 2D ZBuffer | 每像素一个深度，绘制顺序无关 | P4 §8.4 |
| Fog | 按距离把颜色混向雾色 | P4 §10 |
| Hitscan | 用射线判定即时命中 | P4 §12.2 |
| Portal | 射线在出口继续追踪 | P4 §13.1 |
| Mirror | 射线按 `R − 2(R·n)n` 反射 | P4 §13.2 |
| Voxel raytracing | 3D 网格上的 DDA，raycasting 的直接三维化 | P4 §15 |
| BVH | 层次包围盒，raytracing 的空间加速结构 | P4 §15 |

---

# 附录 C　公式总表

> 全部符号见"记号与约定"。每行都标注了出处，可回查推导。

## C.1 相机与射线

| 公式 | 说明 | 出处 |
|---|---|---|
| `u = 2x/w − 1` | 屏幕列 → 相机平面坐标 | P1 §3.2 |
| `r = dir + plane·u` | 该列射线方向（不归一化） | P1 §3.2 |
| `FOV = 2·atan(\|plane\|/\|dir\|)` | 水平视野 | P1 §3.3 |
| `\|plane\| = w/(2h)` | 方形像素条件 | P1 §3.3 |
| `f_x = (w/2)/\|plane\|`, `f_y = h` | 水平/垂直焦距 | P1 §3.3, §6.3 |
| `dir' = R(a)·dir`, `plane' = R(a)·plane` | 旋转（`R = [[cos,−sin],[sin,cos]]`） | P1 §3.4 |

## C.2 DDA 与距离

| 公式 | 说明 | 出处 |
|---|---|---|
| `Δx = 1/\|r.x\|`, `Δy = 1/\|r.y\|` | 参数步长 | P1 §5.3 |
| `sideDist = (pos − map)·Δ` 或 `(map+1 − pos)·Δ` | 初始侧距 | P1 §5.4 |
| `d = sideDist − Δ` | 垂直距离 | P1 §6.2 |
| `dir·r = 1` ⟹ `t = depth` | 核心恒等式 | P1 §6.2 |

## C.3 投影

| 公式 | 说明 | 出处 |
|---|---|---|
| `lineHeight = h/d` | 墙的屏幕高度 | P1 §6.3 |
| `drawStart/End = h/2 ∓ lineHeight/2` | 上下边界 | P1 §6.3 |
| `y_screen = h/2 − f_y(Y−0.5)/d + off` | 通用投影 | P1 §6.3, P4 §2 |
| `off = pitch + h·jump/d` | 俯仰 + 高度 | P4 §2.5 |
| `size = h/a` | 精灵尺寸 | P3 §3.2 |
| `screenX = (w/2)(1 + b/a)` | 精灵横坐标 | P3 §3.1 |

## C.4 纹理

| 公式 | 说明 | 出处 |
|---|---|---|
| `wallX = fract(命中点沿墙坐标)` | 纹理横坐标 | P1 §7.2 |
| `texX = wallX·texW`（+镜像） | 纹理列 | P1 §7.3 |
| `step = texH/lineHeight` | 每像素纹理行增量 | P1 §7.4 |
| `texPos = (drawStart − h/2 + lineHeight/2)·step` | 起始纹理行 | P1 §7.4 |
| `c' = (c>>1) & 0x7F7F7F` | 减半亮度 | P1 §8.1 |

## C.5 地板 / 天花板

| 公式 | 说明 | 出处 |
|---|---|---|
| `p = y − h/2` | 行偏移 | P2 §2.2 |
| `rowDistance = (0.5h)/p` | 行距离 | P2 §2.2 |
| `Δ = rowDistance·2·plane/w` | 横向步长 | P2 §3.1 |
| `floorPos = pos + rowDistance(dir − plane)` | 左端点 | P2 §3.1 |
| `d = h/(2y−h)` | 垂直版逐像素距离 | P2 §11.2 |
| `d_floor = z·h/p`, `d_ceil = (1−z)·h/p` | 非对称眼高 | P2 §5.3 |

## C.6 精灵与扩展

| 公式 | 说明 | 出处 |
|---|---|---|
| `b = (dirY·dx − dirX·dy)/det` | 横向偏移 | P3 §2.2 |
| `a = (−planeY·dx + planeX·dy)/det` | 深度 | P3 §2.2 |
| `det = planeX·dirY − dirX·planeY` | 行列式 | P3 §2.2 |
| `idx = round(θ/(π/4)) & 7` | 8 向精灵选图 | P4 §3.2 |
| `t = cross(A−P, D)/cross(R, D)` | 线段求交 | P4 §4.2 |
| `t = (−b ± √(b²−4ac))/(2a)` | 圆求交 | P4 §7.4 |
| `L = 1 − timer`, `u = frac(s ± timer)` | 门 | P4 §5.3 |
| `c' = (1−f)c + f·fog` | 雾 | P4 §10.1 |
| `R' = R − 2(R·n)n` | 镜面反射 | P4 §13.2 |

---

# 附录 D　实现检查清单

按顺序打勾；每一项都能独立验证，失败时回查右列。

| # | 检查项 | 失败时看 |
|---|---|---|
| 1 | 空地图 + 四周围墙，画面铺满 | P1 §13.1 |
| 2 | 正对墙时，墙顶/底是**水平直线** | P1 §12.4-1 |
| 3 | 四种面（E/W/N/S）纹理都不镜像 | P1 §7.3 |
| 4 | 转身 360°，`dir·plane = 0` 且长度不变 | P1 §12.4-3 |
| 5 | 贴脸（距墙 0.01）不崩、纹理不越界 | P1 §7.4 |
| 6 | 斜看墙时是直线，不是锯齿弧 | P1 §6.1 |
| 7 | 帧时间归一化后，不同帧率速度一致 | P1 §9.2 |
| 8 | 地板从 `h/2+1` 开始，地平线无刺眼分界 | P2 §9.5-1 |
| 9 | 地板纹理"锁在世界里"，不随转身滑动 | P2 §9.5-2 |
| 10 | 地板与墙脚对齐（`posZ` 与 `f_y` 一致） | P2 §2.3 |
| 11 | 天花板与地板镜像对齐、无 2 行黑缝 | P2 §5.2 |
| 12 | 精灵大小随距离反比、居中时不偏移 | P3 §10.4 |
| 13 | 近处精灵挡住远处精灵；墙挡住其后精灵 | P3 §6 |
| 14 | 精灵黑底被正确抠掉 | P3 §7.1 |
| 15 | 抬头时地板/精灵一起下移 | P4 §2.2 |
| 16 | 跳跃时墙整体平移、墙高不变 | P4 §2.3 |
| 17 | 门开合时纹理跟着滑动、开完可通行 | P4 §5 |
| 18 | 薄墙未命中时射线能穿过去 | P4 §4.1 |
| 19 | 开放地图不越界 | P1 §5.6 |

---

# 附录 E　对原教程的增补汇总

四个部分都在原文基础上补了东西。按类归纳：

## E.1 新推导

| 内容 | 原文 | 本手册 |
|---|---|---|
| `perpWallDist = t` | 用相似三角形论证 | 一行恒等式 `dir·r = 1`（P1 §6.2） |
| `posZ = eyeHeight·f_y` | 直接写 `0.5*h` | 从投影公式推出，并给出"改焦距必须同步改 `posZ`"的约束（P2 §2.3） |
| 相机矩阵的逆 | 直接给公式 | 从 `r = dir + plane·u` 推出（P3 §2.1–2.2） |
| `pitch` / `jump` 的统一偏移 | 只给结论 | `off = pitch + h·jump/d` + 量纲对照表（P4 §2.5） |
| 薄墙求交 | 只说"算一个线段交点" | 通用 `cross` 公式 + 轴对齐特化 + 端点约束（P4 §4） |

## E.2 新发现的坑

| 坑 | 影响 | 位置 |
|---|---|---|
| `worldMap[mapX][mapY]` 下标顺序 | 关卡沿对角线镜像 | P1 §2.1 |
| 先算 `texPos` 后裁剪 `drawStart` | 贴脸纹理错位 | P1 §7.4 |
| `drawEnd = h−1` + 右开区间 | 底部少一行 | P1 §7.6 |
| 半像素偏移 | 地平线附近天花板距离差 2× | P2 §5.2 |
| 偶数高度留 2 行未写 | 地平线处黑缝 | P2 §5.2 |
| `atan2` 参数顺序 | 8 向精灵整体反 45° | P4 §3.3 |
| `jump` 量纲 | 墙的位移差 `h` 倍 | P4 §2.3 |
| 负数取模 | 滚动纹理接缝 | P4 §9.3 |
| 门开完仍参与求交 | "幽灵门" | P4 §5.3 |

## E.3 新增的工程件

- **精确测试向量**：P1 §12（4 组）、P2 §9（6 行 + 两组）、P3 §10（3 组）。原教程一个都没有。
- **故障对照表**：P1 §13、P2 §12、P3 §13、P4 §16。
- **参数速查表**：P1 §14、P2 §13、P3 §14。
- **完整可编译程序**：P1 §11、P2 §8、P3 §9（均输出 PPM，零依赖）。
- **跨特性取舍表**：P2 §11.4（逐行 vs 逐列）、P4 §8.5（1D vs 2D ZBuffer）。

---

# 附录 F　出处、许可与版本

## F.1 出处

| 部分 | 原文 | 年份 |
|---|---|---|
| 1 | Lode Vandevenne, *Raycasting* — <https://lodev.org/cgtutor/raycasting.html> | 2004–2020 |
| 2 | *Raycasting II: Floor and Ceiling* — <https://lodev.org/cgtutor/raycasting2.html> | 2019 |
| 3 | *Raycasting III: Sprites* — <https://lodev.org/cgtutor/raycasting3.html> | 2020 |
| 4 | *Raycasting IV: Directional Sprites, Doors, And More* — <https://lodev.org/cgtutor/raycasting4.html> | 2017 |

原文附带的可运行代码：`raycaster_flat.cpp`、`raycaster_textured.cpp`、`raycaster_floor.cpp`、`raycaster_sprites.cpp`、`raycaster_pitch.cpp`（同站点 `files/` 目录）。

## F.2 许可与致谢

原文与示例代码版权归 **Lode Vandevenne**；Wolfenstein 3D 贴图版权归 **id Software**。

本手册是技术整理：公式、推导与代码结构可自由用于学习与实现；引用原文的图片描述或代码片段时请保留出处。

## F.3 版本与勘误

- 1.0：合并四个部分，统一记号，新增附录 A–F。
- 本手册的代码**未经实机编译**（整理环境只有文件工具）。它们是原文代码的机械改写（去掉 SDL、改为输出 PPM），逻辑与公式已逐行核对，测试向量为手算值。若你在编译时发现问题，优先核对：`#include`、`std::` 前缀、以及 `worldMap[mapX][mapY]` 的下标顺序。

## F.4 如果只记三件事

1. **`d = t`**：因为 `dir·r = 1`，射线参数就是垂直距离——这是整个算法的心脏。
2. **等距线的方向决定遍历方向**：墙竖直 → 逐列；地板水平 → 逐行。
3. **一切"3D 感"都只是 `1/d`**：墙高、精灵大小、地板密度，全都是同一个反比关系。

---

*全书完*

