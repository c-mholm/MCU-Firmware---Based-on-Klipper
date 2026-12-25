# Cartographer firmware, `trident-touch` branch

[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](COPYING)
![Status: experimental](https://img.shields.io/badge/status-experimental-orange)
![Based on 6.2.0](https://img.shields.io/badge/based%20on-6.2.0-lightgrey)
![Probe: Cartographer V4](https://img.shields.io/badge/probe-Cartographer%20V4-lightgrey)

> [!WARNING]
> **Experimental, unofficial fork. Not supported by Cartographer3D.**
> Tested on one printer only: a Voron Trident with a **Cartographer V4 on CAN (1 Mbit)**.
> So far: about 400 touches, one bed calibration and two single-layer test prints. No long prints yet.
> The V3 and USB builds have not been tested. A probe firmware fault can drive the nozzle into the bed.
> Use it at your own risk, and keep a hand on the power switch for the first touches.

**Use it only together with the matching plugin: [cartographer3d-plugin, `trident-touch`](https://github.com/c-mholm/cartographer3d-plugin/tree/trident-touch).**

Based on [Cartographer3D/MCU-Firmware---Based-on-Klipper](https://github.com/Cartographer3D/MCU-Firmware---Based-on-Klipper)
and the adaptive touch detector from [Jacob10383's `feat/touch-v2`](https://github.com/Jacob10383/MCU-Firmware---Based-on-Klipper) branch, which does the actual detection work.

Added here:

- A time limit for every touch, independent of the detector. The move is stopped if no contact is found in time.
- A fault when the detector is blind (too much noise) or has lost track of the signal, instead of silently continuing.
- A new home command is refused while one is already running.

Host tests for the guard: `test/touch_guard/run.sh`.

Works with [klipper-mesh-correction](https://github.com/c-mholm/klipper-mesh-correction), which uses Touch to correct the scan mesh. It is optional and also works with the official firmware.

The changes in this fork were written with Claude (Anthropic) and safety-reviewed by OpenAI Codex (gpt-6.3-astra).

License: GPL-3.0, see [COPYING](COPYING). The original Klipper README follows.

---

Welcome to the Klipper project!

[![Klipper](docs/img/klipper-logo-small.png)](https://www.klipper3d.org/)

https://www.klipper3d.org/

The Klipper firmware controls 3d-Printers. It combines the power of a
general purpose computer with one or more micro-controllers. See the
[features document](https://www.klipper3d.org/Features.html) for more
information on why you should use the Klipper software.

Start by [installing Klipper software](https://www.klipper3d.org/Installation.html).

Klipper software is Free Software. See the [license](COPYING) or read
the [documentation](https://www.klipper3d.org/Overview.html). We
depend on the generous support from our
[sponsors](https://www.klipper3d.org/Sponsors.html).
