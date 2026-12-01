"""General PE identification report.

Prints headers, sections, Rich header (toolchain fingerprint), debug directory
(PDB path / GUID), imports, exports, version resources and signatures of
statically linked runtimes. Works on any PE32/PE32+ binary.

Usage: python scripts/pe_info.py <binary> [--json out.json] [--imports-full]
"""
import argparse
import datetime
import hashlib
import json
import re
import sys

import pefile

# Product IDs from the Rich header (comp.id >> 16), sequential as in the
# community 'richprint' comp_id list (VC6 .. VS2010); later IDs omitted as unverified.
_RICH_NAMES = ['Unknown', 'Import0', 'Linker510', 'Cvtomf510', 'Linker600', 'Cvtomf600', 'Cvtres500', 'Utc11_Basic', 'Utc11_C', 'Utc12_Basic', 'Utc12_C', 'Utc12_CPP', 'AliasObj60', 'VisualBasic60', 'Masm613', 'Masm710', 'Linker511', 'Cvtomf511', 'Masm614', 'Linker512', 'Cvtomf512', 'Utc12_C_Std', 'Utc12_CPP_Std', 'Utc12_C_Book', 'Utc12_CPP_Book', 'Implib700', 'Cvtomf700', 'Utc13_Basic', 'Utc13_C', 'Utc13_CPP', 'Linker610', 'Cvtomf610', 'Linker601', 'Cvtomf601', 'Utc12_1_Basic', 'Utc12_1_C', 'Utc12_1_CPP', 'Linker620', 'Cvtomf620', 'AliasObj70', 'Linker621', 'Cvtomf621', 'Masm615', 'Utc13_LTCG_C', 'Utc13_LTCG_CPP', 'Masm620', 'ILAsm100', 'Utc12_2_Basic', 'Utc12_2_C', 'Utc12_2_CPP', 'Utc12_2_C_Std', 'Utc12_2_CPP_Std', 'Utc12_2_C_Book', 'Utc12_2_CPP_Book', 'Implib622', 'Cvtomf622', 'Cvtres501', 'Utc13_C_Std', 'Utc13_CPP_Std', 'Cvtpgd1300', 'Linker622', 'Linker700', 'Export622', 'Export700', 'Masm700', 'Utc13_POGO_I_C', 'Utc13_POGO_I_CPP', 'Utc13_POGO_O_C', 'Utc13_POGO_O_CPP', 'Cvtres700', 'Cvtres710p', 'Linker710p', 'Cvtomf710p', 'Export710p', 'Implib710p', 'Masm710p', 'Utc1310p_C', 'Utc1310p_CPP', 'Utc1310p_C_Std', 'Utc1310p_CPP_Std', 'Utc1310p_LTCG_C', 'Utc1310p_LTCG_CPP', 'Utc1310p_POGO_I_C', 'Utc1310p_POGO_I_CPP', 'Utc1310p_POGO_O_C', 'Utc1310p_POGO_O_CPP', 'Linker624', 'Cvtomf624', 'Export624', 'Implib624', 'Linker710', 'Cvtomf710', 'Export710', 'Implib710', 'Cvtres710', 'Utc1310_C', 'Utc1310_CPP', 'Utc1310_C_Std', 'Utc1310_CPP_Std', 'Utc1310_LTCG_C', 'Utc1310_LTCG_CPP', 'Utc1310_POGO_I_C', 'Utc1310_POGO_I_CPP', 'Utc1310_POGO_O_C', 'Utc1310_POGO_O_CPP', 'AliasObj710', 'AliasObj710p', 'Cvtpgd1310', 'Cvtpgd1310p', 'Utc1400_C', 'Utc1400_CPP', 'Utc1400_C_Std', 'Utc1400_CPP_Std', 'Utc1400_LTCG_C', 'Utc1400_LTCG_CPP', 'Utc1400_POGO_I_C', 'Utc1400_POGO_I_CPP', 'Utc1400_POGO_O_C', 'Utc1400_POGO_O_CPP', 'Cvtpgd1400', 'Linker800', 'Cvtomf800', 'Export800', 'Implib800', 'Cvtres800', 'Masm800', 'AliasObj800', 'PhoenixPrerelease', 'Utc1400_CVTCIL_C', 'Utc1400_CVTCIL_CPP', 'Utc1400_LTCG_MSIL', 'Utc1500_C', 'Utc1500_CPP', 'Utc1500_C_Std', 'Utc1500_CPP_Std', 'Utc1500_CVTCIL_C', 'Utc1500_CVTCIL_CPP', 'Utc1500_LTCG_C', 'Utc1500_LTCG_CPP', 'Utc1500_LTCG_MSIL', 'Utc1500_POGO_I_C', 'Utc1500_POGO_I_CPP', 'Utc1500_POGO_O_C', 'Utc1500_POGO_O_CPP', 'Cvtpgd1500', 'Linker900', 'Export900', 'Implib900', 'Cvtres900', 'Masm900', 'AliasObj900', 'Resource', 'AliasObj1000', 'Cvtpgd1000', 'Cvtres1000', 'Export1000', 'Implib1000', 'Linker1000', 'Masm1000', 'Phx1000_C', 'Phx1000_CPP', 'Phx1000_LTCG_C', 'Phx1000_LTCG_CPP', 'Phx1000_LTCG_MSIL', 'Phx1000_POGO_I_C', 'Phx1000_POGO_I_CPP', 'Phx1000_POGO_O_C', 'Phx1000_POGO_O_CPP', 'Phx1000_CVTCIL_C', 'Phx1000_CVTCIL_CPP', 'Utc1600_C', 'Utc1600_CPP', 'Utc1600_CVTCIL_C', 'Utc1600_CVTCIL_CPP', 'Utc1600_LTCG_C', 'Utc1600_LTCG_CPP', 'Utc1600_LTCG_MSIL', 'Utc1600_POGO_I_C', 'Utc1600_POGO_I_CPP', 'Utc1600_POGO_O_C', 'Utc1600_POGO_O_CPP']
RICH_PRODUCTS = {i: n for i, n in enumerate(_RICH_NAMES)}
# Well known build numbers -> toolset release
RICH_BUILDS = {8168: 'VC6 SP6', 9466: 'VS2002', 3077: 'VS2003', 6030: 'VS2003 SP1',
               50727: 'VS2005', 21022: 'VS2008 RTM', 30729: 'VS2008 SP1',
               30319: 'VS2010 RTM', 40219: 'VS2010 SP1',
               61030: 'VS2012 U4', 50929: 'VS2012 RTM'}

# Byte signatures for statically linked third-party libraries.
LIB_SIGNATURES = [
    (rb"deflate \d[\d.]+ Copyright", "zlib (deflate)"),
    (rb"inflate \d[\d.]+ Copyright", "zlib (inflate)"),
    (rb"libpng version", "libpng"),
    (rb"JFIF", "JPEG (JFIF marker, possibly libjpeg)"),
    (rb"Independent JPEG Group", "libjpeg (IJG)"),
    (rb"LIBJPEG|libjpeg", "libjpeg"),
    (rb"Lua \d\.\d", "Lua"),
    (rb"\$Lua(JIT)?:", "Lua"),
    (rb"SQLite format 3|sqlite3_", "SQLite"),
    (rb"Boost|boost::", "Boost"),
    (rb"TinyXML|tinyxml", "TinyXML"),
    (rb"expat_|Expat", "Expat XML"),
    (rb"Xerces", "Xerces-C"),
    (rb"PhysX|NxPhysics", "PhysX"),
    (rb"Havok|hkBase", "Havok"),
    (rb"bink|Bink|RAD Game Tools", "RAD Bink/Granny"),
    (rb"FreeType|freetype", "FreeType"),
    (rb"Ogg|vorbis|Xiph", "Ogg/Vorbis"),
    (rb"OpenSSL|SSLeay", "OpenSSL"),
    (rb"Microsoft \(R\) .{0,40}C\+\+ Runtime|Microsoft Visual C\+\+ Runtime Library", "MSVC CRT"),
    (rb"D3DX\d|d3dx\d+_\d+", "D3DX"),
    (rb"XInput|xinput1_\d", "XInput"),
    (rb"XLive|xlive", "Games for Windows Live"),
    (rb"Steam|steam_api", "Steamworks"),
    (rb"fmod|FMOD", "FMOD"),
    (rb"Scaleform|GFx", "Scaleform GFx"),
    (rb"protobuf|google::protobuf", "Protocol Buffers"),
    (rb"STLport", "STLport"),
    (rb"Dinkumware|Copyright \(c\) 1992-20\d\d by P\.J\. Plauger", "Dinkumware STL"),
    (rb"Coherent|Awesomium|Berkelium", "HTML UI middleware"),
    (rb"\bWwise\b|AK::", "Wwise"),
    (rb"SpeedTree", "SpeedTree"),
    (rb"Simul|trueSKY", "Simul trueSKY"),
    (rb"Detours", "MS Detours"),
    (rb"\.NET Framework|mscoree", ".NET / CLR"),
    (rb"MSXML|msxml\d", "MSXML"),
    (rb"crypt32|CryptAcquireContext", "Windows Crypto API"),
    (rb"LZMA|7-Zip", "LZMA"),
    (rb"xxhash|XXH\d+", "xxHash"),
    (rb"curl|libcurl", "libcurl"),
    (rb"PCRE|pcre_", "PCRE"),
    (rb"Telemetry|RADTM", "RAD Telemetry"),
    (rb"miles|Miles Sound", "Miles Sound System"),
    (rb"Simconnect|SimConnect", "SimConnect"),
]


def rich_header(pe):
    rich = pe.parse_rich_header()
    if not rich:
        return []
    out = []
    vals = rich["values"]
    for i in range(0, len(vals), 2):
        compid, count = vals[i], vals[i + 1]
        prod, build = compid >> 16, compid & 0xFFFF
        out.append({
            "product_id": prod,
            "product": RICH_PRODUCTS.get(prod, f"unknown 0x{prod:04x}"),
            "build": build,
            "release": RICH_BUILDS.get(build, ""),
            "count": count,
        })
    return out


def debug_info(pe):
    out = []
    for d in getattr(pe, "DIRECTORY_ENTRY_DEBUG", []):
        entry = {"type": pefile.DEBUG_TYPE.get(d.struct.Type, d.struct.Type),
                 "timestamp": d.struct.TimeDateStamp}
        e = d.entry
        if e is not None and hasattr(e, "PdbFileName"):
            entry["pdb"] = e.PdbFileName.rstrip(b"\0").decode(errors="replace")
            if hasattr(e, "Signature_String"):
                entry["guid"] = e.Signature_String
            entry["age"] = getattr(e, "Age", None)
        out.append(entry)
    return out


def version_info(pe):
    out = {}
    for fi in getattr(pe, "FileInfo", []) or []:
        for entry in fi:
            for st in getattr(entry, "StringTable", []):
                for k, v in st.entries.items():
                    out[k.decode(errors="replace")] = v.decode(errors="replace")
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("binary")
    ap.add_argument("--json")
    ap.add_argument("--imports-full", action="store_true")
    args = ap.parse_args()

    data = open(args.binary, "rb").read()
    pe = pefile.PE(data=data)
    fh, oh = pe.FILE_HEADER, pe.OPTIONAL_HEADER
    report = {
        "file": args.binary,
        "size": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
        "machine": hex(fh.Machine),
        "timestamp": fh.TimeDateStamp,
        "timestamp_utc": datetime.datetime.fromtimestamp(fh.TimeDateStamp, datetime.UTC).isoformat(),
        "characteristics": hex(fh.Characteristics),
        "linker_version": f"{oh.MajorLinkerVersion}.{oh.MinorLinkerVersion:02d}",
        "os_version": f"{oh.MajorOperatingSystemVersion}.{oh.MinorOperatingSystemVersion}",
        "subsystem_version": f"{oh.MajorSubsystemVersion}.{oh.MinorSubsystemVersion}",
        "subsystem": oh.Subsystem,
        "image_base": hex(oh.ImageBase),
        "entry_point": hex(oh.ImageBase + oh.AddressOfEntryPoint),
        "dll_characteristics": hex(oh.DllCharacteristics),
        "section_alignment": hex(oh.SectionAlignment),
        "file_alignment": hex(oh.FileAlignment),
        "checksum": hex(oh.CheckSum),
        "sections": [{
            "name": s.Name.rstrip(b"\0").decode(errors="replace"),
            "va": hex(oh.ImageBase + s.VirtualAddress),
            "vsize": hex(s.Misc_VirtualSize),
            "rawsize": hex(s.SizeOfRawData),
            "characteristics": hex(s.Characteristics),
            "entropy": round(s.get_entropy(), 3),
        } for s in pe.sections],
        "rich": rich_header(pe),
        "debug": debug_info(pe),
        "version": version_info(pe),
        "data_directories": {d.name: [hex(d.VirtualAddress), hex(d.Size)]
                             for d in oh.DATA_DIRECTORY if d.Size},
    }
    imports = {}
    for imp in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        imports[imp.dll.decode()] = [
            (i.name.decode() if i.name else f"ord_{i.ordinal}") for i in imp.imports]
    for imp in getattr(pe, "DIRECTORY_ENTRY_DELAY_IMPORT", []):
        imports["[delay] " + imp.dll.decode()] = [
            (i.name.decode() if i.name else f"ord_{i.ordinal}") for i in imp.imports]
    report["imports"] = imports
    exports = []
    if hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
        for e in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            exports.append({"ordinal": e.ordinal, "name": e.name.decode() if e.name else None,
                            "va": hex(oh.ImageBase + e.address)})
    report["exports"] = exports
    tls = getattr(pe, "DIRECTORY_ENTRY_TLS", None)
    report["tls_callbacks"] = bool(tls and tls.struct.AddressOfCallBacks)
    lc = getattr(pe, "DIRECTORY_ENTRY_LOAD_CONFIG", None)
    if lc:
        s = lc.struct
        report["load_config"] = {k: hex(getattr(s, k)) for k in
                                 ("SecurityCookie", "SEHandlerTable", "SEHandlerCount",
                                  "GuardCFCheckFunctionPointer") if hasattr(s, k)}
    libs = {}
    for pat, name in LIB_SIGNATURES:
        hits = [m.start() for m in re.finditer(pat, data)][:5]
        if hits:
            libs.setdefault(name, []).extend(hex(h) for h in hits)
    report["library_signatures"] = libs

    if args.json:
        with open(args.json, "w") as f:
            json.dump(report, f, indent=2)

    # Human readable summary
    for k in ("file", "size", "sha256", "machine", "timestamp_utc", "linker_version",
              "os_version", "subsystem_version", "subsystem", "image_base", "entry_point",
              "dll_characteristics", "checksum", "tls_callbacks"):
        print(f"{k:20} {report[k]}")
    print("\n[sections]")
    for s in report["sections"]:
        print(f"  {s['name']:8} va={s['va']:>10} vsize={s['vsize']:>9} raw={s['rawsize']:>9} "
              f"ch={s['characteristics']} H={s['entropy']}")
    print("\n[rich header]")
    for r in report["rich"]:
        print(f"  {r['product']:22} build {r['build']:6} {r['release']:11} x{r['count']}")
    print("\n[debug]")
    for d in report["debug"]:
        print("  ", d)
    print("\n[version]")
    for k, v in report["version"].items():
        print(f"  {k}: {v}")
    print("\n[load config]", report.get("load_config"))
    print("\n[imports]")
    for dll, fns in imports.items():
        shown = fns if args.imports_full else fns[:8]
        print(f"  {dll} ({len(fns)}): {', '.join(shown)}{' ...' if len(fns) > len(shown) else ''}")
    print(f"\n[exports] {len(exports)}")
    for e in exports[:20]:
        print("  ", e)
    print("\n[library signatures]")
    for name, hits in libs.items():
        print(f"  {name}: {hits[:3]}")


if __name__ == "__main__":
    main()
