#include <gb/gb.h>
#include <stdint.h>
#include <stdio.h>
#include <gbdk/console.h>


// Define board tiles
#define BOARD_X 2
#define BOARD_W 10
#define BOARD_H 18

#define TILE_EMPTY 0 // space character in the default font
#define TILE_WALL 128
#define TILE_BLOCK 129

// Define two 8x8 tiles (16 bytes each - 2 bytes per row)
// pixel prick 1 of 4 shades: 00 white, 10 light gray, 11 black.
const unit8_t game_tiles[] = {
  // Tile 128: Wall (brick pattern)
  0b11111111, 0b11111111,
  0b10000001, 0b11111111,
  0b10000001, 0b10111101,
  0b11111111, 0b11111111,
  0b11111111, 0b11111111,
  0b00011000, 0b11111111,
  0b00011000, 0b11011011,
  0b11111111, 0b11111111,

  // Tile 129: Tetris block (beveled square)
  0b11111111, 0b11111111,
  0b10000001, 0b10000011,
  0b10111101, 0b10000011,
  0b10100101, 0b10011011,
  0b10100101, 0b10011011,
  0b10111101, 0b10111111,
  0b10000001, 0b11111111,
  0b11111111, 0b11111111,
};

// ---- Input -----------------------------------------------------------------
uint8_t keys_now;
uint8_t keys_prev;

void input_update(void) {
    keys_prev = keys_now;
    keys_now = joypad();
}

#define KEY_PRESSED(k) ((keys_now & (k)) && !(keys_prev & (k)))

// ---- Game state ------------------------------------------------------------
typedef enum { STATE_TITLE, STATE_PLAY } GameState;
GameState state;

// ---- Start menu ------------------------------------------------------------
void title_enter(void) {
    cls();
    gotoxy(7, 6);  printf("FOCUS");
    gotoxy(4, 11); printf("PRESS START");
    state = STATE_TITLE;
}

void title_update(void) {
    if (KEY_PRESSED(J_START)) {
        cls();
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
    set_bkg_data(Tile_WAll, 2, game_tiles);
    SHOW_BKG;
    DISPLAY_ON;

    title_enter();

    while (1) {
        input_update();

        switch (state) {
            case STATE_TITLE: title_update(); break;
            case STATE_PLAY:  play_update();  break;
        }

        vsync();
    }
}