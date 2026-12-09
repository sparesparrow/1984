#!/usr/bin/env python3
"""Switch 1984.uproject between Meta Quest and PICO 4 Ultra plugin sets.

Usage: python3 scripts/switch-xr-target.py pico|quest
Then build with XR_TARGET set to the same value, e.g.
  XR_TARGET=pico ./scripts/build-android.sh

PICO needs the PICO Unreal OpenXR plugin (supports UE 5.2-5.4; this project is 5.3)
copied to Plugins/PICOOpenXR from https://developer.picoxr.com/resources/ .
Only one vendor plugin is enabled at a time: both register their own OpenXR loader.
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
UPROJECT = ROOT / "1984.uproject"
PACKAGES = {"quest": "com.sparesparrow.nineteeneightyfour", "pico": "com.sparesparrow.nineteeneightyfour.pico"}


def main() -> int:
    target = (sys.argv[1] if len(sys.argv) > 1 else "").lower()
    if target not in PACKAGES:
        print(__doc__)
        return 2
    data = json.loads(UPROJECT.read_text())
    plugins = {p["Name"]: p for p in data["Plugins"]}
    plugins.setdefault("MetaXR", {"Name": "MetaXR", "SupportedTargetPlatforms": ["Android"]})
    plugins.setdefault("PICOOpenXR", {"Name": "PICOOpenXR", "SupportedTargetPlatforms": ["Android"]})
    plugins["MetaXR"]["Enabled"] = target == "quest"
    plugins["PICOOpenXR"]["Enabled"] = target == "pico"
    data["Plugins"] = list(plugins.values())
    UPROJECT.write_text(json.dumps(data, indent=4) + "\n")
    if target == "pico" and not (ROOT / "Plugins" / "PICOOpenXR").exists():
        print("warning: Plugins/PICOOpenXR not found; download the PICO Unreal OpenXR plugin first")
    ini = ROOT / "Config" / "DefaultEngine.ini"
    text = ini.read_text()
    lines = [f"PackageName={PACKAGES[target]}" if l.startswith("PackageName=") else l for l in text.splitlines()]
    ini.write_text("\n".join(lines) + "\n")
    print(f"1984 now targets {target}: MetaXR={'on' if target == 'quest' else 'off'}, PICOOpenXR={'on' if target == 'pico' else 'off'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
