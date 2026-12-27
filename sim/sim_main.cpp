#include "Vcredit_gate.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include <cstdio>

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    Verilated::traceEverOn(true);

    auto* dut = new Vcredit_gate;
    auto* tfp = new VerilatedVcdC;
    dut->trace(tfp, 99);
    tfp->open("dump.vcd");

    vluint64_t time = 0, accepted = 0, cycles = 0;
    int pending_done = 0;

    dut->rst_n = 0; dut->clk = 0; dut->in_valid = 0; dut->done_pulse = 0;
    for (int i = 0; i < 4; ++i) {
        dut->clk = !dut->clk; dut->eval(); tfp->dump(time++);
    }
    dut->rst_n = 1;

    for (int c = 0; c < 80; ++c) {
        dut->clk = 0;
        dut->in_valid = 1;
        dut->done_pulse = (pending_done > 0) ? 1 : 0;
        if (pending_done > 0) pending_done--;
        dut->eval(); tfp->dump(time++);

        dut->clk = 1;
        dut->eval(); tfp->dump(time++);

        if (dut->accepted_pulse) {
            accepted++;
            pending_done = 2;
        }
        if (c >= 10) cycles++;
    }

    std::printf("IPC/throughput proxy: %llu / %llu = %.3f\n",
                (unsigned long long)accepted, (unsigned long long)cycles,
                cycles ? (double)accepted / cycles : 0.0);

    tfp->close();
    dut->final();
    delete tfp;
    delete dut;
    return 0;
}
