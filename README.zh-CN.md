# GIPSim Tracer Plugin for QEMU

[English](README.md) | **简体中文**

GIPSim tracer plugin for QEMU（GIPSim 的 QEMU 追踪插件）基于扩展的 [QEMU TCG Plugin API](https://www.qemu.org/docs/master/devel/tcg-plugins.html)（[我们扩展的 QEMU](https://github.com/USTC-ADA/qemu-gipsim.git)）构建，用于生成 GIPSim 仿真所需的 trace。

GIPSim tracer plugin for QEMU 以 GNU 通用公共许可证第 2 版（GPL-2.0）发布。

## Trace 结构

GIPSim 需要的 trace 包括全局 IR，以及每个核心各自的指令记录、访存记录、MMU 记录、分支目标记录和 checkpoint。文件组织如下：

``` shell
trace/
├── ir     ──────────────────────────── 全局 IR
└── 0/     ──────────────────────────── 每核心 trace
    ├── instr     ───────────────────┐
    ├── instr_vpage_update     ──────┼─ 指令记录
    ├── instr_ptw_update     ────────┤
    ├── instr_cross_extra_ptw     ───┘
    ├── access_info     ─────────────┐
    ├── ptw     ─────────────────────┼─ 访存记录
    ├── cross_extra_ptw     ─────────┘
    ├── ptw_path     ────────────────┬─ MMU 记录
    ├── mmu_event     ───────────────┘
    ├── br_target     ───────────────── 分支目标记录
    ├── periodic_checkpoint     ─────┬─ Checkpoint
    └── dependency_checkpoint     ───┘
```

下文涉及的数据结构统一定义在 `include/trace` 目录下。

| 文件 | 元素 | 大小 | 每个元素对应 |
| --- | --- | --- | --- |
| `ir` | uop 链 | 变长 | 一种指令语义（所有核心共享） |
| `instr` | 指令记录 | 16 B | 一条执行的指令 |
| `instr_vpage_update` | 虚拟页更新 | 16 B | 一次取指虚拟页变化（稀疏） |
| `instr_ptw_update` | page walk 更新 | 16 B | 一次取指 page walk 路径变化（稀疏） |
| `instr_cross_extra_ptw` | 指令的第二个页面 | 24 B | 一条跨页指令 |
| `access_info` | 访存信息 | 16 B | 一次访存 |
| `ptw` | page walk 路径编号 | 4 B | 一次访存（与 `access_info` 平行） |
| `cross_extra_ptw` | 访存的第二个页面 | 24 B | 一次跨页访存 |
| `ptw_path` | page walk 路径 | 48 B | 一条不同的 page walk 路径 |
| `mmu_event` | MMU 失效事件 | 16 B | 一次 MMU 失效 |
| `br_target` | 分支目标 | 8 B | 一次分支 |
| `periodic_checkpoint` | 周期 checkpoint | 24 B | 每 1000 条指令 |
| `dependency_checkpoint` | 依赖 checkpoint | 32 B | 一个同步点 |

### 全局 IR

Tracer 将一条指令的 IR 记录为一条微操作（uop）链，语义相同的多条指令可以共享同一条链。
所有被仿真的核心共享一个全局 IR trace 文件，其中顺序、连续地存放各条 uop 链，如下图所示。
IR 用于还原所记录指令的执行步骤和延迟。

![全局 IR 文件布局](figures/file-ir.svg)

由于不同指令包含的 uop 数量不同、不同 uop 的存储大小也不同，因此需要 IR 偏移表：IR Offset *i* 定位第 *i* 条链 IR *i*，使指令记录中的 IR 编号（Decoded IR Index）可以在常数时间内解析。每条链由若干 uop 组成，指令的最后一个 uop 带有 `IF` 标记。

单个 uop 的存储格式如下，其大小由源寄存器、目的寄存器和固定后继的数量决定：6 字节的定长头部，后接三个变长数组，数组中每个条目占 1 字节。头部尾部的三个结束偏移标明了各数组的结束位置。

![uop 布局](figures/uop.svg)

| 字段 | 位 | 说明 |
| --- | --- | --- |
| 操作类别（Op Class） | 0 – 7 | uop 对应的 gem5 `OpClass`，决定该 uop 可使用的执行端口。 |
| 类型（Type） | 8 – 10 | `TRIVIAL`、`BRANCH`、`LOAD`、`STORE`、`TRANSLATE`、`CACHE_MAINTAIN`，依次编码为 0 至 5。 |
| 缓存维护标记（Cache Maintenance Flags） | 11 – 15 | `CACHE_MAINTAIN` 可组合使用 `CLEAN`（位 11）、`INVALIDATE`（位 12）和 `STOP_AT_POU`（位 13）。位 14 和 15 保留，其他类型的 uop 将这五位全部置零。 |
| IF | 16 | 标记指令的最后一个 uop。 |
| SB、SA、RB、WB、NS、SQ | 17 – 22 | 序列化相关标记：前序列化、后序列化、读屏障、写屏障、非推测执行、执行后冲刷。 |
| 保留（Rsvd） | 23 | 置 0。 |
| 源结束偏移（Source End Offset） | 24 – 31 | 源寄存器数组的结束偏移（即目的寄存器数组的起点）。 |
| 目的结束偏移（Destination End Offset） | 32 – 39 | 目的寄存器数组的结束偏移（即后继数组的起点）。 |
| 后继结束偏移（Successor End Offset） | 40 – 47 | 后继数组的结束偏移，即该 uop 的结尾。 |
| 源寄存器（Source Reg） | 每个 1 字节 | uop 读取的寄存器编号。 |
| 目的寄存器（Dest Reg） | 每个 1 字节 | uop 写入的寄存器编号。 |
| 后继（Successor） | 每个 1 字节 | 链内固定后继 uop 的偏移。 |

### 指令记录

Tracer 记录指令物理地址、虚拟页号、page walk 路径、指令大小和分支类型，以忠实还原取指阶段时序。虚拟页号和 page walk 路径使用稀疏记录：指令访存通常具有良好的局部性，只记录变化能显著减少空间占用。部分指令会跨越两个页面的边界，这时还会记录第二个页面的虚拟页号和 page walk 路径。
Tracer 还为每条指令记录了对应的 IR 编号，用于确定执行阶段信息。

由于相关的元素类型均为定长，每核心文件的格式均如下（后续各节同）：

![定长文件布局](figures/file-generic.svg)

**`instr`**：每条执行的指令对应一个元素，按程序顺序排列。

![instr 元素](figures/instr.svg)

| 字段 | 说明 |
| --- | --- |
| 物理地址（Physical Address） | 指令的物理地址。 |
| IR 编号（Decoded IR Index） | 指令 uop 链在全局 IR 中的编号。 |
| 大小（Size） | 指令大小（字节）。 |
| 分支类型（Branch Kind） | 指令的分支类型。 |
| 保留（Reserved） | 置 0。 |

**`instr_vpage_update`**：记录虚拟页面发生变化的指令下标和变化后的页面信息。该页面信息对之后的所有指令生效，直到下一次更新。

![instr_vpage_update 元素](figures/instr-vpage-update.svg)

*页面信息*（page info）字由多种记录共用（此处为虚拟页信息；`instr_cross_extra_ptw` 和 `cross_extra_ptw` 中为物理页信息）：

![页面信息](figures/page-info.svg)

| 字段 | 位 | 说明 |
| --- | --- | --- |
| 页面大小对数（Shift） | 0 – 5 | 页面大小的对数；取 0 时代表无有效页面信息。 |
| G | 6 | 页面的 global 标记。 |
| 保留（Reserved） | 7 – 11 | 置 0。 |
| 页基址（Page Base） | 12 – 63 | 页面的基地址（页号）。当页面大于 4 KiB 时，页基址的低位为无效字段，默认清零。 |

**`instr_ptw_update`**：记录 page walk 路径发生变化的指令下标和变化后的 walk 路径（Page Walk Path Index，即 `ptw_path` 中的元素下标）。与虚拟页相同，它在下一次更新前一直有效。

![instr_ptw_update 元素](figures/instr-ptw-update.svg)

**`instr_cross_extra_ptw`**：每条跨页指令对应一个元素，记录指令下标、后续页的物理页信息（格式同上文页面信息；由于虚拟地址连续，只需要物理页号即可）和 page walk 路径。

![instr_cross_extra_ptw 元素](figures/instr-cross-extra-ptw.svg)

### 访存记录

访存记录为仿真时的访存指令提供所需的访存信息。`access_info` 与 `ptw` 是平行的两个流，每次访存各对应一个元素（两者的第 i 个元素都描述第 i 次访存）；`cross_extra_ptw` 为稀疏记录。

**`access_info`**：访存的虚拟 / 物理地址、访存大小和页面信息。

![access_info 元素](figures/access-info.svg)

| 字段 | 位 | 说明 |
| --- | --- | --- |
| 物理地址（Physical Address） | 字节 0 – 7 | 访存的完整物理地址。物理页基址和页内偏移由它结合页面大小对数得到。 |
| 页面大小对数（Page Shift） | 第二个字的位 0 – 5 | 页面大小的对数。 |
| G | 第二个字的位 6 | 页面的 global 标记。 |
| 访存宽度（Access Width） | 第二个字的位 7 – 11 | 访存大小的对数，访存大小为 2^width 字节。 |
| 虚拟页基址（Virtual Page Base） | 第二个字的位 12 – 63 | 虚拟页基址。第二个字的低 12 位只存放元数据，因此最小页内偏移长度为 12 位（4 KiB 页）。 |

**`ptw`**：该次访存的 page walk 路径编号。为避免结构体填充（padding），它与 `access_info` 分开存储。

![ptw 元素](figures/ptw.svg)

**`cross_extra_ptw`**：一次访存可能跨越两个页面，该流保存第二个页面的信息。格式与 `instr_cross_extra_ptw` 相同，只是第一个字段为访存下标。

![cross_extra_ptw 元素](figures/cross-extra-ptw.svg)

### MMU 记录

**`ptw_path`**：所有 page walk 路径的完整记录表，可以通过下标直接获取所需的 walk 路径；I-TLB 与 D-TLB 的 page walk（`instr_ptw_update`、`instr_cross_extra_ptw`、`ptw`、`cross_extra_ptw`）都从这张表查询。

![ptw_path 元素](figures/ptw-path.svg)

| 字段 | 说明 |
| --- | --- |
| 路径地址 0 – 4（Path Address 0 – 4） | page table walk 经过的地址（最多 5 个）。 |
| 深度（Depth） | walk 的深度，即有效路径地址的数量。 |

**`mmu_event`**：记录 MMU 失效事件。

![mmu_event 元素](figures/mmu-event.svg)

| 字段 | 位 | 说明 |
| --- | --- | --- |
| 指令下标（Instruction Index） | 字节 0 – 7 | 触发失效的指令在 `instr` 中的下标。 |
| A | 第二个字的位 0 | 全部清除：使所有地址转换失效，而非单个页面。 |
| G | 第二个字的位 1 | 包含 global：global 页面同样失效。 |
| 保留（Reserved） | 第二个字的位 2 – 11 | 置 0。 |
| 虚拟页基址（Virtual Page Base） | 第二个字的位 12 – 63 | 要失效的虚拟页。 |

### 分支目标记录

**`br_target`**：记录每次分支操作的实际目标。仿真器的分支预测与记录的分支目标不同时，即判定为分支预测错误并施加惩罚。

![br_target 元素](figures/br-target.svg)

### Checkpoint

两类 checkpoint 都记录了当时三个主要每核心流（`instr`、`access_info`、`br_target`）中的位置（指令 / 访存 / 分支目标下标），因此仿真可以从任意 checkpoint 开始。

**`periodic_checkpoint`**：每 1000 条指令记录一次，用来找到 warmup 和基于依赖的 cache 失效（dependency-based cache invalidation）的起点，以及进行任务的分割与聚合。

![periodic_checkpoint 元素](figures/periodic-checkpoint.svg)

**`dependency_checkpoint`**：在同步点记录，用于创建跨核心依赖关系，构造时序有向无环图（DAG），以进行最终的关键路径查找。

![dependency_checkpoint 元素](figures/dependency-checkpoint.svg)

| 字段 | 说明 |
| --- | --- |
| 指令 / 访存 / 分支目标下标（Instruction / Memory Access / Branch Target Index） | 该 checkpoint 处的各流位置，同 `periodic_checkpoint`。 |
| 有效（Valid） | 该 checkpoint 是否依赖其他核心的 checkpoint（即后续字段是否有效）。 |
| 保留（Reserved） | 置 0。 |
| 来源核心（Source Core） | 依赖来源的核心编号。 |
| 来源 checkpoint 下标（Source Checkpoint Index） | 来源 checkpoint 在该核心 `dependency_checkpoint` 文件中的下标。 |

## 仓库组织

本仓库的代码目录组织如下：

```
gipsim-tracer/
├── include/
│   ├── common/     ─────── 通用数据结构与算法
│   ├── decoder/     ────── Decoder 声明，提供接口 DecodeResult * Decoder::decode(std::span<const std::byte>) static
│   ├── output/     ─────── 提供 trace_writer 概念约束和一个二进制 trace writer 实现
│   ├── qemu/     ───────── QEMU（扩展版）的 include/qemu/qemu-plugin.h
│   ├── trace/     ──────── Trace 使用的数据结构定义
│   └── tracer/     ─────── Tracer 插件数据结构与回调函数声明
├── src
│   ├── decoder/     ────── Decoder 实现
│   ├── tracer/     ─────── Tracer 插件数据结构与回调函数实现
│   └── plugin.cpp     ──── 插件入口函数定义
└── CMakeLists.txt     ──── 项目构建描述文件
```
