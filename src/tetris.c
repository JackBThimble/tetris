/* Include directives
 *
 */
#include "tetris.h"
#include "tetris_err.h"
#include "tetromino.h"
#include "utils.h"
#include <ncurses.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <uv.h>

/* Forward declarations
 *
 */
tetris_err_t tetris_event_handler(tetris_t *tetris);
static bool tetris_drop(tetris_t *tetris);
static bool tetris_move(tetris_t *tetris, direction_t direction);
static bool tetris_rotate(tetris_t *tetris, rotation_dir_t direction);
static void tetris_update_score(tetris_t *tetris, int lines_cleared);
static int32_t tetris_clear_lines(tetris_t *tetris);
static uint64_t calculate_gravity_interval_ms(int level);
static void gravity_callback(uv_timer_t *timer);
static bool is_line_complete(tetris_t const *tetris, int row);
static void clear_line(tetris_t *tetris, int row);
static void shift_lines_down(tetris_t *tetris, int cleared_row);
static void flash_completed_lines(tetris_t *tetris, bool const *completed_lines,
                                  int flash_count);
static void animate_lines_disappearing(tetris_t const *tetris,
                                       bool const *completed_lines);

/*
 * Tetris initialization
 */

tetris_t *tetris_init(tetris_config_t const *config) {
        tetris_t *tetris = malloc(sizeof(tetris_t));

        if (tetris == NULL) {
                return NULL;
        }

        srand(time(NULL));

        tetris->state = STATE_PAUSED;
        tetris->width = config->board_width;
        tetris->height = config->board_height;
        tetris->level = config->starting_level || 1;
        tetris->tetris_config = *config;
        tetris->speed = 1000;
        tetris->lines_cleared = 0;
        tetris->score = 0;
        tetris->speed_interval = 100;
        tetris->current_tetromino = NULL;
        tetris->next_tetromino = NULL;
        tetris->event = EVENT_NONE;

        tetris->current_tetromino = tetromino_init();
        tetris->next_tetromino = tetromino_init();

        if (tetris->current_tetromino == NULL ||
            tetris->next_tetromino == NULL) {
                tetris_quit(tetris);
                return NULL;
        }
        tetris->current_tetromino->active = true;

        memset(tetris->board, 0, sizeof(tetris->board));

        tetris->gravity_loop = uv_default_loop();
        tetris->gravity_interval_ms =
            calculate_gravity_interval_ms(tetris->level);

        uv_timer_init(tetris->gravity_loop, &tetris->gravity_timer);
        tetris->gravity_timer.data = tetris;

        return tetris;
}

/*
 * Game loop logic
 */

void tetris_run_event_loop(tetris_t *tetris) {
        uv_run(tetris->gravity_loop, UV_RUN_NOWAIT);
}

tetris_err_t tetris_step(tetris_t *tetris) {
        tetris_event_handler(tetris);

        if (!tetris->current_tetromino->active) {
                for (int r = 0; r < 4; r++) {
                        for (int c = 0; c < 4; c++) {
                                if (tetris->current_tetromino
                                        ->shapes[tetris->current_tetromino
                                                     ->rotation][r][c]) {
                                        int board_x = tetris->current_tetromino
                                                          ->position.x +
                                                      c;
                                        int board_y = tetris->current_tetromino
                                                          ->position.y +
                                                      r;

                                        if (board_x >= 0 && board_x < 10 &&
                                            board_y >= 0 && board_y < 20) {
                                                tetris
                                                    ->board[board_y][board_x] =
                                                    tetris->current_tetromino
                                                        ->shape_type +
                                                    1;
                                        }
                                }
                        }
                }
                int32_t lines_cleared = tetris_clear_lines(tetris);
                tetris_update_score(tetris, lines_cleared);

                if (tetris->current_tetromino->position.y <= 0) {
                        tetris->state = STATE_GAME_OVER;
                        return TETRIS_OK;
                }
                tetromino_destroy(tetris->current_tetromino);
                tetris->current_tetromino = tetris->next_tetromino;
                tetris->current_tetromino->active = true;
                tetris->current_tetromino->position.x = 3;
                tetris->current_tetromino->position.y = 0;
                tetris->current_tetromino->rotation = ROT_0;

                tetris->next_tetromino = tetromino_init();
                if (tetris->next_tetromino == NULL) {
                        return TETRIS_FAIL;
                }
        }

        return TETRIS_OK;
}

tetris_err_t tetris_event_handler(tetris_t *tetris) {
        switch (tetris->event) {
        case EVENT_NONE:
                break;
        case EVENT_DROP:
                tetris_drop(tetris);
                break;
        case EVENT_MOVE_DOWN:
                tetris_move(tetris, DOWN);
                break;
        case EVENT_MOVE_UP:
                tetris_rotate(tetris, ROT_CLOCKWISE);
                break;
        case EVENT_MOVE_LEFT:
                tetris_move(tetris, LEFT);
                break;
        case EVENT_MOVE_RIGHT:
                tetris_move(tetris, RIGHT);
                break;
        case EVENT_PAUSE:
                tetris->state = STATE_PAUSED;
                break;
        case EVENT_RESUME:
                tetris->state = STATE_PLAYING;
                break;
        case EVENT_QUIT:
                tetris_quit(tetris);
                break;
        default:
                return TETRIS_FAIL;
        }

        return TETRIS_OK;
}

/*
 * Tetris movement logic
 */
bool tetris_rotate(tetris_t *tetris, rotation_dir_t rotation_dir) {
        tetromino_t *tetro = tetris->current_tetromino;
        rotation_t current_rotation = tetro->rotation;
        rotation_t new_rotation;

        switch (rotation_dir) {
        case ROT_CLOCKWISE:
                if (current_rotation == ROT_270)
                        new_rotation = ROT_0;
                else
                        new_rotation = current_rotation + 1;
                break;
        case ROT_COUNTERCLOCKWISE:
                if (current_rotation == ROT_0)
                        new_rotation = ROT_270;
                else
                        new_rotation = current_rotation - 1;
                break;
        default:
                break;
        }
        tetris_collision_t collision = tetris_collision_check(
            tetris, tetro->position.x, tetro->position.y, new_rotation);

        if (!collision) {
                tetro->rotation = new_rotation;
                return true;
        } else {
                return false;
        }
}

bool tetris_drop(tetris_t *tetris) {
        bool move;

        while ((move = tetris_move(tetris, DOWN)) == true) {
                continue;
        }

        return false;
}

bool tetris_move(tetris_t *tetris, direction_t direction) {
        tetris_collision_t c = TETRIS_COLLISION_NONE;
        tetromino_t *tetro = tetris->current_tetromino;

        if (!tetro->active) {
                return false;
        }
        int32_t x = tetro->position.x;
        int32_t y = tetro->position.y;

        switch (direction) {
        case LEFT:
                x--;
                c = tetris_collision_check(tetris, x, y, tetro->rotation);
                if (c & (TETRIS_COLLISION_LEFT | TETRIS_COLLISION_TETROMINO))
                        return false;
                else {
                        tetris->current_tetromino->position.x--;
                        break;
                }
        case RIGHT:
                x++;
                c = tetris_collision_check(tetris, x, y, tetro->rotation);
                if (c & (TETRIS_COLLISION_RIGHT | TETRIS_COLLISION_TETROMINO))
                        return false;
                else
                        tetris->current_tetromino->position.x++;
                break;
        case DOWN:
                y++;
                c = tetris_collision_check(tetris, x, y, tetro->rotation);
                if (c &
                    (TETRIS_COLLISION_BOTTOM | TETRIS_COLLISION_TETROMINO)) {
                        tetris->current_tetromino->active = false;
                        return false;
                } else
                        tetris->current_tetromino->position.y++;
                break;
        default: {
                return false;
        }
        }
        return true;
}

/*
 * Gravity timer logic
 */
static uint64_t calculate_gravity_interval_ms(int level) {
        double seconds = (11.0 - level) / 10.0;
        if (seconds < 0.05)
                seconds = 0.05;
        return (uint64_t)(seconds * 1000);
}

static void gravity_callback(uv_timer_t *timer) {
        tetris_t *tetris = (tetris_t *)timer->data;

        if (tetris->state != STATE_PLAYING)
                return;

        tetris_move(tetris, DOWN);
}

/*
 * Game state logic
 */
void tetris_resume(tetris_t *tetris) {
        tetris->state = STATE_PLAYING;
        uv_timer_start(&tetris->gravity_timer, gravity_callback,
                       tetris->gravity_interval_ms,
                       tetris->gravity_interval_ms);
}

void tetris_pause(tetris_t *tetris) {
        tetris->state = STATE_PAUSED;
        uv_timer_stop(&tetris->gravity_timer);
}

void tetris_quit(tetris_t *tetris) {
        tetris->state = STATE_QUIT;
        uv_timer_stop(&tetris->gravity_timer);
        // uv_close((uv_handle_t *)&tetris->gravity_timer, NULL);

        tetromino_destroy(tetris->current_tetromino);
        tetromino_destroy(tetris->next_tetromino);
}

/*
 * Collision detection logic
 */

tetris_collision_t tetris_collision_check(tetris_t const *tetris, int32_t x,
                                          int32_t y, rotation_t rotation) {
        tetris_collision_t result = TETRIS_COLLISION_NONE;

        for (int r = 0; r < 4; r++) {
                for (int c = 0; c < 4; c++) {
                        if (tetris->current_tetromino->shapes[rotation][r][c]) {
                                int board_x = x + c;
                                int board_y = y + r;

                                if (board_x < 0) {
                                        result |= TETRIS_COLLISION_LEFT;
                                }
                                if (board_x >= tetris->width) {
                                        result |= TETRIS_COLLISION_RIGHT;
                                }
                                if (board_y >= tetris->height) {
                                        result |= TETRIS_COLLISION_BOTTOM;
                                }
                                if (board_y >= 0 && board_x < tetris->width &&
                                    board_y < tetris->height &&
                                    tetris->board[board_y][board_x]) {
                                        result |= TETRIS_COLLISION_TETROMINO;
                                }
                        }
                }
        }
        return result;
}

/*
 * Line clearing and scoring logic
 */
static bool is_line_complete(tetris_t const *tetris, int row) {
        for (int col = 0; col < tetris->width; col++) {
                if (tetris->board[row][col] == 0) {
                        return false;
                }
        }
        return true;
}

static void clear_line(tetris_t *tetris, int row) {
        for (int col = 0; col < tetris->width; col++) {
                tetris->board[row][col] = 0;
        }
}

static void shift_lines_down(tetris_t *tetris, int cleared_row) {
        for (int row = cleared_row; row > 0; row--) {
                for (int col = 0; col < tetris->width; col++) {
                        tetris->board[row][col] = tetris->board[row - 1][col];
                }
        }

        for (int col = 0; col < tetris->width; col++) {
                tetris->board[0][col] = 0;
        }
}

static int32_t tetris_clear_lines(tetris_t *tetris) {
        bool completed_lines[20] = {false};
        int32_t lines_cleared = 0;

        for (int32_t row = tetris->height - 1; row >= 0; row--) {
                if (is_line_complete(tetris, row)) {
                        completed_lines[row] = true;
                        lines_cleared++;
                }
        }

        if (lines_cleared == 0) {
                return 0;
        }

        bool was_playing = (tetris->state == STATE_PLAYING);
        if (was_playing)
                tetris_pause(tetris);

        // flash_completed_lines(tetris, completed_lines, 3);

        animate_lines_disappearing(tetris, completed_lines);

        for (int row = tetris->height - 1; row >= 0; row--) {
                if (completed_lines[row]) {
                        clear_line(tetris, row);
                        shift_lines_down(tetris, row);

                        for (int i = row; i > 0; i--) {
                                completed_lines[i] = completed_lines[i - 1];
                        }
                        completed_lines[0] = false;

                        row++;
                }
        }

        if (was_playing)
                tetris_resume(tetris);

        return lines_cleared;
}

static void tetris_update_score(tetris_t *tetris, int32_t lines_cleared) {
        if (lines_cleared == 0) {
                return;
        }

        tetris->lines_cleared += lines_cleared;

        int32_t line_score = 0;

        switch (lines_cleared) {
        case 1:
                line_score = 40 * (tetris->level + 1);
                break;
        case 2:
                line_score = 100 * (tetris->level + 1);
                break;
        case 3:
                line_score = 300 * (tetris->level + 1);
                break;
        case 4:
                line_score = 1200 * (tetris->level + 1);
                break;
        };
        tetris->score += line_score;

        int new_level = tetris->lines_cleared / 10;
        if (new_level > tetris->level) {
                tetris->level = new_level;
                tetris->gravity_interval_ms =
                    calculate_gravity_interval_ms(tetris->level);
                uv_timer_stop(&tetris->gravity_timer);
                uv_timer_start(&tetris->gravity_timer, gravity_callback,
                               tetris->gravity_interval_ms,
                               tetris->gravity_interval_ms);
        }
}

void flash_completed_lines(tetris_t *tetris, bool const *completed_lines,
                           int32_t flash_count) {
        for (int32_t flash = 0; flash < flash_count; flash++) {
                for (int32_t row = 0; row < tetris->height; row++) {
                        if (completed_lines[row]) {
                                for (int col = 0; col < tetris->width; col++) {

                                        int32_t tetromino_type =
                                            tetris->board[row][col];

                                        if (tetromino_type > 0) {
                                                int32_t screen_x =
                                                    2 * (col * 2);
                                                int32_t screen_y = 2 + row;
                                                attron(COLOR_PAIR(
                                                    tetromino_type + 1));
                                                mvaddch(screen_y, screen_x,
                                                        ACS_BLOCK);
                                                addch(ACS_BLOCK);
                                                attroff(COLOR_PAIR(
                                                    tetromino_type + 1));
                                        }
                                }
                        }
                }
                refresh();
                usleep(150000);
        }
}

void animate_lines_disappearing(tetris_t const *tetris,
                                bool const *completed_lines) {
        for (int32_t step = 0; step < tetris->width / 2; step++) {
                for (int32_t row = 0; row < tetris->height; row++) {
                        if (completed_lines[row]) {
                                int32_t left_col = step;
                                int32_t right_col = tetris->width - 1 - step;

                                if (left_col < tetris->width) {
                                        int screen_x = 2 + (left_col * 2);
                                        int screen_y = 2 + row;
                                        mvprintw(screen_y, screen_x, "  ");
                                }
                                if (right_col >= 0 && right_col != left_col) {
                                        int screen_x = 2 + (right_col * 2);
                                        int screen_y = 2 + row;
                                        mvprintw(screen_y, screen_x, "  ");
                                }
                        }
                }
                refresh();
                usleep(80000);
        }
}
