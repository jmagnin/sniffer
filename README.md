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
- [`docs/block-schematic.svg`](docs/block-schematic.svg): block-level schematic (architecture, not a netlist).
- [`docs/pcb-sketch.svg`](docs/pcb-sketch.svg): conceptual placement sketch for 2 x AA (not a layout).
- [`docs/parts-lifecycle.md`](docs/parts-lifecycle.md): lifecycle audit of the parts the BOM recommends.
- [`docs/collaborator-superhet-evaluation.md`](docs/collaborator-superhet-evaluation.md): evaluation of a collaborator's discrete superhet proposal.
- [`docs/three-cell-evaluation.md`](docs/three-cell-evaluation.md): 3 x AA versus 2 x AA, and the decisions it needs.
- [`docs/bench-plan.md`](docs/bench-plan.md): the measurements that turn this proposal into verified numbers.
- [`docs/power-budget.md`](docs/power-budget.md) and `tools/power_budget.py`: battery-life model with every assumption tagged.
- [`firmware/`](firmware): portable core logic with host tests (`make -C firmware test`).

## Licence
MIT, see [`LICENSE`](LICENSE).
