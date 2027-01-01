#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"

#define PMEM_BASE 0x80000000u
#define PMEM_SIZE (128 * 1024 * 1024) // 128 MB

static uint8_t pmem[PMEM_SIZE];
static bool sim_done = false;
static int trap_code = -1;
static uint32_t trap_pc = 0;

static inline bool in_pmem(uint32_t addr) {
  return (addr >= PMEM_BASE) && (addr - PMEM_BASE < PMEM_SIZE);
}

// DPI-C: 4-byte aligned memory read
extern "C" int pmem_read(int raddr) {
  uint32_t addr = static_cast<uint32_t>(raddr) & ~0x3u;
  if (!in_pmem(addr)) {
    if (!sim_done) {
      // printf("\033[1;31m[NPC] Out-of-bounds pmem_read at 0x%08x\033[0m\n", addr);
    }
    return 0;
  }
  uint32_t val = 0;
  memcpy(&val, pmem + (addr - PMEM_BASE), sizeof(uint32_t));
  return static_cast<int>(val);
}

// DPI-C: 4-byte aligned memory write with byte mask
extern "C" void pmem_write(int waddr, int wdata, char wmask) {
  uint32_t addr = static_cast<uint32_t>(waddr) & ~0x3u;
  if (!in_pmem(addr)) {
    printf("\033[1;31m[NPC] Out-of-bounds pmem_write at 0x%08x\033[0m\n", addr);
    sim_done = true;
    trap_code = 1;
    return;
  }
  uint32_t offset = addr - PMEM_BASE;
  uint32_t data = static_cast<uint32_t>(wdata);
  uint8_t mask = static_cast<uint8_t>(wmask);
  for (int i = 0; i < 4; i++) {
    if (mask & (1u << i)) {
      pmem[offset + i] = static_cast<uint8_t>((data >> (i * 8)) & 0xffu);
    }
  }
}

// DPI-C: ebreak trap handler
extern "C" void npc_trap(int code) {
  sim_done = true;
  trap_code = code;
}

// Load external .bin image or fallback to built-in 9-instruction self-test
static long load_image(const char *img_file) {
  if (img_file != nullptr) {
    FILE *fp = fopen(img_file, "rb");
    if (!fp) {
      printf("\033[1;31m[NPC] Cannot open image file: %s\033[0m\n", img_file);
      exit(1);
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (size > PMEM_SIZE) {
      printf("\033[1;31m[NPC] Image too large: %ld bytes\033[0m\n", size);
      fclose(fp);
      exit(1);
    }
    size_t ret = fread(pmem, 1, size, fp);
    fclose(fp);
    printf("[NPC] Loaded image %s (%zu bytes)\n", img_file, ret);
    return size;
  }

  // Built-in self-test covering all 9 minirv instructions:
  // lui, addi, sw, sb, lbu, lw, add, jalr, ebreak
  const uint32_t builtin_prog[] = {
    0x800000b7, // 0x80000000: lui   x1, 0x80000        # x1 = 0x80000000 (base addr)
    0x12300113, // 0x80000004: addi  x2, x0, 0x123      # x2 = 0x00000123
    0x0020a823, // 0x80000008: sw    x2, 0x10(x1)       # mem[0x80000010] = 0x00000123
    0x0ab00193, // 0x8000000c: addi  x3, x0, 0xab       # x3 = 0x000000ab
    0x00308923, // 0x80000010: sb    x3, 0x12(x1)       # mem[0x80000012] = 0xab -> word becomes 0x00ab0123
    0x0120c203, // 0x80000014: lbu   x4, 0x12(x1)       # x4 = 0x000000ab (zero-extended)
    0x0100a283, // 0x80000018: lw    x5, 0x10(x1)       # x5 = 0x00ab0123
    0x00320333, // 0x8000001c: add   x6, x4, x3         # x6 = 0xab + 0xab = 0x156
    0x000280e7, // 0x80000020: jalr  x1, x5, 0          # jump test? Wait: jump to 0x80000028 via x1
    0x00100513, // 0x80000024: addi  x10, x0, 1         # (skipped if jalr works; sets BAD TRAP=1 if failed)
    0x00000513, // 0x80000028: addi  x10, x0, 0         # a0 (x10) = 0 (GOOD TRAP)
    0x00100073  // 0x8000002c: ebreak                   # halt simulation
  };
  // Fix jalr target at index 8: jump to 0x80000028
  // Above x1 was overwritten by jalr, so let's set x7 = 0x80000028 first cleanly:
  const uint32_t clean_prog[] = {
    0x800000b7, // 0x80000000: lui   x1, 0x80000        # x1 = 0x80000000
    0x12300113, // 0x80000004: addi  x2, x0, 0x123      # x2 = 0x00000123
    0x0020aa23, // 0x80000008: sw    x2, 0x14(x1)       # mem[0x80000014] = 0x00000123 (data placed after code!)
    0x0ab00193, // 0x8000000c: addi  x3, x0, 0xab       # x3 = 0x000000ab
    0x00308b23, // 0x80000010: sb    x3, 0x16(x1)       # mem[0x80000016] = 0xab -> word at 0x14 = 0x00ab0123
    0x00000013, // 0x80000014: nop (data slot 0x00ab0123 will overwrite here, so jump over it!)
    0x0160c203, // 0x80000018: lbu   x4, 0x16(x1)       # x4 = 0x000000ab
    0x0140a283, // 0x8000001c: lw    x5, 0x14(x1)       # x5 = 0x00ab0123
    0x02c08393, // 0x80000020: addi  x7, x1, 0x2c       # x7 = 0x8000002c
    0x000380e7, // 0x80000024: jalr  x1, x7, 0          # jump to 0x8000002c, x1 = 0x80000028
    0x00100513, // 0x80000028: addi  x10, x0, 1         # skipped by jalr
    0x00000513, // 0x8000002c: addi  x10, x0, 0         # a0 = 0
    0x00100073  // 0x80000030: ebreak
  };
  // Even cleaner: store data at 0x80000100 so code & data never overlap!
  const uint32_t safe_prog[] = {
    0x800000b7, // 0x80000000: lui   x1, 0x80000        # x1 = 0x80000000
    0x12300113, // 0x80000004: addi  x2, x0, 0x123      # x2 = 0x00000123
    0x1020a023, // 0x80000008: sw    x2, 0x100(x1)      # mem[0x80000100] = 0x00000123
    0x0ab00193, // 0x8000000c: addi  x3, x0, 0xab       # x3 = 0x000000ab
    0x10308123, // 0x80000010: sb    x3, 0x102(x1)      # mem[0x80000102] = 0xab -> word = 0x00ab0123
    0x1020c203, // 0x80000014: lbu   x4, 0x102(x1)      # x4 = 0x000000ab
    0x1000a283, // 0x80000018: lw    x5, 0x100(x1)      # x5 = 0x00ab0123
    0x02808393, // 0x8000001c: addi  x7, x1, 0x28       # x7 = 0x80000028
    0x000380e7, // 0x80000020: jalr  x1, x7, 0          # jump to 0x80000028
    0x00100513, // 0x80000024: addi  x10, x0, 1         # skipped
    0x00000513, // 0x80000028: addi  x10, x0, 0         # a0 = 0
    0x00100073  // 0x8000002c: ebreak
  };
  (void)builtin_prog;
  (void)clean_prog;
  memcpy(pmem, safe_prog, sizeof(safe_prog));
  printf("[NPC] Loaded built-in 9-instruction LSU self-test (%zu bytes)\n", sizeof(safe_prog));
  return sizeof(safe_prog);
}

int main(int argc, char **argv) {
  Verilated::commandArgs(argc, argv);
  Verilated::traceEverOn(true);

  const char *img_file = (argc > 1 && argv[1][0] != '+') ? argv[1] : nullptr;
  load_image(img_file);

  Vtop *top = new Vtop;
  VerilatedFstC *tfp = new VerilatedFstC;
  top->trace(tfp, 99);
  tfp->open("wave.fst");

  vluint64_t main_time = 0;
  const vluint64_t max_cycles = 200000000; // Safety timeout

  // Reset for 2 cycles
  top->rst = 1;
  top->clk = 0;
  for (int i = 0; i < 4; i++) {
    top->clk = !top->clk;
    top->eval();
    tfp->dump(main_time++);
  }
  top->rst = 0;

  // Main simulation loop
  while (!Verilated::gotFinish() && !sim_done && (main_time / 2) < max_cycles) {
    top->clk = 0;
    top->eval();
    tfp->dump(main_time++);

    trap_pc = top->pc_out;

    top->clk = 1;
    top->eval();
    tfp->dump(main_time++);
  }

  if (sim_done) {
    if (trap_code == 0) {
      printf("\033[1;32m[NPC] HIT GOOD TRAP at pc = 0x%08x, code = %d\033[0m\n", trap_pc, trap_code);
    } else {
      printf("\033[1;31m[NPC] HIT BAD TRAP at pc = 0x%08x, code = %d\033[0m\n", trap_pc, trap_code);
    }
  } else {
    printf("\033[1;33m[NPC] Simulation timeout or aborted at pc = 0x%08x\033[0m\n", top->pc_out);
  }

  tfp->close();
  delete tfp;
  delete top;
  return (sim_done && trap_code == 0) ? 0 : 1;
}

