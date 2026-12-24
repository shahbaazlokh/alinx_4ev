#!/usr/bin/env python3
"""Build the ALINX 4EV bare-metal TPG/VTC application with Vitis Unified.

The workspace and platform component are generated under sw/vitis_workspace.
The maintained application source is copied from sw/src only as a build input;
generated workspace source files are never the source of record.
"""

import argparse
import shutil
import sys
from pathlib import Path

import vitis


APP_NAME = "hello_world"
PLATFORM_NAME = "platform"
DOMAIN_NAME = "standalone_psu_cortexa53_0"
CPU_NAME = "psu_cortexa53_0"


def get_component(client, name):
    try:
        component = client.get_component(name=name)
    except Exception:
        return None
    return component if component is not None else None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--rebuild-platform",
        action="store_true",
        help="rebuild the platform even when platform.xpfm already exists",
    )
    args = parser.parse_args()

    sw_dir = Path(__file__).resolve().parents[1]
    project_dir = sw_dir.parent
    workspace_dir = sw_dir / "vitis_workspace"
    source_file = sw_dir / "src" / "helloworld.c"
    xsa_file = project_dir / "xsa" / "alinx_4ev_top.xsa"
    generated_source = workspace_dir / APP_NAME / "src" / "helloworld.c"
    xpfm_file = workspace_dir / PLATFORM_NAME / "export" / "platform" / "platform.xpfm"
    elf_file = workspace_dir / APP_NAME / "build" / f"{APP_NAME}.elf"

    if not source_file.is_file():
        raise FileNotFoundError(f"Maintained source not found: {source_file}")
    if not xsa_file.is_file():
        raise FileNotFoundError(
            f"Hardware XSA not found: {xsa_file}. Run 'make build_hw' first."
        )

    client = vitis.create_client()
    try:
        client.set_workspace(path=str(workspace_dir))

        platform = get_component(client, PLATFORM_NAME)
        created_platform = False
        if platform is None:
            print(f"Creating platform from {xsa_file}")
            advanced_options = client.create_advanced_options_dict(dt_overlay="0")
            client.create_platform_component(
                name=PLATFORM_NAME,
                hw_design=str(xsa_file),
                os="standalone",
                cpu=CPU_NAME,
                domain_name=DOMAIN_NAME,
                generate_dtb=False,
                advanced_options=advanced_options,
                architecture="64-bit",
                compiler="gcc",
            )
            created_platform = True
            platform = get_component(client, PLATFORM_NAME)
            if platform is None:
                raise RuntimeError("Vitis did not create the platform component")

        if created_platform or args.rebuild_platform or not xpfm_file.is_file():
            print("Building platform")
            platform.build()
        else:
            print(f"Using existing platform: {xpfm_file}")

        if not xpfm_file.is_file():
            raise RuntimeError(f"Platform build did not produce {xpfm_file}")

        app = get_component(client, APP_NAME)
        if app is None:
            print(f"Creating application component: {APP_NAME}")
            client.create_app_component(
                name=APP_NAME,
                platform=str(xpfm_file),
                domain=DOMAIN_NAME,
                template=APP_NAME,
            )
            app = get_component(client, APP_NAME)
            if app is None:
                raise RuntimeError("Vitis did not create the application component")

        generated_source.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source_file, generated_source)
        print(f"Copied maintained source to {generated_source}")

        print("Building application")
        app.build()
        if not elf_file.is_file():
            raise RuntimeError(f"Application build did not produce {elf_file}")

        print(f"ELF: {elf_file}")
    finally:
        vitis.dispose()


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        sys.exit(1)
