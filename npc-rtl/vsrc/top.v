module top (
  input         clk,
  input         rst,
  output [31:0] pc_out,
  output [31:0] inst_out
);
  import "DPI-C" function void npc_trap(input int code);

  // 1. Declare internal wires to connect modules
  reg [31:0] pc; 
  wire [31:0]inst, snpc, dnpc;
  wire [4:0] rs1, rd, rs2;
  wire [31:0] imm;
  wire reg_wen, is_addi, is_jalr, is_add, is_lui, is_ebreak;
  wire [31:0] rdata1, rdata2;
  wire [31:0] alu_res;
  wire [31:0] a0;

  //silence unusual signal warning of rdata2 (reserved for addi/sw/sb)
  wire _unused = &{1'b0, rdata2};

  // 2. PC register (reset to 32'h8000_0000 on posedge clk)
  always @(posedge clk)begin
    if(rst)begin
      pc <= 32'h8000_0000;
    end
    else begin
      pc <= dnpc;
      if(is_ebreak) npc_trap(a0);
    end
  end

  // 3. Instantiate IFU, IDU, RegFile, and EXU
  IFU u_ifu( 
  .pc(pc), 
  .inst(inst), 
  .snpc(snpc));

  IDU u_idu( 
  .inst(inst), 
  .rs1(rs1),
  .rs2(rs2),
  .rd(rd), 
  .imm(imm), 
  .reg_wen(reg_wen),
  .is_addi(is_addi),
  .is_jalr(is_jalr),
  .is_add(is_add),
  .is_lui(is_lui),
  .is_ebreak(is_ebreak)
);

  RegFile u_rf( 
  .clk(clk), 
  .wen(~rst && reg_wen), 
  .waddr(rd), 
  .wdata(alu_res), 
  .raddr1(rs1),
  .a0(a0),
  .rdata1(rdata1), 
  .raddr2(rs2), 
  .rdata2(rdata2));

  EXU u_exu( 
  .src1(rdata1), 
  .src2(rdata2),
  .imm(imm),
  .snpc(snpc),
  .is_jalr(is_jalr),
  .is_addi(is_addi),
  .is_add(is_add),
  .is_lui(is_lui),
  .dnpc(dnpc),
  .exu_res(alu_res));
  
  // 4. Assign pc_out and inst_out
  assign pc_out = pc;
  assign inst_out = inst;
endmodule
