#include "tetris_draw.h"
#include "tetris.h"
#include "tetromino.h"
#include <ncurses.h>
#include <stdint.h>

void draw_cell(int board_x, int board_y, int tetromino_type) {
        int screen_x = 2 + (board_x * 2);
        int screen_y = 2 + board_y;

        if (tetromino_type == 0) {
                mvprintw(screen_y, screen_x, "  ");
        } else {
                attron(COLOR_PAIR(tetromino_type + 1));
                mvaddch(screen_y, screen_x, ACS_BLOCK);
                addch(ACS_BLOCK);
                attroff(COLOR_PAIR(tetromino_type + 1));
        }
}

void draw_border(tetris_t *tetris) {
        attron(COLOR_PAIR(8));

        int board_width = tetris->width;
        int board_height = tetris->height;
        int cell_width = 2;
        int left_border = 0;
        int right_border = 2 + (board_width * cell_width);

        for (int x = 0; x <= (tetris->width + 1); x++) {
                mvaddch(1, left_border + (x * cell_width), ACS_BLOCK);
                addch(ACS_BLOCK);
                mvaddch(board_height + cell_width,
                        left_border + (x * cell_width), ACS_BLOCK);
                addch(ACS_BLOCK);
        }

        for (int y = 0; y < (tetris->height); y++) {
                mvaddch(cell_width + y, left_border, ACS_BLOCK);
                addch(ACS_BLOCK);
                mvaddch(2 + y, right_border, ACS_BLOCK);
                addch(ACS_BLOCK);
        }

        mvaddch(1, 0, ACS_BLOCK);
        addch(ACS_BLOCK);

        mvaddch(tetris->height + 2, 0, ACS_BLOCK);
        addch(ACS_BLOCK);
        attroff(COLOR_PAIR(8));
}

void draw_board(tetris_t *tetris) {
        for (int y = 0; y < tetris->height; y++) {
                for (int x = 0; x < tetris->width; x++) {
                        draw_cell(x, y, tetris->board[y][x]);
                }
        }
}

void draw_current_piece(tetris_t *tetris) {
        tetromino_t *tetro = tetris->current_tetromino;
        for (int r = 0; r < 4; r++) {
                for (int c = 0; c < 4; c++) {
                        if (tetro->shapes[tetro->rotation][r][c]) {
                                int board_x = tetro->position.x + c;
                                int board_y = tetro->position.y + r;

                                if (board_x >= 0 && board_x < tetris->width &&
                                    board_y >= 0 && board_y < tetris->height) {
                                        draw_cell(board_x, board_y,
                                                  tetro->shape_type + 1);
                                }
                        }
                }
        }
}

void draw_score(tetris_t *tetris) {
        mvprintw(2, tetris->width * 2 + 10, "Score: %d", tetris->score);
        mvprintw(3, tetris->width * 2 + 10, "Level: %d", tetris->level);
        mvprintw(4, tetris->width * 2 + 10, "Lines: %d", tetris->lines_cleared);

        mvprintw(16, tetris->width * 2 + 10, "Controls:");
        mvprintw(17, tetris->width * 2 + 10, "A/D - Move");
        mvprintw(18, tetris->width * 2 + 10, "W - Rotate");
        mvprintw(19, tetris->width * 2 + 10, "S - Soft Drop");
        mvprintw(20, tetris->width * 2 + 10, "Space - Hard Drop");
        mvprintw(21, tetris->width * 2 + 10, "P - Pause");
        mvprintw(22, tetris->width * 2 + 10, "G - Ghost Toggle");
        mvprintw(23, tetris->width * 2 + 10, "Q - Quit");
}

extern const uint8_t (*TETROMINO_SHAPES[7])[4][4];

void draw_next_piece(tetris_t *tetris) {
        int next_x = tetris->width * 2 + 10;
        int next_y = 6;
        tetromino_t *tetro = tetris->next_tetromino;

        mvprintw(next_y, next_x, "Next: ");

        for (int r = 0; r < 4; r++) {
                for (int c = 0; c < 4; c++) {
                        if (TETROMINO_SHAPES[tetro->shape_type][0][r][c]) {
                                attron(COLOR_PAIR(tetro->shape_type + 1));
                                mvprintw(next_y + 1 + r, next_x + (c * 2),
                                         "%c%c", ACS_BLOCK, ACS_BLOCK);
                                attroff(COLOR_PAIR(tetro->shape_type + 1));
                        } else {
                                mvprintw(next_y + 1 + r, next_x + (c * 2),
                                         "  ");
                        }
                }
        }
}
void draw_game(tetris_t *tetris) {
        clear();

        draw_border(tetris);
        draw_board(tetris);

        if (tetris->current_tetromino && tetris->current_tetromino->active) {
                draw_ghost_piece(tetris);
        }

        if (tetris->current_tetromino && tetris->current_tetromino->active)
                draw_current_piece(tetris);

        draw_score(tetris);
        draw_next_piece(tetris);

        if (tetris->state == STATE_PAUSED)
                mvprintw(12, tetris->width * 2 + 10,
                         "PAUSED - Press 'p' to resume");
        refresh();
}
int32_t calculate_ghost_position(tetris_t *tetris) {
        if (!tetris->current_tetromino || !tetris->current_tetromino->active) {
                return -1;
        }
        tetromino_t *tetro = tetris->current_tetromino;
        int ghost_y = tetro->position.y;

        while (true) {
                tetris_collision_t collision = tetris_collision_check(
                    tetris, tetro->position.x, ghost_y + 1, tetro->rotation);
                if (collision &
                    (TETRIS_COLLISION_BOTTOM | TETRIS_COLLISION_TETROMINO)) {
                        break;
                }
                ghost_y++;
        }
        return ghost_y;
}

void draw_ghost_cell(int32_t board_x, int32_t board_y, int32_t tetromino_type) {
        int screen_x = 2 + (board_x * 2);
        int screen_y = 2 * board_y;

        attron(COLOR_PAIR(tetromino_type + 1));

        mvaddch(screen_y, screen_x, ACS_CKBOARD);
        addch(ACS_CKBOARD);
        attroff(COLOR_PAIR(tetromino_type + 1));
}

void draw_ghost_piece(tetris_t *tetris) {
        if (!tetris->tetris_config.enable_ghost_piece ||
            !tetris->current_tetromino || !tetris->current_tetromino->active)
                return;

        tetromino_t *tetro = tetris->current_tetromino;
        int32_t ghost_y = calculate_ghost_position(tetris);

        if (ghost_y == tetro->position.y || ghost_y < 0)
                return;

        for (int r = 0; r < 4; r++) {
                for (int c = 0; c < 4; c++) {
                        if (tetro->shapes[tetro->rotation][r][c]) {
                                int32_t board_x = tetro->position.x + c;
                                int32_t board_y = ghost_y + r;

                                if (board_x >= 0 && board_x < tetris->width &&
                                    board_y >= 0 && board_y < tetris->height) {
                                        // draw_ghost_cell(board_x, board_y,
                                        // tetro->shape_type + 1);
                                        // draw_ghost_cell_dimmed(
                                        //     board_x, board_y,
                                        //     tetro->shape_type + 1);
                                        draw_ghost_cell_dimmed(
                                            board_x, board_y,
                                            tetro->shape_type + 1);
                                }
                        }
                }
        }
}

void draw_ghost_cell_dimmed(int32_t board_x, int32_t board_y,
                            int32_t tetromino_type) {
        int screen_x = 2 + (board_x * 2);
        int screen_y = 2 + board_y;

        attron(COLOR_PAIR(tetromino_type + 8));
        mvaddch(screen_y, screen_x, ACS_BLOCK);
        addch(ACS_BLOCK);
        attroff(COLOR_PAIR(tetromino_type + 8));
}

void draw_ghost_cell_border(int32_t board_x, int32_t board_y,
                            int32_t tetromino_type) {
        int32_t screen_x = 2 + (board_x * 2);
        int32_t screen_y = 2 + board_y;

        attron(COLOR_PAIR(tetromino_type + 1));
        mvaddch(screen_y, screen_x, ACS_ULCORNER);
        addch(ACS_URCORNER);
        attroff(COLOR_PAIR(tetromino_type + 1));
}
