#include <cstdio>
#include <cstdint>
#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"

// Simple memory initialized with 4 addi instructions
static uint32_t mem[16] = {
  0x00500093, // 0x80000000: addi x1, x0, 5   (x1 = 5)
  0x00a08113, // 0x80000004: addi x2, x1, 10  (x2 = 15)
  0xffd10193, // 0x80000008: addi x3, x2, -3  (x3 = 12)
  0x00000013  // 0x8000000c: addi x0, x0, 0   (nop)
};

// DPI-C memory read function called by IFU
extern "C" int pmem_read(int raddr) {
  uint32_t idx = ((uint32_t)raddr - 0x80000000u) >> 2;
  return (idx < 16) ? (int)mem[idx] : 0;
}

int main(int argc, char** argv) {
  Verilated::commandArgs(argc, argv);
  Vtop* top = new Vtop;

  // Enable FST waveform tracing
  Verilated::traceEverOn(true);
  VerilatedFstC* tfp = new VerilatedFstC;
  top->trace(tfp, 99);
  tfp->open("wave.fst");

  vluint64_t main_time = 0;
  auto single_cycle = [&]() {
    top->clk = 0; top->eval(); tfp->dump(main_time++);
    top->clk = 1; top->eval(); tfp->dump(main_time++);
  };

  // Reset for 2 cycles (PC resets to 0x80000000)
  top->rst = 1;
  single_cycle();
  single_cycle();
  top->rst = 0;

  // Execute 4 cycles and print PC & fetched instruction
  for (int i = 0; i < 4; i++) {
    printf("Cycle %d: pc = 0x%08x, inst = 0x%08x\n", i, top->pc_out, top->inst_out);
    single_cycle();
  }

  tfp->close();
  delete tfp;
  delete top;
  return 0;
}

