# GUSI 2 — Retro68 port

**This is a modified version of GUSI 2, not the original GUSI 2 distribution.**
Retro68/classic-PowerPC (Mac OS 9, CFM) build of GUSI 2 (Grand Unified Socket
Interface), a POSIX/BSD sockets/pthreads compatibility library originally
written by Matthias Neeracher.

Original GUSI 2 Copyright (C) 1992-2001 Matthias Neeracher.
Retro68 port modifications Copyright (C) 2026 Ivan Holmes.
Licensed under the GUSI User License; see [LICENSE](LICENSE) and
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The original `README` (upstream release notes and license) is preserved for
reference.

## History

Upstream CVS history, branches (`master`, `CARBON-BRANCH`, etc.) and release
tags are preserved in this repository. The `main` branch adds the Retro68 port
on top of the `CARBON-BRANCH` snapshot.

## Build

Requires a Retro68 PowerPC classic toolchain (`retroppc.toolchain.cmake`) and
`notangle` from noweb (used to generate C++ sources and headers from the `.nw`
literate sources, as in the original build):

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=../os9uac/Retro68-build/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake
cmake --build build
```

Outputs:

- `build/libGUSI.a` — GUSI core library (POSIX, pthreads, Open Transport, MacTCP, PPC sockets)
- `build/GUSISmoke.bin` / `.dsk` / `.APPL` — minimal example app that configures GUSI, prints via newlib stdio, writes via GUSI fd 1, and opens a socket

Use it from CMake with `add_subdirectory` and link `GUSI`; the target
propagates the Retro68 libraries GUSI needs (`OpenTransportAppPPC`,
`OpenTransportLib`, `OpenTptInetPPC`, `OpenTptInternetLib`, `ThreadsLib`,
`InterfaceLib`). For manual links, those same libraries must come after `libGUSI.a`.
Turn off the example with `-DGUSI_BUILD_EXAMPLES=OFF`.

Client code defines `GUSI_SOURCE` before including GUSI headers and provides the
usual config hooks (`GUSISetupConfig`, `GUSISetupFactories`, `GUSISetupDevices`)
with C linkage. See `Examples/smoke.cp`.

## Configurator CLI

The original Classic Mac GUSI Configurator can be replaced by the
cross-platform Python 3 script `tools/gusiconfig.py` (standard library only). It
reads and writes the same `BEGIN/END GUSI CONFIGURATION` section and produces
byte-compatible output with the old Configurator.

```sh
# Edit an existing source file in place:
python3 tools/gusiconfig.py myconfig.cpp --sockets OTInet,OTTcp --devices Null

# Generate a standalone config file from scratch:
python3 tools/gusiconfig.py GUSIConfig.cpp \
    --sockets OTInet --devices Null --flags AutoSpin=false,SigPipe=true \
    --suffix txt:TEXT:ttxt

# Inspect an existing file, or list available options:
python3 tools/gusiconfig.py myconfig.cpp --show
python3 tools/gusiconfig.py --list-options
```

If no file is supplied, the generated section is printed to stdout. With a
file it updates the file in place (or writes to `-o FILE`); existing header and
footer text and line endings are preserved. Tests: `python3 tools/test_gusiconfig.py`.

## Automated tests

There are two test suites:

```sh
# Host-side test for the GUSI configurator CLI:
python3 tools/test_gusiconfig.py

# Full runtime suite in Mac OS 9 under QEMU (macOS host):
cmake --build build --target GUSITests
python3 tools/run_os9_tests.py
```

`tests/GUSITests.cp` builds to `build/GUSITests.bin` and exercises console
output, POSIX file I/O, newlib stdio files, mkdir/rmdir, pipes/select, timers,
pthreads/mutex, socket creation, DNS (`localhost` and an external name), TCP
and UDP echo, and errno.

`tools/run_os9_tests.py` uses the stock `qemu-system-ppc` mac99 machine with an
installed Mac OS 9 raw disk image (default `../os9emu/os9.raw`, override with
`--emu-dir` or `--disk`). It injects `GUSITests` into
`:System Folder:Startup Items` using `hdiutil`/`macbinary`, starts TCP and UDP
echo servers on host port 34567, boots the VM with QEMU user networking, and
dismisses the Disk First Aid warning if present. The tests reach the host at
`10.0.2.2` and write `results.txt`, which the runner reads back. The guest's
TCP/IP control panel must be configured (DHCP is fine); the first boot with
networking can take longer than a local-only boot, so the default wait is 100
seconds. The emulator disk is not part of this repository.

## Runtime plumbing

- **Console device:** `src/GUSIRetro68.cp` registers a RetroConsole-backed device
  for `dev:console`, `dev:stdin`, `dev:stdout` and `dev:stderr`. GUSI descriptors
  0/1/2 are installed as this console by default, so `read(0)`, `write(1)` and
  `write(2)` work through GUSI and appear in the Retro68 console window.
- **newlib stdio:** the same file implements the newlib syscall layer
  (`_open_r`, `_read_r`, `_write_r`, `_close_r`, `_stat_r`, `_fstat_r`,
  `_lseek_r`, `_isatty_r`, `_fcntl_r`, etc.) on top of GUSI descriptors. `printf`,
  `fopen`/`fread`/`fwrite`, `stat`, directory and file operations therefore flow
  through GUSI (including its devices and sockets), with newlib open flags
  translated to GUSI flags. Console I/O uses RetroConsole's `_consolewrite` /
  `_consoleread` hooks, so stdio and GUSI fd 0-2 share the same console window.
- **Diagnostics:** `GUSIDiag` formats `GUSI_LOG`/`GUSI_ASSERT_CLIENT`/`dfprintf`
  output and writes it to RetroConsole (or to a file when `GUSI_diag_log` is set).
  DCon sockets remain available with working output.
- **MacTCP DNS:** MacTCP name lookups delegate to the Open Transport resolver
  (`GUSIOTNetDB`), so `gethostbyname`/`gethostbyaddr` work in both MacTCP and
  Open Transport configurations on Mac OS 9.

## Port notes

- The `.nw` noweb sources remain the source of truth; CMake runs `notangle` to
  generate `src/*.cp` and headers into `build/generated/`.
- Header shims let GUSI's BSD headers coexist with Retro68 newlib:
  `sys/types.h`, `sys/time.h`, `sys/cdefs.h`, `inttypes.h` and `machine/endian.h`
  delegate to newlib where needed; `errno.h` uses a GUSI `int errno`; `sigset_t`
  matches newlib's `unsigned long`.
- Compiler fixes: enabled `std::` using-declarations for GCC, moved the
  `GUSISpecificData::get()` template definition into the header, fixed nested
  class access, added namespace-scope declarations for Pascal callbacks, used
  `this->addr` in Open Transport template members, fixed `OTByteCount`/size_t
  mismatches and const string-literal conversions, and replaced `PLstrrchr`/
  `PLstrcpy` with inline equivalents (Retro68 has no separate PLStringFuncs lib).
- Not ported: the Metrowerks MSL and MPW stdio adapters and SFIO hookup (Retro68
  newlib replaces them), and the SIOUX/SIOW console devices (RetroConsole
  replaces them).
