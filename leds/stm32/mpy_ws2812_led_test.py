"""
Micropython

WS2812 LED test – NUCLEO-F767ZI, SPI3 (MOSI = PB5)
5 LEDs in series.  Run from the REPL:  execfile("mpy_ws2812_led_test.py")

Tests performed in order:
  1. All off                 – confirm baseline
  2. Single sweep            – one white LED walks from 0 to 4
  3. Colour sweep            – each LED gets its own colour in turn
  4. Rainbow fill            – all 5 lit simultaneously, each a different colour
  5. Brightness ramp         – all white, brightness steps 0→255→0
  6. Blink                   – all red, 5 fast blinks
  7. Chaser                  – green dot bounces back and forth
  8. All off                 – clean finish

Adjust BRIGHTNESS and DELAY_MS to taste.
"""

import time
import machine

# SPI / WS2812 setup

SPI_BUS    = 3
NUM_LEDS   = 5
BRIGHTNESS = 80    # default brightness (0-255)
DELAY_MS   = 120   # pause between frames in most patterns

# 4-bit SPI encoding for WS2812 on STM32F767 SPI3 (APB1 = 54 MHz).
# SPI3 @ 3.375 MHz (54/16): 1 SPI bit = 296 ns
#   WS2812 '0' → 0b1000  H=296 ns, L=888 ns  ✓
#   WS2812 '1' → 0b1110  H=888 ns, L=296 ns  ✓
# 1 LED = 3 channels × 4 bytes = 12 bytes. Reset = 25 zero bytes = 59 µs.
# Note: requesting 2.4 MHz gets rounded to 1.6875 MHz (too slow – every bit
# reads as '1', so all LEDs light white). Always request exactly 3_375_000.
def _build_lookup():
    table = []
    for v in range(256):
        out = 0
        for bit in range(7, -1, -1):
            out <<= 4
            out |= 0b1110 if (v & (1 << bit)) else 0b1000
        table.append(bytes([
            (out >> 24) & 0xFF,
            (out >> 16) & 0xFF,
            (out >>  8) & 0xFF,
             out        & 0xFF,
        ]))
    return table

_LOOKUP      = _build_lookup()
_RESET_BYTES = bytes(25)          # 25 zero bytes = 59 µs reset at 3.375 MHz
_BUF         = bytearray(NUM_LEDS * 12 + 25)

_spi = machine.SPI(
    SPI_BUS,
    baudrate=3_375_000,
    polarity=0,
    phase=0,
    bits=8,
    firstbit=machine.SPI.MSB,
)


def show(pixels):
    """
    Send a list of NUM_LEDS (R, G, B) tuples to the strip.
    WS2812 wire order is G, R, B.
    pixels[0] is the LED closest to the MCU (first in chain).
    """
    offset = 0
    for (r, g, b) in pixels:
        for ch in (g, r, b):
            _BUF[offset:offset+4] = _LOOKUP[ch]
            offset += 4
    _BUF[offset:offset+25] = _RESET_BYTES
    _spi.write(_BUF)


def off():
    """Turn all LEDs off."""
    show([(0, 0, 0)] * NUM_LEDS)


def _scale(colour, brightness):
    """Scale an (R,G,B) tuple to a given brightness (0-255)."""
    r, g, b = colour
    f = brightness / 255
    return (int(r * f), int(g * f), int(b * f))


# Named colours (at full brightness)

RED     = (255,   0,   0)
GREEN   = (  0, 255,   0)
BLUE    = (  0,   0, 255)
WHITE   = (255, 255, 255)
ORANGE  = (255,  80,   0)
PURPLE  = (180,   0, 180)
CYAN    = (  0, 255, 255)
YELLOW  = (255, 200,   0)

# Five distinct colours, one per LED position, used in several tests
RAINBOW = [RED, ORANGE, GREEN, BLUE, PURPLE]


# Test patterns

def test_all_off():
    print("Test 1: all off")
    off()
    time.sleep_ms(500)


def test_single_sweep():
    """White dot walks from LED 0 to LED 4, then all off."""
    print("Test 2: single sweep (white dot)")
    for i in range(NUM_LEDS):
        pixels = [(0, 0, 0)] * NUM_LEDS
        pixels[i] = _scale(WHITE, BRIGHTNESS)
        show(pixels)
        time.sleep_ms(DELAY_MS)
    off()
    time.sleep_ms(300)


def test_colour_sweep():
    """Each LED lights in its own colour one at a time."""
    print("Test 3: colour sweep")
    for i, colour in enumerate(RAINBOW):
        pixels = [(0, 0, 0)] * NUM_LEDS
        pixels[i] = _scale(colour, BRIGHTNESS)
        show(pixels)
        time.sleep_ms(DELAY_MS * 2)
    off()
    time.sleep_ms(300)


def test_rainbow_fill():
    """All 5 LEDs lit simultaneously, each a different colour."""
    print("Test 4: rainbow fill")
    pixels = [_scale(c, BRIGHTNESS) for c in RAINBOW]
    show(pixels)
    time.sleep_ms(1500)
    off()
    time.sleep_ms(300)


def test_brightness_ramp():
    """All white, ramp brightness 0 → 255 → 0."""
    print("Test 5: brightness ramp (all white)")
    steps = list(range(0, 256, 8)) + list(range(255, -1, -8))
    for b in steps:
        show([_scale(WHITE, b)] * NUM_LEDS)
        time.sleep_ms(18)
    off()
    time.sleep_ms(300)


def test_blink():
    """All red, 5 fast blinks."""
    print("Test 6: blink (all red)")
    red = _scale(RED, BRIGHTNESS)
    for _ in range(5):
        show([red] * NUM_LEDS)
        time.sleep_ms(200)
        off()
        time.sleep_ms(200)
    time.sleep_ms(300)


def test_chaser():
    """Green dot bounces back and forth 3 times."""
    print("Test 7: chaser (green bounce)")
    green = _scale(GREEN, BRIGHTNESS)
    path = list(range(NUM_LEDS)) + list(range(NUM_LEDS - 2, 0, -1))
    for _ in range(3):
        for i in path:
            pixels = [(0, 0, 0)] * NUM_LEDS
            pixels[i] = green
            show(pixels)
            time.sleep_ms(DELAY_MS)
    off()
    time.sleep_ms(300)


# Run all tests

def run_all():
    print("=== WS2812 test start ({} LEDs, SPI{}) ===".format(NUM_LEDS, SPI_BUS))
    test_all_off()
    test_single_sweep()
    test_colour_sweep()
    test_rainbow_fill()
    test_brightness_ramp()
    test_blink()
    test_chaser()
    off()
    print("=== WS2812 test complete ===")


run_all()