#include "Vcredit_gate.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include <cassert>
#include <cstdio>
#include <deque>

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    Verilated::traceEverOn(true);

    auto* dut = new Vcredit_gate;
    auto* tfp = new VerilatedVcdC;
    dut->trace(tfp, 99);
    tfp->open("dump.vcd");

    constexpr int MAX_CREDITS = 2;
    constexpr int COMPLETION_LATENCY = 4; // > MAX_CREDITS so credits_q can drain to 0
    std::deque<int> inflight_rem;

    vluint64_t time = 0, accepted = 0, completions = 0, cycles = 0;
    unsigned min_credits = 0xFF;

    dut->rst_n = 0;
    dut->clk = 0;
    dut->in_valid = 0;
    dut->done_pulse = 0;
    for (int i = 0; i < 4; ++i) {
        dut->clk = !dut->clk;
        dut->eval();
        tfp->dump(time++);
    }
    dut->rst_n = 1;

    for (int c = 0; c < 80; ++c) {
        // 1. Advance in-flight completion timers for this cycle
        int due_now = 0;
        for (int& rem : inflight_rem) {
            if (--rem <= 0) due_now++;
        }
        while (!inflight_rem.empty() && inflight_rem.front() <= 0) {
            inflight_rem.pop_front();
        }

        // Drive inputs before rising edge
        dut->clk = 0;
        dut->in_valid = 1;
        dut->done_pulse = (due_now > 0) ? 1 : 0;
        dut->eval();
        tfp->dump(time++);

        // Sample rising edge
        dut->clk = 1;
        dut->eval();
        tfp->dump(time++);

        // 2. Account for completions & newly accepted credits
        completions += due_now;
        if (dut->accepted_pulse) {
            accepted++;
            inflight_rem.push_back(COMPLETION_LATENCY);
        }

        // Debug print for the first 15 cycles
        if (c < 15) {
            std::printf("c=%2d | credits_out=%u | acc=%d | done=%d | inflight=%zu\n",
                        c,
                        static_cast<unsigned>(dut->credits_out),
                        dut->accepted_pulse,
                        dut->done_pulse,
                        inflight_rem.size());
        }

        // 3. Conservation bounds & minimum credit tracking
        const unsigned cur_credits = static_cast<unsigned>(dut->credits_out);
        assert(cur_credits <= MAX_CREDITS && "credits_out exceeded MAX_CREDITS");
        if (cur_credits < min_credits) {
            min_credits = cur_credits;
        }

        if (c >= 10) cycles++;
    }

    assert(min_credits == 0 && "credits_out never reached 0 during burst test");

    std::printf("accepted=%llu completions=%llu min_credits=%u inflight_left=%zu proxy=%.3f\n",
                static_cast<unsigned long long>(accepted),
                static_cast<unsigned long long>(completions),
                min_credits,
                inflight_rem.size(),
                cycles ? static_cast<double>(accepted) / static_cast<double>(cycles) : 0.0);

    tfp->close();
    dut->final();
    delete tfp;
    delete dut;
    return 0;
}
