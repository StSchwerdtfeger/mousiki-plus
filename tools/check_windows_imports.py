#!/usr/bin/env python3
"""Fails when a Windows program or DLL needs the Visual C++ runtime, which a fresh Windows does not have ("MSVCP140.dll is missing").
CMakeLists.txt and tools/milkdrop-windows.ps1 link it statically; this reads the import tables to make sure that it stays so.

    python3 tools/check_windows_imports.py mousiki.exe fpcalc.exe ...
"""
import struct
import sys

RUNTIME = ("msvcp", "vcruntime", "concrt", "vcomp", "ucrtbase", "api-ms-win-crt-")


def imports(data):
    """The names of the DLLs that a PE file loads (import table and delay-load table), in lower case."""
    if data[:2] != b"MZ":
        raise ValueError("not a Windows program")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a Windows program")
    sections, opt_size = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    plus = struct.unpack_from("<H", data, opt)[0] == 0x20B          # PE32+ (64 bit)
    dirs = opt + (112 if plus else 96)
    table = [struct.unpack_from("<IIII", data, opt + opt_size + 40 * i + 8) for i in range(sections)]

    def offset(rva):
        for virtual_size, address, raw_size, raw in table:
            if address <= rva < address + max(virtual_size, raw_size):
                return rva - address + raw
        raise ValueError("an address outside of every section")

    names = []
    # (data directory number, size of one entry, where the entry holds the address of the name)
    for index, size, name_at in ((1, 20, 12), (13, 32, 4)):
        rva = struct.unpack_from("<I", data, dirs + 8 * index)[0]
        if not rva:
            continue
        entry = offset(rva)
        while True:
            name_rva = struct.unpack_from("<I", data, entry + name_at)[0]
            if not name_rva:
                break
            start = offset(name_rva)
            names.append(data[start:data.index(b"\0", start)].decode("ascii", "replace").lower())
            entry += size
    return names


def main(paths):
    if not paths:
        print(__doc__)
        return 2
    bad = 0
    for path in paths:
        try:
            with open(path, "rb") as f:
                found = sorted(n for n in imports(f.read()) if n.startswith(RUNTIME))
        except (OSError, ValueError, struct.error) as e:
            print("%s: cannot be read: %s" % (path, e))
            bad += 1
            continue
        if found:
            print("%s: needs the Visual C++ runtime: %s" % (path, ", ".join(found)))
            bad += 1
        else:
            print("%s: ok, no Visual C++ runtime needed" % path)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
