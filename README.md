# GIPSim Tracer Plugin for QEMU

**English** | [简体中文](README.zh-CN.md)

GIPSim tracer plugin for QEMU is built upon extended [QEMU TCG Plugin API](https://www.qemu.org/docs/master/devel/tcg-plugins.html) ([our extended QEMU](https://github.com/USTC-ADA/qemu-gipsim.git)), generating traces that GIPSim simulation needs.

GIPSim tracer plugin for QEMU is released under the GNU General Public License, version 2.

## Trace Structure

GIPSim requires traces including global IR and per-core instruction records, memory records, MMU records, branch target records and checkpoints. The files are organized as:

``` shell
trace/
├── ir     ──────────────────────────── Global IR
└── 0/     ──────────────────────────── Per-core traces
    ├── instr     ───────────────────┐
    ├── instr_vpage_update     ──────┼─ Instruction records
    ├── instr_ptw_update     ────────┤
    ├── instr_cross_extra_ptw     ───┘
    ├── access_info     ─────────────┐
    ├── ptw     ─────────────────────┼─ Memory records
    ├── cross_extra_ptw     ─────────┘
    ├── ptw_path     ────────────────┬─ MMU records
    ├── mmu_event     ───────────────┘
    ├── br_target     ───────────────── Branch target records
    ├── periodic_checkpoint     ─────┬─ Checkpoints
    └── dependency_checkpoint     ───┘
```

All data structures referenced below are defined in the `include/trace` directory.

| File | Element | Size | One element per … |
| --- | --- | --- | --- |
| `ir` | uop chain | variable | distinct instruction semantics (shared by all cores) |
| `instr` | instruction record | 16 B | executed instruction |
| `instr_vpage_update` | virtual page update | 16 B | change of the instruction virtual page (sparse) |
| `instr_ptw_update` | page walk update | 16 B | change of the instruction page walk path (sparse) |
| `instr_cross_extra_ptw` | second page of an instruction | 24 B | instruction crossing a page boundary |
| `access_info` | memory access info | 16 B | memory access |
| `ptw` | page walk path index | 4 B | memory access (parallel to `access_info`) |
| `cross_extra_ptw` | second page of an access | 24 B | memory access crossing a page boundary |
| `ptw_path` | page walk path | 48 B | distinct page walk path |
| `mmu_event` | MMU invalidation | 16 B | MMU invalidation event |
| `br_target` | branch target | 8 B | branch |
| `periodic_checkpoint` | periodic checkpoint | 24 B | 1000 instructions |
| `dependency_checkpoint` | dependency checkpoint | 32 B | synchronization point |

### Global IR

The tracer records an instruction IR as a chain of micro-operations (uops), whereas multiple instructions with same semantics may share a common chain.
All simulated cores share a global IR trace file, which is organized as a sequential, contiguous storage of uop chains, shown below.
The IR helps reproduce the executing steps and latency of recorded instructions.

![Global IR file layout](figures/file-ir.svg)

The IR offset table is necessary because different instructions may contain different number of uops, and different uops may vary in storage size; IR Offset *i* locates chain IR *i*, so the Decoded IR Index of an instruction record can be resolved in constant time. Each chain is a sequence of uops; the last uop of an instruction has the `IF` flag set.

One uop is stored as below, whose size is determined by the number of source / destination registers and fixed successors: a 6-byte fixed header, followed by three variable-length arrays whose entries take one byte each. The three end offsets at the tail of the header mark where each array ends.

![uop layout](figures/uop.svg)

| Field | Bits | Description |
| --- | --- | --- |
| Op Class | 0 – 7 | gem5 `OpClass` of the uop, determining the execution ports the uop can use. |
| Type | 8 – 10 | `TRIVIAL`, `BRANCH`, `LOAD`, `STORE`, `TRANSLATE`, or `CACHE_MAINTAIN`, encoded as 0 through 5 in that order. |
| Cache Maintenance Flags | 11 – 15 | `CLEAN` (bit 11), `INVALIDATE` (bit 12), and `STOP_AT_POU` (bit 13) can be combined for `CACHE_MAINTAIN`. Bits 14 and 15 are reserved. Other uops set all five bits to zero. |
| IF | 16 | Marks the last uop of an instruction. |
| SB, SA, RB, WB, NS, SQ | 17 – 22 | Serialization flags: serialize before, serialize after, read barrier, write barrier, non-speculative, squash after. |
| Rsvd | 23 | Reserved, set to 0. |
| Source End Offset | 24 – 31 | End offset of the source register array (= start of the destination register array). |
| Destination End Offset | 32 – 39 | End offset of the destination register array (= start of the successor array). |
| Successor End Offset | 40 – 47 | End offset of the successor array, i.e. the end of the uop. |
| Source Reg | 1 byte each | Indices of the registers read by the uop. |
| Dest Reg | 1 byte each | Indices of the registers written by the uop. |
| Successor | 1 byte each | Offsets of the fixed successor uops within the chain. |

### Instruction Records

The tracer records the physical address, virtual page, page walk path, size and branch kind of every instruction to faithfully reproduce the timing of the fetch stage. The virtual page and page walk path are recorded sparsely: instruction fetches usually have good locality, so only recording changes greatly reduces the space needed. Some instructions span the boundary between two pages; for them the virtual page and page walk path of the second page are recorded as well.
The tracer also records the corresponding IR index for each instruction, which determines its execution-stage behavior.

Since all element types here are fixed-length, every per-core file shares the following layout (the same applies to all following sections):

![Fixed-length file layout](figures/file-generic.svg)

**`instr`** — one element per executed instruction, in program order.

![instr element](figures/instr.svg)

| Field | Description |
| --- | --- |
| Physical Address | Physical address of the instruction. |
| Decoded IR Index | Index of the instruction's uop chain in the global IR. |
| Size | Instruction size in bytes. |
| Branch Kind | Branch kind of the instruction. |
| Reserved | Set to 0. |

**`instr_vpage_update`** — records the index of the instruction at which the virtual page changes, and the new page info. The page info stays in effect for all following instructions until the next update.

![instr_vpage_update element](figures/instr-vpage-update.svg)

The *page info* word is shared by several records (virtual page info here; physical page info in `instr_cross_extra_ptw` and `cross_extra_ptw`):

![Page info](figures/page-info.svg)

| Field | Bits | Description |
| --- | --- | --- |
| Shift | 0 – 5 | log₂ of the page size; 0 means no valid page info. |
| G | 6 | Global flag of the page. |
| Reserved | 7 – 11 | Set to 0. |
| Page Base | 12 – 63 | Base address (page number) of the page. For pages larger than 4 KiB, the low bits of the page base are invalid and cleared to 0. |

**`instr_ptw_update`** — records the index of the instruction at which the page walk path changes, and the new walk path (Page Walk Path Index, an element index into `ptw_path`). Like the virtual page, it stays in effect until the next update.

![instr_ptw_update element](figures/instr-ptw-update.svg)

**`instr_cross_extra_ptw`** — one element per instruction that crosses a page boundary, giving the instruction index, the physical page info of the second page (same format as the page info above; since virtual addresses are contiguous, only the physical page is needed) and its page walk path.

![instr_cross_extra_ptw element](figures/instr-cross-extra-ptw.svg)

### Memory Records

Memory records provide the access information that memory instructions need during simulation. `access_info` and `ptw` are parallel streams with one element per memory access (element *i* of both describes memory access *i*); `cross_extra_ptw` is sparse.

**`access_info`** — virtual / physical address, access size and page info of a memory access.

![access_info element](figures/access-info.svg)

| Field | Bits | Description |
| --- | --- | --- |
| Physical Address | bytes 0 – 7 | Full physical address of the access. The physical page base and page offset are derived from it with the page shift. |
| Page Shift | bits 0 – 5 of the second word | log₂ of the page size. |
| G | bit 6 of the second word | Global flag of the page. |
| Access Width | bits 7 – 11 of the second word | log₂ of the access size; the access size is 2^width bytes. |
| Virtual Page Base | bits 12 – 63 of the second word | Virtual page base. The low 12 bits of the second word only hold metadata, so the minimum page offset length is 12 bits (4 KiB pages). |

**`ptw`** — the page walk path index of the access. It is stored separately from `access_info` to avoid padding.

![ptw element](figures/ptw.svg)

**`cross_extra_ptw`** — an access may span across two pages; this stream saves the information of the second page. The layout is the same as `instr_cross_extra_ptw`, except that the first field is a memory access index.

![cross_extra_ptw element](figures/cross-extra-ptw.svg)

### MMU records

**`ptw_path`** — the complete table of all page walk paths. The required walk path can be fetched directly by its index; both I-TLB and D-TLB page walks (`instr_ptw_update`, `instr_cross_extra_ptw`, `ptw`, `cross_extra_ptw`) look up this table.

![ptw_path element](figures/ptw-path.svg)

| Field | Description |
| --- | --- |
| Path Address 0 – 4 | Addresses passed by during the page table walk (at most 5). |
| Depth | Depth of the walk, i.e. the number of valid path addresses. |

**`mmu_event`** — records MMU invalidation events.

![mmu_event element](figures/mmu-event.svg)

| Field | Bits | Description |
| --- | --- | --- |
| Instruction Index | bytes 0 – 7 | Index (in `instr`) of the instruction that triggers the invalidation. |
| A | bit 0 of the second word | Clear all: invalidate all translations instead of a single page. |
| G | bit 1 of the second word | Include global: global pages are invalidated as well. |
| Reserved | bits 2 – 11 of the second word | Set to 0. |
| Virtual Page Base | bits 12 – 63 of the second word | Virtual page to be invalidated. |

### Branch Target records

**`br_target`** — stores the resolved target of each branch operation. When the simulator's branch prediction differs from the recorded target, the branch is judged mispredicted and a penalty is applied.

![br_target element](figures/br-target.svg)

### Checkpoints

Both checkpoint kinds record the current positions (Instruction / Memory Access / Branch Target Index) in the three main per-core streams (`instr`, `access_info`, `br_target`), so simulation can start from any checkpoint.

**`periodic_checkpoint`** — recorded every 1000 instructions. It is used to locate the starting points of warmup and of dependency-based cache invalidation, as well as to split simulation into tasks and aggregate their results.

![periodic_checkpoint element](figures/periodic-checkpoint.svg)

**`dependency_checkpoint`** — recorded at synchronization points. It creates cross-core dependencies, from which a timing directed acyclic graph (DAG) is built to find the final critical path.

![dependency_checkpoint element](figures/dependency-checkpoint.svg)

| Field | Description |
| --- | --- |
| Instruction / Memory Access / Branch Target Index | Stream positions at this checkpoint, same as in `periodic_checkpoint`. |
| Valid | Whether this checkpoint depends on a checkpoint of another core (i.e. whether the following fields are meaningful). |
| Reserved | Set to 0. |
| Source Core | Index of the core that the dependency comes from. |
| Source Checkpoint Index | Index of the source checkpoint in that core's `dependency_checkpoint` file. |

## Repository Organization

The codes are organized as below:

```
gipsim-tracer/
├── include/
│   ├── common/     ─────── Common data structures and algorithms
│   ├── decoder/     ────── Decoder declaration, prividing the interface DecodeResult * Decoder::decode(std::span<const std::byte>) static
│   ├── output/     ─────── Provides trace_writer concept and a binary trace writer implementation
│   ├── qemu/     ───────── The include/qemu/qemu-plugin.h file in QEMU (extended)
│   ├── trace/     ──────── Data structures used in trace
│   └── tracer/     ─────── Data structure and callback function declarations of the tracer plugin
├── src
│   ├── decoder/     ────── Decoder implementation
│   ├── tracer/     ─────── Data structure and callback function definitions of the tracer plugin
│   └── plugin.cpp     ──── Entry function of the plugin
└── CMakeLists.txt     ──── Project build description file
```
