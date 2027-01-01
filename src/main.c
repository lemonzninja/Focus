#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>

// Define board tiles
#define BOARD_X 2
#define BOARD_W 10
#define BOARD_H 18

#define TILE_EMPTY 0 // space character in the default font
#define TILE_WALL 128
#define TILE_BLOCK 129

// Define two 8x8 tiles (16 bytes each - 2 bytes per row)
// pixel prick 1 of 4 shades: 00 white, 10 light gray, 11 black.
const uint8_t game_tiles[] = {
    // Tile 128: Wall (brick pattern)
    0b11111111,
    0b11111111,
    0b10000001,
    0b11111111,
    0b10000001,
    0b10111101,
    0b11111111,
    0b11111111,
    0b11111111,
    0b11111111,
    0b00011000,
    0b11111111,
    0b00011000,
    0b11011011,
    0b11111111,
    0b11111111,

    // Tile 129: Tetris block (beveled square)
    0b11111111,
    0b11111111,
    0b10000001,
    0b10000011,
    0b10111101,
    0b10000011,
    0b10100101,
    0b10011011,
    0b10100101,
    0b10011011,
    0b10111101,
    0b10111111,
    0b10000001,
    0b11111111,
    0b11111111,
    0b11111111,
};

// ---- Input -----------------------------------------------------------------
uint8_t keys_now;
uint8_t keys_prev;

#define KEY_PRESSED(k) ((keys_now & (k)) && !(keys_prev & (k)))

void input_update(void) {
  keys_prev = keys_now;
  keys_now = joypad();
}

void draw_frame(void) {
  cls();
  for (uint8_t y = 0; y < BOARD_H; y++) {
    set_bkg_tile_xy(BOARD_X - 1, y, TILE_WALL);
    set_bkg_tile_xy(BOARD_X + BOARD_W, y, TILE_WALL);
  }
  gotoxy(14, 1);
  printf("SCORE");
  gotoxy(14, 2);
  printf("00000");
  gotoxy(14, 5);
  printf("LINES");
  gotoxy(14, 6);
  printf("000");
  gotoxy(14, 9);
  printf("LEVEL");
  gotoxy(14, 10);
  printf("00");
  gotoxy(14, 13);
  printf("NEXT");
}

// ---- Game state ------------------------------------------------------------
typedef enum { STATE_TITLE, STATE_PLAY } GameState;
GameState state;

// ---- Start menu ------------------------------------------------------------
void title_enter(void) {
  cls();
  gotoxy(7, 6);
  printf("FOCUS");
  gotoxy(4, 11);
  printf("PRESS START");
  state = STATE_TITLE;
}

void title_update(void) {
  if (KEY_PRESSED(J_START)) {
    draw_frame();
    state = STATE_PLAY;
  }
}

// ---- Blank screen ----------------------------------------------------------
void play_update(void) {
  if (KEY_PRESSED(J_SELECT)) {
    title_enter();
  }
}

// ---- Main ------------------------------------------------------------------
void main(void) {
  DISPLAY_OFF;
  set_bkg_data(TILE_WALL, 2, game_tiles);
  SHOW_BKG;
  DISPLAY_ON;

  title_enter();

  while (1) {

    input_update();
    switch (state) {
    case STATE_TITLE:
      title_update();
      break;
    case STATE_PLAY:
      play_update();
      break;
    }

    vsync();
  }
}