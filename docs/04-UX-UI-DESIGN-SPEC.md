# 04 — NovaUI 产品交互与视觉设计规范（UX/UI Design Spec）

> **版本**：v2.0（复审整改版 — 对齐 `steve-jobs-perfectionist` A+ 标准、`E:\Design` 提示词资产与 `02-PRD-REQUIREMENTS.md`）  
> **1:1 交互沙箱原型**：[novaui_dualmode_prototype.html](file:///E:/MyProject/NovaUI/docs/prototype/novaui_dualmode_prototype.html)  
> **关联 `design-rag` 资产**：`novaui-f12-live-inspector-overlay`、`novaui-control-library-theme-showcase`、`comp-macos-sonoma-and-arpg-hud-benchmark`、`comp-gui-devtools-inspectors-benchmark`。

---

## 1. 设计宪法：唯一视觉焦点与主动减法清单

### 1.1 唯一视觉焦点（Single Visual Focal Point）
- **桌面外壳模式（Desktop Shell）**：屏幕顶部中央的**流体毛玻璃灵动岛**与按需呼出的**四分区语义右键菜单**，其余桌面画布保持呼吸感，严禁常驻调试侧栏或文字说明书遮挡主舞台。
- **游戏 HUD 模式（Game HUD）**：画面正中央的 **4×6（24 格）稀有度行囊面板**与底部居中**径向冷却技能栏**，生命/灵力状态条收拢于左上角紧凑暗色衬底卡片内，确保 3D 场景视野通透。

### 1.2 主动减法清单（Explicit Subtraction List）
1. **移除常驻 `312px` 调试面板与 6 枚静态引擎标签**：原型控制收拢为左下角极简悬浮胶囊（`[桌面外壳 | 游戏HUD]` + `[深色 | 浅色]` + `[⚙ 调参]` 折叠抽屉）。
2. **移除桌面操作提示文字墙**：所有引导通过 `450ms` Tooltip、空态轻提示与操作后 Toast 反馈自然呈现，做到零说明书直觉体验。
3. **移除游戏 HUD 中所有开发源码术语**：禁止出现 `.nxml`、`// Slot`、`HP:`，全部替换为玩家沉浸式中文文案（`行囊 · 4 / 24`、`生命值`、`灵力值`）。
4. **灵动岛折叠态零低频按钮**：折叠态严禁塞入设置/主题/截图按钮，仅保留实时时钟与核心状态指示。

---

## 2. 跨模式 `.nss` 视觉 Token 体系（Dark & Light WCAG >= 4.5:1）

所有颜色均经 WCAG 2.1 对比度验算，确保正文与次级辅助文字（`--fg-muted`）在深色与浅色模式下均达到 **`>= 4.5:1`**：

| Token 名称 | Dark 主题值 | Light 主题值 | 用途与对比度保证 |
|---|---|---|---|
| `--surface-glass` | `rgba(22, 24, 30, 0.84)` | `rgba(250, 251, 253, 0.88)` | 主毛玻璃面板/灵动岛/菜单背景 |
| `--surface-elevated` | `rgba(32, 35, 44, 0.92)` | `rgba(255, 255, 255, 0.94)` | 卡片、行囊格子、Tooltip 浮层 |
| `--surface-hover` | `rgba(255, 255, 255, 0.08)` | `rgba(15, 23, 42, 0.06)` | 列表项/菜单项/按钮悬停高亮 |
| `--surface-active` | `rgba(255, 255, 255, 0.14)` | `rgba(15, 23, 42, 0.11)` | 按下态背景反馈 |
| `--fg-primary` | `#F4F4F5`（对比度 `15.4:1`） | `#18181B`（对比度 `16.2:1`） | 主标题、核心数值、正文 |
| `--fg-secondary` | `#D4D4D8`（对比度 `11.8:1`） | `#3F3F46`（对比度 `9.6:1`） | 次级说明、快捷键标签 |
| `--fg-muted` | `#A1A1AA`（对比度 `7.1:1`） | `#52525B`（对比度 `7.0:1`） | 分组标题、辅助元信息（严格 `>= 4.5:1`） |
| `--border-hairline` | `rgba(255, 255, 255, 0.12)` | `rgba(15, 23, 42, 0.12)` | 1px 细腻描边 |
| `--specular-top` | `inset 0 1px 0 rgba(255, 255, 255, 0.16)` | `inset 0 1px 0 rgba(255, 255, 255, 0.90)` | 玻璃顶部 1px 高光反射 |
| `--accent-primary` | `#3B82F6` | `#2563EB` | 主操作、高亮选中、焦点指示 |
| `--focus-ring` | `0 0 0 2px #60A5FA` | `0 0 0 2px #2563EB` | 键盘/手柄统一高可见焦点环 |
| `--danger` | `#F87171` | `#DC2626` | 危险操作（移到回收站）、属性负差值 |
| `--success` | `#34D399` | `#059669` | 正向属性差值、治疗、成功提示 |

---

## 3. 光学几何、排版与同心圆角铁律

1. **4px / 8px 栅格**：所有外边距、内边距、控件间距严格取 `4 / 8 / 12 / 16 / 20 / 24px`；容器内边距 `>= 12px`，控件间距 `>= 8px`。
2. **同心圆角公式**：严格遵守 `R_inner = max(R_outer - padding, 4px)`：
   - 灵动岛展开态：`R_outer = 22px`，`padding = 12px` → 内部文件胶囊 `R_inner = 10px`。
   - 右键菜单：`R_outer = 14px`，`padding = 6px` → 菜单行 `R_inner = 8px`。
   - 游戏行囊面板：`R_outer = 18px`，`padding = 10px` → 物品格 `R_inner = 8px`。
   - 底部技能栏：`R_outer = 16px`，`padding = 8px` → 技能槽 `R_inner = 8px`。
3. **等宽数字防抖动**：时钟、生命值/灵力值、冷却倒计时（`0.1s`）、物品数量、抽屉滑块数值全部强制 `font-variant-numeric: tabular-nums`。

---

## 4. 桌面外壳与游戏 HUD 交互人机工学

### 4.1 桌面模式：`No-Activate` 与防误触规范
- **无焦点抢占（`No-Activate`）**：灵动岛展开、Dock 点击、右键菜单弹出期间，后台前台编辑器光标必须保持闪烁不丢焦（Win32 `WS_EX_NOACTIVATE` + `WM_MOUSEACTIVATE -> MA_NOACTIVATE`）。
- **悬停防误触**：屏幕顶部灵动岛配置 `160ms` 悬停意图延迟（Hover Intent）与 `380ms` 移出防抖（Leave Debounce），快速掠过绝不误弹。
- **动态高度**：灵动岛展开高度由内部内容实际高度（`scrollHeight`）实时计算并经阻尼弹簧过渡，严禁写死固定高度导致多文件溢出或空白冗余。
- **四分区右键菜单**：
  1. **文件操作**：打开、复制路径、重命名
  2. **开发扩展**：在 Git Bash 中打开、用 VS Code 打开
  3. **视图与快捷**：刷新桌面、粘贴（剪贴板为空时呈真实 `Disabled` 态）
  4. **危险操作**：移到回收站（红色警示，点击触发 `3.0s` 带「撤销」按钮的 Toast）
  - 严禁出现硬编码 `.focused` 与 `:hover` 双重高亮；支持 `↑/↓/Enter/Esc` 完整键盘导航与 4 边视口翻转防溢出。

### 4.2 游戏 HUD 模式：键鼠/手柄双模闭环与动态背景可读性
- **4×6（24 格）行囊与属性对比**：
  - 悬停装备 `450ms` 弹出属性对比 Tooltip，自动对比当前已穿戴装备，正向增益以翠绿 `+` 标出，负向以绯红 `-` 标出，支持 4 边防溢出翻转。
  - 双击或按 `Enter` 直接使用消耗品（如「生命药剂」`+220` 生命值，数量 `-1`，归零后自动清空槽位）。
  - 拖拽支持 `4px` 防抖阈值 + 半透明 Ghost 预览 + `Esc` 取消复位。
- **径向扫描冷却（Radial Sweep Cooldown）**：
  - 技能栏使用 `requestAnimationFrame` + CSS `conic-gradient` 顺时针径向扫频遮罩，中心显示 `0.1s` 精度 `tabular-nums` 倒计时。
- **动态 3D 背景衬底**：无论 Dark 还是 Light 主题，游戏 HUD 文字均位于高对比度半透明衬底卡片之上，绝不直接裸露在亮色背景上。

---

## 5. 全局键盘与手柄快捷键映射表

| 按键 / 手柄输入 | 桌面外壳模式行为 | 游戏 HUD 模式行为 |
|---|---|---|
| `ArrowUp / Down / Left / Right` / `D-Pad` | 右键菜单上下切换焦点项（自动跳过 `Disabled`） | 行囊 4×6 网格四向移动焦点环 |
| `Space` / 手柄 `A` | 确认激活当前焦点项 | 行囊**拾取 / 交换**当前格物品（二次按 `Space` 完成交换） |
| `Enter` | 执行当前菜单项 / 确认弹窗 | 使用当前聚焦的消耗品（如生命药剂）或装备 |
| `Esc` / 手柄 `B` | 关闭右键菜单 / 收起灵动岛 / 取消拖拽 | 取消正在进行的拖拽或键盘拾取 / 关闭 Tooltip |
| `Q / W / E / R` | — | 触发对应技能并启动径向扫描冷却 |
| `T` | 切换 Dark / Light 主题 | 切换 Dark / Light 主题 |

---

## 6. 背面栅栏七态完备性验收矩阵（7-State Completeness）

| 状态 | 视觉与交互要求 | 原型验证入口 |
|---|---|---|
| **Default** | 清晰层级、1px 高光、同心圆角、零噪音 | 默认进入桌面与游戏模式 |
| **Hover** | `--surface-hover` 柔和提亮 + `450ms` Tooltip | 悬停菜单项、Dock 图标、行囊物品 |
| **Active** | `transform: scale(0.98)` + `--surface-active` 即时按压手感 | 点击任意按钮、技能、菜单项 |
| **Focus** | `2px` 高对比度 `--focus-ring` 清晰可见 | 键盘方向键导航菜单或行囊格子 |
| **Disabled** | `opacity: 0.42` + `cursor: not-allowed` + 键盘自动跳过 | 右键菜单「粘贴」、满血时禁用「治疗」、空血时禁用「受击」 |
| **Loading** | 流畅骨架屏 Shimmer 动画，不抖动布局 | 点击调参抽屉内「预览加载骨架态」开关 |
| **Empty / Error** | 空态带图标与轻引导文案；错误态带红色边框/Toast 与「重试」按钮 | 切换行囊「任务物品 (0)」空态标签；点击调参抽屉「触发异常重试态」 |
