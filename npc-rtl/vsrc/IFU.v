import "DPI-C" function int pmem_read(input int raddr);
module IFU (
  input  [31:0] pc,    // input：Current instruction address
  output [31:0] inst,  // input：Fetched 32-bit instruction
  output [31:0] snpc   // input：Static next PC (pc+4)
);
  assign inst = pmem_read(pc);
  assign snpc = pc + 32'd4;

endmodule
