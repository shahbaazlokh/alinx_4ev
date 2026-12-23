if {[llength $argv] != 1} {
  error "usage: vivado -mode gui -source open_hw.tcl -tclargs PROJECT_XPR"
}
open_project [file normalize [lindex $argv 0]]
