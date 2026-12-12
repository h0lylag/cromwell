cromwell
========

| Build Status                                                                                                                     | Download                                                      |
| -------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------- |
| [![Build Status](https://api.travis-ci.org/XboxDev/cromwell.svg?branch=master)](https://travis-ci.org/XboxDev/cromwell/branches) | [Latest](https://github.com/XboxDev/cromwell/releases/latest) |

**Cromwell** is a free, legal BIOS replacement for the original Xbox. It is
capable of loading Linux from the Xbox's Hard Disk, and CD-ROM. It is not able
to load original Xbox games, neither originals nor copies.

It can be installed and used in one of two ways:

* Flashed to a modchip: If selected, it will let you boot Linux. If not
  selected, it will load the original MS BIOS, so no functionality is lost.
* Flashed to the TSOP: this replaces the MS BIOS stored on the Xbox, and makes
  it impossible to play games (whether original or not).

The advantage of the second method is that it makes it possible to dedicate the
whole hard disk to Xbox-Linux.

**Xromwell** is a very similar program, built from the same source code.
However, instead of being a BIOS, it is an XBE (Xbox Executable), meaning that
it can be launched like other XBEs. It is not signed with the MS key, which
means you will need either a modchip with a BIOS that allows you to run unsigned
XBEs, or a softmod exploit, such as the UDE.

Cromwell/Xromwell also has a number of other functions, such as locking and
unlocking hard disks, and selecting video modes (PAL/NTSC switching).

## Xbox Linux fork

Develop on `xbox-linux`. This branch builds on Paul Demers' Linux 6.x
handoff, FATX loader and autoboot work. It resets the CRTC interlace
state for progressive scanout when Xromwell starts from the dashboard.
The upstream build links above describe XboxDev releases.

From a sibling xbox-linux checkout, run these commands in its Nix shell.

```sh
XBOX_CROMWELL_TREE="$PWD/../cromwell" scripts/xemu-smoke.sh
XBOX_CROMWELL_TREE="$PWD/../cromwell" scripts/console-package.sh --distro
```

The first command tests CD autoboot. The second stages the FATX XBE
locally. Dashboard handoff needs a separate console test.

### Linux boot entries

CD, FATX and native disk boots require a high-loaded bzImage with Linux
boot protocol **2.10 or newer**. This is the first protocol with
`pref_address` and `init_size`. Older Linux headers are rejected before
relocation. Raw ELF images still use Etherboot.

Run the header checks from the Cromwell checkout. The test also accepts
paths to built bzImages as arguments.

```sh
cc -std=c99 -Wall -Wextra -o /tmp/cromwell-linux-header tests/linux-header.c
/tmp/cromwell-linux-header
```

The heap spans 22 MiB up to the 32 MiB staging address. The first
16 KiB block holds the allocation table, leaving 639 usable blocks.
The host test exercises the same allocation and free routines without
the firmware's interrupt handling.

```sh
cc -std=c99 -Wall -Wextra -O2 -o /tmp/cromwell-heap tests/heap.c
/tmp/cromwell-heap
```

The kernel is staged in the 32–56 MiB initrd window and relocated
before the initrd is read. The kernel file limit is 15 MiB and the
initrd limit is 24 MiB.

Linux entries default to UDMA2 (33 MB/s). On a verified 80-conductor
cable, an experimental `hddudma 4` or `hddudma 5` line in the selected
linuxboot.cfg entry requests UDMA/66 or UDMA/100 for the primary hard
disk. It is a separate directive from `append`. The DVD stays capped
at UDMA2. Unsupported requests fall back to the default ceiling.
Test with a RAM root and the disk unmounted before relying on faster
timings. Prior Linux-only read tests do not validate firmware handoff
or writes. Keep an entry without the override for recovery.

On the Focus test console with an upgraded cable, cold boot at UDMA/100
caused repeated 128 KiB READ DMA timeouts until Linux fell back to
UDMA/66. Avoid mode 5 on that system. UDMA/66 sustained 53–55 MiB/s
in RAM-root tests (xbox-linux console run 22).
A dashboard cold boot with the writable distro root also passed at
UDMA/66, with two 128 MiB reads at 53.8 MiB/s (run 23).
