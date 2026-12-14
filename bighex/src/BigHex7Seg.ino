// BigHex7Seg.ino - six large hexadecimal "LED-style" 7-segment digits
// on an HD44780 character LCD (20x4 or 16x2).
//
//  20x4: each digit is 3 columns x 2 rows -> 6 digits = 18 columns. Uses 8 custom chars.
//  16x2: each digit is 2 columns x 2 rows -> 6 digits = 12 columns. Uses 7 custom chars
//        (slot 7 is free, e.g. for a colon or a decimal point).
//
// The HD44780 has only 8 CGRAM slots, so each glyph is one segment *combination per cell*,
// not one per digit. Any of the 128 segment patterns can be drawn, not just 0-F.

#include <LiquidCrystal.h>          // for an I2C backpack use LiquidCrystal_I2C instead

#define LCD_20x4                    // <-- comment this out for a 16x2 display

#ifdef LCD_20x4
  const uint8_t LCD_COLS = 20, LCD_ROWS = 4, DIG_W = 3;
#else
  const uint8_t LCD_COLS = 16, LCD_ROWS = 2, DIG_W = 2;
#endif
const uint8_t NUM_DIGITS = 6;

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);   // RS, E, D4, D5, D6, D7 - change for your wiring

// Segment bits: a=bit0 (top), b, c, d (bottom), e, f, g=bit6 (middle)
enum { SA = 1, SB = 2, SC = 4, SD = 8, SE = 16, SF = 32, SG = 64 };
const uint8_t HEX_SEG[16] = {
  0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,   // 0-7
  0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71    // 8, 9, A, b, C, d, E, F
};
const uint8_t BLANK = ' ';

#ifdef LCD_20x4
// ---------- 3x2 layout: [vertical][bars][vertical] ----------
// The middle segment g is split: 1 px at the bottom of the top cell and 1 px at the top
// of the bottom cell, so the upper and lower "holes" are the same height (5 px).
enum { VL, VR, T_A, T_AG, T_G, B_D, B_GD, B_G };
const uint8_t GLYPHS[8][8] = {
  {3,3,3,3,3,3,3,3},                  // VL   left vertical, hugging the middle column
  {24,24,24,24,24,24,24,24},          // VR   right vertical
  {31,31,0,0,0,0,0,0},                // T_A  a
  {31,31,0,0,0,0,0,31},               // T_AG a + upper half of g
  {0,0,0,0,0,0,0,31},                 // T_G  upper half of g
  {0,0,0,0,0,0,31,31},                // B_D  d
  {31,0,0,0,0,0,31,31},               // B_GD lower half of g + d
  {31,0,0,0,0,0,0,0},                 // B_G  lower half of g
};
const uint8_t NUM_GLYPHS = 8;

void segToCells(uint8_t s, uint8_t top[], uint8_t bot[]) {
  top[0] = (s & SF) ? VL : BLANK;
  top[1] = (s & SA) ? ((s & SG) ? T_AG : T_A) : ((s & SG) ? T_G : BLANK);
  top[2] = (s & SB) ? VR : BLANK;
  bot[0] = (s & SE) ? VL : BLANK;
  bot[1] = (s & SD) ? ((s & SG) ? B_GD : B_D) : ((s & SG) ? B_G : BLANK);
  bot[2] = (s & SC) ? VR : BLANK;
}

#else
// ---------- 2x2 layout: [left vertical + bars][right vertical] ----------
// The right vertical uses the same glyph as the left one (cols 0-1); the glass gap
// between character cells gives the "segment gap" look of a real LED display.
enum { L_T, T_B, L_B, L_T_B, G_T, G_B, G_L };
const uint8_t GLYPHS[7][8] = {
  {31,31,24,24,24,24,24,24},          // L_T   left + top bar
  {31,31,0,0,0,0,31,31},              // T_B   top + bottom bar
  {24,24,24,24,24,24,31,31},          // L_B   left + bottom bar
  {31,31,24,24,24,24,31,31},          // L_T_B left + top + bottom bar
  {31,31,0,0,0,0,0,0},                // G_T   top bar
  {0,0,0,0,0,0,31,31},                // G_B   bottom bar
  {24,24,24,24,24,24,24,24},          // G_L   vertical bar (left AND right)
};
const uint8_t NUM_GLYPHS = 7;

// index = left | top<<1 | bottom<<2
const uint8_t COMBO[8] = { BLANK, G_L, G_T, L_T, G_B, L_B, T_B, L_T_B };

void segToCells(uint8_t s, uint8_t top[], uint8_t bot[]) {
  // top cell: f = left, a = top bar, g = bottom bar
  top[0] = COMBO[((s & SF) ? 1 : 0) | ((s & SA) ? 2 : 0) | ((s & SG) ? 4 : 0)];
  top[1] = (s & SB) ? G_L : BLANK;
  // bottom cell: e = left, d = bottom bar
  bot[0] = COMBO[((s & SE) ? 1 : 0) | ((s & SD) ? 4 : 0)];
  bot[1] = (s & SC) ? G_L : BLANK;
}
#endif

const uint8_t START_COL = (LCD_COLS - NUM_DIGITS * DIG_W) / 2;   // centre horizontally
uint8_t shown[NUM_DIGITS];                                       // cache: avoid rewrites

// Draw one raw segment pattern at digit position pos (0 = leftmost) on rows row, row+1
void drawSegments(uint8_t pos, uint8_t seg, uint8_t row) {
  uint8_t top[3], bot[3];
  segToCells(seg, top, bot);
  uint8_t col = START_COL + pos * DIG_W;
  lcd.setCursor(col, row);
  for (uint8_t i = 0; i < DIG_W; i++) lcd.write(top[i]);
  lcd.setCursor(col, row + 1);
  for (uint8_t i = 0; i < DIG_W; i++) lcd.write(bot[i]);
}

// Show a 24-bit value as 6 hex digits; only changed digits are rewritten (no flicker)
void showHex(uint32_t value, uint8_t row = 0) {
  for (int8_t pos = NUM_DIGITS - 1; pos >= 0; pos--) {
    uint8_t seg = HEX_SEG[value & 0xF];
    value >>= 4;
    if (seg != shown[pos]) { drawSegments(pos, seg, row); shown[pos] = seg; }
  }
}

void setup() {
  lcd.begin(LCD_COLS, LCD_ROWS);
  for (uint8_t i = 0; i < NUM_GLYPHS; i++) lcd.createChar(i, (uint8_t *)GLYPHS[i]);
  lcd.clear();                          // createChar leaves the address in CGRAM - reset it
  memset(shown, 0xFF, sizeof shown);    // force a full first draw
#ifdef LCD_20x4
  lcd.setCursor(0, 3); lcd.print("  big hex demo");
#endif
}

void loop() {
  static uint32_t n = 0x000000;
  showHex(n, 0);                        // rows 0-1
  n = (n + 0x111111) & 0xFFFFFF;        // walks every digit through 0..F
  delay(400);
}
