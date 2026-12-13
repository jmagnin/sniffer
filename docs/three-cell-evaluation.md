# 3 x AA versus 2 x AA (evaluation, not yet a decision)

Question from the owner: what about 3 x AA? Three independent analyses (electrical, mechanical, energy) were run, then an adversarial
check re-derived the numbers. Energy figures come from `tools/power_budget.py` and are **model outputs, not measurements**.
Status after the 2026-12-13 reassessment (`reassessment.md`, authoritative): the baseline stays **2 x AA alkaline with the LNA unpopulated**; this page is the
fallback evaluation if an LNA is populated or the owner wants margin. Stock figures below are DigiKey snapshots of 2026-12-13.

## Verdict
**3 x AA is feasible and is the only cell-count option that clearly improves runtime.** 3 x AAA is not a substitute for AA. It needs three owner
decisions before it becomes the baseline (see the end).

## Energy (output of `python3 -I tools/power_budget.py`: alkaline, room temperature, normal audio 20 mW, 85 % converter efficiency, 85 % capacity derate)
Pack energy is 6.25 Wh (2 x AA) and 9.38 Wh (3 x AA) nominal, typical and unverified. The LO current including mixer drive is unknown, so it is swept (3, 8, 12 mA; planning figure 8-12 mA per `reassessment.md`).

| LNA scenario | 2 x AA, LO 3 / 8 / 12 mA | **3 x AA**, LO 3 / 8 / 12 mA |
|---|---|---|
| none (default, prototype 1) | 50.5 / 42.6 / 37.9 h | **75.7 / 63.9 / 56.9 h** |
| TSY-13LNB+ at 2.7 V (datasheet; 121 MHz unverified; needs an LDO) | 39.3 / 34.4 / 31.2 h | **59.0 / 51.6 / 46.9 h** |
| SPF5043Z at 3 V (datasheet, receiver track's read) | 26.3 / 24.0 / 22.4 h | **39.4 / 35.9 / 33.6 h** |
| SPF5043Z at 5 V (datasheet; overstates the 3.3 V rail) | 18.7 / 17.5 / 16.7 h | **28.1 / 26.3 / 25.0 h** |

- 24 h is a **proposal** (research/04 section 3.3), not an owner requirement (reassessment owner decision 2). At 24 h (normal audio) the rail may draw 57 mA on 2 x AA and 85 mA on 3 x AA, so
  LO plus LNA must stay at or under **61 mA** (3 x AA) versus **32 mA** (2 x AA); at loud audio (50 mW) the limits are 53 mA and 24 mA. For a 48 h target the limit is about 18 mA on 3 x AA
  and about 4 mA on 2 x AA (normal audio), which leaves almost nothing after the LO.
- 2 x AAA (script, no LNA) gives 20.2 / 17.0 / 15.2 h at LO 3 / 8 / 12 mA. The script has no 3 x AAA row; 1.5 times the 2 x AAA figure (the model is linear in watt-hours) is about 30 h at LO 3 mA, derived here and not a script output.
- The gain is +50 % by construction (the model is linear in watt-hours). A converter efficiency of 80-90 % moves the result by about +-6 %.
- Not modelled: cold (the Duracell chart suggests about -30 % at 0 degrees C at 100 mA, unverified), self-discharge, and the real per-cell average
  voltage (1.25 V assumed). Lithium (Li-FeS2) helps in the cold, but that benefit is not modelled either, and the L91 capacity and voltage curve are unread (`reassessment.md`).
- Cross-check: hour figures quoted in `reassessment.md` (for example 35-39 h at the planning LO) come from a reassessment run, not reproducible with the script; the script table above is the single source. At the planning LO of 8-12 mA the script gives 37.9-42.6 h on 2 x AA with no LNA.
- LNA current: SPF5043Z draws 46 mA at 5 V but 25 mA at 3 V (receiver track's datasheet read, not re-opened by the reviewer). In the script's SPF5043Z-at-3-V row, 2 x AA gives 22.4-26.3 h
  (24.0 h at LO 8 mA, so no margin over 24 h, and below it at LO 12 mA) and 3 x AA gives 33.6-39.4 h. A populated SPF5043Z is therefore what makes 3 x AA worth considering;
  the default is an unpopulated LNA (footprint with bypass), for which 2 x AA is enough (37.9-50.5 h in the script). Measure the LO current and the real SPF5043Z current at 3.3 V.
- Cost of the third cell: about 23 g and about USD 0.75 of cells (Adafruit retail), plus a larger holder and door.

## Electrical
- Pack voltage: alkaline about 4.8 V fresh, NiMH about 4.2 V charged, **lithium iron disulfide (Li-FeS2) 5.37-5.49 V fresh** (1.79-1.83 V per cell, Energizer
  Li/FeS2 handbook; the handbook URL is not recorded in the repo, and `research/03-components-bom.md` notes that the Energizer L91 datasheet URL returned 404, so this figure is second-hand until the
  document is re-found. Energizer's Ultimate Lithium AA PDF, https://energizer.com/wp-content/uploads/2025/01/Ultimate-Lithium-AA.pdf, was read by the lifecycle check only for its UN 38.3 summary, not for voltage).
- The baseline TPS63900 is rated 1.8-5.5 V recommended, 5.9 V absolute maximum (TI datasheet). Fresh lithium is **0.01-0.13 V under the
  recommended maximum**, with hot-plug overshoot unquantified. So 3 x lithium on a TPS63900 needs owner sign-off and a bench test.
- Options if lithium must be supported (it is the best chemistry in the cold, not modelled here): a converter rated at 6.5 V or more in, for example the TPS62840 buck
  (1.8-6.5 V, 7 V absolute maximum, 60 nA). It regulates 3.3 V only while the pack is above about 3.35-3.45 V, so it strands part of the alkaline
  capacity (about 15 % read from a 100 mA graph, **unverified** at the real drain). Its efficiency is about 88-93 % at 10-50 mA (graph reading), not clearly better than the buck-boost. **Stock caveat (DigiKey, 2026-12-13):** TPS62840DLCR is Active but at **0 in stock** (restocks of 1,917 on 04-Jan-2027 and 1,083 on 20-Jan-2027 are
  listed, 26 weeks lead time; TPS62840YBGR, a BGA, is also at 0), and `reassessment.md` reports TPS63060DSCR at 0 stock too. Do not design either in as a hard dependency yet.
- If lithium is excluded: keep the TPS63900 and the regulated rail, and label the battery door "alkaline or NiMH only".
- Reverse insertion: with one reversed Li-FeS2 cell the net is about 1.8 V, at or above the TPS63900 start-up threshold (1.73-1.77 V), so the converter could start. This is an inference and is untested.
- Battery sense: a 1:2 divider still works (5.49 V gives 2.75 V). **The BOM's 2 x 1 MOhm divider is wrong for either cell count**: its 500 kOhm source impedance is
  above the STM32U083 ADC limit of 50 kOhm (the U083 is not buyable; `reassessment.md` selects the STM32U073KCU6, whose ADC limit was not re-checked here). The final divider in `research/03-components-bom.md` and `reassessment.md` is 2 x 470 kOhm plus 100 nF, permanently connected (no switch to get wrong), **provisional pending a bench accuracy check**, with 2 x 47 kOhm as the fallback (the 47 kOhm option draws 19-57 uA). Whichever is used, compute VDDA from VREFINT for every
  reading so the result stays correct even if a buck converter drops out (BOM 4.2 now says so; verify on the bench).
- Thresholds for 3 cells are proposals only: warn about 3.45 V, shut down about 3.0 V. With the buck option the rail follows the pack below about 3.35-3.45 V, so the 3.0 V
  shutdown happens in dropout; that is why VDDA must come from VREFINT. The loads then see a rail below 3.3 V (the Si4730-family minimum supply of about 2.72 V is unverified for the Si4732).
- Safety: Energizer (per the handbook cited above, URL not recorded) says a sealed alkaline compartment must address hydrogen-gas generation. This applies to 2 x AA too and needs a vent design.

## Mechanical
- Keystone 2464 (3 x AA, PC mount) is 58.0 x 48.3 x 17.0 mm (Keystone catalog p.32, the catalogue is not linked in the repo; the dimensions were not on the DigiKey page re-read on 2026-12-13): **34.6 % of the 90 x 90 mm PCB area** versus 24.2 % for the 2 x AA Keystone 2462 (59.5 x 32.9 x 16.0 mm).
  It adds only about 1 mm in height. The PCB sketch reserved about 60 x 34 mm, so the back-side layout must be redone.
- Case thickness is about 35 mm with 3 x AA (about 34 mm with 2 x AA), from an assumed stack-up (wall 2.5 mm, lid 3 mm). The thickness limit has never been set.
- Mass: about 69 g of 3 x AA cells versus about 46 g for 2 x AA.
- Keystone 2464 DigiKey page (Active, 14,050 in stock plus 8,400 at the factory, 11 weeks, $1.517 at 10, snapshot 2026-12-13): https://www.digikey.com/en/products/detail/keystone-electronics/2464/303813
- **No sealed side-by-side 3-cell holder was found.** The only sealed 3 x AA holders (Bulgin BXS013) are in-line, 159-171 mm long, so they do not fit 100 mm.
  The door is a DIY gasketed or O-ring door on a 3D-printed case, and its seal is untested (printed faces are porous).
- 3 x AAA (Keystone 2479, 52.7 x 37.5 x 13.0 mm) is 4 mm thinner and 35 g lighter but only about 60 % of the 2 x AA runtime (derived from the linear model, see the energy section).
- Unverified: cell metal and wiring near the RF shield at 121.5 MHz.

## Decisions needed from the owner
1. **Is lithium allowed?** `reassessment.md` recommends no lithium for the baseline (open owner decision). If yes, use a regulator rated for at least 6.5 V in, and accept a runtime cost that is unverified (the buck strands alkaline capacity). If no, keep the TPS63900 and label the door.
2. **Is a case about 35 mm thick acceptable?** No thickness limit has been set.
3. **Accept a larger 3-cell door and case,** with a seal that has to be built and tested?

If all three are yes, 3 x AA becomes the baseline. The 61 mA figure above (3 x AA, 24 h proposal, normal audio) is **conditional**: it assumes alkaline capacity used down to 0.8 V per cell through a buck-boost at 85 % and an 85 % capacity derate.
A buck option with a 3.0 V pack cutoff stops at about 1.0 V per cell and strands capacity (unverified at the real drain), so the allowance would be lower; the model has no
cutoff-specific capacity input yet.
Measure the LO current and the real SPF5043Z current first, because together they dominate the runtime.
