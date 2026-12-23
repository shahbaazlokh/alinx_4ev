`timescale 1ns / 1ps
`default_nettype none

// Small synthesizable pixel overlay for the HDMI TX-only design.
// It renders the fixed text "ALINX 4EV" in red at (32,32).
module pl_overlay(
    input  wire        clk,
    input  wire        rst,
    input  wire        i_hs,
    input  wire        i_vs,
    input  wire        i_de,
    input  wire [23:0] i_data,
    output reg         o_hs,
    output reg         o_vs,
    output reg         o_de,
    output reg  [23:0] o_data
);

reg [11:0] x;
reg [11:0] y;
reg        de_d;
reg        vs_d;
reg        overlay_pixel;
reg [3:0]  character;
reg [2:0]  glyph_row;
reg [7:0]  glyph_bits;

function [7:0] font_row;
    input [3:0] character_index;
    input [2:0] row;
    begin
        font_row = 8'h00;
        case (character_index)
            4'd0: case (row) // A
                3'd0: font_row = 8'h18; 3'd1: font_row = 8'h24;
                3'd2: font_row = 8'h42; 3'd3: font_row = 8'h7e;
                3'd4: font_row = 8'h42; 3'd5: font_row = 8'h42;
                3'd6: font_row = 8'h42; default: font_row = 8'h00;
            endcase
            4'd1: case (row) // L
                3'd0: font_row = 8'h40; 3'd1: font_row = 8'h40;
                3'd2: font_row = 8'h40; 3'd3: font_row = 8'h40;
                3'd4: font_row = 8'h40; 3'd5: font_row = 8'h40;
                3'd6: font_row = 8'h7e; default: font_row = 8'h00;
            endcase
            4'd2: case (row) // I
                3'd0: font_row = 8'h7e; 3'd1: font_row = 8'h18;
                3'd2: font_row = 8'h18; 3'd3: font_row = 8'h18;
                3'd4: font_row = 8'h18; 3'd5: font_row = 8'h18;
                3'd6: font_row = 8'h7e; default: font_row = 8'h00;
            endcase
            4'd3: case (row) // N
                3'd0: font_row = 8'h42; 3'd1: font_row = 8'h62;
                3'd2: font_row = 8'h52; 3'd3: font_row = 8'h4a;
                3'd4: font_row = 8'h46; 3'd5: font_row = 8'h42;
                3'd6: font_row = 8'h42; default: font_row = 8'h00;
            endcase
            4'd4: case (row) // X
                3'd0: font_row = 8'h42; 3'd1: font_row = 8'h24;
                3'd2: font_row = 8'h18; 3'd3: font_row = 8'h18;
                3'd4: font_row = 8'h18; 3'd5: font_row = 8'h24;
                3'd6: font_row = 8'h42; default: font_row = 8'h00;
            endcase
            4'd5: case (row) // space
                default: font_row = 8'h00;
            endcase
            4'd6: case (row) // 4
                3'd0: font_row = 8'h0c; 3'd1: font_row = 8'h14;
                3'd2: font_row = 8'h24; 3'd3: font_row = 8'h44;
                3'd4: font_row = 8'h7e; 3'd5: font_row = 8'h04;
                3'd6: font_row = 8'h04; default: font_row = 8'h00;
            endcase
            4'd7: case (row) // E
                3'd0: font_row = 8'h7e; 3'd1: font_row = 8'h40;
                3'd2: font_row = 8'h40; 3'd3: font_row = 8'h7c;
                3'd4: font_row = 8'h40; 3'd5: font_row = 8'h40;
                3'd6: font_row = 8'h7e; default: font_row = 8'h00;
            endcase
            4'd8: case (row) // V
                3'd0: font_row = 8'h42; 3'd1: font_row = 8'h42;
                3'd2: font_row = 8'h42; 3'd3: font_row = 8'h24;
                3'd4: font_row = 8'h24; 3'd5: font_row = 8'h18;
                3'd6: font_row = 8'h18; default: font_row = 8'h00;
            endcase
            default: font_row = 8'h00;
        endcase
    end
endfunction

always @* begin
    character  = 4'd0;
    glyph_row  = 3'd0;
    glyph_bits = 8'h00;
    overlay_pixel = 1'b0;

    if (i_de && x >= 12'd32 && x < 12'd104 &&
        y >= 12'd32 && y < 12'd40) begin
        character = (x - 12'd32) >> 3;
        glyph_row = y - 12'd32;
        glyph_bits = font_row(character, glyph_row);
        overlay_pixel = glyph_bits[7 - ((x - 12'd32) & 12'd7)];
    end
end

always @(posedge clk) begin
    if (rst) begin
        x     <= 12'd0;
        y     <= 12'd0;
        de_d  <= 1'b0;
        vs_d  <= 1'b0;
        o_hs  <= 1'b0;
        o_vs  <= 1'b0;
        o_de  <= 1'b0;
        o_data <= 24'd0;
    end else begin
        o_hs <= i_hs;
        o_vs <= i_vs;
        o_de <= i_de;
        if (overlay_pixel)
            o_data <= 24'hff0000;
        else
            o_data <= i_data;

        de_d <= i_de;
        vs_d <= i_vs;

        if (i_vs && !vs_d) begin
            x <= 12'd0;
            y <= 12'd0;
        end else if (i_de) begin
            x <= x + 12'd1;
        end else if (de_d) begin
            x <= 12'd0;
            y <= y + 12'd1;
        end else begin
            x <= 12'd0;
        end
    end
end

endmodule

`default_nettype wire
