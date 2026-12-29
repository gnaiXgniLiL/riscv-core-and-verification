module EXU (
  input  [31:0] src1,     // Operand 1 (from RegFile rdata1)
  input  [31:0] src2,
  input  [31:0] imm,      // Immediate operand (from IDU imm)
  input  [31:0] snpc,
  input         is_jalr,
  input         is_addi,
  input         is_add,
  input         is_lui,

  output [31:0] dnpc,
  output [31:0] exu_res   // ALU computation result
);

  wire [31:0]op2 =  is_add? src2: imm;
  wire [31:0]sum = src1 + op2;
  assign dnpc = is_jalr? sum & ~32'h1:snpc;
  assign exu_res = is_addi? sum:(is_jalr? snpc : (is_add? sum:(is_lui? imm:32'h0)));

endmodule

