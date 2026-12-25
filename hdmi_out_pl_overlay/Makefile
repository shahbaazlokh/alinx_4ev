SHELL := /bin/bash

PROJECT := hdmi_out_pl_overlay
HW_DIR := $(abspath $(CURDIR)/hw)
XPR := $(HW_DIR)/$(PROJECT).xpr
VIVADO ?= vivado
JOBS ?= 4
.DEFAULT_GOAL := all

.PHONY: all help clean clean_hw open_hw build_hw

help:
	@printf '%s\n' \
		'ALINX 4EV build targets:' \
		'  make                         Build the hardware project' \
		'  make build_hw                Build the Vivado project and export the XSA' \
		'  make clean                   Clean generated hardware state' \
		'  make clean_hw                Clean Vivado state and the exported XSA' \
		'  make open_hw                 Open the Vivado project GUI' \
		'' \
		'Tool overrides:' \
		'  make VIVADO=/path/to/vivado build_hw' \
		'  make JOBS=8 build_hw'

all: build_hw

clean: clean_hw

clean_hw:
	@test -d "$(HW_DIR)" || { echo "Missing $(HW_DIR)" >&2; exit 1; }
	rm -rf -- \
		"$(HW_DIR)/$(PROJECT).cache" \
		"$(HW_DIR)/$(PROJECT).gen" \
		"$(HW_DIR)/$(PROJECT).hw" \
		"$(HW_DIR)/$(PROJECT).ip_user_files" \
		"$(HW_DIR)/$(PROJECT).sim" \
		"$(HW_DIR)/$(PROJECT).runs" \
		"$(CURDIR)/xsa/$(PROJECT).xsa" \
		"$(HW_DIR)/.Xil" \
		"$(HW_DIR)"/*.jou \
		"$(HW_DIR)"/*.log \
		"$(HW_DIR)"/vivado_pid*.str
	@test -d "$(HW_DIR)/$(PROJECT).srcs" && test -f "$(XPR)"
	@echo "Preserved $(PROJECT).srcs and $(PROJECT).xpr"

open_hw:
	@test -x "$(VIVADO)" || command -v "$(VIVADO)" >/dev/null 2>&1 || { echo "Vivado not found: $(VIVADO)" >&2; exit 1; }
	@test -f "$(XPR)" || { echo "Project not found: $(XPR)" >&2; exit 1; }
	cd "$(HW_DIR)" && "$(VIVADO)" -mode gui -nojournal -log open_hw.log \
		-source "$(CURDIR)/scripts/open_hw.tcl" -tclargs "$(XPR)"

build_hw:
	@test -x "$(VIVADO)" || command -v "$(VIVADO)" >/dev/null 2>&1 || { echo "Vivado not found: $(VIVADO)" >&2; exit 1; }
	@test -f "$(XPR)" || { echo "Project not found: $(XPR)" >&2; exit 1; }
	cd "$(HW_DIR)" && "$(VIVADO)" -mode batch -nojournal -nolog \
		-source "$(CURDIR)/scripts/build_hw.tcl" -tclargs "$(XPR)" "$(JOBS)"
