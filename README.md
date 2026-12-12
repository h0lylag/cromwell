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
