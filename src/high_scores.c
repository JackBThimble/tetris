#include "tetris.h"
#include <menu.h>
#include <ncurses.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void load_high_scores(high_scores_t *scores) {
        FILE *file = fopen(HIGH_SCORE_FILE, "rb");
        if (file == NULL) {
                scores->count = 0;
                memset(scores->entries, 0, sizeof(scores->entries));
                return;
        }

        size_t read = fread(scores, sizeof(high_scores_t), 1, file);
        fclose(file);

        if (read != 1) {
                scores->count = 0;
                memset(scores->entries, 0, sizeof(scores->entries));
        }

        if (scores->count > MAX_HIGH_SCORES) {
                scores->count = MAX_HIGH_SCORES;
        }
}

void save_high_scores(high_scores_t const *scores) {
        FILE *file = fopen(HIGH_SCORE_FILE, "wb");
        if (file == NULL) {
                return;
        }

        fwrite(scores, sizeof(high_scores_t), 1, file);
        fclose(file);
}

bool is_high_score(high_scores_t *scores, uint32_t score) {
        if (scores->count < MAX_HIGH_SCORES) {
                return true;
        }

        return score > scores->entries[scores->count - 1].score;
}

void add_high_score(high_scores_t *scores, const char *name, uint32_t score,
                    uint32_t level, uint32_t lines) {
        high_score_entry_t new_entry;
        strncpy(new_entry.name, name, MAX_NAME_LENGTH - 1);
        new_entry.name[MAX_NAME_LENGTH - 1] = '\0';
        new_entry.score = score;
        new_entry.level = level;
        new_entry.lines = lines;

        int pos = 0;
        while (pos < scores->count && scores->entries[pos].score >= score) {
                pos++;
        }

        if (pos < MAX_HIGH_SCORES) {
                int entries_to_move = scores->count - pos;
                if (entries_to_move > 0 && pos < MAX_HIGH_SCORES - 1) {
                        if (entries_to_move > MAX_HIGH_SCORES - pos - 1) {
                                entries_to_move = MAX_HIGH_SCORES - pos - 1;
                        }
                        memmove(&scores->entries[pos + 1],
                                &scores->entries[pos],
                                entries_to_move * sizeof(high_score_entry_t));
                }

                scores->entries[pos] = new_entry;
                if (scores->count < MAX_HIGH_SCORES) {
                        scores->count++;
                }
        }
}

void get_player_name(char *name, int max_length) {
        clear();
        mvprintw(10, 20, "NEW HIGH SCORE!");
        mvprintw(12, 20, "Enter your name: ");
        refresh();

        echo();
        curs_set(1);

        getnstr(name, max_length - 1);

        noecho();
        curs_set(0);

        name[max_length - 1] = '\0';

        if (strlen(name) == 0) {
                strcpy(name, "Anonymous");
        }
}

menu_option_t show_main_menu(void) {
        ITEM **items;
        MENU *menu;
        WINDOW *menu_win;
        int choice = -1;
        int c;

        items = (ITEM **)calloc(4, sizeof(ITEM *));
        if (items == NULL)
                return MENU_QUIT;
        items[0] = new_item("Play Game", "Start a new Tetris game");
        items[1] = new_item("High Scores", "View the leaderboard");
        items[2] = new_item("Configuration", "Change game settings");
        items[3] = new_item("Quit", "Exit the game");
        items[4] = (ITEM *)NULL;

        menu = new_menu((ITEM **)items);

        menu_win = newwin(15, 50, 8, 25);
        keypad(menu_win, TRUE);

        set_menu_win(menu, menu_win);
        set_menu_sub(menu, derwin(menu_win, 6, 38, 3, 1));
        set_menu_format(menu, 3, 1);

        set_menu_mark(menu, " > ");

        clear();
        mvprintw(4, 25, "████████ ███████ ████████ ██████  ██ ███████");
        mvprintw(5, 25, "   ██    ██         ██    ██   ██ ██ ██     ");
        mvprintw(6, 25, "   ██    █████      ██    ██████  ██ ███████");
        mvprintw(7, 25, "   ██    ██         ██    ██   ██ ██      ██");
        mvprintw(8, 25, "   ██    ███████    ██    ██   ██ ██ ███████");

        box(menu_win, 0, 0);
        mvwprintw(menu_win, 1, 18, "Main Menu");
        mvwprintw(menu_win, 2, 1,
                  "Use arrow keys to navigate, Enter to select");

        post_menu(menu);
        wrefresh(menu_win);
        refresh();

        while ((c = wgetch(menu_win)) != KEY_F(1)) {
                switch (c) {
                case KEY_DOWN:
                case 'j':
                case 's':
                        menu_driver(menu, REQ_DOWN_ITEM);
                        break;
                case KEY_UP:
                case 'k':
                case 'w':
                        menu_driver(menu, REQ_UP_ITEM);
                        break;
                case 10:  // ENTER
                case 13:  // RETURN
                case ' ': // SPACE
                        choice = item_index(current_item(menu));
                        goto cleanup;
                case 'q':
                case 27: // ESC
                        choice = MENU_QUIT;
                        goto cleanup;
                }
                wrefresh(menu_win);
        }
cleanup:
        unpost_menu(menu);
        free_menu(menu);
        for (int i = 0; i < 4; ++i)
                free_item(items[i]);
        free(items);
        delwin(menu_win);
        clear();
        refresh();

        return (choice >= 0) ? choice : MENU_QUIT;
}

void show_high_scores(high_scores_t *scores) {
        WINDOW *score_win;
        clear();

        score_win = newwin(20, 70, 2, 5);
        keypad(score_win, TRUE);

        box(score_win, 0, 0);
        mvwprintw(score_win, 1, 28, "HIGH SCORES");
        mvwprintw(score_win, 2, 20, "========================");
        mvwprintw(score_win, 4, 5,
                  "Rank  Name              Score        Level  Lines");
        mvwprintw(score_win, 5, 5,
                  "====  ================  ===========  =====  =====");

        for (int i = 0; i < scores->count; i++) {
                mvwprintw(score_win, 6 + i, 5, "%2d.    %-16s  %8u   %3u  %5u",
                          i + 1, scores->entries[i].name,
                          scores->entries[i].score, scores->entries[i].level,
                          scores->entries[i].lines);
        }

        if (scores->count == 0) {
                mvwprintw(score_win, 10, 28, "No scores yet!");
        }

        mvwprintw(score_win, 18, 20, "Press any key to return to menu");

        wrefresh(score_win);
        wgetch(score_win);

        delwin(score_win);
        clear();
        refresh();
}

void show_game_over(tetris_t *tetris, high_scores_t *scores) {
        clear();

        mvprintw(8, 35, "GAME OVER");
        mvprintw(10, 30, "Final Score: %u", tetris->score);
        mvprintw(11, 30, "Level: %u", tetris->level);
        mvprintw(12, 30, "Lines: %u", tetris->lines_cleared);

        if (is_high_score(scores, tetris->score)) {
                char name[MAX_NAME_LENGTH];
                get_player_name(name, MAX_NAME_LENGTH);
                add_high_score(scores, name, tetris->score, tetris->level,
                               tetris->lines_cleared);
                save_high_scores(scores);

                clear();
                mvprintw(10, 28, "Congratulations! New high score!");
                mvprintw(12, 30, "Score: %u", tetris->score);
                mvprintw(14, 30, "Press any key to continue");
                refresh();
                getch();
        } else {
                mvprintw(14, 30, "Press any key to continue");
                refresh();
                getch();
        }
}
