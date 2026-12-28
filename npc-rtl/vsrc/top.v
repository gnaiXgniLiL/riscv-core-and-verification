module top (
  input         clk,
  input         rst,
  output [31:0] pc_out,
  output [31:0] inst_out
);

  // 1. Declare internal wires to connect modules
  reg [31:0] pc; 
  wire [31:0]inst, snpc;
  wire [4:0] rs1, rd;
  wire [31:0] imm;
  wire reg_wen;
  wire [31:0] rdata1, rdata2;
  wire [31:0] alu_res;

  //silence unusual signal warning of rdata2 (reserved for addi/sw/sb)
  wire _unused = &{1'b0, rdata2};

  // 2. PC register (reset to 32'h8000_0000 on posedge clk)
  always @(posedge clk)begin
    if(rst)begin
      pc <= 32'h8000_0000;
    end
    else begin
      pc <= snpc;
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
  .rd(rd), 
  .imm(imm), 
  .reg_wen(reg_wen));

  RegFile u_rf( 
  .clk(clk), 
  .wen(rst && reg_wen), 
  .waddr(rd), 
  .wdata(alu_res), 
  .raddr1(rs1), 
  .rdata1(rdata1), 
  .raddr2(5'd0), 
  .rdata2(rdata2));

  EXU addi_exu( 
  .src1(rdata1), 
  .imm(imm), 
  .alu_res(alu_res));
  
  // 4. Assign pc_out and inst_out
  assign pc_out = pc;
  assign inst_out = inst;
endmodule
