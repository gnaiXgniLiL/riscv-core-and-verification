module LSU (
  input         clk,
  input         rst,
  input  [31:0] addr,      // Effective memory address from EXU (src1 + imm)
  input  [31:0] wdata,     // Store data from RegFile (rs2)
  input         is_lw,
  input         is_lbu,
  input         is_sw,
  input         is_sb,
  output reg[31:0] rdata      // Formatted load data to RegFile
);
  import "DPI-C" function int  pmem_read(input int raddr);
  import "DPI-C" function void pmem_write(input int waddr, input int wdata, input byte wmask);

  reg [31:0] raw_data;

  //-------------Address Splitter-------------//
  wire [31:0] aligned_addr = ({addr[31:2], 2'b00});
  wire [1:0]  offset = addr[1:0];
  reg  [31:0] aligned_wdata;
  reg [7:0] wmask;

  always @(*)begin
    wmask = 8'd0;
    aligned_wdata = 32'd0;
    case(offset)      
      2'b00: begin
        wmask = is_sb? 8'h01: 8'h0f;
        aligned_wdata = is_sb? {24'd0, wdata[7:0]}: wdata;
      end
      2'b01: begin
        wmask = is_sb? 8'h02: 8'h0f;
        aligned_wdata = is_sb? {16'd0, wdata[7:0], 8'd0}: wdata;
      end
      2'b10: begin
        wmask = is_sb? 8'h04: 8'h0f;
        aligned_wdata = is_sb? {8'd0, wdata[7:0], 16'd0}: wdata;
      end
      2'b11: begin
        wmask = is_sb? 8'h08: 8'h0f;
        aligned_wdata = is_sb? {wdata[7:0], 24'd0}: wdata;
      end
      default:wmask = 8'd0;
    endcase
  end
  //----------------Load Path-----------------//
  always @(posedge clk)begin
    if(!rst && (is_sw || is_sb))begin
      pmem_write(aligned_addr,aligned_wdata, wmask);
    end
  end

  always @(*)begin
    raw_data = 32'd0;
    rdata = 32'd0;
    if(is_lw || is_lbu) begin
      raw_data = pmem_read(aligned_addr);
      case(offset)
        2'b00: rdata = is_lw? raw_data: {24'd0, raw_data[7:0]};
        2'b01: rdata = is_lw? raw_data: {24'd0, raw_data[15:8]}; 
        2'b10: rdata = is_lw? raw_data: {24'd0, raw_data[23:16]};
        2'b11: rdata = is_lw? raw_data: {24'd0, raw_data[31:24]};
        default: rdata = 32'd0;
      endcase
    end
  end
endmodule




