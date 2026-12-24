# Validate that Vivado can discover the local ALINX 4EV board definition.
set repo [file normalize [file join [file dirname [info script]] .. board_files]]
set_param board.repoPaths [list $repo]

set board_parts [get_board_parts *alinx_4ev*]
puts "Board repository: $repo"
puts "Discovered board parts: $board_parts"

if {[lsearch -exact $board_parts "alinx.com:alinx_4ev:part0:1.0"] < 0} {
    error "ALINX 4EV board part was not discovered"
}

set board_part [get_board_parts alinx.com:alinx_4ev:part0:1.0]
set ps_presets [::xilinx::board::get_board_presets \
    -of_objects $board_part \
    -ip xilinx.com:ip:zynq_ultra_ps_e:3.5]
puts "Zynq UltraScale+ PS presets: $ps_presets"
if {[llength $ps_presets] == 0} {
    error "Zynq UltraScale+ PS preset was not discovered"
}

puts "ALINX 4EV board definition: OK"
