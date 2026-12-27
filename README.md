# YotasaweSniffer

A minimalist handheld direction-finding receiver for locating aircraft emergency beacons (ELT) on **121.500 MHz** (real) and **121.375 MHz** (exercise), for French SATER (search and rescue) exercises and real searches. Target: a batch of 10 to 15 units, about 4-5 h of consecutive use per charge.

**Status: design proposal. Nothing has been bench-tested and no complete unit exists yet.** A bring-up firmware builds and runs on a dev board; the receiver, battery life and bearing accuracy are not measured.

An independent implementation of the concept of the VK3YNG Foxhunt Sniffer (auto-ranging RSSI, range indication, pitch tone). Its public manual was read and the starting antenna dimensions are cited from it; none of its firmware, PCB layout or text is used. Whether the name is too close to the original product name is an open question.

## Where to start
- [`docs/architecture.md`](docs/architecture.md): the design, risks, open decisions and next steps.
- [`docs/bom.md`](docs/bom.md): parts with lifecycle status, stock and lead time.
- [`docs/receiver.md`](docs/receiver.md), [`docs/firmware-ux.md`](docs/firmware-ux.md), [`docs/power-budget.md`](docs/power-budget.md), [`docs/battery-liion.md`](docs/battery-liion.md), [`docs/usb-port.md`](docs/usb-port.md), [`docs/esp32c6-evaluation.md`](docs/esp32c6-evaluation.md), [`docs/dev-board-waveshare-esp32-c6-lcd-1.3.md`](docs/dev-board-waveshare-esp32-c6-lcd-1.3.md).
- [`docs/bench-plan.md`](docs/bench-plan.md): the measurements that turn this proposal into verified numbers.
- [`docs/block-schematic.svg`](docs/block-schematic.svg) and [`docs/pcb-sketch.svg`](docs/pcb-sketch.svg): architecture diagram (not a netlist) and placement sketch (not a layout).
- [`firmware/`](firmware): portable core logic with host tests (`make -C firmware test`) and an ESP-IDF bring-up project for the ESP32-C6.
- [`CHANGELOG.md`](CHANGELOG.md): decisions that replaced earlier ones.

## Licence
MIT, see [`LICENSE`](LICENSE).
