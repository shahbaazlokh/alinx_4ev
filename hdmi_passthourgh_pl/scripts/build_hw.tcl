if {[llength $argv] < 1 || [llength $argv] > 2} {
  error "usage: vivado -mode batch -source build_hw.tcl -tclargs PROJECT_XPR ?JOBS?"
}

set xpr [file normalize [lindex $argv 0]]
set jobs [expr {[llength $argv] == 2 ? [lindex $argv 1] : 4}]
open_project $xpr
update_compile_order -fileset sources_1
launch_runs impl_1 -to_step write_bitstream -jobs $jobs
wait_on_run impl_1

set status [get_property STATUS [get_runs impl_1]]
puts "PASSTHROUGH_BUILD_STATUS $status"
if {![string match "*Complete*" $status]} {
  close_project
  error "implementation failed: $status"
}

set project_dir [file dirname $xpr]
set repo_dir [file dirname $project_dir]
set xsa_dir [file join $repo_dir xsa]
file mkdir $xsa_dir
set xsa_file [file join $xsa_dir alinx_4ev_passthrough.xsa]
write_hw_platform -fixed -include_bit -force -file $xsa_file
puts "PASSTHROUGH_XSA $xsa_file"
close_project
