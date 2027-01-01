module IDU (
  input  [31:0] inst,     // 32-bit instruction from IFU
  output [4:0]  rs1,      // Source register 1 index
  output [4:0]  rs2,
  output [4:0]  rd,       // Destination register index
  output [31:0] imm,      // 32-bit sign-extended immediate
  output        reg_wen,  // Register write enable
  output        is_jalr,  // Enable jalr
  output        is_add,
  output        is_lui,
  output        is_lw,
  output        is_lbu,
  output        is_sw,
  output        is_sb,
  output        is_ebreak
);
  assign rs1 = inst[19:15];
  assign rs2 = inst[24:20];
  wire [2:0]funct3 = inst[14:12];
  wire [6:0]funct7 = inst[31:25];
  assign rd = inst[11:7];
  wire [6:0]opcode = inst[6:0];
  wire is_addi;

  wire [31:0] immI = {{20{inst[31]}}, inst[31:20]};
  wire [31:0] immU = {inst[31:12], 12'b0};
  wire [31:0] immS = {{20{inst[31]}}, inst[31:25], inst[11:7]};
  wire type_U = (opcode == 7'b0110111);
  wire type_S = (opcode == 7'b0100011);


  assign imm = type_U ? immU :
             type_S ? immS : immI;
  // -----------------I type-----------------//
  assign is_addi = (funct3 == 3'b000) && (opcode == 7'b0010011);
  assign is_jalr = (funct3 == 3'b000) && (opcode == 7'b1100111);
  assign is_lw   = (funct3 == 3'b010) && (opcode == 7'b0000011);
  assign is_lbu  = (funct3 == 3'b100) && (opcode == 7'b0000011);
  assign is_sw   = (funct3 == 3'b010) && (opcode == 7'b0100011);
  assign is_sb   = (funct3 == 3'b000) && (opcode == 7'b0100011);
  // -----------------R type-----------------//
  assign is_add  = (funct3 == 3'b000) && (funct7 ==7'b0000000) && (opcode == 7'b0110011);
  // -----------------U type-----------------//
  assign is_lui  = (opcode == 7'b0110111);

  assign is_ebreak = (inst == 32'h0010_0073);

  assign reg_wen = is_addi || is_jalr || is_add || is_lui || is_lw || is_lbu;  

endmodule
