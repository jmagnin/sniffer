# YotasaweSniffer

A minimalist, battery-efficient handheld direction-finding receiver for locating aircraft emergency
beacons (ELT) on **121.500 MHz** (real) and **121.375 MHz** (exercise), for French SATER
(search and rescue) exercises and real searches. Target: a batch of 10 to 15 units on a small budget.

**Status: design proposal. Nothing has been bench-tested and no hardware exists yet.**
Battery life and bearing accuracy are goals, not measured results.

This is a clean-room design inspired by the concept of the VK3YNG Foxhunt Sniffer (auto-ranging RSSI,
range display, pitch tone). It uses none of that product's firmware, PCB layout, text or name.

## Where to start
- [`docs/architecture.md`](docs/architecture.md): decisions, risks, next steps.
- [`docs/research/`](docs/research): reference design, signal and RF, components and BOM, firmware and UX.
- [`docs/pcb-sketch.svg`](docs/pcb-sketch.svg): conceptual placement sketch (not a layout; still shows the older 18650 battery, to be redrawn for 2 x AA/AAA).
- [`firmware/`](firmware): portable core logic with host tests (`make -C firmware test`).

## Licence
MIT, see [`LICENSE`](LICENSE).
