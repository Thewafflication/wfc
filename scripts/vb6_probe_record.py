"""Capture and validate the provenance of a local VB6 probe result.

A probe runs in the IDE (Start With Full Compile) or is compiled with
`VB6.EXE /make` and run as an executable; the record names which.
"""

import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import struct
import sys
import tempfile
from datetime import datetime, timezone

MODES = ("vb6-ide-full-compile", "vb6-make-compile")


def identity(path):
    digest = hashlib.sha256()
    size = 0
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            size += len(chunk)
            digest.update(chunk)
    return {"name": path.name, "size": size, "sha256": digest.hexdigest()}


def pe_machine(path):
    with path.open("rb") as stream:
        header = stream.read(64)
        if len(header) == 64 and header[:2] == b"MZ":
            stream.seek(struct.unpack_from("<I", header, 60)[0])
            pe = stream.read(6)
            if len(pe) == 6 and pe[:4] == b"PE\0\0":
                machine = struct.unpack_from("<H", pe, 4)[0]
                if machine == 0x14C:
                    return "x86"
    raise ValueError(f"not an x86 PE binary: {path}")


def windows_file_version(path):
    from ctypes import wintypes

    version = ctypes.WinDLL("version", use_last_error=True)
    version.GetFileVersionInfoSizeW.argtypes = [
        wintypes.LPCWSTR, ctypes.POINTER(wintypes.DWORD)
    ]
    version.GetFileVersionInfoSizeW.restype = wintypes.DWORD
    version.GetFileVersionInfoW.argtypes = [
        wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p
    ]
    version.GetFileVersionInfoW.restype = wintypes.BOOL
    version.VerQueryValueW.argtypes = [
        ctypes.c_void_p, wintypes.LPCWSTR, ctypes.POINTER(ctypes.c_void_p),
        ctypes.POINTER(wintypes.UINT)
    ]
    version.VerQueryValueW.restype = wintypes.BOOL
    size = version.GetFileVersionInfoSizeW(str(path), None)
    if not size:
        raise OSError(f"cannot read version resource: {path}")
    data = ctypes.create_string_buffer(size)
    if not version.GetFileVersionInfoW(str(path), 0, size, data):
        raise OSError(f"cannot read version resource: {path}")
    pointer, length = ctypes.c_void_p(), wintypes.UINT()
    if not version.VerQueryValueW(
        data, "\\", ctypes.byref(pointer), ctypes.byref(length)
    ):
        raise OSError(f"no fixed version resource: {path}")
    if length.value < 52:
        raise ValueError(f"truncated fixed version resource: {path}")
    signature, _, ms, ls = struct.unpack("<4I", ctypes.string_at(pointer, 16))
    if signature != 0xFEEF04BD:
        raise ValueError(f"invalid fixed version resource: {path}")
    return f"{ms >> 16}.{ms & 0xFFFF}.{ls >> 16}.{ls & 0xFFFF}"


def windows_locale(api):
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    buffer = ctypes.create_unicode_buffer(85)
    if not getattr(kernel, api)(buffer, len(buffer)):
        raise ctypes.WinError(ctypes.get_last_error())
    return buffer.value


def inputs(project, vb6, runtime, components):
    binaries = {}
    for key, path in [
        ("ide", vb6), ("runtime", runtime),
        *((f"component:{path.name.lower()}", path) for path in components),
    ]:
        if key in binaries:
            raise ValueError(f"duplicate probe component: {path.name}")
        binaries[key] = {
            **identity(path), "architecture": pe_machine(path),
            "file_version": windows_file_version(path),
        }
    return {
        "project": identity(project),
        "windows": {
            "version": ".".join(
                map(str, sys.getwindowsversion().platform_version)
            ),
            "architecture": (
                os.environ.get("PROCESSOR_ARCHITEW6432") or platform.machine()
            ),
            "user_locale": windows_locale("GetUserDefaultLocaleName"),
            "system_locale": windows_locale("GetSystemDefaultLocaleName"),
        },
        "binaries": binaries,
    }


def record_path(output):
    return output.with_name(output.name + ".provenance.json")


def validate(record, output):
    if (
        not isinstance(record, dict)
        or type(record.get("schema_version")) is not int
    ):
        raise ValueError("missing or unsupported provenance schema")
    if (
        record["schema_version"] != 1
        or record.get("mode") not in MODES
    ):
        raise ValueError("missing or unsupported provenance schema or mode")

    def valid_text(value):
        return isinstance(value, str) and bool(value.strip())

    def valid_identity(value):
        return (
            isinstance(value, dict)
            and valid_text(value.get("name"))
            and "/" not in value["name"] and "\\" not in value["name"]
            and type(value.get("size")) is int and value["size"] > 0
            and isinstance(value.get("sha256"), str)
            and re.fullmatch("[0-9a-f]{64}", value["sha256"])
        )

    if not valid_text(record.get("captured_at_utc")):
        raise ValueError("missing capture timestamp")
    captured = datetime.fromisoformat(record["captured_at_utc"])
    if captured.utcoffset() != timezone.utc.utcoffset(None):
        raise ValueError("capture timestamp must be UTC")
    if not valid_identity(record.get("project")):
        raise ValueError("missing or invalid probe project identity")
    windows = record.get("windows")
    if not isinstance(windows, dict) or any(
        not valid_text(windows.get(key))
        for key in ("version", "architecture", "user_locale", "system_locale")
    ):
        raise ValueError("missing Windows environment identity")
    binaries = record.get("binaries")
    if (
        not isinstance(binaries, dict)
        or not {"ide", "runtime"} <= binaries.keys()
    ):
        raise ValueError("missing IDE or runtime file identity")
    for key, binary in binaries.items():
        if (
            not valid_identity(binary) or binary.get("architecture") != "x86"
            or not isinstance(binary.get("file_version"), str)
            or not re.fullmatch(
                r"[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+", binary["file_version"]
            )
        ):
            raise ValueError(f"invalid binary identity: {key}")
    result = record.get("result")
    if not valid_identity(result) or result != identity(output):
        raise ValueError("probe result is empty or does not match its record")


def write_record(output, environment, mode=MODES[0]):
    record = {
        "schema_version": 1,
        "mode": mode,
        "captured_at_utc": datetime.now(timezone.utc).isoformat(
            timespec="seconds"
        ),
        **environment,
        "result": identity(output),
    }
    validate(record, output)
    destination = record_path(output)
    with tempfile.NamedTemporaryFile(
        mode="w", encoding="utf-8", dir=destination.parent, delete=False
    ) as stream:
        source = Path(stream.name)
        try:
            json.dump(record, stream, indent=2, sort_keys=True)
            stream.write("\n")
            stream.close()
            source.replace(destination)
        finally:
            source.unlink(missing_ok=True)
    return destination


def main():
    parser = argparse.ArgumentParser(
        description="Validate a VB6 IDE probe output and its provenance."
    )
    parser.add_argument("output", type=Path, help="captured output to validate")
    args = parser.parse_args()
    try:
        path = record_path(args.output)
        record = json.loads(path.read_text(encoding="utf-8"))
        validate(record, args.output)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"probe provenance: {exc}\n")
    print(f"{args.output}: probe provenance verified")


if __name__ == "__main__":
    main()
