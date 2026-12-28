module IDU (
  input  [31:0] inst,     // 32-bit instruction from IFU
  output [4:0]  rs1,      // Source register 1 index
  output [4:0]  rd,       // Destination register index
  output [31:0] imm,      // 32-bit sign-extended immediate
  output        reg_wen   // Register write enable (1 for addi)
);
  assign imm = {{20{inst[31]}}, inst[31:20]};
  assign rs1 = inst[19: 15];
  wire [2:0]funct3 = inst[14:12];
  assign rd = inst[11:7];
  wire [6:0]opcode = inst[6:0];

  assign reg_wen = (funct3 == 3'b000) && (opcode == 7'b0010011);
endmodule
