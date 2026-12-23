# Engineering & Verification Development Log

Chronological technical record of ISA reference modeling, single-cycle RTL design, and differential verification (`DiffTest`) for the RV32I processor project.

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
