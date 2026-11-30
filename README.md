# EnvShaper

A very simple envelope shaper. Put it on a track, drag the points, and you're done. Every time a hit comes in (a drum, a pluck, a bass note), EnvShaper runs your curve over it.

It only changes volume. There are no filters, no saturation and no colouring. When the curve sits on the top line (0 dB), the sound comes out **bit-for-bit identical** to what went in.

## The graph
- **Start point** (left edge): drag up or down to set the starting volume of each hit.
- **Attack, Hold and End points**: drag them anywhere. They always stay in time order.
- **Small dots on the lines**: drag up or down to bend a line inward or outward.
- **Double-click** a point to reset it, or a small dot to make its line straight again.
- After the last point, the volume **stays at that point's level** until the next hit. Drag it to the bottom for a full cut, or a bit higher for a quieter tail.
- The faint grey waveform is the last hit as it came in. The blue one is that hit after the curve.
- Vertical scale: top = 0 dB (unchanged), each line is 12 dB lower, bottom = silence. The curve never boosts.

## Controls
| Control | What it does |
|---|---|
| **Time** | How long the whole graph lasts, from 10 ms to 2 s. Use short times for hats and long times for toms or bass. |
| **Sensitivity** | How easily a hit is detected. Turn it up if quiet hits are missed, and down if it triggers on things that aren't hits. The **HIT** light flashes on each detected hit. |
| **Mix** | Blends the shaped sound with the original. |
| **Output** | Final level, from -24 to +12 dB. |
| **Lookahead 2 ms** | Reads 2 ms ahead, so the curve starts exactly on the hit and the attack stays untouched. REAPER compensates the 2 ms automatically. Turn it off for zero latency while recording. |

**Shapes** (top right) has ready-made starting points: Neutral (No Change), Tight Kick, Punchy Snare, Short Hat, Soften Attack, Pluck, Gate Tail and Swell.
**Save As / Load** opens the usual file window (`.envshaper` files).

## Build
GitHub Actions builds the Windows VST3 on every push and runs it through pluginval at strictness 10. To get it: **Actions → latest run → EnvShaper-VST3-Windows**. Copy `EnvShaper.vst3` to `C:\Program Files\Common Files\VST3`.
