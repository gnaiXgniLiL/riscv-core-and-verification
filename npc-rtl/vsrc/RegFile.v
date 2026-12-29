module RegFile (
  input         clk,
  input         wen,      // Write enable
  input  [4:0]  waddr,    // Write register address (rd)
  input  [31:0] wdata,    // Data to write back
  input  [4:0]  raddr1,   // Read port 1 address (rs1)
  
  output [31:0] a0,
  output [31:0] rdata1,   // Read port 1 data
  input  [4:0]  raddr2,   // Read port 2 address (rs2, reserved for add/sw/sb)
  output [31:0] rdata2    // Read port 2 data
);
  reg [31:0] rf[31:0];

  always @(posedge clk) begin
    if(wen && waddr != 5'd0)begin
      rf[waddr] <= wdata;
    end
  end

  assign a0     = rf[5'd10];
  assign rdata1 = (raddr1 == 5'd0)? 32'd0: rf[raddr1];
  assign rdata2 = (raddr2 == 5'd0)? 32'd0: rf[raddr2];
endmodule
