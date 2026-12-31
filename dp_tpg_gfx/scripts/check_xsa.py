"""Validate the TPG to DDR path and PS graphics configuration in the export."""

from pathlib import Path
from xml.etree import ElementTree
from zipfile import ZipFile

project = Path(__file__).resolve().parents[1]
with ZipFile(project / "xsa/dp_tpg_gfx.xsa") as archive:
    if not any(f.filename.endswith(".bit") and f.file_size for f in archive.infolist()):
        raise SystemExit("No bitstream in the hardware export")
    design = ElementTree.fromstring(archive.read("design_1.hwh"))

modules = {m.get("INSTANCE"): m for m in design.iter("MODULE")}


def check(instance, **settings):
    params = {p.get("NAME"): p.get("VALUE")
              for p in modules[instance].findall("PARAMETERS/PARAMETER")}
    for name, expected in settings.items():
        if params.get(name) != str(expected):
            raise SystemExit(f"{instance}.{name} expected {expected}, got {params.get(name)}")


def net(instance, port):
    pin = modules[instance].find(f"PORTS/PORT[@NAME='{port}']")
    if pin is None or not pin.get("SIGNAME"):
        raise SystemExit(f"Missing connection at {instance}/{port}")
    return pin.get("SIGNAME")


tpg = "v_tpg_0"
packer = "axis_subset_converter_0"
writer = "axi_vdma_0"
check("zynq_ultra_ps_e_0", PSU__DISPLAYPORT__PERIPHERAL__ENABLE=1,
      PSU__DISPLAYPORT__LANE0__ENABLE=1, PSU__DISPLAYPORT__LANE1__ENABLE=1,
      PSU__USE__VIDEO=0)
check(tpg, SAMPLES_PER_CLOCK=2, MAX_DATA_WIDTH=10, MAX_COLS=4096,
      MAX_ROWS=2160, COLOR_BAR=1, FOREGROUND=1)
check(packer, TDATA_REMAP="8'b11111111,tdata[49:42],tdata[39:32],tdata[59:52],"
                         "8'b11111111,tdata[19:12],tdata[9:2],tdata[29:22]")
check(writer, C_INCLUDE_S2MM=1, C_INCLUDE_MM2S=0, C_S_AXIS_S2MM_TDATA_WIDTH=64,
      C_S2MM_SOF_ENABLE=1)
for field in ("tdata", "tuser", "tlast", "tkeep", "tready", "tvalid"):
    if net(tpg, "m_axis_video_" + field.upper()) != net(packer, "s_axis_" + field):
        raise SystemExit(f"TPG to converter mismatch on {field}")
    if net(packer, "m_axis_" + field) != net(writer, "s_axis_s2mm_" + field):
        raise SystemExit(f"Converter to VDMA mismatch on {field}")
print("Verified 2 PPC TPG, RGBA8888 packing, S2MM and dual-lane PS DisplayPort")
