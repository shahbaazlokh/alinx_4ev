"""Check the exported HDMI-to-DisplayPort hardware against the app's assumptions."""

from pathlib import Path
from xml.etree import ElementTree
from zipfile import ZipFile

project = Path(__file__).resolve().parents[1]
with ZipFile(project / "xsa/hdmi_in_to_dp_out.xsa") as archive:
    if not any(name.endswith(".bit") for name in archive.namelist()):
        raise SystemExit("Missing bitstream in hardware export")
    hwh, = (name for name in archive.namelist() if name.endswith(".hwh"))
    design = ElementTree.fromstring(archive.read(hwh))

modules = {m.get("INSTANCE"): m for m in design.iter("MODULE")}
for module in modules.values():
    if ":hls:" in module.get("VLNV", ""):
        raise SystemExit(f"Unexpected HLS IP {module.get('INSTANCE')}")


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
check_param(ps, "PSU__I2C1__PERIPHERAL__ENABLE", 1)
check_param(bridge, "C_NATIVE_COMPONENT_WIDTH", 12)
for channel in ("axi_vdma_in", "axi_vdma_out"):
    check_param(channel, "c_num_fstores", 3)

if signal("axi_vdma_in", "s2mm_frame_ptr_out") != signal("axi_vdma_out", "mm2s_frame_ptr_in"):
    raise SystemExit("VDMA frame pointer mismatch")

for source, sink in (("data", "pixel1"), ("active_video", "de"),
                     ("hsync", "hsync"), ("vsync", "vsync")):
    if signal(bridge, "vid_" + source) != signal(ps, "dp_live_video_in_" + sink):
        raise SystemExit(f"Missing live DisplayPort connection for {source}")

if modules[ps].find("PORTS/PORT[@NAME='dp_video_in_clk']").get("CLKFREQUENCY") != "148500000":
    raise SystemExit("Expected a 148.5 MHz DisplayPort pixel clock")
clock = signal(ps, "dp_video_in_clk")
if clock != signal(bridge, "vid_io_out_clk") or clock != signal("v_tc_out", "clk"):
    raise SystemExit("DisplayPort pixel clock mismatch")
print("Verified VDMA frame stores, genlock wiring and live DisplayPort path")
