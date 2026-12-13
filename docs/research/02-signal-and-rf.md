# 02 - Signal and RF architecture (121.500 / 121.375 MHz AM, receive only)

> **Lifecycle note (added after the audit in `../parts-lifecycle.md`):** the SN74CBT3253 named below is obsolete (family NRND). NXP SA615, SA605 and SA612 are discontinued.
> The replacement for the R2 mixer is the SN74CB3Q3253 (active, 2.3-3.6 V). Specs quoted below for the CBT3253 do not carry over, so re-check the CB3Q part.


Revision 3 (2026-12-13). Scope: two AM channels, 121.500 MHz (real ELT) and 121.375 MHz
(exercise beacons; user: "same signal as a real ELT", authorised frequency), 125 kHz apart.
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

EU distributors (Mouser, TME, DigiKey, Octopart) block automated access: EU stock/prices not checked.
Context: `01-reference-design.md` (VK3YNG sniffer: dual-conversion superhet, 45.1 MHz first IF in
V4.1/4.2, 16 kHz channel filter, IF-chip log RSSI, 9 attenuator steps of ~15 dB = ~135 dB).

---------------------------------------------------------------------------------------

## 1. Requirements, in the order the team lead set them

| Id | Requirement | How I test candidates |
|---|---|---|
| Q1 | **AM audio** so an operator hears the sweep and recognises an ELT by ear | True AM demod, or a credible way to rebuild the envelope as sound |
| Q2 | **~100 dB total RSSI range** (see 3) via attenuator + detector | Detector window per range >= 30 dB, plus 15 dB attenuator steps |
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
  plus LO error (+-25 ppm of 110 MHz = +-2.75 kHz `[CALC]`) means a **6 kHz** filter can clip a legitimate
  carrier; the sniffer uses 16 kHz `[MAN p.18]`.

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
trustworthy over >= 30 dB, not if it spans 100 dB by itself. Attenuator parts: HMC472ALP4E (6-bit, 0.5 dB steps)
`[LIB]` stock 215, $4.25/$3.60 (its datasheet was not read `[UNV]`); PIN-diode pairs (BAP64-xx, stock 2.4k-22k, ~$0.05 `[LIB]`).
Shielding is needed to reach 100+ dB: leakage, not the parts, limits it `[CALC]`.

---------------------------------------------------------------------------------------

## 4. Candidates scored against Q1-Q6

Legend: yes / partial / no. Current = receiver block only (no LNA/MCU/display/audio amp).

| # | Candidate | Q1 AM audio | Q2 RSSI window | Q3 retune | Q4 current | Q5 sourcing (China) | Q6 DIY |
|---|---|---|---|---|---|---|---|
| B | Down-converter + **Si4732** AM tuner (SW band) | **yes**, analog AM demod, audio out 60 mVrms `[DS]` | 0-127 dBuV, 1 dB/step `[DS AN332]`; trustworthy window `[UNV]` (est. ~80 dB sens-to-overload `[CALC]`); AGC may flatten RSSI `[UNV]` | retune the chip by 125 kHz (1 kHz steps `[DS]`); LO fixed. Time: FM seek/tune <= 60 ms `[DS]`, AM figure not stated `[UNV]`; power-up 110 ms `[DS]` | AM analog mode ~15.3 mA typ (Si4730/31/34/35 SSOP; Si4732 sheet not read `[UNV]`) | Si4732-A10-GSR stock 123, $2.72/$2.32 `[LIB]`: **ok but thin**, second listing stock 0. Fakes `[UNV]` | easy (SOIC-16) + VHF mixer stage |
| G1 | **Discrete low-IF chain**: LNA + BPF + passive-switch mixer + Si5351 LO + 8-16 kHz active filter + log detector (AD8310) | **yes**, the log-detector output is the envelope, so the sweep is audible after AC coupling and amplification `[CALC]` | log amp "95 dB, -91..+4 dBV, 24 mV/dB" `[DS AD8310]`: passes even without attenuator for W | **reprogram Si5351** I2C. Output enable 10 us `[DS]`; PLL settle after new multiplier `[UNV]` (expect ~ms `[CALC]`) | Si5351 22 mA typ core with 3 outputs, +2.2 mA/extra output `[DS]` (single-output figure `[UNV]`); AD8310 8 mA typ `[DS]`; op-amps ~1 mA `[CALC]`; **total ~35-45 mA** `[CALC]` | All in stock `[LIB]`: Si5351A-B-GTR stock 9302 $1.19; AD8310ARMZ-REEL7 stock 3298 $10.34/$9.13; SN74CBT3253PWR stock 954 $0.91/$0.75; TLV9062IDR stock 169k $0.11; SPF5043Z stock 5503 $3.44/$3.05. **Counterfeit exposure: Si5351 clones, AD8310 relabels `[UNV]`** | medium: analog design (LO leak, image, filter); not in the sniffer manual |
| A | Superhet with log-RSSI IF chip (NXP SA615/SA605, AKM AK2365A) + Si5351 | partial: AM via RSSI/limiter envelope; quadrature detector is FM `[DS SA615]` | SA615: log RSSI "in excess of 90 dB" `[DS]` | reprogram Si5351 | SA615 5.7 mA typ at 6 V `[DS]` + Si5351 22 mA `[DS]` | **SA615 stock 0** ($2.85-9.40), SA605D stock 0..3, AK2365A stock 0 $7.11 `[LIB]`; NE/SA612 stock 0 `[LIB]`; 10.7 MHz filters stock 0 `[LIB]`; 45 MHz crystal filter not found `[LIB]`. Single-source/marketplace dependent | hard: dual conversion + filters |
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

### 4.2 Discrete option G1, in more detail [CALC, untested]
Chain: BPF 121.5 MHz -> LNA (SPF5043Z, the same part as sniffer V4.2 `[01]`) -> passive switch mixer (SN74CBT3253PWR as
a switch, `[LIB]`) -> LO from Si5351 at 121.490 / 121.365 MHz (10 kHz offset) -> low-IF ~10 kHz -> op-amp band-pass
8-16 kHz (TLV9062) -> AD8310 log detector -> MCU ADC (RSSI) and AC-coupled tap -> audio amp (tone).
Why this shape: LCSC has **no stock** of NE/SA612 (SA612AD/01,118: stock 0, $1.94-2.26 `[LIB]`) nor of 10.7 MHz filters
(SFELF10M7, LT10.7MA5: stock 0 `[LIB]`); a low-IF design avoids both and has no image problem (the "image" is the
mirror 10 kHz on the other side of the LO).
Risks: LO leakage to the antenna at 121.490 MHz (10 kHz from the beacon channel: another team unit with a 16 kHz filter could hear it) - needs LNA
reverse isolation; passive-mixer noise figure and Si5351 phase noise decide the -120 dBm target; baseband DC/1/f; ~110 dB of
total gain control. The log detector compresses the AM tone but it stays audible `[CALC]`.
A conventional SA612 + 10.7/455 kHz superhet would be a second discrete option but is blocked by the stock above.

---------------------------------------------------------------------------------------

## 5. China sourcing and counterfeit risk, ranked

Snapshot `[LIB]` (USD at 1 / 10): Si4732-A10-GSR 123 pcs 2.72/2.32; Si5351A-B-GT 45 pcs 3.04/2.60 and -GTR 9302 pcs
1.19/1.04; SA615D/01,118 stock 0 8.55/7.39; AK2365A stock 0 7.11; AD8307ARZ-RL7 244 pcs 15.97/15.24; AD8310ARMZ-REEL7 3298 pcs
10.34/9.13; BK4819 stock 0; Si4464-B1B-FM stock 0 11.90; SPF5043Z 5503 pcs 3.44/3.05; HMC472ALP4E 215 pcs 4.25/3.60.

Risk order (best to worst), all counterfeit statements `[UNV]` (general knowledge, not read in a source):
1. B (Si4732, Si5351 or fixed XO, SPF5043Z): all in stock; clone/remark risk on Si4732 and Si5351 exists. Stock of the Si4732 is only 123.
2. G1: in stock, but AD8310 and Si5351 are both attractive to relabellers; AD parts cost $9-10, so a very cheap AD8310 is a red flag.
3. A: the IF chip is not in LCSC stock, so you would buy from marketplaces or brokers: highest counterfeit exposure.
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

1. **R1 - B: down-converter + Si4732.** Best for Q1 (real AM demod), Q4 (~15 mA tuner) and Q5 (in stock); channel change is a chip retune with a fixed LO.
   Gate before committing: measure the Si4732 RSSI window under AGC (needs >= 30 dB, see 3), retune time, and 6 kHz filter vs real carrier offset.
2. **R2 - G1: discrete low-IF chain with Si5351 and AD8310.** The only discrete option buildable from in-stock parts; satisfies Q1 and Q2 on paper.
   Costs ~35-45 mA `[CALC]` and the most analog design risk.
- A (SA615/AK2365A superhet) is the sniffer's own topology and the best on RSSI, but is **out of the ranking until an authorised source for the IF chip and filters is found**.
- E (Si4464) and D (BK4819) are out: they fail Q1/Q5 as shown in 4.1.

## 8. Verification summary
- Datasheet-verified: Si473x bands, AM current, AM sensitivity 25 uV EMF, 60 ms FM seek/tune, 110 ms power-up, 1 kHz AM tuning, 1-6 kHz channel filters;
  Si5351 current and 10 us output enable; AD8310 95 dB / 24 mV/dB / 8 mA; SA615 90 dB log RSSI / 5.7 mA; Si4464 bands/RSSI mechanics/10-13 mA;
  BK4819 18-660 MHz, RSSI 0.5 dB, 42 mA; T.001 timing; TSO-C91a spectrum rule.
- Manual-verified: antenna dimensions, 15 dB x 9 steps, -120 dBm sensitivity, 16 kHz filter.
- My calculation only: link budget, 30 dB window rule, G1 chain and its current, Si4732 usable window, LO-leakage and image arguments,
  channel-filter clipping, antenna re-tuning caveat.
- Unverified: ELT waveform details, tolerance, PLL settle times, AM tune time, counterfeit statements, EU stock/prices, regulatory points.

## 9. Regulatory (France), receive-only
No transmitter is built. A receiver is still "radio equipment" under RED 2014/53/EU `[DS]`
https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32014L0053 ("emits and/or receives radio waves"); applicability to
one-off builds is `[UNV]` (ask ANFR). Receiving 121.5 MHz needs no licence `[UNV]` (Legifrance blocks access). Exercise-beacon operation is the organiser's responsibility.

## 10. Open questions
1. DO-204A/ED-62A waveform; the exercise beacons' power and tolerance on 121.375 MHz.
2. Bench test of B (RSSI window, retune time) and of G1 (LO leakage, noise figure) before ordering 10-15 units.
3. EU stock and price of Si4732, Si5351, AD8310, SPF5043Z; any authorised source for SA615/AK2365A and narrow IF filters.
