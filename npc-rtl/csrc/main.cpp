#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"

int main(int argc, char** argv) {
  VerilatedContext* contextp = new VerilatedContext;
  contextp->commandArgs(argc, argv);
  contextp->traceEverOn(true);

  Vtop* top = new Vtop{contextp};
  VerilatedFstC* tfp = new VerilatedFstC;
  top->trace(tfp, 99);
  tfp->open("wave.fst");

  for (int i = 0; i < 20; i++) {
    int a = rand() & 1;
    int b = rand() & 1;
    top->a = a;
    top->b = b;
    top->eval();
    printf("i = %2d, a = %d, b = %d, f = %d\n", i, a, b, top->f);
    assert(top->f == (a ^ b));
    tfp->dump(i);
    contextp->timeInc(1);
  }

  tfp->close();
  delete tfp;
  delete top;
  delete contextp;
  return 0;
}

