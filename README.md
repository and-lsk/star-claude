# STAR CLAUDE 🎄

**A 3D-printed, light-up star for the top of your Christmas tree. Every vibe coder needs one.**

<img src="images/cover.jpg" alt="STAR CLAUDE: glowing wireframe turning into a 3D-printed star" width="360">

## Files

| Folder | What is inside |
|---|---|
| [`models/`](models) | STL files for 3D printing |
| [`code/star_claude/`](code/star_claude) | Arduino sketch with 37 light modes |

## Parts list

> **Affiliate links:** links marked with * are affiliate links. If you buy through them, I may earn a small commission, at no extra cost to you.

| Part | What to choose |
|---|---|
| [WS2812B LED strip, 5 V, 5 mm wide](https://s.click.aliexpress.com/e/_c3j3J3sm)* | **160Leds**, **5m**. You need about 300 LEDs (≈ 1.9 m) |
| [Arduino Nano compatible board, USB-C, CH340](https://s.click.aliexpress.com/e/_c30142PC)* | Soldered pins are not needed |
| [Power supply, 5 V / 3 A](https://www.aliexpress.com/item/1005010516995696.html) | Your plug type, **DC 5V**, **3A**. ⚠️ The same page sells 12 V and 24 V versions: they will destroy the LEDs and the Nano |
| [DC jack adapter with screw terminals, 5.5 × 2.1 mm](https://s.click.aliexpress.com/e/_c3OEcLPG)* | **Female** |

Also needed: wires and filament in two colors (for example white and orange).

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

⚠️ Use a **5 V** supply only. The jack adapter sits between the supply and the wires.

| From | To |
|---|---|
| Supply +5 V | 5 V of the strip, directly, **not** through the Nano 5V pin |
| Supply GND | GND of the strip **and** GND of the Nano |
| Supply +5 V | Nano 5V pin, this powers the Nano |
| Nano D6 | DIN of the strip |

Solder the three wires at the **start** of the strip only: the arrows on the strip must point away from the wires. Some strips use short names: G = GND, DI = DIN, + = +5V.

<sub>Nano photo: © Arduino, [docs.arduino.cc](https://docs.arduino.cc/hardware/nano), [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), cropped. The wiring diagram is under the same license.</sub>

## Code

> [!CAUTION]
> **Never connect USB while the 5 V supply is plugged in.** Two power sources at once can damage the Nano or your computer.
>
> **Best way:** upload the code **before** you solder anything to the Nano.
>
> **Already soldered?** Do this in order:
> 1. Pull the 5 V supply out of the socket.
> 2. Disconnect the wire from the Nano **5V** pin. Otherwise the LED strip will draw its power through your USB port.
> 3. Plug in USB and upload.
> 4. Unplug USB, reconnect the 5V wire, then plug the supply back in.

1. Install the **FastLED** library in the Arduino IDE.
2. Open `code/star_claude/star_claude.ino`, choose **Arduino Nano**, upload.
3. If your strip has a different length, change `NUM_LEDS`.

The modes change by themselves every 2 seconds, nothing to press.

If the upload fails:

- The board does not show up as a port: install the CH340 driver.
- The port is there, but the upload does not start: choose **Tools > Processor > ATmega328P (Old Bootloader)**.

`MAX_MA` limits the LED current. Raise it only if your supply and wires can take it: 300 LEDs at full white can draw about 18 A.

⚠️ Some modes flash and strobe. Not for people with photosensitive epilepsy.

## Disclaimer

The files are free. Some parts links are affiliate links, see the parts list. This is a fan project. It is not affiliated with, sponsored or endorsed by Anthropic. Claude and its logo belong to Anthropic. Build it at your own risk.

Made by [@and_lsk](https://www.instagram.com/and_lsk/)
