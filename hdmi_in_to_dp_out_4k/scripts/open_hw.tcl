# Open the FHD HDMI to UHD DisplayPort project and its block design in Vivado GUI mode.
if {[llength $argv] != 1} {
  error "usage: vivado -mode gui -source open_hw.tcl -tclargs PROJECT_XPR"
}

set xpr [file normalize [lindex $argv 0]]
open_project $xpr
open_bd_design [get_files design_1.bd]
regenerate_bd_layout
