module credit_gate #(
    parameter int MAX_CREDITS = 2
) (
    input  logic       clk,
    input  logic       rst_n,
    input  logic       in_valid,
    output logic       in_ready,
    input  logic       done_pulse,
    output logic [7:0] credits_out,
    output logic       accepted_pulse
);
    logic [7:0] credits_q;
    logic [1:0] bubble_cnt_q;

    assign in_ready       = (credits_q != 8'd0) && (bubble_cnt_q != 2'd3);
    assign accepted_pulse = in_valid && in_ready;
    assign credits_out    = credits_q;

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            credits_q    <= MAX_CREDITS[7:0];
            bubble_cnt_q <= 2'd0;
        end else begin
            bubble_cnt_q <= bubble_cnt_q + 2'd1;
            unique case ({accepted_pulse, done_pulse})
                2'b10: credits_q <= credits_q - 8'd1;
                2'b01: credits_q <= (credits_q < MAX_CREDITS[7:0]) ? (credits_q + 8'd1) : credits_q;
                default: credits_q <= credits_q;
            endcase
        end
    end
endmodule
