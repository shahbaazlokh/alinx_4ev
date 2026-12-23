SHELL := /bin/bash

ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
PROJECT := hdmi_passthourgh_pl
HW_DIR := $(ROOT_DIR)/hw
XPR := $(HW_DIR)/$(PROJECT).xpr
VIVADO ?= /media/shahbaaz/xpg_s70_nvme/xilinx_2025_1/2025.1/Vivado/bin/vivado
JOBS ?= 4

.PHONY: clean_hw open_hw build_hw

clean_hw:
	@test -f "$(XPR)" || { echo "Project not found: $(XPR)" >&2; exit 1; }
	rm -rf -- \
		"$(HW_DIR)/$(PROJECT).cache" \
		"$(HW_DIR)/$(PROJECT).gen" \
		"$(HW_DIR)/$(PROJECT).hw" \
		"$(HW_DIR)/$(PROJECT).ip_user_files" \
		"$(HW_DIR)/$(PROJECT).sim" \
		"$(HW_DIR)/$(PROJECT).runs" \
		"$(ROOT_DIR)/xsa/*.xsa" \
		"$(HW_DIR)/.Xil" \
		"$(HW_DIR)"/*.jou \
		"$(HW_DIR)"/*.log \
		"$(HW_DIR)"/vivado_pid*.str


open_hw:
	@test -f "$(XPR)" || { echo "Project not found: $(XPR)" >&2; exit 1; }
	cd "$(HW_DIR)" && "$(VIVADO)" -mode gui -nojournal -log open_hw.log \
		-source "$(ROOT_DIR)/scripts/open_hw.tcl" -tclargs "$(XPR)"

build_hw:
	@test -f "$(XPR)" || { echo "Project not found: $(XPR)" >&2; exit 1; }
	cd "$(HW_DIR)" && "$(VIVADO)" -mode batch -nojournal -nolog \
		-source "$(ROOT_DIR)/scripts/build_hw.tcl" -tclargs "$(XPR)" "$(JOBS)"
