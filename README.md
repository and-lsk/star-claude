# STAR CLAUDE 🎄

**A 3D-printed, light-up star for the top of your Christmas tree. Every vibe coder needs one.**

<img src="images/cover.jpg" alt="STAR CLAUDE: glowing wireframe turning into a 3D-printed star" width="360">

## Files

| Folder | What is inside |
|---|---|
| [`models/`](models) | STL files for 3D printing |
| [`code/star_claude/`](code/star_claude) | Arduino sketch with 37 light modes |

## Parts list

- Arduino Nano (ATmega328P), USB Type-C. Soldered pins are not needed
- WS2812B LED strip, 5 V, 160 LEDs/m, about 300 LEDs (≈ 1.9 m)
- 5 V power supply. The code limits the LEDs to 1.8 A, which suits a 5 V / 2 A supply
- 330 Ohm resistor
- Wires
- Push button (optional)
- Filament in two colors, for example white and orange

## Printing

| File | Size | Notes |
|---|---|---|
| `star_body.stl` | 222 × 246 × 10 mm | Print face down. Needs a bed of at least 256 × 256 mm |
| `star_core.stl` | 117 × 115 × 1 mm | Second color, sits inside the face of the body |
| `lid.stl` | 222 × 215 × 9 mm | Back cover, clips in without screws |
| `tree_holder.stl` | 24 × 24 × 85 mm | The leg of the star goes in one end, the tree top (up to 15 mm) in the other |

For two colors, load `star_body.stl` and `star_core.stl` together as **one object with several parts** and give each part its own color.

## Wiring

![Wiring diagram: 5 V supply, Arduino Nano and WS2812B strip](images/wiring.png)

⚠️ Use a **5 V** supply only.

| From | To |
|---|---|
| Supply +5 V | 5 V of the strip, directly, **not** through the Nano 5V pin |
| Supply GND | GND of the strip **and** GND of the Nano |
| Supply +5 V | Nano 5V pin, this powers the Nano |
| Nano D6 | 330 Ohm resistor, then DIN of the strip |
| Nano D2 | Button, then GND (optional) |

Feed power at the start, middle and end of the strip.

Upload the code over USB first. For later updates, unplug the wire from the Nano 5V pin before you connect USB.

## Code

1. Install the **FastLED** library in the Arduino IDE.
2. Open `code/star_claude/star_claude.ino`, choose **Arduino Nano**, upload.
3. If your strip has a different length, change `NUM_LEDS`.

`MAX_MA` limits the LED current. Raise it only if your supply and wires can take it: 300 LEDs at full white can draw about 18 A.

⚠️ Some modes flash and strobe. Not for people with photosensitive epilepsy.

## Disclaimer

Nothing here is for sale. This is a free, non-commercial fan project. It is not affiliated with, sponsored or endorsed by Anthropic. Claude and its logo belong to Anthropic. Build it at your own risk.

Made by [@and_lsk](https://www.instagram.com/and_lsk/)
