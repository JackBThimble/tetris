#ifndef TETRIS_H_
#define TETRIS_H_

#include "tetris_err.h"
#include "tetromino.h"
#include <ncurses.h>
#include <stdbool.h>
#include <stdint.h>
#include <uv.h>

typedef enum {
        EVENT_NONE,
        EVENT_MOVE_DOWN,
        EVENT_MOVE_UP,
        EVENT_MOVE_RIGHT,
        EVENT_MOVE_LEFT,
        EVENT_DROP,
        EVENT_PAUSE,
        EVENT_RESUME,
        EVENT_QUIT
} tetris_event_t;

typedef enum {
        STATE_PLAYING,
        STATE_PAUSED,
        STATE_GAME_OVER,
        STATE_QUIT,
} tetris_state_t;

typedef enum {
        TETRIS_COLLISION_NONE = 0,
        TETRIS_COLLISION_LEFT = 1 << 0,
        TETRIS_COLLISION_RIGHT = 1 << 1,
        TETRIS_COLLISION_BOTTOM = 1 << 2,
        TETRIS_COLLISION_TETROMINO = 1 << 3,
} tetris_collision_t;

typedef struct {
        int board_width;
        int board_height;
        int starting_level;
        bool enable_ghost_piece;
        char controls[6];
} tetris_config_t;

typedef enum {
        MENU_PLAY,
        MENU_HIGH_SCORES,
        MENU_CONFIG,
        MENU_QUIT,
        MENU_MAX,
} menu_option_t;

typedef struct {
        uint32_t width;
        uint32_t height;
        uint32_t score;
        uint32_t speed;
        uint32_t speed_interval;
        uint32_t level;
        uint32_t lines_cleared;

        uint8_t board[20][10];

        tetris_state_t state;

        tetris_event_t event;

        tetris_config_t tetris_config;

        uv_loop_t *gravity_loop;
        uv_timer_t gravity_timer;
        uint64_t gravity_interval_ms;

        tetromino_t *current_tetromino;
        tetromino_t *next_tetromino;
} tetris_t;

/**
 * @brief Initializes tetris game with configuration parameters.
 *
 * @param config Pointer to configuration struct
 * @return Pointer to tetris instance
 */
tetris_t *tetris_init(tetris_config_t const *config);

/**
 * @brief Handles key presses and state changes for the game
 *
 * @param tetris Instance of tetris game
 * @return TETRIS_OK
 */

/**
 * @brief Runs tetris cycle
 * @param tetris Pointer to tetris instance
 * @return TETRIS_OK
 */
tetris_err_t tetris_step(tetris_t *tetris);

/**
 * @brief Runs tetris event loop (uses libuv)
 *
 * @param tetris Pointer to tetris instance
 */
void tetris_run_event_loop(tetris_t *tetris);

void tetris_quit(tetris_t *tetris);
void tetris_resume(tetris_t *tetris);
void tetris_pause(tetris_t *tetris);
tetris_collision_t tetris_collision_check(tetris_t const *tetris, int32_t x,
                                          int32_t y, rotation_t rotation);

#define MAX_HIGH_SCORES 10
#define MAX_NAME_LENGTH 16
#define HIGH_SCORE_FILE "tetris_scores.dat"

typedef struct {
        char name[MAX_NAME_LENGTH];
        uint32_t score;
        uint32_t level;
        uint32_t lines;
} high_score_entry_t;

typedef struct {
        high_score_entry_t entries[MAX_HIGH_SCORES];
        int count;
} high_scores_t;

void load_high_scores(high_scores_t *scores);
void save_high_scores(high_scores_t const *scores);
bool is_high_score(high_scores_t *scores, uint32_t score);
void add_high_score(high_scores_t *scores, const char *name, uint32_t score,
                    uint32_t level, uint32_t lines);
void get_player_name(char *name, int max_length);
menu_option_t show_main_menu(void);
void show_high_scores(high_scores_t *scores);
void show_game_over(tetris_t *tetris, high_scores_t *scores);

#define CONFIG_FILE "tetris_config.dat"
typedef struct {
        bool enable_ghost_piece;
        int32_t starting_level;
        bool show_next_piece;
        bool enable_sound;

        int key_left;
        int key_right;
        int key_down;
        int key_rotate;
        int key_drop;
        int key_pause;

        bool show_controls;
        int animation_speed;

        int board_width;
        int board_height;
        int lines_per_level;
} game_config_t;

typedef enum {
        CONFIG_GAMEPLAY,
        CONFIG_CONTROLS,
        CONFIG_DISPLAY,
        CONFIG_ADVANCED,
        CONFIG_RESET_SCORES,
        CONFIG_RESET_CONFIG,
        CONFIG_BACK,
        CONFIG_MAX,
} config_option_t;

void load_config(game_config_t *config);
void save_config(game_config_t const *config);
void reset_config_to_defaults(game_config_t *config);
void show_config_menu(game_config_t *config, high_scores_t *scores);
void config_gameplay_menu(game_config_t *config);
void config_controls_menu(game_config_t *config);
void config_display_menu(game_config_t *config);
void config_advanced_menu(game_config_t *config);
bool confirm_action(const char *message);
void clear_all_high_scores(high_scores_t *scores);
int get_key_input(const char *prompt);

#endif // TETRIS_H_
