#include "tetris.h"
#include "tetris_draw.h"
#include <locale.h>
#include <ncurses.h>
#include <stdlib.h>
#include <unistd.h>

void init_colors(void);
void handle_input(tetris_t *tetris);

void init_colors(void) {
        start_color();
        init_pair(1, COLOR_CYAN, COLOR_CYAN);
        init_pair(2, COLOR_YELLOW, COLOR_YELLOW);
        init_pair(3, COLOR_MAGENTA, COLOR_MAGENTA);
        init_pair(4, COLOR_GREEN, COLOR_GREEN);
        init_pair(5, COLOR_RED, COLOR_RED);
        init_pair(6, COLOR_BLUE, COLOR_BLUE);
        init_pair(7, COLOR_WHITE, COLOR_WHITE);
        init_pair(8, COLOR_WHITE, COLOR_WHITE);

        init_pair(9, COLOR_CYAN, COLOR_BLACK);
        init_pair(10, COLOR_YELLOW, COLOR_BLACK);
        init_pair(11, COLOR_MAGENTA, COLOR_BLACK);
        init_pair(12, COLOR_GREEN, COLOR_BLACK);
        init_pair(13, COLOR_RED, COLOR_BLACK);
        init_pair(14, COLOR_BLUE, COLOR_BLACK);
        init_pair(15, COLOR_WHITE, COLOR_BLACK);
}

void handle_input(tetris_t *tetris) {
        int ch = getch();
        tetris->event = EVENT_NONE;

        switch (ch) {
        case 'a':
        case KEY_LEFT:
        case 'h':
                tetris->event = EVENT_MOVE_LEFT;
                break;
        case 'd':
        case KEY_RIGHT:
        case 'l':
                tetris->event = EVENT_MOVE_RIGHT;
                break;
        case 's':
        case KEY_DOWN:
        case 'j':
                tetris->event = EVENT_MOVE_DOWN;
                break;
        case 'w':
        case KEY_UP:
        case 'k':
                tetris->event = EVENT_MOVE_UP;
                break;
        case ' ':
                tetris->event = EVENT_DROP;
                break;
        case 'p':
                if (tetris->state == STATE_PLAYING)
                        tetris->event = EVENT_PAUSE;
                else if (tetris->state == STATE_PAUSED)
                        tetris->event = EVENT_RESUME;
                break;
        case 'g':
                tetris->tetris_config.enable_ghost_piece =
                    !tetris->tetris_config.enable_ghost_piece;
                break;
        case 'q':
        case 27: // ESC
                tetris->event = EVENT_QUIT;
                break;
        default:
                break;
        }
}

void game_loop(high_scores_t *scores, game_config_t const *config) {
        tetris_t *tetris = NULL;
        tetris_config_t tetris_config = {
            .board_height = config->board_height,
            .board_width = config->board_width,
            .enable_ghost_piece = config->enable_ghost_piece,
            .starting_level = config->starting_level,
        };

        tetris = tetris_init(&tetris_config);
        if (tetris == NULL) {
                return;
        }
        tetris_resume(tetris);

        while (tetris->state != STATE_QUIT) {
                handle_input(tetris);
                tetris_run_event_loop(tetris);
                tetris_step(tetris);
                draw_game(tetris);
                usleep(50000);
        }

        show_game_over(tetris, scores);

        tetris_quit(tetris);
        free(tetris);
}

int main(int argc, char **argv) {
        setlocale(LC_ALL, "");
        initscr();
        cbreak();
        noecho();
        nodelay(stdscr, TRUE);
        keypad(stdscr, TRUE);
        curs_set(0);

        if (has_colors()) {
                init_colors();
        }

        high_scores_t scores;
        game_config_t config;
        load_high_scores(&scores);
        load_config(&config);

        while (true) {
                menu_option_t choice = show_main_menu();
                switch (choice) {
                case MENU_PLAY:
                        game_loop(&scores, &config);
                        break;
                case MENU_HIGH_SCORES:
                        show_high_scores(&scores);
                        break;
                case MENU_CONFIG:
                        show_config_menu(&config, &scores);
                        break;
                case MENU_QUIT:
                        goto cleanup;
                default:
                        break;
                }
        }

cleanup:

        endwin();
        return 0;
}
