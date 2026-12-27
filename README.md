# YotasaweSniffer

A minimalist, battery-efficient handheld direction-finding receiver for locating aircraft emergency
beacons (ELT) on **121.500 MHz** (real) and **121.375 MHz** (exercise), for French SATER
(search and rescue) exercises and real searches. Target: a batch of 10 to 15 units on a small budget.

**Status: design proposal. Nothing has been bench-tested and no hardware exists yet.**
Battery life and bearing accuracy are goals, not measured results.

This is an independent implementation inspired by the concept of the VK3YNG Foxhunt Sniffer (auto-ranging RSSI,
range display, pitch tone). It uses none of that product's firmware, PCB layout or text, and does not use its name (name question pending: the project name contains "Sniffer", see owner decision 13 in [`docs/reassessment.md`](docs/reassessment.md#decisions-that-are-the-owners)). The public MK4
manual (V4.2, page 17, cited in [`docs/research/01-reference-design.md`](docs/research/01-reference-design.md) as S3)
was read, and the starting 3-element Yagi dimensions are taken from it. This is not a clean-room design.

## Where to start
- [`docs/reassessment.md`](docs/reassessment.md): the design reassessment of 2026-12-13 (read this first). It holds the final design, the claims the reviewer refuted, what is not verified, and the [open decisions that are the owner's](docs/reassessment.md#decisions-that-are-the-owners) (cells, 24 h target, minimum temperature, case, IP target, purchase, MCU, speaker, bearing-accuracy criterion, programming path, R3m, LNA footprint, README wording and RED/CE).
- [`docs/architecture.md`](docs/architecture.md): decisions, risks, next steps.
- [`docs/research/`](docs/research): reference design, signal and RF, components and BOM, firmware and UX.
- [`docs/block-schematic.svg`](docs/block-schematic.svg): block-level schematic (architecture, not a netlist).
- [`docs/pcb-sketch.svg`](docs/pcb-sketch.svg): conceptual placement sketch for 2 x AA (not a layout).
- [`docs/esp32c6-evaluation.md`](docs/esp32c6-evaluation.md): lifecycle, stock, ADC and radio findings for the ESP32-C6.
- [`docs/usb-port.md`](docs/usb-port.md): the USB port for loading and flashing firmware.
- [`docs/battery-liion.md`](docs/battery-liion.md): the Li-ion cell, holder and converter on one cell.
- [`docs/parts-lifecycle.md`](docs/parts-lifecycle.md): lifecycle audit, partial: 77 of the 101 parts extracted from the docs were checked (24 were rejected by the design; passives, connectors and generic lines are not covered). Statuses and stock are snapshots, mostly second-hand from DigiKey; see [`docs/reassessment.md`](docs/reassessment.md) for the 42 parts proposed since and what could not be read.
- [`docs/collaborator-superhet-evaluation.md`](docs/collaborator-superhet-evaluation.md): evaluation of a collaborator's discrete superhet proposal.
- [`docs/three-cell-evaluation.md`](docs/three-cell-evaluation.md): 3 x AA versus 2 x AA, and the decisions it needs.
- [`docs/bench-plan.md`](docs/bench-plan.md): the measurements that turn this proposal into verified numbers.
- [`docs/power-budget.md`](docs/power-budget.md) and `tools/power_budget.py`: battery-life model with every assumption tagged.
- [`firmware/`](firmware): portable core logic with host tests (`make -C firmware test`).

## Licence
MIT, see [`LICENSE`](LICENSE).
