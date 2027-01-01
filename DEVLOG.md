# Engineering & Verification Development Log

Chronological technical record of ISA reference modeling, single-cycle RTL design, and differential verification (`DiffTest`) for the RV32I processor project.

---
## 2027-01-01 — Complete ysyx D4: Hand-Written LSU Datapath & AM minirv-npc Integration (35/35 PASS)

- **RTL Implementation & Iterative Debugging (`npc-rtl/vsrc/LSU.v`, `IDU.v`, `EXU.v`, `top.v`)**:
  - Hand-wrote `LSU.v` (with iterative code review) for `lw`, `lbu`, `sw`, and `sb` using 4-byte aligned DPI-C `pmem_read` / `pmem_write`; resolved combinational vs. sequential `pmem_read` timing, `sb` low-byte (`wdata[7:0]`) lane shifting, byte-mask (`wmask`) generation, and latch prevention.
  - Extended `IDU.v` with format-based immediate decoding (`immI`, `immU`, `immS` via `type_U` / `type_S`), internal `is_addi` wire, and `reg_wen` for load instructions; cleaned up unused ports in `EXU.v`.
  - Wired `LSU` and write-back selection in `top.v`, debugging and fixing port contention (`MULTIDRIVEN` on `alu_res`), `rs2` vs. `rdata2` data-width mismatch, and `is_lw` vs. `is_sw` MUX typo to pass `verilator --lint-only -Wall` with zero warnings.
- **Simulation Harness & AM Runtime Integration (`npc-rtl/csrc/main.cpp`, `abstract-machine`)**:
  - Integrated a standard DPI-C C++ simulation harness supporting `.bin` image loading and 128 MB aligned `pmem` access.
  - Configured `halt()` (`mv a0, code; ebreak`) in `abstract-machine/am/src/riscv/npc/trm.c` and the `run` target in `abstract-machine/scripts/platform/npc.mk`, passing all 35/35 valid `cpu-tests` benchmarks (`HIT GOOD TRAP`, excluding expected-fail `wrong` and `sp/gp/tp`-dependent `riscv-arch-test`).
- **Next Step / Review Note**:
  - Scheduled a dedicated review session to thoroughly internalize the `vsrc/` datapath signal flow, `csrc/main.cpp` DPI-C harness internals, and AM build/boot flow before starting C1/C2 DiffTest.

## 2026-12-29 — Single-Cycle RTL Control Flow (`jalr`), DPI-C Trap (`ebreak`), and Arithmetic (`add`, `lui`)

### Summary
Extended `npc-rtl` to support `jalr`, `ebreak` DPI-C trap handling (`npc_trap`), and `add` / `lui`, passing `-Wall` lint checks and `HIT GOOD TRAP` simulation.

### Technical Accomplishments & Implementation Scope
- **Control Flow & Trap (`IDU.v`, `EXU.v`, `RegFile.v`, `top.v`)**:
  - **Implementation Scope (Hand-Written & Iteratively Debugged)**: Decoded `jalr` (`7'b1100111`) and `ebreak` (`32'h0010_0073`), gating `reg_wen` strictly to register-writing instructions (`is_addi || is_jalr || is_add || is_lui`).
  - **Dynamic Next-PC & Trap**: Computed `dnpc = (src1 + imm) & ~32'h1` while writing `snpc` (`pc + 4`) to `rd`; exposed `a0` (`x10`) from `RegFile` and invoked `npc_trap(a0)` on `posedge clk` when `!rst && is_ebreak`.
- **Arithmetic & Immediate Expansion (`IDU.v`, `EXU.v`, `top.v`)**:
  - **Implementation Scope (Hand-Written & Iteratively Debugged)**: Added `add` (`7'b0110011`, `funct3=000`, `funct7=0000000`) and `lui` (`7'b0110111`), wiring `rs2` (`inst[24:20]`) to `RegFile` port 2, muxing U-type `{inst[31:12], 12'b0}` against I-type immediates in `IDU`, and sharing one 32-bit adder (`src1 + op2`) in `EXU`.
- **C++ Simulation Harness (`npc-rtl/csrc/main.cpp`)**:
  - **Implementation Scope (Template Integration)**: Updated the loop to halt via `npc_trap` and verified a `lui` + `addi` + `jalr` + `add` + `ebreak` self-check sequence.

### Verification
- Passed `verilator --lint-only -Wall --top-module top` with zero warnings across all modules.
- Confirmed exact PC redirection (`0x80000010 -> 0x00000018 -> 0x0000001c -> 0x80000014`) and `HIT GOOD TRAP at pc = 0x80000018 (code = 0)`.

### Next Steps
- Implement `LSU.v` (`lw`, `lbu`, `sw`, `sb`) with 4-byte aligned DPI-C memory masking (`wmask`).
- Add `.bin` image loading and wire `ARCH=minirv-npc` (`halt()` via `ebreak` + `run` target) to execute `cpu-tests`.

## 2026-12-28 — Modular Single-Cycle RTL Core Skeleton & Initial `addi` Datapath Verification
## Summary
Transitioned from software ISA simulation to hardware RTL design (**Phase D4**), decoupling the standalone `npc-rtl` build system from legacy `ysyx-workbench` dependencies. Hand-wrote and debugged the initial modular single-cycle RISC-V processor skeleton (`IFU`, `IDU`, `RegFile`, `EXU`, and `top`) supporting the `addi` instruction, integrated a Verilator DPI-C simulation harness with FST waveform tracing, and verified sequential instruction execution across `0x80000000`–`0x8000000c` in GTKWave.
### Technical Accomplishments & Implementation Scope

- **Standalone Verilator Build System (`npc-rtl/Makefile`):**
    - Removed legacy parent `../Makefile` and `git_commit` hooks to establish a self-contained build pipeline enforcing strict `-Wall` linting (`verilator --lint-only -Wall`) and `--trace-fst` waveform generation.
- **Modular RTL Processor Core (`npc-rtl/vsrc/`):**
    - **Implementation Scope (Hand-Written & Iteratively Debugged):** Authored the core RTL modules (`IFU.v`, `IDU.v`, `RegFile.v`, `EXU.v`, and `top.v`) from scratch based on single-cycle datapath specifications.
    - **Microarchitectural Alignment:** Configured a 32×32-bit general-purpose `RegFile` (with `x0` hardwired to zero, asynchronous combinational reads, and synchronous rising-edge writes) and initialized the `PC` reset vector to `32'h8000_0000` to ensure seamless forward compatibility with full RV32I expansion (`C2`) and DiffTest (`C1`).
    - **RTL Debugging & Hardware Thinking:** Resolved initial C-to-Verilog modeling pitfalls through `-Wall` static analysis and code review—including distinguishing `reg` state elements from combinational `wire` interconnects, explicitly declaring multi-bit wire widths to prevent 1-bit truncation, separating `assign` continuous assignments from `always @(posedge clk)` blocks, and gating register write-enable (`reg_wen && !rst`) during reset.
- **C++ DPI-C Simulation Harness (`npc-rtl/csrc/main.cpp`):**
    - **Implementation Scope (Template Integration):** Adopted a lightweight C++ Verilator testbench template providing clock/reset toggling, `VerilatedFstC` waveform dumping (`wave.fst`), and a DPI-C `pmem_read` memory stub preloaded with a 4-instruction `addi` test sequence (`0x00500093`, `0x00a08113`, `0xffd10193`, `0x00000013`).

### Verification

- Passed `verilator --lint-only -Wall --top-module top` with zero warnings across all Verilog source files (`common.v`, `IFU.v`, `IDU.v`, `RegFile.v`, `EXU.v`, `top.v`).
- Executed `make wave`, confirming cycle-accurate `PC` increments (`0x80000000` -> `0x80000004` -> `0x80000008` -> `0x8000000c`) in console output and verifying intermediate register state updates (`x1 = 5`, `x2 = 15`, `x3 = 12`) in GTKWave.

### Next Steps

- Extend `IDU`, `EXU`, and `top` to support control flow (`jalr`) and DPI-C `ebreak` trap termination (`HIT GOOD/BAD TRAP`).
- Implement `LSU` (`lw`, `lbu`, `sw`, `sb` with 4-byte aligned DPI-C memory masking) alongside `add` and `lui` to complete the 8-instruction `minirv` core and connect the `minirv-npc` AbstractMachine runtime.
---

## 2026-12-26 — Bare-Metal Runtime Libraries (`klib` String & `sprintf`) & Full `cpu-tests` Verification

### Summary
Completed the essential architecture-independent runtime library routines (`klib/src/string.c` and simplified `sprintf` in `klib/src/stdio.c`) for the `AbstractMachine` (`AM`) bare-metal environment. Verified `string` and `hello-str` benchmarks, achieving 100% pass across all applicable `am-kernels` (`cpu-tests`) test cases and concluding the `NEMU` + `AM` reference software phase (`D1`–`D3`).

### Technical Accomplishments & Implementation Scope
* **Memory & String Manipulation (`abstract-machine/klib/src/string.c`):**
  * **Implementation Scope:** Reconstructed and typed out the standard memory (`memset`, `memcpy`, `memmove`, `memcmp`) and string (`strlen`, `strcpy`, `strncpy`, `strcat`, `strcmp`, `strncmp`) routines by referencing standard C99 idioms, focusing on grasping core pointer arithmetic, `void *` to `unsigned char *` byte-level casting, signed vs. unsigned byte comparison pitfalls, and bidirectional traversal for overlapping memory regions in `memmove`.
* **Variadic String Formatting (`abstract-machine/klib/src/stdio.c`):**
  * **Implementation Scope (Pragmatic Integration):** Adopted an existing lightweight `sprintf` template supporting `%s` and `%d` to unblock bare-metal test verification without getting bogged down in low-level decimal-to-ASCII conversion details. Focused on understanding the architectural/ABI skeleton: extracting variadic arguments via `<stdarg.h>` macros (`va_list`, `va_start`, `va_arg`, `va_end`) and scanning the format string into the output buffer.
* **Runtime Execution Chain Inspection:**
  * Traced the bare-metal execution lifecycle from `_start` (`start.S` stack pointer setup) through `_trm_init()` and `main()` to `halt()` (`mv a0, ret; ebreak`), diagnosing how unimplemented `klib` panics trigger out-of-bounds serial MMIO accesses (`0xa00003f8`) when peripheral devices are disabled.

### Verification
* Executed `make ARCH=riscv32-nemu ALL=string NEMUFLAGS="-b" run` and `make ARCH=riscv32-nemu ALL=hello-str NEMUFLAGS="-b" run`, passing both benchmarks with `HIT GOOD TRAP`.
* Confirmed full pass across all **35/35** functional benchmarks in `cpu-tests` (excluding the intentional `wrong` negative test), freezing the golden software reference model ahead of RTL processor implementation.

### Next Steps
* Begin **Phase D4**: Implement an 8-instruction single-cycle RISC-V processor (`minirv` subset) in Verilog and integrate Verilator DPI-C memory and `ebreak` simulation hooks.

---

## 2026-12-24 — Complete RV32IM Instruction Set & Machine-Level Disassembly Analysis (`cpu-tests` Passed)

### Summary
Completed the remaining RV32I base integer and RV32M integer multiplication/division instructions in `NEMU` (`inst.c`), achieving full pass across all 33 core compute and memory benchmarks in the `am-kernels` (`cpu-tests`) regression suite. Conducted static disassembly analysis on bare-metal ELF binaries (`add-riscv32-nemu.elf`) to verify compiler inlining, stack frame allocation, and RISC-V ABI calling conventions.

### Technical Accomplishments
* **Full RV32I ISA Coverage (`inst.c`):**
  * **Control Flow & Branches:** Implemented signed and unsigned conditional branches (`bge`, `blt`, `bltu`, `bgeu`) with proper `(sword_t)` type casting for signed comparisons.
  * **Sub-Word Memory Access:** Implemented byte/half-word loads and stores (`lb`, `lh`, `lhu`, `sh`), applying `SEXT` sign-extension for signed byte/half-word loads (`8`-bit and `16`-bit).
  * **ALU, Logic & Shifts:** Implemented `lui`, signed/unsigned comparisons (`slti`, `slt`, `sltu`), bitwise logic (`xori`, `ori`, `andi`, `xor`, `or`, `and`), and logical/arithmetic shifts (`slli`, `srli`, `srai`, `sll`, `srl`, `sra`) using 5-bit shift amount masking (`& 0x1f`) and arithmetic right-shift casting.
* **RV32M Multiplication & Division Extension:**
  * Implemented 32-bit and upper-32-bit multiplication (`mul`, `mulh`, `mulhsu`, `mulhu`) via 64-bit intermediate sign/zero extensions (`int64_t` / `uint64_t`).
  * Implemented signed/unsigned division and remainder (`div`, `divu`, `rem`, `remu`), strictly handling RISC-V edge cases including division-by-zero (`~0u` / dividend) and signed `INT32_MIN / -1` overflow.
* **Machine-Level Representation & ABI Inspection:**
  * Inspected `riscv64-linux-gnu-objdump -d` output of `add-riscv32-nemu.elf`, tracing bare-metal stack initialization (`_start` setting `sp` to `_end`), function prologue callee-saved register preservation (`s0`–`s8`, `ra`), and `-O2` compiler function inlining.

### Verification
* Executed batch regression across `cpu-tests` (`make ARCH=riscv32-nemu NEMUFLAGS="-b" run`) at ~571k inst/s simulation throughput.
* Verified **33/33** standalone compute, memory, recursion, and arithmetic benchmarks (`leap-year`, `mersenne`, `quick-sort`, `matrix-mul`, `crc32`, `mul-longlong`, `div`, `shift`, `unalign`, etc.) passed with `HIT GOOD TRAP` (excluding `wrong` negative test and `string`/`hello-str` pending `klib` string support).

### Next Steps
* Implement core memory and string manipulation routines (`memset`, `memcpy`, `memmove`, `memcmp`, `strlen`, `strcpy`, `strncpy`, `strcat`, `strcmp`, `strncmp`) in `abstract-machine/klib/src/string.c` to pass `string` and `hello-str`.
* Begin single-cycle RISC-V RTL processor design (`D4`) and Verilator DPI-C co-simulation setup.

---

## 2026-12-23 — Memory Load, Arithmetic, and Conditional Branch Instructions (`add` Benchmark Passed)

### Summary
Expanded the RV32I instruction coverage in `NEMU` (`inst.c`) by implementing word memory load, integer arithmetic, unsigned immediate comparison, and conditional branch instructions. Successfully verified the `add` bare-metal benchmark across 840 dynamic instructions (`HIT GOOD TRAP`).

### Technical Accomplishments
* **Memory & Arithmetic Operations:**
  * Implemented `lw` (32-bit word load via `vaddr_read`), `add`, and `sub` within the `INSTPAT` decoding table.
  * Implemented `sltiu` (unsigned immediate set-less-than), enabling support for `seqz` pseudo-instructions used in assertion checks.
* **Control Flow & Conditional Branching:**
  * Implemented `beq` and `bne` using `TYPE_B` sign-extended immediate offsets, properly updating `s->dnpc` on branch taken conditions to support loops and `beqz` pseudo-instructions.
* **Verification:**
  * Iteratively debugged instruction execution via disassembly inspection (`add-riscv32-nemu.txt`) and single-step tracing, achieving full pass (`HIT GOOD TRAP` at `pc = 0x80000120`) on the `add` benchmark.

### Next Steps
* Implement remaining RV32I instructions (signed/unsigned branches `blt`/`bge`/`bltu`/`bgeu`, sub-word memory accesses `lb`/`lh`/`lhu`/`sh`, shifts, and bitwise logic).
* Run and validate the remaining `cpu-tests` suite.
---

## 2026-12-22 — RISC-V Cross-Compilation Toolchain & Initial RV32I Instruction Execution

### Summary
Configured the bare-metal `cpu-tests` cross-compilation environment for `riscv32`, completed the operand decoding extensions for B-type and J-type instructions in the reference simulator (`NEMU`), and achieved the first successful bare-metal C program execution (`dummy` benchmark passing with `HIT GOOD TRAP`).

### Technical Accomplishments
* **Bare-Metal Testbench Setup:**
  * Integrated `am-kernels` (`cpu-tests`) into the build system and resolved `riscv64-linux-gnu` toolchain compatibility headers (`gnu/stubs.h` and `bits/wordsize.h`) for 32-bit `rv32i` bare-metal targets.
* **Instruction Decoder & Immediate Extension (`inst.c`):**
  * Extended the ISA decoder (`decode_operand`) to support `TYPE_R`, `TYPE_B`, and `TYPE_J` instruction formats.
  * Implemented bit-field extraction and sign-extension macros (`immB` and `immJ`) strictly following the RISC-V Unprivileged ISA Specification.
* **Core RV32I Instruction Implementation:**
  * Implemented `addi`, `sw`, `jal`, and `jalr` within the `INSTPAT` pattern-matching engine, properly handling dynamic next-PC (`s->dnpc`) updates, LSB alignment masking (`~1u`) for indirect jumps, and `rd == rs1` write-back hazards.
* **Verification:**
  * Compiled and executed the `dummy` bare-metal test program on the `riscv32` reference simulator, verifying correct stack frame initialization, function call/return flow, and `ebreak` termination (`HIT GOOD TRAP` at `pc = 0x80000030`).

### Next Steps
* Expand `INSTPAT` coverage across the remaining RV32I base integer instructions (branches, loads/stores, shifts, and logical/arithmetic operations).
* Run and validate the full `cpu-tests` regression suite on the reference model.

---

## 2026-12-21 — NEMU Simple Debugger (`sdb`) Core Commands

### Summary
Completed the initial exploration of the `NEMU` codebase structure (`monitor`, `sdb`, `cpu`, and `isa` modules) and implemented the core interactive debugging commands (`si`, `info r`, and simplified `x`) on `riscv32` to support step-by-step execution and runtime state inspection.

### Completed Tasks
* **Codebase & Architecture Exploration (`RTFSC`):**
  * Traced the command dispatch flow in `nemu/src/monitor/sdb/sdb.c` (`readline` -> `strtok` -> `cmd_table` function pointers).
  * Clarified header/source separation between `nemu/include/cpu/cpu.h` and `nemu/src/cpu/cpu-exec.c`, as well as how `cpu_exec(n)` drives instruction execution loops and state transitions (`NEMU_RUNNING`, `NEMU_STOP`, `NEMU_END`).
  * Understood the role of `monitor` as the host-side control layer managing the guest virtual machine.
* **Single-Step Execution (`si [N]`):**
  * Implemented `cmd_si()` in `sdb.c` with default step count `N = 1` when no argument is provided.
  * Added input validation using `sscanf` to reject non-numeric, trailing-garbage, or non-positive (`N <= 0`) arguments before casting to `uint64_t`.
* **Register Inspection (`info r`):**
  * Implemented `isa_reg_display()` in `nemu/src/isa/riscv32/reg.c` using `reg_name()`, `gpr()`, and `FMT_WORD` to print all 32 general-purpose registers alongside `pc`.
  * Registered `cmd_info()` in `sdb.c` to dispatch the `r` subcommand.
* **Simplified Memory Examination (`x N ADDR`):**
  * Implemented `cmd_x()` in `sdb.c` using `<memory/vaddr.h>` (`vaddr_read()`) to read and display `N` consecutive 4-byte words starting from a hexadecimal address.

### Verification
* Verified `si 2` and `si 3` on the built-in `riscv32` guest image, confirming exact step counts and normal termination (`HIT GOOD TRAP` at `pc = 0x8000000c`).
* Verified `info r` after `si` (`auipc t0, 0`), confirming `t0` updated to `0x80000000` and `pc` incremented to `0x80000004`.
* Verified `x 4 0x80000000` output (`0x00000297`, `0x00028823`, `0x0102c503`, `0x00100073`) matched the disassembled guest instructions, and confirmed error handling for malformed commands (`x 4`, `x4 0x80000000`).
