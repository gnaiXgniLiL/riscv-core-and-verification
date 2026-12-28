module EXU (
  input  [31:0] src1,     // Operand 1 (from RegFile rdata1)
  input  [31:0] imm,      // Immediate operand (from IDU imm)
  output [31:0] alu_res   // ALU computation result
);
  assign alu_res = src1 + imm;
  // Write your RTL code here (use English comments)

endmodule

