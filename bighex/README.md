# BIGHEX

In the old days we used 7-segment LED displays, even Nixie tubes. Today we have LCD screens in all sizes and colors. Somewhere in the middle are the alpha-numeric HD44780 based displays that come in many different versions. Two populair types were the 16x2 and 20x4.

![16x2](/bighex/doc/sample_16x2.png)

In an effort to bring those two together this project displays custome 7-segment characters on these displays.

![20x4](/bighex/doc/sample_20x4.png)

# Arduino

To use the big_hex display you can try download [BigHex7Seg](/bighex/src/BigHex7Seg.ino). 

# Retro 6502

[`bighex.s`](/bighex/retro-65/bighex.s) is the variant for the A-ONE Arduino Shield which uses a PIA or VIA as parallel port adapter. It uses the 16x2 display as also used in `lcdrtc.s` (see A-ONE projects). It reuses part of the code used in that project.

How to use it:
```
F4: CA FE 42
300R
```

The 24-bit value in `$F4–$F6` appears as `CA FE 42`. Every 0.5s the program adds `STEP` (default `$111111`) to it, so you see all 16 digit shapes. Set `STEP = 0` if you just want a static display. Any key returns to the Woz monitor and keeps the value.

## How it works

At startup the program loads 8 custom character shapes into the LCD (7 digit pieces and a colon dot). Each digit is built from 4 character cells.

**big_hex** takes each 4-bit digit (nibble) and looks up its 4 cells in a 64-byte table. It only rewrites digits that have changed, so there's no flicker. A full redraw takes about 3–4 ms, well inside your 50 ms tick.
Layout: `.DD.DD.DD.` with the pairs at columns 1, 6 and 11. To get `CA:FE:42`, change `SEPCHAR = SEP_COLON`.

Big clock: your BCD time digits are just hex nibbles from 0–9. If you copy `T_HRS/T_MIN/T_SEC` into `$F4–$F6` and call `big_hex` with `SEPCHAR = SEP_COLON`, you get a big `23:08:00` clock with no extra code. Note that both programs use zero page `$F4–$F6`.
