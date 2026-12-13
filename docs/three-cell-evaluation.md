# 3 x AA versus 2 x AA (evaluation, not yet a decision)

Question from the owner: what about 3 x AA? Three independent analyses (electrical, mechanical, energy) were run, then an adversarial
check re-derived the numbers. Energy figures come from `tools/power_budget.py` and are **model outputs, not measurements**.

## Verdict
**3 x AA is feasible and is the only cell option that clearly improves runtime.** 3 x AAA is not a substitute for AA. It needs three owner
decisions before it becomes the baseline (see the end).

## Energy (normal audio, 85 % converter efficiency, room temperature)
| LNA bias [UNKNOWN] | 2 x AA | **3 x AA** | 2 x AAA | 3 x AAA |
|---|---|---|---|---|
| 0 mA | 45 h | **68 h** | 18 h | 27 h |
| 15 mA | 30 h | **46 h** | 12 h | 18 h |
| 30 mA | 23 h | **34 h** | 9 h | 14 h |

- LNA plus unknown loads must stay under about **55 mA** (3 x AA) versus **27 mA** (2 x AA) to reach 24 h. For 48 h the limit is about 13 mA on 3 x AA
  and unreachable on 2 x AA.
- The gain is +50 % by construction (the model is linear in watt-hours). A converter efficiency of 80-90 % moves the result by about +-6 %.
- Not modelled: cold (the Duracell chart suggests about -30 % at 0 degrees C at 100 mA, unverified), self-discharge, and the real per-cell average
  voltage (1.25 V assumed).
- Cost of the third cell: about 24 g and about USD 0.75 of cells (Adafruit retail), plus a larger holder and door.

## Electrical
- Pack voltage: alkaline about 4.8 V fresh, NiMH about 4.2 V charged, **lithium iron disulfide (Li-FeS2) 5.37-5.49 V fresh** (1.79-1.83 V per cell, Energizer
  Li/FeS2 handbook).
- The baseline TPS63900 is rated 1.8-5.5 V recommended, 5.9 V absolute maximum (TI datasheet). Fresh lithium is **0.01-0.13 V under the
  recommended maximum**, with hot-plug overshoot unquantified. So 3 x lithium on a TPS63900 needs owner sign-off and a bench test.
- Options if lithium must be supported (it is the best chemistry in the cold): a converter rated at 6.5 V or more in, for example the TPS62840 buck
  (1.8-6.5 V, 7 V absolute maximum, 60 nA). It regulates 3.3 V only while the pack is above about 3.35-3.45 V, so it strands part of the alkaline
  capacity (about 15 % read from a 100 mA graph, **unverified** at the real drain). Its efficiency is about 88-93 % at 10-50 mA (graph reading), not clearly better than the buck-boost.
- If lithium is excluded: keep the TPS63900 and the regulated rail, and label the battery door "alkaline or NiMH only".
- Reverse insertion: with one reversed Li-FeS2 cell the net is about 1.8 V, at or above the TPS63900 start-up threshold (1.73-1.77 V), so the converter could start. This is an inference and is untested.
- Battery sense: a 1:2 divider still works (5.49 V gives 2.75 V). **The BOM's 2 x 1 MOhm divider is wrong for either cell count**: its 500 kOhm source impedance is
  above the STM32U083 ADC limit of 50 kOhm. Use 2 x 47 kOhm, permanently connected (about 57 uA, negligible; no switch to get wrong), and compute VDDA from VREFINT for every
  reading so the result stays correct even if a buck converter drops out (BOM 4.2 now says so; verify on the bench).
- Thresholds for 3 cells are proposals only: warn about 3.45 V, shut down about 3.0 V. With the buck option the rail follows the pack below about 3.35-3.45 V, so the 3.0 V
  shutdown happens in dropout; that is why VDDA must come from VREFINT. The loads then see a rail below 3.3 V (the Si4730-family minimum supply of about 2.72 V is unverified for the Si4732).
- Safety: Energizer says a sealed alkaline compartment must address hydrogen-gas generation. This applies to 2 x AA too and needs a vent design.

## Mechanical
- Keystone 2464 (3 x AA, PC mount) is 58.0 x 48.3 x 17.0 mm (catalog p.32): **34.6 % of the 90 x 90 mm PCB area** versus 24.2 % for the 2 x AA Keystone 2462 (59.5 x 32.9 x 16.0 mm).
  It adds only about 1 mm in height. The PCB sketch reserved about 60 x 34 mm, so the back-side layout must be redone.
- Case thickness is about 35 mm with 3 x AA (about 34 mm with 2 x AA), from an assumed stack-up (wall 2.5 mm, lid 3 mm). The thickness limit has never been set.
  The "18 mm display stack" in my earlier note is not in the repo docs and Sharp's bare module is 0.741 mm, so ignore that figure.
- Mass: about 69 g of 3 x AA cells versus about 46 g for 2 x AA.
- **No sealed side-by-side 3-cell holder was found.** The only sealed 3 x AA holders (Bulgin BXS013) are in-line, 159-171 mm long, so they do not fit 100 mm.
  The door is a DIY gasketed or O-ring door on a 3D-printed case, and its seal is untested (printed faces are porous).
- 3 x AAA (Keystone 2479, 52.7 x 37.5 x 13.0 mm) is 4 mm thinner and 35 g lighter but only about 60 % of the 2 x AA runtime.
- Unverified: cell metal and wiring near the RF shield at 121.5 MHz.

## Decisions needed from the owner
1. **Is lithium allowed?** If yes, use a regulator rated for at least 6.5 V in, and accept a runtime cost that is unverified (the buck strands alkaline capacity). If no, keep the TPS63900 and label the door.
2. **Is a case about 35 mm thick acceptable?** No thickness limit has been set.
3. **Accept a larger 3-cell door and case,** with a seal that has to be built and tested?

If all three are yes, 3 x AA becomes the baseline. The 55 mA figure above is **conditional**: it assumes alkaline capacity used down to 0.8 V per cell through a buck-boost at 85 %.
A buck option with a 3.0 V pack cutoff stops at about 1.0 V per cell and strands capacity (unverified at the real drain), so the allowance would be lower; the model has no
cutoff-specific capacity input yet.
Measure the LNA bias first, because it dominates the runtime.
