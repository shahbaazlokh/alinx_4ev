#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
VITIS_BIN="${VITIS:-/media/shahbaaz/xpg_s70_nvme/xilinx_2025_1/2025.1/Vitis/bin/vitis}"

if [[ ! -x "$VITIS_BIN" ]]; then
    echo "Vitis executable not found: $VITIS_BIN" >&2
    echo "Set VITIS=/path/to/Vitis/bin/vitis and run this script again." >&2
    exit 1
fi

exec "$VITIS_BIN" -s "$SCRIPT_DIR/build_vitis.py" "$@"
