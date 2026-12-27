TOP     := credit_gate
RTL     := rtl/$(TOP).sv
TB      := sim/sim_main.cpp
BIN     := obj_dir/V$(TOP)

.PHONY: run clean

run:
	verilator --cc --exe --build --trace $(RTL) $(TB) --top-module $(TOP)
	./$(BIN)

clean:
	rm -rf obj_dir dump.vcd
