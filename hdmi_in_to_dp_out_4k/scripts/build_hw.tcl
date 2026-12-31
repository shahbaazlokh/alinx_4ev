# Build the 4K HDMI to DisplayPort project in Vivado batch mode.
if {[llength $argv] < 1 || [llength $argv] > 2} {
  error "usage: vivado -mode batch -source build_hw.tcl -tclargs PROJECT_XPR ?JOBS?"
}

set xpr [file normalize [lindex $argv 0]]
set jobs [expr {[llength $argv] == 2 ? [lindex $argv 1] : 4}]

open_project $xpr
set bd [get_files design_1.bd]
open_bd_design $bd
# In 2025.1 a clean build needs a full validation to elaborate the
# scaler's nested SmartConnect. Reapply the saved subset mappings first
# so interface propagation does not turn them into pass-throughs.
foreach {name width remap} {
  pack_422   M_TDATA_NUM_BYTES TDATA_REMAP
  unpack_422 M_TDATA_NUM_BYTES TDATA_REMAP
} {
  set cell [get_bd_cells $name]
  set_property -dict [list CONFIG.$width [get_property CONFIG.$width $cell] \
                           CONFIG.$remap [get_property CONFIG.$remap $cell]] $cell
}
validate_bd_design -force
save_bd_design
generate_target all $bd
update_compile_order -fileset sources_1
launch_runs impl_1 -to_step write_bitstream -jobs $jobs
wait_on_run impl_1

set status [get_property STATUS [get_runs impl_1]]
puts "BUILD_HW_STATUS $status"
if {![string match "*Complete*" $status]} {
  close_project
  error "implementation failed: $status"
}

set hw_dir [file dirname $xpr]
set board_dir [file dirname $hw_dir]
set xsa_dir [file join $board_dir xsa]
file mkdir $xsa_dir
set xsa_file [file join $xsa_dir hdmi_in_to_dp_out_4k.xsa]
write_hw_platform -fixed -include_bit -force -file $xsa_file
puts "BUILD_HW_XSA $xsa_file"

close_project
