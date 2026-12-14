#!/usr/bin/env python3
"""Cross-platform GUSI 2 Configurator CLI.

Reads and writes the same "BEGIN/END GUSI CONFIGURATION" section as the
original Classic Mac GUSI Configurator, preserving any text around it.
"""

import argparse
import os
import sys
import tempfile
import time

SOCKET_NAMES = ["Inet", "Local", "MTInet", "MTTcp", "MTUdp",
                "OTInet", "OTTcp", "OTUdp", "PPC"]
DEVICE_NAMES = ["DCon", "Null"]
FLAG_DEFAULTS = {
    "AutoSpin": True,
    "AccurateStat": False,
    "AutoInitGraf": True,
    "SharedOpen": False,
    "HandleAppleEvents": True,
    "SigPipe": False,
    "SigInt": True,
}
DEFAULT_SOCKETS = {"Inet": True, "Local": False, "MTInet": False,
                   "MTTcp": False, "MTUdp": False, "OTInet": False,
                   "OTTcp": False, "OTUdp": False, "PPC": False}
DEFAULT_DEVICES = {"DCon": False, "Null": True}
DEFAULT_TYPE = "TEXT"
DEFAULT_CREATOR = "MPS "
BEGIN_MARKER = "BEGIN GUSI CONFIGURATION"
END_MARKER = "END GUSI CONFIGURATION"


class Config:
    def __init__(self, has_section=False):
        self.sockets = dict.fromkeys(SOCKET_NAMES, False)
        self.devices = dict.fromkeys(DEVICE_NAMES, False)
        self.flags = dict(FLAG_DEFAULTS)
        self.files = {}
        self.type = DEFAULT_TYPE
        self.creator = DEFAULT_CREATOR
        self.has_config = not has_section
        if not has_section:
            self.sockets = dict(DEFAULT_SOCKETS)
            self.devices = dict(DEFAULT_DEVICES)

    def enabled_sockets(self):
        return sorted(k for k, v in self.sockets.items() if v)

    def enabled_devices(self):
        return sorted(k for k, v in self.devices.items() if v)


def decode_fourcc(value, name="fourcc"):
    value = value.strip()
    if len(value) >= 2 and value[0] == "'" and value[-1] == "'":
        value = value[1:-1]
    if len(value) > 4:
        raise ValueError(f"{name} must be at most 4 characters: {value!r}")
    value = value.ljust(4)
    try:
        value.encode("ascii")
    except UnicodeEncodeError:
        raise ValueError(f"{name} must be ASCII: {value!r}")
    return value


def ostype(value):
    if len(value) < 4:
        value = value.ljust(4)
    return "'" + value[:4] + "'"


def _strip_comments(line, in_comment):
    if "//" in line:
        line = line.split("//", 1)[0]
    while "/*" in line:
        pos = line.find("/*")
        end = line.find("*/", pos + 2)
        if end >= 0:
            line = line[:pos] + line[end + 2:]
        else:
            line = line[:pos]
            in_comment = True
            break
    if in_comment and "*/" in line:
        line = line.split("*/", 1)[1]
        in_comment = False
    return line, in_comment


def parse_section(section_text):
    """Parse a generated GUSI Configuration section (compatible with GCData.cp)."""
    cfg = Config(has_section=True)
    in_procedure = False
    in_suffices = False
    in_comment = False
    for raw_line in section_text.splitlines():
        line = raw_line
        if line and line[0] == "{":
            in_procedure = True
        if line and line[0] == "}":
            in_procedure = in_suffices = False
        line, in_comment = _strip_comments(line, in_comment)
        stripped = line.strip()
        if "sSuffices[]" in stripped:
            cfg.has_config = in_suffices = True
            continue
        if in_suffices:
            if stripped.startswith("}"):
                in_suffices = False
                continue
            q1 = stripped.find('"')
            q2 = stripped.find('"', q1 + 1) if q1 >= 0 else -1
            if q1 >= 0 and q2 >= 0:
                rest = stripped[q2 + 1:]
                p1 = rest.find("'")
                t1 = p1 + 5 if p1 >= 0 else -1
                p2 = rest.find("'", t1) if t1 >= 0 else -1
                p3 = rest.find("'", p2 + 1) if p2 >= 0 else -1
                t2 = p3 + 5 if p3 >= 0 else -1
                p4 = rest.find("'", t2) if t2 >= 0 else -1
                if p1 >= 0 and t1 > p1 and p2 >= 0 and t2 > p3 and p4 >= 0:
                    name = stripped[q1 + 1:q2]
                    if name:
                        cfg.files[name] = (rest[p1 + 1:t1], rest[p3 + 1:t2])
            continue
        if in_comment or not in_procedure:
            continue
        if "GUSIwith" in stripped:
            after = stripped.split("GUSIwith", 1)[1]
            if "Sockets" in after:
                name = after.split("Sockets", 1)[0]
                if name in cfg.sockets:
                    cfg.sockets[name] = True
                elif name in cfg.devices:
                    cfg.devices[name] = True
            continue
        if "ConfigureDefaultTypeCreator" in stripped:
            args = stripped.split("ConfigureDefaultTypeCreator", 1)[1]
            parts = args.split("'")
            # parts: ..., type, ", ", creator, ...
            if len(parts) >= 4:
                cfg.type = parts[1]
                cfg.creator = parts[3]
            continue
        if "ConfigureSuffices" in stripped:
            continue
        if "Configure" in stripped:
            after = stripped.split("Configure", 1)[1]
            name = ""
            for ch in after:
                if ch.isalpha():
                    name += ch
                else:
                    break
            rest = after[len(name):]
            if name in cfg.flags and ("t" in rest or "f" in rest):
                cfg.flags[name] = next(c for c in rest if c in "tf") == "t"
    return cfg


def render_section(cfg, timestamp, newline="\n"):
    lines = []
    add = lines.append
    add("/**************** BEGIN GUSI CONFIGURATION ****************************")
    add(" *")
    add(" * GUSI Configuration section generated by GUSI Configurator")
    add(" * last modified: " + timestamp)
    add(" *")
    add(" * This section will be overwritten by the next run of Configurator.")
    add(" */")
    add("")
    add("#define GUSI_SOURCE")
    add("#include <GUSIConfig.h>")
    add("#include <sys/cdefs.h>")
    add("")
    add("/* Declarations of Socket Factories */")
    add("")
    add("__BEGIN_DECLS")
    for name in sorted(cfg.sockets):
        add(f"void GUSIwith{name}Sockets();")
    add("void GUSISetupFactories();")
    add("__END_DECLS")
    add("")
    add("/* Configure Socket Factories */")
    add("")
    add("void GUSISetupFactories()")
    add("{")
    add("#ifdef GUSISetupFactories_BeginHook")
    add("\tGUSISetupFactories_BeginHook")
    add("#endif")
    for name in sorted(cfg.sockets):
        if cfg.sockets[name]:
            add(f"\tGUSIwith{name}Sockets();")
    add("#ifdef GUSISetupFactories_EndHook")
    add("\tGUSISetupFactories_EndHook")
    add("#endif")
    add("}")
    add("")
    add("/* Declarations of File Devices */")
    add("")
    add("__BEGIN_DECLS")
    for name in sorted(cfg.devices):
        add(f"void GUSIwith{name}Sockets();")
    add("void GUSISetupDevices();")
    add("__END_DECLS")
    add("")
    add("/* Configure File Devices */")
    add("")
    add("void GUSISetupDevices()")
    add("{")
    add("#ifdef GUSISetupDevices_BeginHook")
    add("\tGUSISetupDevices_BeginHook")
    add("#endif")
    for name in sorted(cfg.devices):
        if cfg.devices[name]:
            add(f"\tGUSIwith{name}Sockets();")
    add("#ifdef GUSISetupDevices_EndHook")
    add("\tGUSISetupDevices_EndHook")
    add("#endif")
    add("}")
    add("")
    if cfg.has_config:
        add("#ifndef __cplusplus")
        add("#error GUSISetupConfig() needs to be written in C++")
        add("#endif")
        add("")
        add("GUSIConfiguration::FileSuffix\tsSuffices[] = {")
        for suffix in sorted(cfg.files):
            ftype, fcreator = cfg.files[suffix]
            add(f'\t"{suffix}", {ostype(ftype)}, {ostype(fcreator)},')
        add('\t"", \'????\', \'????\'')
        add("};")
        add("")
        add('extern "C" void GUSISetupConfig()')
        add("{")
        add("\tGUSIConfiguration * config =")
        add("\t\tGUSIConfiguration::CreateInstance(GUSIConfiguration::kNoResource);")
        add("")
        if cfg.type != DEFAULT_TYPE or cfg.creator != DEFAULT_CREATOR:
            add(f"\tconfig->ConfigureDefaultTypeCreator({ostype(cfg.type)}, {ostype(cfg.creator)});")
        add("\tconfig->ConfigureSuffices(")
        add("\t\tsizeof(sSuffices)/sizeof(GUSIConfiguration::FileSuffix)-1, sSuffices);")
        for name in sorted(cfg.flags):
            if cfg.flags[name] != FLAG_DEFAULTS[name]:
                value = "true" if cfg.flags[name] else "false"
                add(f"\tconfig->Configure{name}({value});")
        add("}")
        add("")
    add("/**************** END GUSI CONFIGURATION *************************/")
    return newline.join(lines) + newline


def _line_start(data, pos):
    return max(data.rfind(b"\n", 0, pos), data.rfind(b"\r", 0, pos)) + 1


def _line_end(data, pos):
    ends = [x for x in (data.find(b"\n", pos), data.find(b"\r", pos)) if x >= 0]
    if not ends:
        return len(data)
    end = min(ends)
    if data[end:end + 2] == b"\r\n":
        return end + 2
    return end + 1


def find_section(data):
    marker = data.find(BEGIN_MARKER.encode("ascii"))
    if marker < 0:
        return None
    start = _line_start(data, marker)
    end_marker = data.find(END_MARKER.encode("ascii"), marker)
    if end_marker < 0:
        raise ValueError("found BEGIN GUSI CONFIGURATION but no END marker")
    return data[start:_line_end(data, end_marker)]


def replace_section(data, block):
    """Replace an existing section or append a new one, preserving other bytes."""
    marker = data.find(BEGIN_MARKER.encode("ascii"))
    block_bytes = block.encode("latin1")
    if marker < 0:
        if data and not data.endswith(b"\n"):
            data += b"\n"
        if data and not data.endswith(b"\n\n"):
            data += b"\n"
        return data + block_bytes
    start = _line_start(data, marker)
    end_marker = data.find(END_MARKER.encode("ascii"), marker)
    if end_marker < 0:
        raise ValueError("found BEGIN GUSI CONFIGURATION but no END marker")
    end = _line_end(data, end_marker)
    return data[:start] + block_bytes + data[end:]


def detect_newline(data):
    if b"\r\n" in data and data.count(b"\r\n") >= max(1, data.count(b"\n") // 2):
        return "\r\n"
    if b"\n" not in data and b"\r" in data:
        return "\r"
    return "\n"


def canonical_name(value, names, what):
    for name in names:
        if value.lower() == name.lower():
            return name
    raise ValueError(f"unknown {what} {value!r}; choices: {', '.join(names)}")


def parse_list(value, names, what):
    value = value.strip()
    if not value or value.lower() in ("none", "(none)"):
        return []
    result = []
    for item in value.split(","):
        item = item.strip()
        if not item:
            continue
        name = canonical_name(item, names, what)
        if name not in result:
            result.append(name)
    return result


def parse_bool(value):
    v = value.strip().lower()
    if v in ("1", "true", "yes", "on", "t", "y"):
        return True
    if v in ("0", "false", "no", "off", "f", "n"):
        return False
    raise ValueError(f"expected true/false, got {value!r}")


def apply_overrides(cfg, args):
    if args.sockets is not None:
        enabled = set(parse_list(args.sockets, SOCKET_NAMES, "socket"))
        cfg.sockets = {name: (name in enabled) for name in SOCKET_NAMES}
    if args.devices is not None:
        enabled = set(parse_list(args.devices, DEVICE_NAMES, "device"))
        cfg.devices = {name: (name in enabled) for name in DEVICE_NAMES}
    for spec_list in args.flags or []:
        for item in spec_list.split(","):
            item = item.strip()
            if not item:
                continue
            if "=" not in item:
                raise ValueError(f"flag must be NAME=true/false: {item!r}")
            key, value = item.split("=", 1)
            name = canonical_name(key.strip(), list(FLAG_DEFAULTS), "flag")
            cfg.flags[name] = parse_bool(value)
    if args.type is not None:
        cfg.type = decode_fourcc(args.type, "type")
    if args.creator is not None:
        cfg.creator = decode_fourcc(args.creator, "creator")
    if args.clear_suffixes:
        cfg.files.clear()
    for spec in args.suffix or []:
        parts = spec.split(":", 2)
        if len(parts) != 3:
            raise ValueError(f"suffix must be SUFFIX:TYPE:CREATOR, got {spec!r}")
        suffix, ftype, fcreator = parts
        suffix = suffix.lstrip(".")
        if not suffix or len(suffix) > 4:
            raise ValueError(f"suffix must be 1..4 characters: {suffix!r}")
        if any(c in suffix for c in '"\\'):
            raise ValueError(f"invalid suffix characters: {suffix!r}")
        cfg.files[suffix] = (decode_fourcc(ftype, "suffix type"),
                             decode_fourcc(fcreator, "suffix creator"))
    if args.no_config:
        cfg.has_config = False
    if args.config:
        cfg.has_config = True


def show_config(cfg):
    print("sockets: " + (", ".join(cfg.enabled_sockets()) or "(none)"))
    print("devices: " + (", ".join(cfg.enabled_devices()) or "(none)"))
    print("config block: " + ("yes" if cfg.has_config else "no"))
    print(f"default type/creator: {cfg.type}/{cfg.creator}")
    print("suffixes:")
    if not cfg.files:
        print("  (none)")
    for suffix in sorted(cfg.files):
        ftype, fcreator = cfg.files[suffix]
        print(f"  {suffix}: {ftype}/{fcreator}")
    print("flags:")
    for name in sorted(cfg.flags):
        marker = "" if cfg.flags[name] == FLAG_DEFAULTS[name] else " (non-default)"
        print(f"  {name}={str(cfg.flags[name]).lower()}{marker}")


def list_options():
    print("sockets: " + ", ".join(SOCKET_NAMES))
    print("devices: " + ", ".join(DEVICE_NAMES))
    print("flags (defaults):")
    for name in sorted(FLAG_DEFAULTS):
        print(f"  {name}={str(FLAG_DEFAULTS[name]).lower()}")
    print(f"default type/creator: {DEFAULT_TYPE}/{DEFAULT_CREATOR}")


def write_result(path, data, in_place_mode=None):
    if path is None or path == "-":
        sys.stdout.buffer.write(data)
        return
    directory = os.path.dirname(os.path.abspath(path)) or "."
    fd, tmp = tempfile.mkstemp(prefix=".gusiconfig.", dir=directory)
    try:
        with os.fdopen(fd, "wb") as f:
            f.write(data)
        if in_place_mode is not None:
            os.chmod(tmp, in_place_mode)
        os.replace(tmp, path)
    except Exception:
        try:
            os.unlink(tmp)
        except OSError:
            pass
        raise


def build_parser():
    p = argparse.ArgumentParser(
        description="Edit or generate a GUSI 2 configuration section.",
        epilog=(
            "Examples:\n"
            "  gusiconfig.py myconfig.cpp --sockets OTInet,OTTcp --devices Null\n"
            "  gusiconfig.py GUSIConfig_OTINET.cp --flags AutoSpin=false,SigPipe=true\n"
            "  gusiconfig.py --sockets OTInet --suffix txt:TEXT:ttxt > GUSIConfig.cpp\n"
            "If FILE is omitted the generated section is printed to stdout. "
            "If FILE exists and no -o is given it is updated in place."
        ),
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    p.add_argument("file", nargs="?", help="existing or new configuration source file")
    p.add_argument("-o", "--output", help="write result here ('-' for stdout)")
    p.add_argument("--sockets", metavar="LIST",
                   help="comma-separated enabled sockets, or 'none'")
    p.add_argument("--devices", metavar="LIST",
                   help="comma-separated enabled devices, or 'none'")
    p.add_argument("--flags", action="append", metavar="LIST",
                   help="comma-separated NAME=true/false assignments (repeatable)")
    p.add_argument("--suffix", action="append", metavar="EXT:TYPE:CREATOR",
                   help="add/update a file suffix rule (repeatable)")
    p.add_argument("--clear-suffixes", action="store_true",
                   help="remove all file suffix rules first")
    p.add_argument("--type", metavar="FOURCC", help="default file type (default TEXT)")
    p.add_argument("--creator", metavar="FOURCC", help="default file creator (default 'MPS ')")
    p.add_argument("--config", action="store_true", help="include GUSISetupConfig block")
    p.add_argument("--no-config", action="store_true", help="omit GUSISetupConfig block")
    p.add_argument("--show", action="store_true", help="show resulting configuration and exit")
    p.add_argument("--list-options", action="store_true", help="list valid names/defaults and exit")
    return p


def main(argv=None):
    args = build_parser().parse_args(argv)
    if args.list_options:
        list_options()
        return 0
    if args.config and args.no_config:
        raise SystemExit("cannot use --config and --no-config together")

    source_data = None
    output_path = args.output
    if args.file and args.file != "-":
        if os.path.exists(args.file):
            with open(args.file, "rb") as f:
                source_data = f.read()
        if output_path is None:
            output_path = args.file
    elif args.file == "-":
        source_data = sys.stdin.buffer.read()
        if output_path is None:
            output_path = "-"

    if source_data is not None:
        section = find_section(source_data)
        cfg = parse_section(section.decode("latin1")) if section is not None else Config()
    else:
        cfg = Config()

    apply_overrides(cfg, args)
    if args.show:
        show_config(cfg)
        return 0

    timestamp = time.ctime()
    newline = detect_newline(source_data) if source_data else "\n"
    block = render_section(cfg, timestamp, newline)
    if source_data is not None:
        result = replace_section(source_data, block)
    else:
        result = block.encode("latin1")

    mode = None
    if (args.file and args.file != "-" and output_path == args.file
            and os.path.exists(args.file)):
        mode = os.stat(args.file).st_mode & 0o777
    write_result(output_path, result, mode)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, OSError) as exc:
        print(f"gusiconfig: error: {exc}", file=sys.stderr)
        sys.exit(1)
