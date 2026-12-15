#!/usr/bin/env python3
"""Run GUSITests inside a Mac OS 9 QEMU (mac99) virtual machine.

Requires an installed Mac OS 9 raw HFS+ disk image at --emu-dir/os9.raw (with a
System Folder). On macOS, hdiutil and macbinary are used to inject the test
application into :System Folder:Startup Items and to read back results.txt.
The VM uses the stock qemu-system-ppc emulator with the mac99 machine.
"""

import argparse
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import threading
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_APP = os.path.join(REPO, "build", "GUSITests.bin")
DEFAULT_EMU_DIR = os.environ.get(
    "GUSI_OS9_DIR", os.path.normpath(os.path.join(REPO, "..", "os9emu")))
STARTUP_REL = os.path.join("System Folder", "Startup Items")


def run(cmd, check=True, **kwargs):
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       text=True, **kwargs)
    if check and r.returncode != 0:
        raise RuntimeError(f"{' '.join(cmd)} failed:\n{r.stdout}")
    return r


def attach_image(path, readonly=False):
    cmd = ["hdiutil", "attach", "-nobrowse"]
    if readonly:
        cmd.append("-readonly")
    cmd += ["-imagekey", "diskimage-class=CRawDiskImage", path]
    r = run(cmd)
    dev = None
    mount = None
    for line in r.stdout.splitlines():
        m = re.match(r"^(/dev/disk\d+)", line)
        if m and dev is None:
            dev = m.group(1)
        parts = line.split("\t")
        if len(parts) >= 3 and parts[-1].startswith("/Volumes/"):
            mount = parts[-1].strip()
    if not dev or not mount:
        raise RuntimeError("unexpected hdiutil output:\n" + r.stdout)
    return dev, mount


def detach_image(dev, mount):
    run(["diskutil", "unmount", mount], check=False)
    run(["hdiutil", "detach", dev], check=False)


def inject_app(disk, app_bin, remove_results=True):
    tmp = tempfile.mkdtemp(prefix="gusi-app-")
    dev = mount = None
    try:
        run(["macbinary", "decode", "-C", tmp, app_bin])
        app = os.path.join(tmp, "GUSITests")
        if not os.path.exists(app):
            raise RuntimeError("macbinary did not produce GUSITests")
        dev, mount = attach_image(disk)
        startup = os.path.join(mount, STARTUP_REL)
        if not os.path.isdir(startup):
            raise RuntimeError("System Folder:Startup Items not found on disk")
        for name in ("Mac OS Setup Assistant", "AirPort Setup Assistant"):
            p = os.path.join(startup, name)
            if os.path.exists(p):
                os.unlink(p)
        target = os.path.join(startup, "GUSITests")
        if os.path.exists(target):
            os.unlink(target)
        run(["cp", "-p", app, target])
        if remove_results:
            res = os.path.join(startup, "results.txt")
            if os.path.exists(res):
                os.unlink(res)
        print("Injected GUSITests into System Folder:Startup Items")
    finally:
        if dev:
            detach_image(dev, mount)
        shutil.rmtree(tmp, ignore_errors=True)


def read_results(disk):
    dev = mount = None
    try:
        dev, mount = attach_image(disk, readonly=False)
        path = os.path.join(mount, STARTUP_REL, "results.txt")
        if not os.path.exists(path):
            return None
        with open(path, "r", errors="replace") as f:
            data = f.read()
        os.unlink(path)
        return data
    finally:
        if dev:
            detach_image(dev, mount)



class EchoServers:
    def __init__(self, port=34567):
        self.port = port
        self.stop = threading.Event()
        self.threads = []
        self.socks = []
        self.tcp_hits = 0
        self.udp_hits = 0

    def _tcp(self):
        srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind(("0.0.0.0", self.port))
        srv.listen(5)
        srv.settimeout(0.2)
        self.socks.append(srv)
        while not self.stop.is_set():
            try:
                conn, _ = srv.accept()
            except socket.timeout:
                continue
            except OSError:
                break
            with conn:
                conn.settimeout(2)
                try:
                    data = conn.recv(1024)
                    if data:
                        self.tcp_hits += 1
                        conn.sendall(data)
                except OSError:
                    pass

    def _udp(self):
        srv = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind(("0.0.0.0", self.port))
        srv.settimeout(0.2)
        self.socks.append(srv)
        while not self.stop.is_set():
            try:
                data, addr = srv.recvfrom(2048)
            except socket.timeout:
                continue
            except OSError:
                break
            try:
                self.udp_hits += 1
                srv.sendto(data, addr)
            except OSError:
                pass

    def __enter__(self):
        for fn in (self._tcp, self._udp):
            t = threading.Thread(target=fn, daemon=True)
            t.start()
            self.threads.append(t)
        return self

    def __exit__(self, *exc):
        self.stop.set()
        for s in self.socks:
            try:
                s.close()
            except OSError:
                pass
        for t in self.threads:
            t.join(timeout=1)

def find_bios_dir(qemu, override=None):
    if override:
        return override
    for d in ["/opt/homebrew/share/qemu", "/usr/local/share/qemu",
              "/usr/share/qemu"]:
        if os.path.isdir(d):
            return d
    return None


def qmp_quit(sock_path):
    try:
        s = socket.socket(socket.AF_UNIX)
        s.connect(sock_path)
        time.sleep(.2)
        s.recv(65536)
        s.sendall(b'{"execute":"qmp_capabilities"}\n')
        time.sleep(.2)
        s.recv(65536)
        s.sendall(b'{"execute":"quit"}\n')
        s.close()
    except OSError:
        pass


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--emu-dir", default=DEFAULT_EMU_DIR)
    ap.add_argument("--disk", help="installed Mac OS 9 raw disk (default EMU_DIR/os9.raw)")
    ap.add_argument("--app", default=DEFAULT_APP)
    ap.add_argument("--qemu", default=shutil.which("qemu-system-ppc") or "qemu-system-ppc")
    ap.add_argument("--bios-dir")
    ap.add_argument("--boot-timeout", type=int, default=100,
                    help="seconds to let the VM boot and run Startup Items "
                         "(DHCP networking needs a longer wait)")
    args = ap.parse_args()

    if not shutil.which("hdiutil") or not shutil.which("macbinary"):
        raise SystemExit("run_os9_tests.py currently requires macOS (hdiutil and macbinary)")

    emu_dir = os.path.abspath(args.emu_dir)
    disk = os.path.abspath(args.disk or os.path.join(emu_dir, "os9.raw"))
    app = os.path.abspath(args.app)
    qmp_sock = os.path.join(emu_dir, "test-qmp.sock")
    if not os.path.exists(disk):
        raise SystemExit(f"OS disk not found: {disk}")
    if not os.path.exists(app):
        raise SystemExit(f"test app not found: {app} (build GUSITests first)")

    inject_app(disk, app)
    try:
        os.unlink(qmp_sock)
    except FileNotFoundError:
        pass
    qargs = [
        args.qemu, "-boot", "c", "-M", "mac99,via=pmu",
        "-m", "512", "-cpu", "g3",
        "-prom-env", "auto-boot?=true",
        "-drive", f"file={disk},format=raw,if=ide,index=0,media=disk,cache=writethrough",
        "-display", "none",
        "-qmp", f"unix:{qmp_sock},server=on,wait=off",
        "-netdev", "user,id=net0", "-device", "sungem,netdev=net0",
        "-audiodev", "none,id=snd0",
    ]
    bios = find_bios_dir(args.qemu, args.bios_dir)
    if bios:
        qargs[1:1] = ["-L", bios]
    print(f"Booting Mac OS 9 and running GUSITests (waiting {args.boot_timeout}s)...")
    echo = EchoServers(34567)
    echo.__enter__()
    proc = subprocess.Popen(qargs, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)
    try:
        deadline = time.time() + args.boot_timeout
        q = None
        while time.time() < deadline:
            if proc.poll() is not None:
                raise RuntimeError("QEMU exited early: " + (proc.stdout.read() or ""))
            if q is None and os.path.exists(qmp_sock):
                time.sleep(.3)
                try:
                    q = socket.socket(socket.AF_UNIX)
                    q.connect(qmp_sock)
                    time.sleep(.2)
                    q.recv(65536)
                    q.sendall(b'{"execute":"qmp_capabilities"}\n')
                    time.sleep(.2)
                    q.recv(65536)
                except OSError:
                    q = None
            if q is not None:
                # Dismiss the "computer did not shut down properly" Disk First Aid
                # dialog if present; Return activates its default Done button.
                q.sendall((json.dumps({"execute": "human-monitor-command",
                    "arguments": {"command-line": "sendkey ret"}}) + "\n").encode())
                try:
                    q.recv(65536)
                except OSError:
                    pass
            time.sleep(2)
        if q is not None:
            try:
                q.sendall(b'{"execute":"quit"}\n')
                q.close()
            except OSError:
                pass
        else:
            qmp_quit(qmp_sock)
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
    finally:
        qmp_quit(qmp_sock)
        echo.__exit__(None, None, None)
        print(f"Echo server hits: tcp={echo.tcp_hits} udp={echo.udp_hits}")
    result = read_results(disk)
    if not result:
        raise RuntimeError("no results.txt produced by GUSITests")
    print(result.strip())
    summary = [l for l in result.splitlines() if l.startswith("SUMMARY")]
    if not summary:
        raise RuntimeError("no SUMMARY line in results")
    parts = dict(p.split("=") for p in summary[-1].split()[1:])
    return 0 if parts.get("fail") == "0" else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (RuntimeError, SystemExit) as exc:
        if isinstance(exc, SystemExit):
            raise
        print("run_os9_tests:", exc, file=sys.stderr)
        sys.exit(2)
