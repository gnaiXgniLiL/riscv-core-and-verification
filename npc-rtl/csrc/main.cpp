#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"

static bool is_finished = false;
static int trap_code = 0;

// DPI-C trap callback invoked when ebreak is executed
extern "C" void npc_trap(int code) {
  is_finished = true;
  trap_code = code;
}

// Comprehensive test for lui, addi, add, jalr, and ebreak
// Expected result: a0 (x10) == 0 -> HIT GOOD TRAP
static uint32_t mem[16] = {
  0x123450b7, // 0x80000000: lui   x1, 0x12345       -> x1 = 0x12345000
  0x67808093, // 0x80000004: addi  x1, x1, 0x678     -> x1 = 0x12345678
  0xedcbb137, // 0x80000008: lui   x2, 0xedcbb       -> x2 = 0xedcbb000
  0x98810113, // 0x8000000c: addi  x2, x2, -0x678    -> x2 = 0xedcba988 (-0x12345678)
  0x01800267, // 0x80000010: jalr  x4, 24(x0)        -> jump to 0x18, x4 = 0x80000014
  0x00100073, // 0x80000014: ebreak                  -> return target; check a0 == 0
  0x00208533, // 0x80000018: add   a0, x1, x2        -> a0 = 0x12345678 + 0xedcba988 = 0
  0x00020067  // 0x8000001c: jalr  x0, 0(x4)         -> return to 0x80000014
};

extern "C" int pmem_read(int raddr) {
  uint32_t addr = (uint32_t)raddr;
  // Map low address 0x00000018..0x0000001c directly to mem[6]..mem[7]
  if (addr >= 0x00000018u && addr <= 0x0000001cu) {
    return (int)mem[addr >> 2];
  }
  uint32_t idx = (addr - 0x80000000u) >> 2;
  return (idx < 16) ? (int)mem[idx] : 0;
}

int main(int argc, char** argv) {
  Verilated::commandArgs(argc, argv);
  Vtop* top = new Vtop;

  Verilated::traceEverOn(true);
  VerilatedFstC* tfp = new VerilatedFstC;
  top->trace(tfp, 99);
  tfp->open("wave.fst");

  vluint64_t main_time = 0;
  auto single_cycle = [&]() {
    top->clk = 0; top->eval(); tfp->dump(main_time++);
    top->clk = 1; top->eval(); tfp->dump(main_time++);
  };

  top->rst = 1;
  single_cycle();
  single_cycle();
  top->rst = 0;

  while (!is_finished && main_time < 2000) {
    printf("pc = 0x%08x, inst = 0x%08x\n", top->pc_out, top->inst_out);
    single_cycle();
  }

  if (is_finished) {
    printf("\33[1;%dmHIT %s TRAP\33[0m at pc = 0x%08x (code = %d)\n",
           trap_code == 0 ? 32 : 31,
           trap_code == 0 ? "GOOD" : "BAD",
           top->pc_out, trap_code);
  } else {
    printf("Timeout!\n");
  }

  tfp->close();
  delete tfp;
  delete top;
  return trap_code;
}

