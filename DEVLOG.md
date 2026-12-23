# Engineering & Verification Development Log

Chronological technical record of ISA reference modeling, single-cycle RTL design, and differential verification (`DiffTest`) for the RV32I processor project.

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
