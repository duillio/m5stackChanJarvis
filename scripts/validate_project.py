#!/usr/bin/env python3
"""Validate manifests, webflash/simulator assets, backend syntax, and secrets."""
import json
import py_compile
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

EXPECTED_OFFSETS = {
    "bootloader.bin": 0x0,
    "partition-table.bin": 0x8000,
    "ota_data_initial.bin": 0xD000,
    "stack-chan.bin": 0x20000,
    "generated_assets.bin": 0xA00000,
}

def check_manifests() -> None:
    for name in ("manifest-prerelease.json", "manifest-prerelease-erase.json"):
        p = ROOT / "webflash" / name
        data = json.loads(p.read_text(encoding="utf-8"))
        assert data["builds"][0]["chipFamily"] == "ESP32-S3", f"Bad chipFamily in {name}"
        parts = data["builds"][0]["parts"]
        assert len(parts) == len(EXPECTED_OFFSETS), f"Part count mismatch in {name}"
        for part in parts:
            fname = Path(part["path"]).name
            assert fname in EXPECTED_OFFSETS, f"Unexpected binary {fname}"
            assert part["offset"] == EXPECTED_OFFSETS[fname], f"Offset mismatch for {fname}"
    print("[OK] WebFlash manifests validated against ESP-IDF partition offsets.")

def check_backend() -> None:
    py_compile.compile(str(ROOT / "backend" / "main.py"), doraise=True)
    print("[OK] FastAPI backend syntax validated.")

def check_secrets() -> None:
    patterns = [
        re.compile(r"sk-[A-Za-z0-9]{24,}"),
        re.compile(r"ghp_[A-Za-z0-9]{30,}"),
        re.compile(r"gho_[A-Za-z0-9]{30,}"),
        re.compile(r"AIza[0-9A-Za-z\-_]{35}"),
    ]
    scan_dirs = [ROOT / "firmware" / "main" / "jarvis", ROOT / "firmware" / "main" / "apps" / "app_jarvis",
                 ROOT / "webflash", ROOT / "simulator", ROOT / "backend", ROOT / "docs", ROOT / "scripts"]
    for d in scan_dirs:
        if not d.exists():
            continue
        for f in d.rglob("*"):
            if f.is_file() and f.suffix in {".c", ".cpp", ".h", ".py", ".js", ".html", ".json", ".md", ".ps1", ".sh"}:
                txt = f.read_text(encoding="utf-8", errors="ignore")
                for pat in patterns:
                    if pat.search(txt):
                        raise RuntimeError(f"Potential secret detected in {f}")
    print("[OK] Secret scan clean across all JARVIS sources and web assets.")

if __name__ == "__main__":
    check_manifests()
    check_backend()
    check_secrets()
    print("ALL VALIDATION CHECKS PASSED.")
