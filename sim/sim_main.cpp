#include "Vcredit_gate.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include <cstdio>
#include <deque>

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    Verilated::traceEverOn(true);

    auto* dut = new Vcredit_gate;
    auto* tfp = new VerilatedVcdC;
    dut->trace(tfp, 99);
    tfp->open("dump.vcd");

    const int COMPLETION_LATENCY = 2; // cycles after acceptance until done_pulse
    std::deque<int> inflight_rem;

    vluint64_t time = 0, accepted = 0, completions = 0, cycles = 0;

    dut->rst_n = 0; dut->clk = 0; dut->in_valid = 0; dut->done_pulse = 0;
    for (int i = 0; i < 4; ++i) {
        dut->clk = !dut->clk; dut->eval(); tfp->dump(time++);
    }
    dut->rst_n = 1;

    for (int c = 0; c < 80; ++c) {
        // 1. Advance in-flight completions for this cycle
        int due_now = 0;
        for (int& rem : inflight_rem) {
            if (--rem <= 0) due_now++;
        }
        while (!inflight_rem.empty() && inflight_rem.front() <= 0) {
            inflight_rem.pop_front();
        }

        // Drive inputs on negedge / before posedge eval
        dut->clk = 0;
        dut->in_valid = 1;
        dut->done_pulse = (due_now > 0) ? 1 : 0;
        dut->eval(); tfp->dump(time++);

        // Sample rising edge
        dut->clk = 1;
        dut->eval(); tfp->dump(time++);

        // 2. Account for completions & newly accepted credits
        completions += due_now;
        if (dut->accepted_pulse) {
            accepted++;
            inflight_rem.push_back(COMPLETION_LATENCY);
        }
        if (c >= 10) cycles++;
    }

    std::printf("accepted=%llu completions=%llu inflight_left=%zu proxy=%.3f\n",
                (unsigned long long)accepted,
                (unsigned long long)completions,
                inflight_rem.size(),
                cycles ? (double)accepted / cycles : 0.0);

    tfp->close();
    dut->final();
    delete tfp;
    delete dut;
    return 0;
}
