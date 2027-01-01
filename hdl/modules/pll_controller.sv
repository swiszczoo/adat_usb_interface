module pll_controller(
    input       clk_44100_i,        // 11.2896MHz xtal out
    input       clk_48000_i,        // 12.2880MHz xtal out
    input       fs_sel_i,           // 0 - 48 kHz, 1 - 44.1 kHz

    output      clk_x4_o,           // Oversampling clock for phase-locking to ADAT signal
    output      clk_sys_o,          // System clock or bitclock, equal to xtal input frequency
    output      clk_word_o,         // Word clock, equal to either 48 kHz or 44.1 kHz
    output      pll_locked_o,       // Whether the PLL is currently locked
    output      pll_locked_snh_o    // Whether the PLL is currently locked, switches to HIGH after some delay
);
    wire active_clock;

    wire fs_sel_sync;
    synchronizer_2stage u_fs_sel_sync (
        .clk_i          (clk_sys_o),
        .data_i         (fs_sel_i),
        .data_o         (fs_sel_sync)
    );

    pll u_pll (
        .areset         (1'b0),
        .clkswitch      (clkswitch_r),
        .inclk0         (clk_48000_i),
        .inclk1         (clk_44100_i),
        .activeclock    (active_clock),
        .c0             (clk_x4_o),
        .c1             (clk_sys_o),
        .c2             (clk_word_o),
        .locked         (pll_locked_o)
    );

    typedef enum bit[1:0] {
        StWaitForSwitchRequest,
        StWait8Cycles,
        StWaitForPllLocked,
        StGenerate8CyclePulse
    } controller_state_t;

    controller_state_t controller_state = StWaitForSwitchRequest;
    controller_state_t controller_state_next;

    var bit [3:0] counter_r = 4'b0;
    logic [3:0] counter_next;

    var bit clkswitch_r = 1'b0;
    logic clkswitch_next;

    always_comb begin
        counter_next = 4'b0;
        clkswitch_next = 1'b0;

        unique case (controller_state)
            StWaitForSwitchRequest: begin
                controller_state_next = (fs_sel_sync != active_clock) ? (StWait8Cycles) : (StWaitForSwitchRequest);
            end
            StWait8Cycles: begin
                counter_next = counter_r + 4'd1;
                controller_state_next = (counter_r >= 4'd8) ? (StWaitForPllLocked) : (StWait8Cycles);
            end
            StWaitForPllLocked: begin
                controller_state_next = (pll_locked_snh_o) ? (StGenerate8CyclePulse) : (StWaitForPllLocked);
            end
            StGenerate8CyclePulse: begin
                clkswitch_next = 1'b1;
                counter_next = counter_r + 4'd1;
                controller_state_next = (counter_r >= 4'd8) ? (StWaitForSwitchRequest) : (StGenerate8CyclePulse);
            end
        endcase
    end

    always_ff @(posedge clk_sys_o) begin
        controller_state <= controller_state_next;
        counter_r <= counter_next;
        clkswitch_r <= clkswitch_next;
    end

    wire pll_locked_and_clock_valid = pll_locked_o && (fs_sel_sync == active_clock);
    sample_and_hold_zero #(
        .COUNTER_VAL    (6144000) // half a second
    ) u_sample_and_hold_zero (
        .clk_i          (clk_sys_o),
        .signal_i       (pll_locked_and_clock_valid),
        .signal_o       (pll_locked_snh_o)
    );
endmodule
