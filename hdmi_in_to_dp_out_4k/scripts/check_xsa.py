"""Check the exported HDMI-to-DisplayPort hardware against the app's assumptions."""

from pathlib import Path
from xml.etree import ElementTree
from zipfile import ZipFile

project = Path(__file__).resolve().parents[1]
with ZipFile(project / "xsa/hdmi_in_to_dp_out_4k.xsa") as archive:
    if not any(name.endswith(".bit") for name in archive.namelist()):
        raise SystemExit("Missing bitstream in hardware export")
    design = ElementTree.fromstring(archive.read("design_1.hwh"))

modules = {m.get("INSTANCE"): m for m in design.iter("MODULE")}


def check_param(instance, name, expected):
    param = modules[instance].find(f"PARAMETERS/PARAMETER[@NAME='{name}']")
    actual = param.get("VALUE") if param is not None else None
    if actual != str(expected):
        raise SystemExit(f"{instance}.{name} expected {expected}, got {actual}")


def signal(instance, port):
    pin = modules[instance].find(f"PORTS/PORT[@NAME='{port}']")
    if pin is None or not pin.get("SIGNAME"):
        raise SystemExit(f"Unconnected {instance}/{port}")
    return pin.get("SIGNAME")


ps = "zynq_ultra_ps_e_0"
bridge = "v_axi4s_vid_out_0"
check_param(ps, "PSU__USE__VIDEO", 1)
check_param(ps, "PSU__DISPLAYPORT__PERIPHERAL__ENABLE", 1)
for lane in (0, 1):
    check_param(ps, f"PSU__DISPLAYPORT__LANE{lane}__ENABLE", 1)
check_param(ps, "PSU__I2C1__PERIPHERAL__ENABLE", 1)
check_param(bridge, "C_NATIVE_COMPONENT_WIDTH", 12)
check_param(bridge, "C_PIXELS_PER_CLOCK", 1)
check_param("v_tc_out", "C_GEN_HFRAME_SIZE", 4400)
check_param("v_tc_out", "C_GEN_F0_VFRAME_SIZE", 2250)
check_param("axi_vdma_in", "C_S_AXIS_S2MM_TDATA_WIDTH", 16)
check_param("axi_vdma_out", "C_M_AXIS_MM2S_TDATA_WIDTH", 16)
check_param("unpack_422", "TDATA_REMAP", "8'b00000000,tdata[15:0]")
for source, out_bus, sink, in_bus, bits in (
    ("axi_vdma_out", "m_axis_mm2s", "unpack_422", "s_axis", 16),
    ("unpack_422", "m_axis", "v_proc_ss_yuv_rgb", "s_axis", 24),
    ("v_proc_ss_yuv_rgb", "m_axis", "v_proc_ss_scaler", "s_axis", 24),
    ("v_proc_ss_scaler", "m_axis", bridge, "s_axis_video", 24),
):
    for field in ("tdata", "tuser", "tlast", "tready", "tvalid"):
        if signal(source, f"{out_bus}_{field}") != signal(sink, f"{in_bus}_{field}"):
            raise SystemExit(f"Missing {field} connection from {source} to {sink}")
    data = modules[sink].find(f"PORTS/PORT[@NAME='{in_bus}_tdata']")
    if int(data.get("LEFT")) - int(data.get("RIGHT")) + 1 != bits:
        raise SystemExit(f"Expected {bits} bits at {sink}/{in_bus}")

for name, topology, width, height in (
    ("v_proc_ss_rgb_yuv", 3, 1920, 1080),
    ("v_proc_ss_yuv_rgb", 3, 1920, 1080),
    ("v_proc_ss_scaler", 0, 3840, 2160),
):
    check_param(name, "C_TOPOLOGY", topology)
    check_param(name, "C_SAMPLES_PER_CLK", 1)
    check_param(name, "C_MAX_DATA_WIDTH", 8)
    check_param(name, "C_MAX_COLS", width)
    check_param(name, "C_MAX_ROWS", height)

check_param("axi_gpio_0", "C_IS_DUAL", 1)
check_param("axi_gpio_0", "C_GPIO2_WIDTH", 1)
check_param("axi_gpio_0", "C_ALL_OUTPUTS_2", 1)
check_param("axi_gpio_0", "C_DOUT_DEFAULT_2", "0x00000000")
for controller, original, vpss, suffix in (
    ("rst_vpss_capture", "rst_video_148M", "v_proc_ss_rgb_yuv", ""),
    ("rst_vpss_display", "rst_video_300M", "v_proc_ss_yuv_rgb", ""),
    ("rst_vpss_scaler", "rst_ps8_0_99M", "v_proc_ss_scaler", "_ctrl"),
):
    check_param(controller, "C_EXT_RESET_HIGH", 0)
    check_param(controller, "C_AUX_RESET_HIGH", 1)
    for pin, peer, port in (
        ("aux_reset_in", "axi_gpio_0", "gpio2_io_o"),
        ("ext_reset_in", original, "peripheral_aresetn"),
        ("slowest_sync_clk", vpss, "aclk" + suffix),
        ("peripheral_aresetn", vpss, "aresetn" + suffix),
    ):
        if signal(controller, pin) != signal(peer, port):
            raise SystemExit(f"Reset wiring mismatch: {controller}/{pin} and {peer}/{port}")

for channel in ("axi_vdma_in", "axi_vdma_out"):
    check_param(channel, "c_num_fstores", 3)

if signal("axi_vdma_in", "s2mm_frame_ptr_out") != signal("axi_vdma_out", "mm2s_frame_ptr_in"):
    raise SystemExit("VDMA frame pointer mismatch")

if signal(bridge, "vtg_ce") != signal("v_tc_out", "gen_clken"):
    raise SystemExit("Video Out must drive the VTC generator clock enable")

for source, sink in (("data", "pixel1"), ("active_video", "de"),
                     ("hsync", "hsync"), ("vsync", "vsync")):
    if signal(bridge, "vid_" + source) != signal(ps, "dp_live_video_in_" + sink):
        raise SystemExit(f"Missing live DisplayPort connection for {source}")

if modules[ps].find("PORTS/PORT[@NAME='dp_video_in_clk']").get("CLKFREQUENCY") != "297000000":
    raise SystemExit("Expected a 297 MHz DisplayPort pixel clock")
clock = signal(ps, "dp_video_in_clk")
if clock != signal(bridge, "vid_io_out_clk") or clock != signal("v_tc_out", "clk"):
    raise SystemExit("DisplayPort pixel clock mismatch")
print("Verified 1 PPC VPSS and GPIO resets, packed VDMA buffers, genlock and UHD30 DisplayPort path")
