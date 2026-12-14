#!/usr/bin/env python3
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gusiconfig as g

FIXED_TIME = "Tue Jun 29 23:53:41 1999"


def test_golden_old_config():
    path = os.path.join(HERE, "..", "test", "GUSIConfig_OTINET.cp")
    raw = open(path, "rb").read()
    section = g.find_section(raw)
    cfg = g.parse_section(section.decode("latin1"))
    assert cfg.enabled_sockets() == ["OTInet"]
    assert cfg.enabled_devices() == ["Null"]
    assert cfg.has_config
    rendered = g.render_section(cfg, FIXED_TIME).encode("latin1")
    assert rendered == raw, "rendered section differs from old Configurator output"


def test_roundtrip_and_overrides():
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "config.cpp")
        header = b"// project header\r\nconst char *before = 1;\r\n\r\n"
        footer = b"\r\n// project footer\r\n"
        old = g.render_section(g.Config(), FIXED_TIME).encode("latin1")
        old = old.replace(b"\n", b"\r\n")
        open(path, "wb").write(header + old + footer)

        script = os.path.join(HERE, "gusiconfig.py")
        subprocess.check_call([
            sys.executable, script, path,
            "--sockets", "OTInet,OTTcp", "--devices", "None",
            "--flags", "AutoSpin=false,SigPipe=true",
            "--suffix", ".txt:TEXT:ttxt", "--suffix", "bin:APPL:TEST",
            "--type", "BIN ", "--creator", "ABCD",
        ])
        data = open(path, "rb").read()
        assert data.startswith(header)
        assert data.endswith(footer)
        assert b"\r\n" in data
        cfg = g.parse_section(g.find_section(data).decode("latin1"))
        assert cfg.enabled_sockets() == ["OTInet", "OTTcp"]
        assert cfg.enabled_devices() == []
        assert cfg.flags["AutoSpin"] is False
        assert cfg.flags["SigPipe"] is True
        assert cfg.type == "BIN " and cfg.creator == "ABCD"
        assert cfg.files == {"txt": ("TEXT", "ttxt"), "bin": ("APPL", "TEST")}
        assert cfg.has_config is True
        # Header/footer bytes must survive byte-for-byte.
        assert data[:len(header)] == header
        assert data[-len(footer):] == footer


def test_new_file_and_no_config():
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "new.cpp")
        script = os.path.join(HERE, "gusiconfig.py")
        subprocess.check_call([
            sys.executable, script, path,
            "--sockets", "OTInet", "--devices", "Null", "--no-config",
        ])
        data = open(path, "rb").read()
        cfg = g.parse_section(g.find_section(data).decode("latin1"))
        assert cfg.enabled_sockets() == ["OTInet"]
        assert cfg.enabled_devices() == ["Null"]
        assert cfg.has_config is False
        assert b"sSuffices[]" not in data


def test_defaults_and_invalid_name():
    try:
        g.parse_list("NoSuchSocket", g.SOCKET_NAMES, "socket")
    except ValueError:
        pass
    else:
        raise AssertionError("invalid socket name accepted")
    section = g.find_section(g.render_section(g.Config(), FIXED_TIME).encode("latin1"))
    cfg = g.parse_section(section.decode("latin1"))
    assert cfg.enabled_sockets() == ["Inet"]
    assert cfg.enabled_devices() == ["Null"]
    assert cfg.has_config is True


if __name__ == "__main__":
    test_golden_old_config()
    test_roundtrip_and_overrides()
    test_new_file_and_no_config()
    test_defaults_and_invalid_name()
    print("gusiconfig tests passed")
