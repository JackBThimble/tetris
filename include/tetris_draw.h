#ifndef TETRIS_DRAW_H_
#define TETRIS_DRAW_H_

#include "tetris.h"
#include <stdint.h>

void draw_cell(int board_x, int board_y, int tetromino_type);
void draw_score(tetris_t *tetris);
void draw_border(tetris_t *tetris);
void draw_board(tetris_t *tetris);
void draw_current_piece(tetris_t *tetris);
void draw_game(tetris_t *tetris);
void draw_ghost_piece(tetris_t *tetris);
void draw_ghost_cell(int32_t board_x, int32_t board_y, int32_t tetromino_type);
void draw_ghost_cell_dimmed(int32_t board_x, int32_t board_y,
                            int32_t tetromino_type);
void draw_ghost_cell_border(int32_t board_x, int32_t board_y,
                            int32_t tetromino_type);
int32_t calculate_ghost_position(tetris_t *tetris);
#endif // TETRIS_DRAW_H_
