# 02 - Signal and RF architecture (121.500 / 121.375 MHz AM, receive only)

> **Lifecycle note (added after the audit in `../parts-lifecycle.md`):** the SN74CBT3253 named below is obsolete (family NRND). NXP SA615, SA605 and SA612 are discontinued.
> The audit proposed the SN74CB3Q3253 (active, 2.3-3.6 V) as the R2 mixer replacement. Specs quoted below for the CBT3253 do not carry over.
>
> **Superseded by `../reassessment.md` (2026-12-13, nothing bench-measured):** R2 (this document's G1, the SN74CB3Q3253 low-IF chain) is **dropped**, not provisional:
> S-to-A propagation delay 1.5-6.7 ns against a 4.1 ns half-period at 121 MHz, and about 28 mA of control-input current (0.23 mA/MHz x 121.5 MHz, extrapolation `[CALC]`).
> Topology A (SA615/SA605/SA612/AK2365A superhet) is **dropped** (see 4 and 7). The primary receiver is R1 (ADE-1L+ down-converter, fixed 100 MHz LO, Si4732); R3m (Si5351 supradyne, paper design only) is the fallback.
> The G1 and A text below is kept as the evidence trail, marked superseded where it matters. Status, stock and lead-time figures in the reassessment are DigiKey (and some TME) snapshots read on 2026-12-13, many second-hand.


Revision 3 (2026-12-13). Scope: two AM channels, 121.500 MHz (real ELT) and 121.375 MHz
(exercise beacons; user: "same signal as a real ELT"; the frequency is stated by the owner, no published source), 125 kHz apart.
406 and 243 MHz are out and no longer influence any ranking. Parts may come from China
(LCSC, JLCPCB, AliExpress).

## 0. Evidence legend (used on every number)

| Tag | Meaning |
|---|---|
| `[DS]` | Read in a datasheet/standard I downloaded this session (URL given) |
| `[MAN]` | Read in the VK3YNG MK4 manual V4.2: http://www.foxhunt.com.au/2m_sniffer/manual_V4_2.pdf |
| `[LIB]` | JLCPCB/LCSC parts-library API snapshot, 2026-12-13, USD at 1 / 10 pcs. Listings of one part differ a lot |
| `[SEC]` | Secondary source only (Wikipedia etc.) |
| `[CALC]` | My arithmetic or design reasoning; assumptions stated; untested |
| `[UNV]` | Not verified. Includes everything from memory |

Mouser, TME, DigiKey and Octopart blocked this document's automated reads, so EU stock/prices were not checked here. DigiKey (and some TME) pages were read later, on 2026-12-13, by the reassessment; those figures are quoted second-hand via `../reassessment.md`.
Context: `01-reference-design.md` (VK3YNG sniffer: dual-conversion superhet, 45.1 MHz first IF in
V4.1/4.2, 16 kHz channel filter, IF-chip log RSSI, 9 attenuator steps of ~15 dB = ~135 dB).

---------------------------------------------------------------------------------------

## 1. Requirements, in the order the team lead set them

| Id | Requirement | How I test candidates |
|---|---|---|
| Q1 | **AM audio** so an operator hears the sweep and recognises an ELT by ear | True AM demod, or a credible way to rebuild the envelope as sound |
| Q2 | **~100 dB total RSSI range** (see 3) via attenuator + detector | Detector window per range at least 35 dB (bench A1 in `../bench-plan.md`; 30 dB is the derivation in 3), plus 15 dB attenuator steps |
| Q3 | Per-channel retune (125 kHz) and settle time | Time and parts needed to switch channel |
| Q4 | Low current | mA at the receiver block, datasheet where possible |
| Q5 | China-sourcing risk | Stock in LCSC, counterfeit exposure, marketplace-only parts |
| Q6 | Hand-solderable, 10-15 units | package, parts count |

## 2. Signal facts that matter

- 121.5 MHz homer, AM, swept audio 1600 -> 300 Hz, 2-4 sweeps/s, 25-100 mW class, carrier
  121.5 MHz +-6 kHz `[SEC]` https://en.wikipedia.org/wiki/Emergency_locator_transmitter .
  Primary sources: FAA TSO-C91a only fixes carrier purity (>= 30% of energy within +-30 Hz over the sweep)
  and defers to RTCA DO-183 `[DS]` https://web.archive.org/web/20080704061123if_/http://www.airweb.faa.gov/Regulatory_and_Guidance_Library/rgTSO.nsf/0/e2b1e589c98200f886256dc900695b8c/$FILE/C91a.pdf ;
  47 CFR 87.199 requires a 121.500 MHz continuous homer on 406 ELTs, waveform per RTCA DO-204
  https://www.ecfr.gov/current/title-47/part-87/section-87.199 (read via a summariser).
  Modulation depth, duty cycle, exact sweep, tolerance: `[UNV]` (DO-183/DO-204/ED-62A paywalled).
- Why 406 is out, one line: a 406 MHz ELT sends a ~0.5 s burst about every 50 s (C/S T.001 Issue 4 Rev 9
  section 2.2 `[DS]` https://www.cospas-sarsat.int/images/stories/SystemDocs/Current/T001-MAR-25-2022.pdf), too sparse for
  RSSI homing; the continuous 121.5 MHz homer is the terminal signal. Satellite processing of 121.5 MHz ended on
  1 Feb 2009 but homers are unaffected `[DS]`
  https://web.archive.org/web/20101121070529/http://www.cospas-sarsat.org/index.php?option=com_content&view=article&id=165&catid=29&lang=en
- French SATER: ADRASEC amateurs do beacon radiogoniometry `[SEC]` https://fr.wikipedia.org/wiki/Plan_SATER ;
  actual kit used by ground teams `[UNV]`.
- Channel plan: 125 kHz spacing; a 12-16 kHz channel filter rejects the other channel easily; ELT +-6 kHz `[SEC]`
  plus LO error means a **6 kHz** filter can clip a legitimate carrier; the sniffer uses 16 kHz `[MAN p.18]`.
  LO error at the real LO frequencies `[CALC]` (the earlier "25 ppm of 110 MHz" was not an LO in either design):
  R1 LO 100 MHz: 25 ppm = +-2.5 kHz; the chosen SiT8008 is +-20 ppm = +-2.0 kHz (`../reassessment.md`); the per-unit offset is to be calibrated once and stored in firmware.
  R3m LO 142.9 / 142.775 MHz: 25 ppm would be +-3.6 kHz (the Si5351 reference-crystal tolerance is not given in `../reassessment.md`; 25 ppm is only the figure used in this document). R2 (dropped) LO 121.49 MHz: 25 ppm = +-3.0 kHz.
  Mitigation in R1: Si4732 AFC (see 4.3).

## 3. How much RSSI range is really needed [CALC unless tagged]

FSPL(dB) = 20log10(d_km) + 20log10(121.5) + 32.44 = 20log10(d_km) + 74.1 (standard formula).
Assumed homer EIRP +14 dBm (25 mW ideal) to -6 dBm (antenna loss: my assumption).

| Distance | FSPL | Level at antenna |
|---|---|---|
| 10 km LOS | 94 dB | -80 .. -100 dBm (terrain adds 20-40 dB) |
| 1 km | 74 dB | -60 .. -80 dBm |
| 3 m | 24 dB | -10 .. -30 dBm |

So ~-120 dBm .. -10 dBm = ~110 dB. The sniffer states "better than -120 dBm" sensitivity and 9 x ~15 dB steps
(~135 dB) `[MAN p.3, p.18]`.

**Key reasoning for Q2:** with auto-ranging (insert one 15 dB step when the detector tops out, remove it with a
delay), the detector does not need 100 dB. It needs a window W per range with hysteresis: W >= 2 x 15 = 30 dB.
Total range = W + N x 15 dB: W = 30 dB and N = 5 steps gives 105 dB. So a candidate passes Q2 if its RSSI is
trustworthy over at least 35 dB (`../bench-plan.md` A1 states 35 dB as the single pass value; 30 dB above is only the derivation), not if it spans 100 dB by itself.
With the 6 attenuator settings of `04-firmware-ux.md` (0 to 75 dB, i.e. 5 insertable 15 dB steps) plus a 35 dB window, the coverage is about 110 dB `[CALC]` (75 + 35). Attenuator parts: HMC472ALP4E (6-bit, 0.5 dB steps)
`[LIB]` stock 215, $4.25/$3.60 (its datasheet was not read `[UNV]`); PIN-diode pairs (BAP64-xx, stock 2.4k-22k, ~$0.05 `[LIB]`).
Shielding is needed to reach 100+ dB: leakage, not the parts, limits it `[CALC]`.

---------------------------------------------------------------------------------------

## 4. Candidates scored against Q1-Q6

Legend: yes / partial / no. Current = receiver block only (no LNA/MCU/display/audio amp).

| # | Candidate | Q1 AM audio | Q2 RSSI window | Q3 retune | Q4 current | Q5 sourcing (China) | Q6 DIY |
|---|---|---|---|---|---|---|---|
| B (= **R1**, primary) | Down-converter (ADE-1L+, fixed 100 MHz LO, IF 21.5 / 21.375 MHz, see 4.3) + **Si4732** AM tuner (SW band) | **yes**, analog AM demod, audio out 60 mVrms `[DS]` (Si4730/31/34/35-D60 sheet; `../reassessment.md` quotes 300 mVrms from the same sheet: **unresolved**, not re-read in this pass, so neither value is to be relied on until the sheet is re-read) | 0-127 dBuV, 1 dB/step `[DS AN332]`; trustworthy window `[UNV]` (est. ~80 dB sens-to-overload `[CALC]`); AGC may flatten RSSI `[UNV]`; no published AM RSSI accuracy (`../reassessment.md`); bench plan reads the AGC index with a blocker present (see 4.3) | retune the chip by 125 kHz (1 kHz steps `[DS]`); LO fixed. `AM_TUNE_FREQ` is limited to 149-23000 kHz (AN332 as quoted in `../reassessment.md`, not re-read here), so the 21.5 MHz IF fits and a direct 121.5 MHz tune does not. Time: FM seek/tune <= 60 ms `[DS]`, AM figure not stated `[UNV]`; power-up 110 ms `[DS]` | AM analog mode ~15.3 mA typ is a **D60 sibling figure** (Si4730/31/34/35-D60 SSOP datasheet; the Si4732-A10 has only a 2021 data short, so its AM current is `[UNV]`; `../reassessment.md` and `tools/power_budget.py` use 15.4 mA for the same figure: **unresolved** 15.3 vs 15.4, not re-read in this pass; the battery numbers use 15.4 mA) | Si4732-A10-GSR stock 123, $2.72/$2.32 `[LIB]`: **ok but thin**, second listing stock 0. DigiKey 2026-12-13 (second-hand, via `../reassessment.md`): Si4732-A10-GS 522 in stock, 8 wk, $4.47 at 1; single-source. Fakes `[UNV]` | easy (SOIC-16) + VHF mixer stage |
| G1 (= R2, **DROPPED**, see 4.2) | **Discrete low-IF chain**: LNA + BPF + passive-switch mixer + Si5351 LO + 8-16 kHz active filter + log detector (AD8310) | **yes**, the log-detector output is the envelope, so the sweep is audible after AC coupling and amplification `[CALC]` | log amp "95 dB, -91..+4 dBV, 24 mV/dB" `[DS AD8310]`: passes even without attenuator for W | **reprogram Si5351** I2C. Output enable 10 us `[DS]`; PLL settle after new multiplier `[UNV]` (expect ~ms `[CALC]`) | Si5351 22 mA typ core with 3 outputs, +2.2 mA/extra output `[DS]` (single-output figure `[UNV]`); AD8310 8 mA typ `[DS]`; op-amps ~1 mA `[CALC]`; **total ~35-45 mA** `[CALC]` | `[LIB]` snapshot (LCSC/JLCPCB listings, not a stock guarantee): Si5351A-B-GTR stock 9302 $1.19; AD8310ARMZ-REEL7 stock 3298 $10.34/$9.13; SN74CBT3253PWR (obsolete part, replaced by SN74CB3Q3253PWR: DigiKey 2026-12-13 1,390 in stock, 26 wk, $0.78 at 1 / $0.56 at 10, second-hand) was stock 954 $0.91/$0.75; TLV9062IDR stock 169k $0.11; SPF5043Z stock 5503 $3.44/$3.05. DigiKey 2026-12-13 (second-hand, `../reassessment.md`): Si5351A-B-GTR 0 in stock (2,500 expected 22-Dec-2026), AD8310ARMZ-REEL7 0 in stock (1,000 expected 21-Jan-2027). **Counterfeit exposure: Si5351 clones, AD8310 relabels `[UNV]`** | medium: analog design (LO leak, image, filter); not in the sniffer manual |
| A (**DROPPED**) | Superhet with log-RSSI IF chip (NXP SA615/SA605, AKM AK2365A) + Si5351 | partial: AM via RSSI/limiter envelope; quadrature detector is FM `[DS SA615]` | SA615: log RSSI "in excess of 90 dB" `[DS]` | reprogram Si5351 | SA615 5.7 mA typ at 6 V `[DS]` + Si5351 22 mA `[DS]` | **SA615 stock 0** ($2.85-9.40), SA605D stock 0..3, AK2365A stock 0 $7.11 `[LIB]`; NE/SA612 stock 0 `[LIB]`; 10.7 MHz filters stock 0 `[LIB]`; 45 MHz crystal filter not found `[LIB]`. Single-source/marketplace dependent. **Dropped** (`../reassessment.md`): SA615/SA605/SA612 are discontinued, and AK2365A is an FM IF detector that needs a first IF at LO +-0.45 MHz, so it is not a drop-in for this chain | hard: dual conversion + filters |
| E | **Si4464** transceiver used as RSSI receiver | **no true AM audio** (see 4.1) | 0.5 dB RSSI resolution `[DS]`; window `[UNV]` | retune; automatic RX hopping exists, time `[UNV]` | 10/13 mA RX `[DS]` | Si4464-B1B-FM stock 0, $11.90 `[LIB]`: **fails Q5** | easy (QFN-20 4x4) |
| D | BK4819 (UV-K5 chip) | AM used by community firmware, not in the V1.0 datasheet `[UNV]`; FM `[DS]` | 9-bit, 0.5 dB/step `[DS reg list]` | trivial | 42 mA RX typ `[DS]` | LCSC: stock 0, placeholder rows `[LIB]`: **fails Q5** | n/a |
| F | RTL-SDR (R820T2 24-1766 MHz `[DS-ish]` https://www.rtl-sdr.com/about-rtl-sdr/) + SBC | software | software | software | watts-class with SBC `[CALC]` | dongle `[UNV]` | bench reference only |

Rejected with evidence: Si473x as direct airband receiver (FM 64-108 MHz, AM 520-1710 kHz, SW 2.3-26.1 MHz) `[DS]`
https://www.skyworksinc.com/-/media/Skyworks/SL/documents/public/data-sheets/Si4730-31-34-35-D60.pdf ;
SA818/DRA818V (134-174 MHz FM) `[DS]` https://web.archive.org/web/2022if_/http://www.dorji.com/docs/data/DRA818V.pdf (SA818
sheet itself `[UNV]`); CC1101 387-464 MHz `[DS]`; Si4463/61/60 142-1050 MHz with sub-bands `[DS]`; MC3361 (stock 706,
$0.27 `[LIB]`) has no log RSSI `[UNV from memory]`; AD8307/AD8310 alone are log detectors, not receivers.

### 4.1 Si4464: what the lack of AM demod costs, plainly
- The chip offers (G)FSK/4(G)FSK/(G)MSK/OOK only `[DS]` https://web.archive.org/web/2023if_/https://www.silabs.com/documents/public/data-sheets/Si4464-63-61-60.pdf .
  There is no analog AM output, so **no audible tone from the chip itself**. Strictly, E fails Q1.
- The sweep is visible to the MCU only through RSSI. The datasheet does not support the claim "RSSI too slow
  to see 300-1600 Hz": the "current" RSSI can be read with GET_MODEM_STATUS, which sets CTS after 33 us plus 4-5 SPI
  bytes, and RSSI "may be defined to update every bit period" `[DS 5.2.4]`. A poll rate of several kHz therefore
  looks feasible. Unknowns that decide it: how often the RSSI value really refreshes at the data rate chosen,
  filter group delay, and noise on the 0.5 dB steps `[UNV]`. The latched/fast-response RSSI (once per packet) is too slow
  for this and must not be used.
- If polling works, firmware could synthesise a tone from the envelope (a "pitch follows RSSI" sound). That is a
  reconstructed sound, not the ELT's actual audio, and hearing a clean sweep depends on the poll rate and resolution `[CALC]`.
- Even then E fails Q5 (stock 0 at LCSC, $11.90) and 121.5 MHz sits just above the chip's 119 MHz band edge, where
  matching and sensitivity are not specified `[UNV]`. Verdict: out of the ranking.

### 4.2 Discrete option G1 (= R2), in more detail [CALC, untested] - DROPPED, kept as evidence trail
> **Superseded.** `../reassessment.md` drops R2. The SN74CB3Q3253 has a 1.5-6.7 ns S-to-A propagation delay against a 4.1 ns half-period at 121 MHz (the switch has to be toggled at the LO rate), and its control-input dynamic current is 0.23 mA/MHz, about 28 mA at 121.5 MHz by extrapolation (0.23 x 121.5 = 27.9 `[CALC]`). With the Si5351 LO only 10 kHz from the beacon channel in low-IF, R2 is dropped, not kept provisional.

Chain: BPF 121.5 MHz -> LNA (SPF5043Z, the same part as sniffer V4.2 `[01]`) -> passive switch mixer (SN74CBT3253PWR as
a switch, `[LIB]`; that part is obsolete and its SN74CB3Q3253 replacement fails as above) -> LO from Si5351 at 121.490 / 121.365 MHz (10 kHz offset) -> low-IF ~10 kHz -> op-amp band-pass
8-16 kHz (TLV9062) -> AD8310 log detector -> MCU ADC (RSSI) and AC-coupled tap -> audio amp (tone).
Why this shape: LCSC has **no stock** of NE/SA612 (SA612AD/01,118: stock 0, $1.94-2.26 `[LIB]`) nor of 10.7 MHz filters
(SFELF10M7, LT10.7MA5: stock 0 `[LIB]`); a low-IF design avoids both and has no image problem (the "image" is the
mirror 10 kHz on the other side of the LO).
Risks: LO leakage to the antenna at 121.490 MHz (10 kHz from the beacon channel: another team unit with a 16 kHz filter could hear it) - needs LNA
reverse isolation; passive-mixer noise figure and Si5351 phase noise decide the -120 dBm target; baseband DC/1/f; ~110 dB of
total gain control. The log detector compresses the AM tone but it stays audible `[CALC]`.
A conventional SA612 + 10.7/455 kHz superhet would be a second discrete option but is blocked by the stock above, and SA612 is discontinued (see the lifecycle note at the top).

### 4.3 R1 frequency plan, spur arithmetic and Si4732 mitigations [CALC unless tagged]
Low-side injection with a fixed 100 MHz LO (SiT8008 XO, +-20 ppm) into the ADE-1L+; the Si4732 then tunes the IF (`../reassessment.md`; nothing here is bench-measured).

| Channel | RF (MHz) | LO (MHz) | IF = RF - LO (MHz) | Image = LO - IF (MHz) |
|---|---|---|---|---|
| 121.500 (real ELT) | 121.500 | 100.000 | 21.500 | 78.500 |
| 121.375 (exercise) | 121.375 | 100.000 | 21.375 | 78.625 |

Mixer spurs of order m x m (m RF - m LO = IF) fall at RF = LO + IF/m:

| Product | RF for IF 21.5 (ch. 121.500) | RF for IF 21.375 (ch. 121.375) |
|---|---|---|
| 2x2 | 110.75 MHz | 110.6875 MHz |
| 3x3 | 107.17 MHz (100 + 7.1667) | 107.125 MHz |
| 4x4 | 105.4 MHz (100 + 5.375) | 105.34 MHz (100 + 5.34375) |

- The 2x2 spur lands inside the 108-112 MHz ILS localizer band `[SEC]` https://en.wikipedia.org/wiki/Instrument_landing_system . Whether 110.75 / 110.6875 MHz carries an ILS channel rests on that band edge plus the reassessment's memory of channel spacing: `[UNV]`, check an official ILS channel table.
  The 3x3 and 4x4 spurs sit near the FM broadcast band edge (`../reassessment.md`; band occupancy `[UNV]`).
- The ADE-1L+ datasheet figures (Level 3, +3 dBm LO) are the receiver track's read (minicircuits.com returned 403), and the 2x2 / 3x3 suppression at a 100 MHz LO is not in it (receiver track): `[UNV]`. Plan: an RF preselector of at least 3 poles, and a bench test with an ILS-frequency generator on the 2x2, 3x3 and 4x4 frequencies plus the 78.5 MHz image.
- A 3.3 V square-wave LO has strong 300 and 500 MHz harmonics that sit on mil UHF-air and other bands: resistive pad plus a fundamental band-pass (`../reassessment.md`).
- 21.5 MHz being in the 13 m broadcast band is a claim carried from the repo with no source: `[UNV]`. Measure IF feedthrough at 21.5 MHz.
- LO error: +-20 ppm of 100 MHz = +-2.0 kHz, stored as a per-unit offset in firmware (see 2).

Si4732 mitigations (AN332, Oct 2024, as quoted in the reassessment workflow's doc-fix list and `../reassessment.md`; AN332 not re-read here):
- `AM_TUNE_FREQ` is limited to 149-23000 kHz, so the IF must stay at or below 23 MHz. 21.5 / 21.375 MHz satisfies this; tuning 121.5 MHz directly cannot.
- AFC: the SW AFC properties 0x3104 / 0x3105 give pull-in 115 ppm and lock-in 85 ppm, about 2.5 kHz and 1.8 kHz at 21.5 MHz (115 ppm x 21.5 MHz = 2.47 kHz; 85 ppm = 1.83 kHz). `AM_CHANNEL_FILTER` offers 6/4/3/2/2.5/1.8/1 kHz, so 6 kHz is the widest filter.
  Compare the 2.5 kHz pull-in with ELT +-6 kHz `[SEC]` plus +-2 kHz LO error: the AFC range alone may not cover the sum. Whether it does is a bench item (AFC pull-in against +-6 kHz drift plus +-2 kHz LO error), not a conclusion.
- AGC: no AGC property is named in any source in this repo. The mitigation is measurement: a two-signal blocker test with the real ADE-1L+ front end, reading the AGC index and the RSSI window with the blocker present.
- The only Si4732-A10 document is a 2021 data short. AM current, sensitivity (25 uV), audio level and the 6 kHz filter are Si4730/31/34/35-D60 sibling figures. Fallback tuner: SI4735-D60-GU (24-SSOP, different pinout, needs a board respin).

R3m (paper fallback only, not for the batch board): ADE-1L+ with an Si5351A-B-GTR supradyne LO at 142.9 / 142.775 MHz (IF 21.4 MHz, divide-by-6, VCO 857.4 MHz), a 15 kHz crystal filter (ECS-96SMF21A15), a log detector (AD8310 or AD8307) and an IF amplifier with **no part selected**. Model output of `tools/power_budget.py` (2xAA alkaline, room temperature, normal audio, IF amplifier swept because no part is selected): 26.5 h at 5 mA and 22.2 h at 15 mA; the reassessment rounds this to 22-27 h. Not measured.

---------------------------------------------------------------------------------------

## 5. China sourcing and counterfeit risk, ranked

Snapshot `[LIB]` (USD at 1 / 10): Si4732-A10-GSR 123 pcs 2.72/2.32; Si5351A-B-GT 45 pcs 3.04/2.60 and -GTR 9302 pcs
1.19/1.04; SA615D/01,118 stock 0 8.55/7.39; AK2365A stock 0 7.11; AD8307ARZ-RL7 244 pcs 15.97/15.24; AD8310ARMZ-REEL7 3298 pcs
10.34/9.13; BK4819 stock 0; Si4464-B1B-FM stock 0 11.90; SPF5043Z 5503 pcs 3.44/3.05; HMC472ALP4E 215 pcs 4.25/3.60.

Risk order (best to worst), all counterfeit statements `[UNV]` (general knowledge, not read in a source):
1. B = R1 (Si4732, fixed 100 MHz SiT8008 XO, ADE-1L+; SPF5043Z is now an unpopulated-by-default footprint): in stock at the snapshot; clone/remark risk on Si4732 exists. Stock of the Si4732 is only 123 (`[LIB]`; 522 at DigiKey 2026-12-13, second-hand). Si5351 only matters for the R3m paper fallback.
2. G1 (R2, dropped): was in stock on `[LIB]`, but AD8310 and Si5351 are both attractive to relabellers; AD parts cost $9-10, so a very cheap AD8310 is a red flag. DigiKey showed Si5351A-B-GTR and AD8310ARMZ-REEL7 at 0 stock on 2026-12-13 (second-hand).
3. A (dropped; SA615/SA605/SA612 discontinued): the IF chip is not in LCSC stock, so you would buy from marketplaces or brokers: highest counterfeit exposure.
4. D, E: single-marketplace or zero-stock parts.
Rules: buy RF ICs from LCSC in-house stock or EU authorised distributors, not AliExpress; AliExpress modules only as bench
references; buy 25-30% spares; incoming test of every lot (supply current, crystal start, RSSI against a generator);
re-check stock on order day; never let the design depend on a part with one seller.

---------------------------------------------------------------------------------------

## 6. Antenna: reconciling "Yagi too long" with the BOM track

BOM track (`03-components-bom.md`) proposes a DIY 3-element tape-measure Yagi, ~1.0 m boom: reflector 1.22 m, driven 1.17 m,
director 1.09 m, spacing 0.49 m (0.2 lambda textbook ratios). My earlier "too long for a handheld" was overstated.

Evidence: the sniffer manual has a 3-element 121 MHz design based on the VK3VT Yagi, tip-to-tip lengths reflector 1237 mm, driven
1178 mm, director 1118 mm, element spacing 373 mm (so boom ~0.75 m), 10 mm aluminium tube, 815 mm RG174 balun `[MAN p.17]`. The manual says
designs for portable use vary between 2 and 4 elements, "more elements give better directivity and more precise bearings but are more
difficult to carry", and "three elements offer a good compromise"; the sniffer mounts on a 73 x 80 mm plate on the antenna `[MAN p.17]`.
So the proven handheld practice is: sniffer attached to a ~1.2 m wide, ~0.75 m long 3-element beam, carried in hand, not pocketed.

**Recommendation:** build the 3-element Yagi with the manual's dimensions as starting values (spacing 373 mm, shorter than the BOM's 490 mm,
gives the 0.75 m boom). Keep the BOM's tape-measure idea only if elements are re-tuned: the manual dimensions are for 10 mm aluminium
tube, and a thin steel blade will resonate differently `[CALC]`; measure with a nanoVNA or by RSSI peak before copying. Offer a 2-element
variant for packing. Use of the manual's numbers as starting values is an engineering choice; the manual is (c) Bryan Ackerly, so cite, do not copy text/drawings `[01]`.
Bandwidth is no issue: 121.375-121.5 MHz is 0.1% of the carrier `[CALC]`. Small loop/ sense antennas remain an alternative for tight spaces, at lower gain `[CALC]`.

---------------------------------------------------------------------------------------

## 7. Recommendation

1. **R1 - B: ADE-1L+ down-converter (fixed 100 MHz LO, IF 21.5 / 21.375 MHz) + Si4732.** Primary. Best for Q1 (real AM demod), Q4 (~15 mA tuner, a D60 sibling figure, see 4.3) and Q5 (in stock, but single-source and thin); channel change is a chip retune with a fixed LO.
   Gate before committing: measure the Si4732 RSSI window under AGC (needs at least 35 dB, bench A1 in `../bench-plan.md`; 30 dB is only the derivation in 3), retune time, AFC pull-in and the 6 kHz filter vs real carrier offset, and the 2x2 / 3x3 / 4x4 spurs and image of 4.3 (preselector of at least 3 poles).
2. ~~**R2 - G1: discrete low-IF chain with Si5351 and AD8310.**~~ **Dropped** (`../reassessment.md`): the SN74CB3Q3253 switch cannot be driven at 121 MHz (1.5-6.7 ns S-to-A delay vs a 4.1 ns half-period; about 28 mA control current by extrapolation), and the chain costs ~35-45 mA `[CALC]`. Original text: the only discrete option buildable from in-stock parts; satisfies Q1 and Q2 on paper.
3. **R3m - paper fallback only**, if R1 fails the A-series bench tests (4.3). It has no IF-amplifier part, and Si5351 / AD8310 stock was 0 at DigiKey on 2026-12-13.
- A (SA615/AK2365A superhet) is the sniffer's own topology and the best on RSSI, but is **dropped**: SA615, SA605 and SA612 are discontinued, and AK2365A is an FM IF detector needing a first IF at LO +-0.45 MHz, so it is not a drop-in. The earlier "out of the ranking until an authorised source is found" wording is superseded.
- E (Si4464) and D (BK4819) are out: they fail Q1/Q5 as shown in 4.1.

## 8. Verification summary
- Datasheet-verified on the **Si4730/31/34/35-D60 datasheet only** (a sibling family, not the Si4732-A10, whose only document is a 2021 data short): Si473x bands, AM current, AM sensitivity 25 uV EMF, 60 ms FM seek/tune, 110 ms power-up, 1 kHz AM tuning, 1-6 kHz channel filters. These are not verified Si4732 data.
- Datasheet-verified: Si5351 current and 10 us output enable; AD8310 95 dB / 24 mV/dB / 8 mA; SA615 90 dB log RSSI / 5.7 mA; Si4464 bands/RSSI mechanics/10-13 mA;
  BK4819 18-660 MHz, RSSI 0.5 dB, 42 mA; T.001 timing; TSO-C91a spectrum rule.
- Manual-verified: antenna dimensions, 15 dB x 9 steps, -120 dBm sensitivity, 16 kHz filter.
- My calculation only: link budget, 30 dB window derivation (the bench-plan pass value is 35 dB), G1 chain and its current, Si4732 usable window, LO-leakage and image arguments,
  channel-filter clipping, antenna re-tuning caveat, ppm at the real LO frequencies, the R1 spur frequencies of 4.3, the 28 mA CB3Q3253 control-current extrapolation.
- Second-hand (quoted in `../reassessment.md`, not read here): AN332 AM_TUNE_FREQ range and AFC properties, ADE-1L+ datasheet figures, the AK2365A first-IF requirement, DigiKey status and stock at 2026-12-13.
- Unverified: ELT waveform details, tolerance, PLL settle times, AM tune time, counterfeit statements, EU stock/prices, regulatory points, whether 110.75 / 110.6875 MHz carry ILS channels, Si4732 AM RSSI accuracy.

## 9. Regulatory (France), receive-only
No transmitter is built. A receiver is still "radio equipment" under RED 2014/53/EU `[DS]`
https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32014L0053 ("emits and/or receives radio waves"); applicability to
one-off builds is `[UNV]` (ask ANFR). Receiving 121.5 MHz needs no licence `[UNV]` (Legifrance blocks access). Exercise-beacon operation is the organiser's responsibility.

## 10. Open questions
1. DO-204A/ED-62A waveform; the exercise beacons' power and tolerance on 121.375 MHz.
2. Bench test of B = R1 (RSSI window under a blocker, retune time, AFC pull-in, spurs and image of 4.3) before ordering 10-15 units. G1 / R2 is dropped; its LO-leakage and noise-figure tests apply only if R3m is ever built.
3. EU stock and price of Si4732, ADE-1L+, SiT8008 (and Si5351, AD8310, SPF5043Z if R3m or an LNA is built). SA615/AK2365A sources are no longer pursued (topology A dropped).
