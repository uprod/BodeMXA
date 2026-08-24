# Product

<!-- impeccable:product-schema 1 -->

## Platform

desktop

Native JUCE audio plugin (AU/VST3/Standalone, macOS 11+, Windows via CI). Sibling of the MXA suite; the family design authority is `../PhaserMXA/DESIGN.md` and the family product context is `../PhaserMXA/PRODUCT.md` (users, distribution, brand rules — all shared).

## Product Purpose

A single-sideband frequency shifter (after Harald Bode): every frequency moves by the same number of HERTZ, not semitones — harmonic ratios break, the timbre turns bell-like and metallic; tiny shifts give the endless barber-pole phasing. What no pitch shifter can do. Success: a stranger reads on FIG. 1 why +50 Hz is not +one interval.

## Capabilities and Constraints

- Exactly four parameters: `shift` (±2 kHz, symmetric skew — fine around zero where the slow spirals live; default +50 Hz), `stereo` (right channel shifts the opposite way at 100 %: `shiftForChannel`, shared with FIG. 1's L/R tallies), `feedback` (0–0.9, shifted output re-enters the shifter — spirals; tanh guard), `mix`.
- DSP: IIR Hilbert pair (Niemitalo phase-difference network, 2×4 allpass sections, I path +1 sample delay) into a signed-phase quadrature oscillator: y = I·cos − Q·sin. Negative results fold around 0 Hz like the original Bode.
- Physics-checked: the snapshot tool feeds a pure 1000 Hz sine with +200 Hz shift and MEASURES 1200 Hz by zero-crossing count (guard fails outside 1150–1250).
- UI truth tap: atomic `uiPhase01` — FIG. 2's OSC dot is the real oscillator phase.
- Editor: Service Manual family sheet, 820×470, spot ink ultraviolet #C94FE8, DWG NO. MXA-BD-01. FIG. 1 = a 220 Hz harmonic series (ink) and the same series shifted by the same Hz (spot) on a log axis — low partials leap, high ones barely move: the broken ratios drawn. FIG. 2 = the single-sideband modulator: HILBERT (I 0°/Q 90°), two multipliers fed cos/sin, sideband sum, feedback loop.

## Roadmap (later phases)

- V2 candidates: dual-output UP+DOWN blend, LFO on the shift (siren/riser), envelope follower to shift.
