SHELL := /bin/bash

ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
PROJECT := hdmi_tx_vdma
HW_DIR := $(ROOT_DIR)/hw
XPR := $(HW_DIR)/$(PROJECT).xpr
VIVADO ?= /media/shahbaaz/xpg_s70_nvme/xilinx_2025_1/2025.1/Vivado/bin/vivado
VITIS ?= /media/shahbaaz/xpg_s70_nvme/xilinx_2025_1/2025.1/Vitis/bin/vitis
JOBS ?= 4
SW_DIR := $(ROOT_DIR)/sw
SW_WORKSPACE := $(SW_DIR)/vitis_workspace

.PHONY: clean_hw open_hw build_hw clean_sw build_sw open_vitis_workspace

# Remove generated Vivado state, but preserve the project sources and .xpr.
clean_hw:
	@test -d "$(HW_DIR)" || { echo "Missing $(HW_DIR)" >&2; exit 1; }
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
	@test -d "$(HW_DIR)/$(PROJECT).srcs" && test -f "$(XPR)"
	@echo "Preserved $(PROJECT).srcs and $(PROJECT).xpr"

# Open the project and its block design in Vivado GUI mode.
open_hw:
	@test -x "$(VIVADO)" || { echo "Vivado not found: $(VIVADO)" >&2; exit 1; }
	@test -f "$(XPR)" || { echo "Project not found: $(XPR)" >&2; exit 1; }
	cd "$(HW_DIR)" && "$(VIVADO)" -mode gui -nojournal -log open_hw.log \
		-source "$(ROOT_DIR)/scripts/open_hw.tcl" -tclargs "$(XPR)"

# Build the current project entirely through Vivado batch mode.
build_hw:
	@test -x "$(VIVADO)" || { echo "Vivado not found: $(VIVADO)" >&2; exit 1; }
	@test -f "$(XPR)" || { echo "Project not found: $(XPR)" >&2; exit 1; }
	cd "$(HW_DIR)" && "$(VIVADO)" -mode batch -nojournal -nolog \
		-source "$(ROOT_DIR)/scripts/build_hw.tcl" -tclargs "$(XPR)" "$(JOBS)"

clean_sw:
	@test -d "$(SW_WORKSPACE)" || { echo "Workspace not found: $(SW_WORKSPACE)" >&2; exit 1; }
	find "$(SW_WORKSPACE)" -mindepth 1 -maxdepth 1 ! -name .gitkeep \
		-exec rm -rf -- {} +
	@echo "Preserved $(SW_WORKSPACE)/.gitkeep"

build_sw:
	@test -x "$(SW_DIR)/scripts/build_vitis.sh" || { echo "Vitis build script not found" >&2; exit 1; }
	cd "$(SW_DIR)" && "$(SW_DIR)/scripts/build_vitis.sh" $(if $(REBUILD_PLATFORM),--rebuild-platform,)

open_vitis_workspace:
	@test -x "$(VITIS)" || { echo "Vitis not found: $(VITIS)" >&2; exit 1; }
	@test -d "$(SW_WORKSPACE)" || { echo "Workspace not found: $(SW_WORKSPACE)" >&2; exit 1; }
	cd "$(SW_WORKSPACE)" && "$(VITIS)" -w ./

