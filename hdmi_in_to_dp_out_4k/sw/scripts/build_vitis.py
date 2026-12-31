#!/usr/bin/env python3
"""Build the ALINX 4EV HDMI to 4K DisplayPort bare-metal application with Vitis."""

import argparse
import sys
from pathlib import Path

import vitis


APP_NAME = "hdmi_in_to_dp_out_4k"
PLATFORM_NAME = "platform"
DOMAIN_NAME = "standalone_psu_cortexa53_0"
CPU_NAME = "psu_cortexa53_0"


def get_component(client, name):
    try:
        return client.get_component(name=name)
    except Exception:
        return None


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
    source_dir = sw_dir / "src"
    xsa_file = project_dir / "xsa" / "hdmi_in_to_dp_out_4k.xsa"
    xpfm_file = workspace_dir / PLATFORM_NAME / "export" / PLATFORM_NAME / f"{PLATFORM_NAME}.xpfm"
    elf_file = workspace_dir / APP_NAME / "build" / f"{APP_NAME}.elf"
    source_files = sorted(
        path for path in source_dir.rglob("*")
        if path.is_file() and path.suffix in {".c", ".h"}
    )

    if not source_files:
        raise FileNotFoundError(f"No maintained C sources found in {source_dir}")
    if not xsa_file.is_file():
        raise FileNotFoundError(
            f"Hardware XSA not found: {xsa_file}. Run 'make build_hw' first."
        )

    print("Starting Vitis client", flush=True)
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
                template="empty_application",
            )
            app = get_component(client, APP_NAME)
            if app is None:
                raise RuntimeError("Vitis did not create the application component")

        app.import_files(
            from_loc=str(source_dir),
            files=[str(path.relative_to(source_dir)) for path in source_files],
            dest_dir_in_cmp="src",
        )
        print(f"Imported {len(source_files)} maintained source files")

        # Vitis 2025.1 SDT declares an unsized array, which GCC allocates
        # as one entry even though GetDrvIndex returns indices 0 through 2.
        # Compile the corrected driver in the app, leaving the BSP intact.
        driver = (workspace_dir / PLATFORM_NAME / CPU_NAME / DOMAIN_NAME
                  / "bsp/libsrc/vprocss/src/xvprocss.c")
        override = workspace_dir / "xvprocss_multi.c"
        source = driver.read_text()
        declaration = "XVprocSs_SubCores subcoreRepo[];"
        if declaration in source:
            override.write_text('#include "xparameters.h"\n' + source.replace(
                declaration, "XVprocSs_SubCores subcoreRepo[XPAR_XVPROCSS_NUM_INSTANCES];"
            ))
            app.import_files(from_loc=str(workspace_dir), files=[override.name],
                             dest_dir_in_cmp="src")

        print("Building application")
        # A failed Vitis build can leave a previous executable in place.
        elf_file.unlink(missing_ok=True)
        result = app.build()
        if not elf_file.is_file():
            raise RuntimeError(
                f"Application build returned {result!r} but did not produce {elf_file}"
            )
        print(f"ELF: {elf_file}")
    finally:
        vitis.dispose()


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        sys.exit(1)
