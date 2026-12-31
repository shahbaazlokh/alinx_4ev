SHELL := /bin/bash

PROJECT := dp_tpg_gfx
HW_DIR := $(abspath $(CURDIR)/hw)
XPR := $(HW_DIR)/$(PROJECT).xpr
VIVADO ?= vivado
VITIS ?= vitis
JOBS ?= 4
SW_DIR := $(abspath $(CURDIR)/sw)
SW_WORKSPACE := $(SW_DIR)/vitis_workspace
.DEFAULT_GOAL := all

.PHONY: all help clean clean_hw open_hw build_hw clean_sw build_sw open_vitis_workspace

help:
	@printf '%s\n' \
		'ALINX 4EV build targets:' \
		'  make                         Build hardware, then software' \
		'  make build_hw                Build the Vivado project and export the XSA' \
		'  make build_sw                Build the Vitis platform and application' \
		'  make clean                   Clean generated hardware and software state' \
		'  make clean_hw                Clean Vivado state and the exported XSA' \
		'  make clean_sw                Clean generated Vitis workspace components' \
		'  make open_hw                 Open the Vivado project GUI' \
		'  make open_vitis_workspace    Open the Vitis workspace GUI' \
		'' \
		'Tool overrides:' \
		'  make VIVADO=/path/to/vivado build_hw' \
		'  make VITIS=/path/to/vitis build_sw'

all: build_hw
	$(MAKE) build_sw

clean: clean_sw clean_hw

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
	python3 scripts/check_xsa.py

clean_sw:
	@test -d "$(SW_WORKSPACE)" || { echo "Workspace not found: $(SW_WORKSPACE)" >&2; exit 1; }
	find "$(SW_WORKSPACE)" -mindepth 1 -maxdepth 1 ! -name .gitkeep \
		-exec rm -rf -- {} +
	@echo "Preserved $(SW_WORKSPACE)/.gitkeep"

build_sw:
	python3 scripts/check_xsa.py
	@test -x "$(SW_DIR)/scripts/build_vitis.sh" || { echo "Vitis build script not found" >&2; exit 1; }
	cd "$(SW_DIR)" && "$(SW_DIR)/scripts/build_vitis.sh" $(if $(REBUILD_PLATFORM),--rebuild-platform,)

open_vitis_workspace:
	@test -x "$(VITIS)" || command -v "$(VITIS)" >/dev/null 2>&1 || { echo "Vitis not found: $(VITIS)" >&2; exit 1; }
	@test -d "$(SW_WORKSPACE)" || { echo "Workspace not found: $(SW_WORKSPACE)" >&2; exit 1; }
	cd "$(SW_WORKSPACE)" && "$(VITIS)" -w ./
