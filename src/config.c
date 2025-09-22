#include "tetris.h"
#include <menu.h>
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void reset_config_to_defaults(game_config_t *config) {
        config->enable_ghost_piece = true;
        config->starting_level = 0;
        config->show_next_piece = true;
        config->enable_sound = false;

        config->key_left = 'a';
        config->key_right = 'd';
        config->key_down = 's';
        config->key_rotate = 'w';
        config->key_drop = ' ';
        config->key_pause = 'p';

        config->show_controls = true;
        config->animation_speed = 3;

        config->board_width = 10;
        config->board_height = 20;
        config->lines_per_level = 10;
}

void load_config(game_config_t *config) {
        FILE *file = fopen(CONFIG_FILE, "rb");
        if (file == NULL) {
                reset_config_to_defaults(config);
                return;
        }

        size_t read = fread(config, sizeof(game_config_t), 1, file);
        fclose(file);

        if (read != 1) {
                reset_config_to_defaults(config);
        }
}

void save_config(game_config_t const *config) {
        FILE *file = fopen(CONFIG_FILE, "wb");
        if (file == NULL) {
                return;
        }

        fwrite(config, sizeof(game_config_t), 1, file);
        fclose(file);
}

bool confirm_action(const char *message) {
        WINDOW *confirm_win;
        int ch;
        bool result = false;

        confirm_win = newwin(8, 50, 10, 15);
        keypad(confirm_win, TRUE);

        box(confirm_win, 0, 0);
        mvwprintw(confirm_win, 2, 2, "Confirmation");
        mvwprintw(confirm_win, 4, 2, "%s", message);
        mvwprintw(confirm_win, 6, 2, "Press Y to confirm, N to cancel");

        wrefresh(confirm_win);

        while ((ch = wgetch(confirm_win)) != 'n' && ch != 'N' && ch != 27) {
                if (ch == 'y' || ch == 'Y') {
                        result = true;
                        break;
                }
        }

        delwin(confirm_win);
        clear();
        refresh();
        return result;
}

void clear_all_high_scores(high_scores_t *scores) {
        if (confirm_action("Clear all high scores? This cannot be undone!")) {
                scores->count = 0;
                memset(scores->entries, 0, sizeof(scores->entries));
                save_high_scores(scores);

                WINDOW *msg_win = newwin(6, 40, 12, 20);
                box(msg_win, 0, 0);
                mvwprintw(msg_win, 2, 8, "High scores cleared!");
                mvwprintw(msg_win, 4, 8, "Press any key...");
                wrefresh(msg_win);
                wgetch(msg_win);
                delwin(msg_win);
                clear();
                refresh();
        }
}

int get_key_input(const char *prompt) {
        WINDOW *key_win;
        int ch;

        key_win = newwin(8, 50, 10, 15);
        keypad(key_win, TRUE);

        box(key_win, 0, 0);
        mvwprintw(key_win, 2, 2, "Key Configuration");
        mvwprintw(key_win, 4, 2, "%s", prompt);
        mvwprintw(key_win, 6, 2, "Press the key you want to use...");

        wrefresh(key_win);

        ch = wgetch(key_win);

        delwin(key_win);
        clear();
        refresh();
        return ch;
}

void config_gameplay_menu(game_config_t *config) {
        ITEM **items;
        MENU *menu;
        WINDOW *menu_win;
        int choice = -1;
        int c;
        char ghost_str[20], level_str[20], next_str[20], sound_str[20];

        while (true) {
                snprintf(ghost_str, sizeof(ghost_str), "Ghost Piece: %s",
                         config->enable_ghost_piece ? "ON" : "OFF");
                snprintf(level_str, sizeof(level_str), "Starting Level: %d",
                         config->starting_level);
                snprintf(next_str, sizeof(next_str), "Show Next Piece: %s",
                         config->show_next_piece ? "ON" : "OFF");
                snprintf(sound_str, sizeof(sound_str), "Sound: %s",
                         config->enable_sound ? "ON" : "OFF");

                items = (ITEM **)calloc(6, sizeof(ITEM *));
                if (items == NULL) {
                        return;
                }
                items[0] = new_item(ghost_str, "Toggle ghost piece visibility");
                items[1] = new_item(level_str, "Change starting level (0-9)");
                items[2] = new_item(next_str, "Toggle next piece preview");
                items[3] = new_item(sound_str, "Toggle sound effects");
                items[4] = new_item("Back", "Return to main config menu");
                items[5] = (ITEM *)NULL;

                menu = new_menu((ITEM **)items);
                menu_win = newwin(12, 50, 6, 15);
                keypad(menu_win, TRUE);

                set_menu_win(menu, menu_win);
                set_menu_sub(menu, derwin(menu_win, 6, 38, 3, 1));
                set_menu_format(menu, 5, 1);
                set_menu_mark(menu, " > ");

                box(menu_win, 0, 0);
                mvwprintw(menu_win, 1, 16, "Gameplay Settings");
                mvwprintw(menu_win, 2, 1, "Press Enter to toggle/change");

                post_menu(menu);
                wrefresh(menu_win);

                while ((c = wgetch(menu_win)) != KEY_F(1)) {
                        switch (c) {
                        case KEY_DOWN:
                        case 'j':
                                menu_driver(menu, REQ_DOWN_ITEM);
                                break;
                        case KEY_UP:
                        case 'k':
                                menu_driver(menu, REQ_UP_ITEM);
                                break;
                        case 10:
                        case 13:
                                choice = item_index(current_item(menu));
                                switch (choice) {
                                case 0:
                                        config->enable_ghost_piece =
                                            !config->enable_ghost_piece;
                                        goto refresh_menu;
                                case 1: {
                                        WINDOW *level_win =
                                            newwin(6, 30, 12, 25);
                                        box(level_win, 0, 0);
                                        mvwprintw(level_win, 2, 2,
                                                  "Enter level (0-9): ");
                                        wrefresh(level_win);
                                        echo();
                                        curs_set(1);
                                        char level_input[3];
                                        wgetnstr(level_win, level_input, 2);
                                        noecho();
                                        curs_set(0);
                                        int new_level = atoi(level_input);
                                        if (new_level >= 0 && new_level <= 9) {
                                                config->starting_level =
                                                    new_level;
                                        }
                                        delwin(level_win);
                                        goto refresh_menu;
                                }
                                case 2:
                                        config->show_next_piece =
                                            !config->show_next_piece;
                                        goto refresh_menu;
                                case 3:
                                        config->enable_sound =
                                            !config->enable_sound;
                                        goto refresh_menu;
                                case 4:
                                        goto cleanup;
                                }
                                break;
                        case 27:
                        case 'q':
                                goto cleanup;
                        }
                        wrefresh(menu_win);
                }
        refresh_menu:
                unpost_menu(menu);
                free_menu(menu);
                menu = NULL;
                for (int i = 0; i < 5; i++)
                        free_item(items[i]);
                free(items);
                items = NULL;
                delwin(menu_win);
                continue;
        }
cleanup:
        unpost_menu(menu);
        free_menu(menu);
        menu = NULL;
        for (int i = 0; i < 5; ++i) {
                free_item(items[i]);
                items[i] = NULL;
        }
        free(items);
        items = NULL;
        delwin(menu_win);
        clear();
        refresh();
}

void config_controls_menu(game_config_t *config) {
        ITEM **items;
        MENU *menu;
        WINDOW *menu_win;
        int choice = -1;
        int c;
        char left_str[30], right_str[30], down_str[30], rotate_str[30],
            drop_str[30], pause_str[30];

        while (true) {
                snprintf(left_str, sizeof(left_str), "Move Left: %c",
                         config->key_left);
                snprintf(right_str, sizeof(right_str), "Move Right: %c",
                         config->key_right);
                snprintf(down_str, sizeof(down_str), "Soft Drop: %c",
                         config->key_down);
                snprintf(rotate_str, sizeof(rotate_str), "Rotate: %c",
                         config->key_rotate);
                snprintf(drop_str, sizeof(drop_str), "Hard Drop: %c",
                         (config->key_drop == ' ') ? '_' : config->key_drop);
                snprintf(pause_str, sizeof(pause_str), "Pause: %c",
                         config->key_pause);

                items = (ITEM **)calloc(8, sizeof(ITEM *));
                if (items == NULL)
                        return;
                items[0] = new_item(left_str, "Change left movement key");
                items[1] = new_item(right_str, "Change right movement key");
                items[2] = new_item(down_str, "Change soft drop key");
                items[3] = new_item(rotate_str, "Change rotation key");
                items[4] = new_item(drop_str, "Change hard drop key");
                items[5] = new_item(pause_str, "Change pause key");
                items[6] = new_item("Back", "Change left movement key");
                items[7] = (ITEM *)NULL;

                menu = new_menu((ITEM **)items);
                menu_win = newwin(14, 50, 5, 15);
                keypad(menu_win, TRUE);

                set_menu_win(menu, menu_win);
                set_menu_sub(menu, derwin(menu_win, 8, 38, 3, 1));
                set_menu_format(menu, 7, 1);
                set_menu_mark(menu, " > ");

                box(menu_win, 0, 0);
                mvwprintw(menu_win, 1, 17, "Control Settings");
                mvwprintw(menu_win, 2, 1, "Press Enter to change key");

                post_menu(menu);
                wrefresh(menu_win);

                while ((c = wgetch(menu_win)) != KEY_F(1)) {
                        switch (c) {
                        case KEY_DOWN:
                        case 'j':
                                menu_driver(menu, REQ_DOWN_ITEM);
                                break;
                        case KEY_UP:
                        case 'k':
                                menu_driver(menu, REQ_UP_ITEM);
                                break;
                        case 10:
                        case 13:
                                choice = item_index(current_item(menu));
                                switch (choice) {
                                case 0:
                                        config->key_left = get_key_input(
                                            "Press key for MOVE LEFT:");
                                        goto refresh_menu;
                                case 1:
                                        config->key_right = get_key_input(
                                            "Press key for MOVE RIGHT:");
                                        goto refresh_menu;
                                case 2:
                                        config->key_down = get_key_input(
                                            "Press key for SOFT DROP:");
                                        goto refresh_menu;
                                case 3:
                                        config->key_rotate = get_key_input(
                                            "Press key for ROTATE:");
                                        goto refresh_menu;
                                case 4:
                                        config->key_down = get_key_input(
                                            "Press key for HARD DROP:");
                                        goto refresh_menu;
                                case 5:
                                        config->key_pause = get_key_input(
                                            "Press key for PAUSE:");
                                        goto refresh_menu;
                                case 6:
                                        goto cleanup;
                                }
                                break;
                        case 27:
                        case 'q':
                                goto cleanup;
                        }
                        wrefresh(menu_win);
                }
        refresh_menu:
                unpost_menu(menu);
                free_menu(menu);
                menu = NULL;
                for (int i = 0; i < 7; ++i) {
                        free_item(items[i]);
                        items[i] = NULL;
                }
                free(items);
                items = NULL;
                delwin(menu_win);
                continue;
        }
cleanup:
        unpost_menu(menu);
        free_menu(menu);
        menu = NULL;
        for (int i = 0; i < 7; ++i) {
                free_item(items[i]);
                items[i] = NULL;
        }
        free(items);
        items = NULL;
        delwin(menu_win);
        clear();
        refresh();
}

void config_display_menu(game_config_t *config) {
        WINDOW *menu_win;
        ITEM **items;
        MENU *menu;
        int choice = -1;
        int c;
        char board_width_str[30], board_height_str[30], animation_speed_str[30],
            show_controls_str[30];

        while (true) {
                snprintf(board_width_str, sizeof(board_width_str),
                         "Board Width: %d", config->board_width);
                snprintf(board_height_str, sizeof(board_height_str),
                         "Board Height: %d", config->board_height);
                snprintf(animation_speed_str, sizeof(animation_speed_str),
                         "Animation Speed: %c", config->animation_speed);
                snprintf(show_controls_str, sizeof(show_controls_str),
                         "Show Controls: %c", config->key_rotate);

                items = (ITEM **)calloc(8, sizeof(ITEM *));
                if (items == NULL)
                        return;
                items[0] = new_item("Board Width", "Set custom board width");
                items[1] = new_item("Board Height", "Set cusom board height");
                items[2] =
                    new_item("Animation Speed", "Set animation speed (1-5)");
                items[3] = new_item("Show Controls", "Show controls on screen");
                items[4] = new_item("Back", "Change left movement key");
                items[5] = (ITEM *)NULL;

                menu = new_menu((ITEM **)items);
                menu_win = newwin(14, 50, 5, 15);
                keypad(menu_win, TRUE);

                set_menu_win(menu, menu_win);
                set_menu_sub(menu, derwin(menu_win, 8, 38, 3, 1));
                set_menu_format(menu, 5, 1);
                set_menu_mark(menu, " > ");

                box(menu_win, 0, 0);
                mvwprintw(menu_win, 1, 17, "Display Settings");
                mvwprintw(menu_win, 2, 1, "Press Enter to change key");

                post_menu(menu);
                wrefresh(menu_win);

                while ((c = wgetch(menu_win)) != KEY_F(1)) {
                        switch (c) {
                        case KEY_DOWN:
                        case 'j':
                                menu_driver(menu, REQ_DOWN_ITEM);
                                break;
                        case KEY_UP:
                        case 'k':
                                menu_driver(menu, REQ_UP_ITEM);
                                break;
                        case 10:
                        case 13:
                                choice = item_index(current_item(menu));
                                switch (choice) {
                                case 0:
                                        config->board_width =
                                            get_key_input("Enter board width:");
                                        goto refresh_menu;
                                case 1:
                                        config->board_height = get_key_input(
                                            "Enter board height:");
                                        goto refresh_menu;
                                case 2:
                                        config->animation_speed = get_key_input(
                                            "Enter animation speed (1-5):");
                                        goto refresh_menu;
                                case 3:
                                        config->show_controls = get_key_input(
                                            "Show controls on menu:");
                                        goto refresh_menu;
                                case 4:
                                        goto cleanup;
                                }
                                break;
                        case 27:
                        case 'q':
                                goto cleanup;
                        }
                        wrefresh(menu_win);
                }
        refresh_menu:
                unpost_menu(menu);
                free_menu(menu);
                menu = NULL;
                for (int i = 0; i < 5; ++i) {
                        free_item(items[i]);
                        items[i] = NULL;
                }
                free(items);
                items = NULL;
                delwin(menu_win);
                continue;
        }
cleanup:
        unpost_menu(menu);
        free_menu(menu);
        menu = NULL;
        for (int i = 0; i < 5; ++i) {
                free_item(items[i]);
                items[i] = NULL;
        }
        free(items);
        items = NULL;
        delwin(menu_win);
        clear();
        refresh();
}

void show_config_menu(game_config_t *config, high_scores_t *scores) {
        ITEM **items;
        MENU *menu;
        WINDOW *menu_win;
        int choice = -1;
        int c;

        while (true) {
                items = (ITEM **)calloc(8, sizeof(ITEM *));
                if (items == NULL)
                        return;
                items[0] =
                    new_item("Gameplay Settings", "Game rules and features");
                items[1] =
                    new_item("Control Settings", "Customize keyboard controls");
                items[2] = new_item("Display Settings", "Visual preferences");
                items[3] =
                    new_item("Advanced Settings", "Board size and difficulty");
                items[4] =
                    new_item("Clear High Scores", "Delete all saved scores");
                items[5] =
                    new_item("Reset to Defaults", "Restore default settings");
                items[6] = new_item("Back", "Return to main menu");
                items[7] = (ITEM *)NULL;

                menu = new_menu((ITEM **)items);
                menu_win = newwin(14, 60, 5, 10);
                keypad(menu_win, TRUE);

                set_menu_win(menu, menu_win);
                set_menu_sub(menu, derwin(menu_win, 8, 48, 3, 1));
                set_menu_format(menu, 7, 1);
                set_menu_mark(menu, " > ");

                clear();
                mvprintw(2, 28, "CONFIGURATION MENU");
                mvprintw(3, 25, "========================");

                box(menu_win, 0, 0);
                mvwprintw(menu_win, 1, 22, "Configuration");
                mvwprintw(menu_win, 2, 1, "Select category to configure:");

                post_menu(menu);
                wrefresh(menu_win);
                refresh();

                while ((c = wgetch(menu_win)) != KEY_F(1)) {
                        switch (c) {
                        case KEY_DOWN:
                        case 'j':
                                menu_driver(menu, REQ_DOWN_ITEM);
                                break;
                        case KEY_UP:
                        case 'k':
                                menu_driver(menu, REQ_UP_ITEM);
                                break;
                        case 10:
                        case 13:
                                choice = item_index(current_item(menu));
                                unpost_menu(menu);
                                free_menu(menu);
                                menu = NULL;
                                for (int i = 0; i < 7; ++i) {
                                        free_item(items[i]);
                                        items[i] = NULL;
                                }
                                free(items);
                                items = NULL;
                                delwin(menu_win);

                                switch (choice) {
                                case 0:
                                        config_gameplay_menu(config);
                                        save_config(config);
                                        break;
                                case 1:
                                        config_controls_menu(config);
                                        save_config(config);
                                        break;
                                case 2:
                                        config_display_menu(config);
                                        save_config(config);
                                        break;
                                case 3:
                                        // config_advanced_menu(config);
                                        // save_config(config);
                                        break;
                                case 4:
                                        clear_all_high_scores(scores);
                                        break;
                                case 5:
                                        if (confirm_action("Reset all settings "
                                                           "to defaults?")) {
                                                reset_config_to_defaults(
                                                    config);
                                                save_config(config);
                                        }
                                        break;
                                case 6:
                                        return;
                                }
                                goto menu_loop;
                        case 27:
                        case 'q':
                                goto cleanup;
                        }
                        wrefresh(menu_win);
                }
        menu_loop:
                continue;
        }

cleanup:
        unpost_menu(menu);
        free_menu(menu);
        menu = NULL;
        for (int i = 0; i < 7; ++i) {
                free_item(items[i]);
                items[i] = NULL;
        }
        free(items);
        items = NULL;
        delwin(menu_win);
        clear();
        refresh();
}
