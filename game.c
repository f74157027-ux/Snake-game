#include "game.h"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>

// -----------------------------------------------------------------------------
// DYNAMIC MEMORY MANAGEMENT
// -----------------------------------------------------------------------------
Map init_map(int width, int height) {
    Map map;
    map.width = (width < MIN_MAP_SIZE) ? MIN_MAP_SIZE : width;
    map.height = (height < MIN_MAP_SIZE) ? MIN_MAP_SIZE : height;

    map.grid = (int **)malloc(map.height * sizeof(int *));
    for (int i = 0; i < map.height; i++) {
        map.grid[i] = (int *)calloc(map.width, sizeof(int));
    }
    return map;
}

void free_map(Map *map) {
    if (map->grid != NULL) {
        for (int i = 0; i < map->height; i++) {
            free(map->grid[i]);
        }
        free(map->grid);
        map->grid = NULL;
    }
}

// -----------------------------------------------------------------------------
// RESOLUTION LOGIC
// -----------------------------------------------------------------------------
void apply_resolution(GameState *state) {
    int w = 900;
    int h = 700;

    switch (state->selected_res) {
        case RES_1920x1200: w = 1920; h = 1200; break;
        case RES_1920x1080: w = 1920; h = 1080; break;
        case RES_1600x900:  w = 1600; h = 900;  break;
        case RES_1280x720:  w = 1280; h = 720;  break;
        case RES_900x700:   w = 900;  h = 700;  break;
        default: break;
    }

    state->screen_width = w;
    state->screen_height = h;
    SetWindowSize(w, h);
}

// -----------------------------------------------------------------------------
// PROPORTIONAL RETRO TEXT HELPERS
// -----------------------------------------------------------------------------
void DrawRetroText(const GameState *state, const char *text, float posX, float posY, float baseFontSize, Color color) {
    float scale = (float)GetScreenHeight() / 700.0f;
    float fontSize = baseFontSize * scale;
    float spacing = 2.0f * scale;

    Vector2 pos = { posX, posY };
    DrawTextEx(state->font_retro, text, pos, fontSize, spacing, color);
}

void DrawRetroTextCentered(const GameState *state, const char *text, float posY, float baseFontSize, Color color) {
    float scale = (float)GetScreenHeight() / 700.0f;
    float fontSize = baseFontSize * scale;
    float spacing = 2.0f * scale;

    Vector2 size = MeasureTextEx(state->font_retro, text, fontSize, spacing);
    float posX = ((float)GetScreenWidth() - size.x) / 2.0f;
    Vector2 pos = { posX, posY };

    DrawTextEx(state->font_retro, text, pos, fontSize, spacing, color);
}

// -----------------------------------------------------------------------------
// INITIALIZATION
// -----------------------------------------------------------------------------
void init_game_state(GameState *state) {
    state->current_screen = SCREEN_TITLE;
    state->should_close = false;
    state->title_menu_selected = 0;
    state->selected_mode = MODE_CLASSIC;
    state->selected_res = RES_900x700;
    state->screen_width = 900;
    state->screen_height = 700;
    state->custom_w = DEFAULT_MAP_WIDTH;
    state->custom_h = DEFAULT_MAP_HEIGHT;
    state->is_custom_size = false;
    state->volume = 0.8f;
    state->is_fullscreen = false;
    state->score_p1 = 0;
    state->score_p2 = 0;
    state->winner_player = 0;
    state->map.grid = NULL;
}

void start_new_game(GameState *state) {
    free_map(&state->map);

    int w = state->is_custom_size ? state->custom_w : DEFAULT_MAP_WIDTH;
    int h = state->is_custom_size ? state->custom_h : DEFAULT_MAP_HEIGHT;
    if (w < MIN_MAP_SIZE) w = MIN_MAP_SIZE;
    if (h < MIN_MAP_SIZE) h = MIN_MAP_SIZE;

    state->map = init_map(w, h);

    state->player_count = (state->selected_mode == MODE_TWO_PLAYER) ? 2 : 1;
    state->score_p1 = 0;
    state->score_p2 = 0;
    state->winner_player = 0;

    state->snakes[0].length = 3;
    state->snakes[0].dir = DIR_RIGHT;
    state->snakes[0].lives = 1;
    state->snakes[0].move_speed = 0.15f;
    state->snakes[0].speed_timer = 0.0f;
    state->snakes[0].is_alive = true;
    state->snakes[0].color = GREEN;

    int start_x = state->snakes[0].length - 1;
    if (start_x >= w) start_x = w - 1;
    int start_y = h / 2;

    for (int i = 0; i < state->snakes[0].length; i++) {
        int px = start_x - i;
        if (px < 0) px = 0;
        state->snakes[0].body[i] = (GridPoint){ px, start_y };
    }

    if (state->player_count == 2) {
        state->snakes[1].length = 3;
        state->snakes[1].dir = DIR_LEFT;
        state->snakes[1].lives = 1;
        state->snakes[1].move_speed = 0.15f;
        state->snakes[1].speed_timer = 0.0f;
        state->snakes[1].is_alive = true;
        state->snakes[1].color = BLUE;

        int p2_x = w - state->snakes[1].length;
        if (p2_x < 0) p2_x = 0;
        int p2_y = h / 2;
        for (int i = 0; i < state->snakes[1].length; i++) {
            int px = p2_x + i;
            if (px >= w) px = w - 1;
            state->snakes[1].body[i] = (GridPoint){ px, p2_y };
        }
    }

    spawn_food(state);

    state->booster.active = false;
    state->portal.active = false;
    if (state->selected_mode == MODE_PORTAL) {
        spawn_portals(state);
    }

    state->current_screen = SCREEN_GAMEPLAY;
}

// -----------------------------------------------------------------------------
// SPAWNING LOGIC
// -----------------------------------------------------------------------------
void spawn_food(GameState *state) {
    bool valid = false;
    while (!valid) {
        state->food.x = rand() % state->map.width;
        state->food.y = rand() % state->map.height;
        
        valid = true;
        for (int p = 0; p < state->player_count; p++) {
            for (int i = 0; i < state->snakes[p].length; i++) {
                if (state->snakes[p].body[i].x == state->food.x &&
                    state->snakes[p].body[i].y == state->food.y) {
                    valid = false;
                    break;
                }
            }
        }
    }
}

void spawn_booster(GameState *state) {
    state->booster.pos.x = rand() % state->map.width;
    state->booster.pos.y = rand() % state->map.height;
    state->booster.type = (BoosterType)((rand() % 3) + 1);
    state->booster.active = true;
}

void spawn_portals(GameState *state) {
    state->portal.p1 = (GridPoint){ rand() % state->map.width, rand() % state->map.height };
    state->portal.p2 = (GridPoint){ rand() % state->map.width, rand() % state->map.height };
    state->portal.active = true;
}

// -----------------------------------------------------------------------------
// GAMEPLAY UPDATE & INTERACTIVE MENU BUTTONS
// -----------------------------------------------------------------------------
static float step_timer = 0.0f;

void update_game(GameState *state, float delta_time) {
    float win_w = (float)GetScreenWidth();
    float win_h = (float)GetScreenHeight();
    float scale = win_h / 700.0f;

    // 1. Advance Background Frame Loop
    state->bg_frame_timer += delta_time;
    if (state->bg_frame_timer >= state->bg_frame_speed) {
        state->bg_frame_timer = 0.0f;
        state->current_bg_frame = (state->current_bg_frame + 1) % BG_FRAME_COUNT;
    }

    // 2. Mouse Tracking Parallax Calculation
    Vector2 mouse = GetMousePosition();
    float center_x = win_w / 2.0f;
    float center_y = win_h / 2.0f;

    float norm_x = (mouse.x - center_x) / center_x;
    float norm_y = (mouse.y - center_y) / center_y;

    float max_shift = 35.0f * scale;
    state->bg_offset_x = norm_x * max_shift;
    state->bg_offset_y = norm_y * max_shift;

    Vector2 mousePos = GetMousePosition();

    // Global ESC key handling
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (state->current_screen == SCREEN_TITLE) {
            state->should_close = true;
            return;
        } else if (state->current_screen == SCREEN_OPTIONS || state->current_screen == SCREEN_MODE_SELECT) {
            state->current_screen = SCREEN_TITLE;
            return;
        } else if (state->current_screen == SCREEN_GAMEPLAY) {
            state->current_screen = SCREEN_MODE_SELECT;
            return;
        }
    }

    // 1. TITLE SCREEN INTERACTIVE BUTTONS
    if (state->current_screen == SCREEN_TITLE) {
        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
            state->title_menu_selected = (state->title_menu_selected - 1 + 3) % 3;
        }
        if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) {
            state->title_menu_selected = (state->title_menu_selected + 1) % 3;
        }

        float btn_w = 260.0f * scale;
        float btn_h = 50.0f * scale;
        Rectangle btn_start   = { (win_w - btn_w) / 2.0f, win_h * 0.42f, btn_w, btn_h };
        Rectangle btn_options = { (win_w - btn_w) / 2.0f, win_h * 0.52f, btn_w, btn_h };
        Rectangle btn_exit    = { (win_w - btn_w) / 2.0f, win_h * 0.62f, btn_w, btn_h };

        if (CheckCollisionPointRec(mousePos, btn_start))   state->title_menu_selected = 0;
        if (CheckCollisionPointRec(mousePos, btn_options)) state->title_menu_selected = 1;
        if (CheckCollisionPointRec(mousePos, btn_exit))    state->title_menu_selected = 2;

        bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool enterPressed = IsKeyPressed(KEY_ENTER);

        if ((clicked && CheckCollisionPointRec(mousePos, btn_start)) || (enterPressed && state->title_menu_selected == 0)) {
            state->current_screen = SCREEN_MODE_SELECT;
        } else if ((clicked && CheckCollisionPointRec(mousePos, btn_options)) || (enterPressed && state->title_menu_selected == 1) || IsKeyPressed(KEY_O)) {
            state->current_screen = SCREEN_OPTIONS;
        } else if ((clicked && CheckCollisionPointRec(mousePos, btn_exit)) || (enterPressed && state->title_menu_selected == 2) || IsKeyPressed(KEY_E)) {
            state->should_close = true;
        }
        return;
    }

    // 2. OPTIONS SCREEN
    if (state->current_screen == SCREEN_OPTIONS) {
        if (IsKeyPressed(KEY_ENTER)) state->current_screen = SCREEN_TITLE;
        if (IsKeyPressed(KEY_UP) && state->volume < 1.0f) { state->volume += 0.1f; SetMasterVolume(state->volume); }
        if (IsKeyPressed(KEY_DOWN) && state->volume > 0.0f) { state->volume -= 0.1f; SetMasterVolume(state->volume); }
        
        if (IsKeyPressed(KEY_RIGHT)) {
            state->selected_res = (state->selected_res + 1) % RES_COUNT;
            apply_resolution(state);
        }
        if (IsKeyPressed(KEY_LEFT)) {
            state->selected_res = (state->selected_res - 1 + RES_COUNT) % RES_COUNT;
            apply_resolution(state);
        }
        if (IsKeyPressed(KEY_F)) {
            state->is_fullscreen = !state->is_fullscreen;
            ToggleFullscreen();
        }
        return;
    }

    // 3. MODE SELECT INTERACTIVE BUTTONS
    if (state->current_screen == SCREEN_MODE_SELECT) {
        float box_w = 320.0f * scale;
        float box_h = 140.0f * scale;
        Rectangle box = { (win_w - box_w) / 2.0f, win_h * 0.25f, box_w, box_h };

        Rectangle btn_left  = { box.x - 75.0f * scale, box.y + (box_h - 50.0f * scale) / 2.0f, 55.0f * scale, 50.0f * scale };
        Rectangle btn_right = { box.x + box.width + 20.0f * scale, box.y + (box_h - 50.0f * scale) / 2.0f, 55.0f * scale, 50.0f * scale };
        Rectangle btn_size  = { (win_w - 240.0f * scale) / 2.0f, box.y + box_h + 35.0f * scale, 240.0f * scale, 40.0f * scale };
        Rectangle btn_play  = { (win_w - 220.0f * scale) / 2.0f, win_h - 90.0f * scale, 220.0f * scale, 50.0f * scale };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mousePos, btn_left))  state->selected_mode = (state->selected_mode - 1 + MODE_COUNT) % MODE_COUNT;
            if (CheckCollisionPointRec(mousePos, btn_right)) state->selected_mode = (state->selected_mode + 1) % MODE_COUNT;
            if (CheckCollisionPointRec(mousePos, btn_size))  state->is_custom_size = !state->is_custom_size;
            if (CheckCollisionPointRec(mousePos, btn_play))  { start_new_game(state); return; }
        }

        if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_LEFT)) state->selected_mode = (state->selected_mode - 1 + MODE_COUNT) % MODE_COUNT;
        if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_RIGHT)) state->selected_mode = (state->selected_mode + 1) % MODE_COUNT;
        if (IsKeyPressed(KEY_TAB)) state->is_custom_size = !state->is_custom_size;
        
        if (state->is_custom_size) {
            if (IsKeyPressed(KEY_W)) state->custom_h++;
            if (IsKeyPressed(KEY_S) && state->custom_h > MIN_MAP_SIZE) state->custom_h--;
            if (IsKeyPressed(KEY_D)) state->custom_w++;
            if (IsKeyPressed(KEY_A) && state->custom_w > MIN_MAP_SIZE) state->custom_w--;
        }

        if (IsKeyPressed(KEY_ENTER)) {
            start_new_game(state);
        }
        return;
    }

    if (state->current_screen == SCREEN_GAMEOVER || state->current_screen == SCREEN_WINNER) {
        if (IsKeyPressed(KEY_R)) start_new_game(state);
        if (IsKeyPressed(KEY_M)) state->current_screen = SCREEN_TITLE;
        return;
    }

    // Input P1 Controls
    if (IsKeyPressed(KEY_W) && state->snakes[0].dir != DIR_DOWN) state->snakes[0].dir = DIR_UP;
    if (IsKeyPressed(KEY_S) && state->snakes[0].dir != DIR_UP) state->snakes[0].dir = DIR_DOWN;
    if (IsKeyPressed(KEY_A) && state->snakes[0].dir != DIR_RIGHT) state->snakes[0].dir = DIR_LEFT;
    if (IsKeyPressed(KEY_D) && state->snakes[0].dir != DIR_LEFT) state->snakes[0].dir = DIR_RIGHT;

    // Input P2 Controls
    if (state->player_count == 2) {
        if (IsKeyPressed(KEY_UP) && state->snakes[1].dir != DIR_DOWN) state->snakes[1].dir = DIR_UP;
        if (IsKeyPressed(KEY_DOWN) && state->snakes[1].dir != DIR_UP) state->snakes[1].dir = DIR_DOWN;
        if (IsKeyPressed(KEY_LEFT) && state->snakes[1].dir != DIR_RIGHT) state->snakes[1].dir = DIR_LEFT;
        if (IsKeyPressed(KEY_RIGHT) && state->snakes[1].dir != DIR_LEFT) state->snakes[1].dir = DIR_RIGHT;
    }

    step_timer += delta_time;
    if (step_timer < state->snakes[0].move_speed) return;
    step_timer = 0.0f;

    for (int p = 0; p < state->player_count; p++) {
        Snake *s = &state->snakes[p];
        if (!s->is_alive) continue;

        GridPoint new_head = s->body[0];
        switch (s->dir) {
            case DIR_UP:    new_head.y--; break;
            case DIR_DOWN:  new_head.y++; break;
            case DIR_LEFT:  new_head.x--; break;
            case DIR_RIGHT: new_head.x++; break;
        }

        if (state->selected_mode == MODE_WALLESS || state->selected_mode == MODE_PORTAL) {
            new_head.x = (new_head.x + state->map.width) % state->map.width;
            new_head.y = (new_head.y + state->map.height) % state->map.height;
        } else {
            if (new_head.x < 0 || new_head.x >= state->map.width ||
                new_head.y < 0 || new_head.y >= state->map.height) {
                if (s->lives > 1) {
                    s->lives--;
                    new_head = s->body[0];
                } else {
                    s->is_alive = false;
                    continue;
                }
            }
        }

        if (state->selected_mode == MODE_PORTAL && state->portal.active) {
            if (new_head.x == state->portal.p1.x && new_head.y == state->portal.p1.y) {
                new_head = state->portal.p2;
            } else if (new_head.x == state->portal.p2.x && new_head.y == state->portal.p2.y) {
                new_head = state->portal.p1;
            }
        }

        for (int i = 0; i < s->length; i++) {
            if (s->body[i].x == new_head.x && s->body[i].y == new_head.y) {
                if (s->lives > 1) {
                    s->lives--;
                } else {
                    s->is_alive = false;
                }
                break;
            }
        }

        if (!s->is_alive) continue;

        for (int i = s->length - 1; i > 0; i--) {
            s->body[i] = s->body[i - 1];
        }
        s->body[0] = new_head;

        // EATING FOOD
        if (new_head.x == state->food.x && new_head.y == state->food.y) {
            if (p == 0) state->score_p1 += 10;
            else state->score_p2 += 10;

            if (state->selected_mode == MODE_REVERSE && s->length > 1) {
                for (int i = 0; i < s->length / 2; i++) {
                    GridPoint temp = s->body[i];
                    s->body[i] = s->body[s->length - 1 - i];
                    s->body[s->length - 1 - i] = temp;
                }
                if (s->length < MAX_SNAKE_LENGTH) {
                    s->body[s->length] = s->body[s->length - 1];
                    s->length++;
                }
                if (s->body[0].x > s->body[1].x) s->dir = DIR_RIGHT;
                else if (s->body[0].x < s->body[1].x) s->dir = DIR_LEFT;
                else if (s->body[0].y > s->body[1].y) s->dir = DIR_DOWN;
                else if (s->body[0].y < s->body[1].y) s->dir = DIR_UP;
            } else {
                if (s->length < MAX_SNAKE_LENGTH) {
                    s->body[s->length] = s->body[s->length - 1];
                    s->length++;
                }
            }

            spawn_food(state);

            if (!state->booster.active && (rand() % 4 == 0)) {
                spawn_booster(state);
            }
        }

        if (state->booster.active && new_head.x == state->booster.pos.x && new_head.y == state->booster.pos.y) {
            switch (state->booster.type) {
                case BOOSTER_SPEED: s->move_speed = 0.08f; s->speed_timer = 5.0f; break;
                case BOOSTER_SIZE_REDUCER: if (s->length > 3) s->length -= 2; break;
                case BOOSTER_EXTRA_LIFE: s->lives++; break;
                default: break;
            }
            state->booster.active = false;
        }

        if (s->speed_timer > 0) {
            s->speed_timer -= delta_time;
            if (s->speed_timer <= 0) s->move_speed = 0.15f;
        }

        if (s->length >= state->map.width * state->map.height) {
            state->winner_player = p + 1;
            state->current_screen = SCREEN_WINNER;
            return;
        }
    }

    if (state->player_count == 1 && !state->snakes[0].is_alive) {
        state->current_screen = SCREEN_GAMEOVER;
    } else if (state->player_count == 2) {
        if (!state->snakes[0].is_alive && !state->snakes[1].is_alive) {
            state->current_screen = SCREEN_GAMEOVER;
        } else if (!state->snakes[0].is_alive) {
            state->winner_player = 2;
            state->current_screen = SCREEN_WINNER;
        } else if (!state->snakes[1].is_alive) {
            state->winner_player = 1;
            state->current_screen = SCREEN_WINNER;
        }
    }
}

// -----------------------------------------------------------------------------
// RENDERING FUNCTIONS
// -----------------------------------------------------------------------------
void draw_game(const GameState *state) {
    BeginDrawing();
    ClearBackground(BLACK);

    float win_w = (float)GetScreenWidth();
    float win_h = (float)GetScreenHeight();
    float scale = win_h / 700.0f;

    // LAYER 1: Zoomed animated video background (moves with the mouse)
    if (state->bg_frames[state->current_bg_frame].id > 0) {
        Texture2D cur_bg = state->bg_frames[state->current_bg_frame];
        Rectangle src_bg = { 0, 0, (float)cur_bg.width, (float)cur_bg.height };

        float zoom_factor = 1.12f;
        float dest_w = win_w * zoom_factor;
        float dest_h = win_h * zoom_factor;
        float dest_x = (win_w - dest_w) / 2.0f - state->bg_offset_x;
        float dest_y = (win_h - dest_h) / 2.0f - state->bg_offset_y;

        Rectangle dest_bg = { dest_x, dest_y, dest_w, dest_h };
        DrawTexturePro(cur_bg, src_bg, dest_bg, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

    // LAYER 2: Bezel overlay (counter-shifts for 3D depth)
    if (state->tex_bezel.id > 0) {
        Rectangle src_bezel = {
            0, 0, (float)state->tex_bezel.width, (float)state->tex_bezel.height
        };
        float fg_x = (win_w - (win_w * 1.04f)) / 2.0f + (state->bg_offset_x * 0.25f);
        float fg_y = (win_h - (win_h * 1.04f)) / 2.0f + (state->bg_offset_y * 0.25f);
        Rectangle dest_bezel = { fg_x, fg_y, win_w * 1.04f, win_h * 1.04f };

        DrawTexturePro(state->tex_bezel, src_bezel, dest_bezel, (Vector2){ 0, 0 }, 0.0f, WHITE);
    }

    Vector2 mousePos = GetMousePosition();

    // 1. TITLE SCREEN
    if (state->current_screen == SCREEN_TITLE) {
        DrawRetroTextCentered(state, "SNAKE ADVENTURES", win_h * 0.20f, 38.0f, DARKGREEN);

        float btn_w = 260.0f * scale;
        float btn_h = 50.0f * scale;
        Rectangle btn_start   = { (win_w - btn_w) / 2.0f, win_h * 0.42f, btn_w, btn_h };
        Rectangle btn_options = { (win_w - btn_w) / 2.0f, win_h * 0.52f, btn_w, btn_h };
        Rectangle btn_exit    = { (win_w - btn_w) / 2.0f, win_h * 0.62f, btn_w, btn_h };

        Color col0 = (state->title_menu_selected == 0) ? LIGHTGRAY : RAYWHITE;
        DrawRectangleRec(btn_start, col0);
        DrawRectangleLinesEx(btn_start, 3.0f * scale, (state->title_menu_selected == 0) ? DARKGREEN : BLACK);
        DrawRetroTextCentered(state, "START", btn_start.y + 12.0f * scale, 20.0f, DARKGREEN);

        Color col1 = (state->title_menu_selected == 1) ? LIGHTGRAY : RAYWHITE;
        DrawRectangleRec(btn_options, col1);
        DrawRectangleLinesEx(btn_options, 3.0f * scale, (state->title_menu_selected == 1) ? DARKBLUE : BLACK);
        DrawRetroTextCentered(state, "OPTIONS", btn_options.y + 12.0f * scale, 20.0f, DARKBLUE);

        Color col2 = (state->title_menu_selected == 2) ? LIGHTGRAY : RAYWHITE;
        DrawRectangleRec(btn_exit, col2);
        DrawRectangleLinesEx(btn_exit, 3.0f * scale, (state->title_menu_selected == 2) ? RED : BLACK);
        DrawRetroTextCentered(state, "EXIT GAME", btn_exit.y + 12.0f * scale, 20.0f, RED);

        DrawRetroTextCentered(state, "Use WASD/Arrows or Mouse to select", win_h - 60.0f * scale, 15.0f, GRAY);
        EndDrawing();
        return;
    }

    // 2. OPTIONS SCREEN
    if (state->current_screen == SCREEN_OPTIONS) {
        const char *res_names[] = { 
            "1920 x 1200 (16:10 WUXGA)", 
            "1920 x 1080 (16:9 Full HD)", 
            "1600 x 900  (16:9 HD+)", 
            "1280 x 720  (16:9 HD)", 
            "900 x 700   (Default)" 
        };

        DrawRetroTextCentered(state, "OPTIONS", win_h * 0.12f, 32.0f, BLACK);
        DrawRetroText(state, TextFormat("Volume: %.0f%% (Use UP/DOWN arrows)", state->volume * 100), win_w * 0.10f, win_h * 0.28f, 18.0f, DARKGRAY);
        DrawRetroText(state, TextFormat("Resolution: %s", res_names[state->selected_res]), win_w * 0.10f, win_h * 0.38f, 18.0f, DARKBLUE);
        DrawRetroText(state, "  -> Press [LEFT] / [RIGHT] to change resolution", win_w * 0.10f, win_h * 0.43f, 15.0f, GRAY);
        DrawRetroText(state, TextFormat("Fullscreen: %s (Press [F] to toggle)", state->is_fullscreen ? "ON" : "OFF"), win_w * 0.10f, win_h * 0.53f, 18.0f, DARKGRAY);
        DrawRetroText(state, "Press [ESC] or [ENTER] to Return", win_w * 0.10f, win_h * 0.68f, 18.0f, RED);
        EndDrawing();
        return;
    }

    // 3. MODE SELECT SCREEN
    if (state->current_screen == SCREEN_MODE_SELECT) {
        const char *mode_names[] = { "CLASSIC", "WALLESS", "FOG OF WAR", "PORTAL", "REVERSE", "2 PLAYER" };
        
        DrawRetroTextCentered(state, "SELECT GAME MODE", win_h * 0.08f, 30.0f, BLACK);

        float box_w = 320.0f * scale;
        float box_h = 140.0f * scale;
        Rectangle box = { (win_w - box_w) / 2.0f, win_h * 0.25f, box_w, box_h };
        DrawRectangleLinesEx(box, 4.0f * scale, BLACK);

        DrawRetroTextCentered(state, mode_names[state->selected_mode], box.y + box_h / 2.0f - 12.0f * scale, 22.0f, DARKBLUE);

        Rectangle btn_left  = { box.x - 75.0f * scale, box.y + (box_h - 50.0f * scale) / 2.0f, 55.0f * scale, 50.0f * scale };
        Rectangle btn_right = { box.x + box.width + 20.0f * scale, box.y + (box_h - 50.0f * scale) / 2.0f, 55.0f * scale, 50.0f * scale };
        
        DrawRectangleRec(btn_left, CheckCollisionPointRec(mousePos, btn_left) ? LIGHTGRAY : RAYWHITE);
        DrawRectangleLinesEx(btn_left, 3.0f * scale, BLACK);
        DrawRetroText(state, "Q <", btn_left.x + 8.0f * scale, btn_left.y + 12.0f * scale, 18.0f, BLACK);

        DrawRectangleRec(btn_right, CheckCollisionPointRec(mousePos, btn_right) ? LIGHTGRAY : RAYWHITE);
        DrawRectangleLinesEx(btn_right, 3.0f * scale, BLACK);
        DrawRetroText(state, "> E", btn_right.x + 8.0f * scale, btn_right.y + 12.0f * scale, 18.0f, BLACK);

        Rectangle btn_size = { (win_w - 240.0f * scale) / 2.0f, box.y + box_h + 35.0f * scale, 240.0f * scale, 40.0f * scale };
        DrawRectangleRec(btn_size, CheckCollisionPointRec(mousePos, btn_size) ? LIGHTGRAY : RAYWHITE);
        DrawRectangleLinesEx(btn_size, 2.0f * scale, BLACK);
        DrawRetroTextCentered(state, state->is_custom_size ? "Size: CUSTOM" : "Size: DEFAULT (20x20)", btn_size.y + 10.0f * scale, 16.0f, DARKGRAY);

        if (state->is_custom_size) {
            DrawRetroTextCentered(state, TextFormat("Dimensions: %dx%d [W/S: Height | A/D: Width]", state->custom_w, state->custom_h), btn_size.y + 50.0f * scale, 15.0f, MAROON);
            
            if (state->custom_w < 10 || state->custom_h < 10) {
                DrawRetroTextCentered(state, "WARNING: Sizes below 10x10 are not recommended!", btn_size.y + 75.0f * scale, 15.0f, RED);
            }
        }

        Rectangle btn_play = { (win_w - 220.0f * scale) / 2.0f, win_h - 90.0f * scale, 220.0f * scale, 50.0f * scale };
        DrawRectangleRec(btn_play, CheckCollisionPointRec(mousePos, btn_play) ? GREEN : DARKGREEN);
        DrawRectangleLinesEx(btn_play, 3.0f * scale, BLACK);
        DrawRetroTextCentered(state, "PLAY", btn_play.y + 12.0f * scale, 22.0f, WHITE);

        EndDrawing();
        return;
    }

    int scaled_tile_size = (int)(TILE_SIZE * scale);
    int grid_pixel_w = state->map.width * scaled_tile_size;
    int grid_pixel_h = state->map.height * scaled_tile_size;
    int offset_x = ((int)win_w - grid_pixel_w) / 2;
    int offset_y = ((int)win_h - grid_pixel_h) / 2 + (int)(20.0f * scale);

    for (int y = 0; y < state->map.height; y++) {
        for (int x = 0; x < state->map.width; x++) {
            Color tile_col = ((x + y) % 2 == 0) ? LIGHTGRAY : RAYWHITE;
            DrawRectangle(offset_x + x * scaled_tile_size, offset_y + y * scaled_tile_size, scaled_tile_size, scaled_tile_size, tile_col);
        }
    }

    DrawRectangleLines(offset_x - 2, offset_y - 2, grid_pixel_w + 4, grid_pixel_h + 4, BLACK);

    DrawCircle(offset_x + state->food.x * scaled_tile_size + scaled_tile_size / 2, offset_y + state->food.y * scaled_tile_size + scaled_tile_size / 2, scaled_tile_size / 2 - 2, RED);

    if (state->booster.active) {
        Color b_col = YELLOW;
        if (state->booster.type == BOOSTER_SIZE_REDUCER) b_col = PURPLE;
        if (state->booster.type == BOOSTER_EXTRA_LIFE) b_col = PINK;
        DrawRectangle(offset_x + state->booster.pos.x * scaled_tile_size + 4, offset_y + state->booster.pos.y * scaled_tile_size + 4, scaled_tile_size - 8, scaled_tile_size - 8, b_col);
    }

    if (state->selected_mode == MODE_PORTAL && state->portal.active) {
        DrawCircleLines(offset_x + state->portal.p1.x * scaled_tile_size + scaled_tile_size / 2, offset_y + state->portal.p1.y * scaled_tile_size + scaled_tile_size / 2, scaled_tile_size / 2 - 2, SKYBLUE);
        DrawCircleLines(offset_x + state->portal.p2.x * scaled_tile_size + scaled_tile_size / 2, offset_y + state->portal.p2.y * scaled_tile_size + scaled_tile_size / 2, scaled_tile_size / 2 - 2, ORANGE);
    }

    for (int p = 0; p < state->player_count; p++) {
        const Snake *s = &state->snakes[p];
        if (!s->is_alive) continue;
        for (int i = 0; i < s->length; i++) {
            Color seg_color = (i == 0) ? DARKGREEN : s->color;
            if (p == 1 && i == 0) seg_color = DARKBLUE;
            DrawRectangle(offset_x + s->body[i].x * scaled_tile_size + 1, offset_y + s->body[i].y * scaled_tile_size + 1, scaled_tile_size - 2, scaled_tile_size - 2, seg_color);
        }
    }

    if (state->selected_mode == MODE_FOG_OF_WAR) {
        int head_x = state->snakes[0].body[0].x;
        int head_y = state->snakes[0].body[0].y;
        float vision_radius = 4.0f;

        for (int y = 0; y < state->map.height; y++) {
            for (int x = 0; x < state->map.width; x++) {
                float dist = sqrtf(powf(x - head_x, 2) + powf(y - head_y, 2));
                if (dist > vision_radius) {
                    DrawRectangle(offset_x + x * scaled_tile_size, offset_y + y * scaled_tile_size, scaled_tile_size, scaled_tile_size, BLACK);
                }
            }
        }
    }

    DrawRetroText(state, TextFormat("P1 SCORE: %d | LIVES: %d", state->score_p1, state->snakes[0].lives), 20.0f * scale, 15.0f * scale, 16.0f, DARKGREEN);
    if (state->player_count == 2) {
        DrawRetroText(state, TextFormat("P2 SCORE: %d | LIVES: %d", state->score_p2, state->snakes[1].lives), win_w - 300.0f * scale, 15.0f * scale, 16.0f, DARKBLUE);
    }

    if (state->current_screen == SCREEN_GAMEOVER) {
        DrawRectangle(0, 0, (int)win_w, (int)win_h, Fade(BLACK, 0.7f));
        DrawRetroTextCentered(state, "GAME OVER", win_h / 2.0f - 40.0f * scale, 36.0f, RED);
        DrawRetroTextCentered(state, "Press [R] to Restart | [M] for Menu", win_h / 2.0f + 20.0f * scale, 18.0f, WHITE);
    } else if (state->current_screen == SCREEN_WINNER) {
        DrawRectangle(0, 0, (int)win_w, (int)win_h, Fade(GOLD, 0.8f));
        const char *w_text = (state->player_count == 2) ? TextFormat("PLAYER %d WINS!", state->winner_player) : "VICTORY! MAP FILLED!";
        DrawRetroTextCentered(state, w_text, win_h / 2.0f - 40.0f * scale, 36.0f, DARKGREEN);
        DrawRetroTextCentered(state, "Press [R] to Play Again | [M] for Menu", win_h / 2.0f + 20.0f * scale, 18.0f, BLACK);
    }

    EndDrawing();
}

// -----------------------------------------------------------------------------
// ASSET MANAGEMENT (SINGLE CONSOLIDATED IMPLEMENTATION)
// -----------------------------------------------------------------------------
void load_game_assets(GameState *state) {
    state->current_bg_frame = 0;
    state->bg_frame_timer = 0.0f;
    state->bg_frame_speed = 0.04f; // ~25 FPS playback speed

    // Load PNG-converted frames because the bundled raylib build has no JPEG decoder.
    for (int i = 0; i < BG_FRAME_COUNT; i++) {
        const char *filepath = TextFormat("assets/bg/ezgif-frame-%03d.png", i + 1);
        if (FileExists(filepath)) {
            state->bg_frames[i] = LoadTexture(filepath);
        } else {
            state->bg_frames[i] = (Texture2D){ 0 };
        }
    }

    if (FileExists("assets/bezel.png")) {
        state->tex_bezel = LoadTexture("assets/bezel.png");
    } else {
        state->tex_bezel = (Texture2D){ 0 };
    }

    if (FileExists("assets/pixel_font.ttf")) {
        state->font_retro = LoadFont("assets/pixel_font.ttf");
    } else {
        state->font_retro = GetFontDefault();
    }
}

void unload_game_assets(GameState *state) {
    // Unload background video frames
    for (int i = 0; i < BG_FRAME_COUNT; i++) {
        if (state->bg_frames[i].id > 0) {
            UnloadTexture(state->bg_frames[i]);
        }
    }

    // Unload computer screen bezel
    if (state->tex_bezel.id > 0) {
        UnloadTexture(state->tex_bezel);
    }

    // Unload font
    if (state->font_retro.texture.id != GetFontDefault().texture.id) {
        UnloadFont(state->font_retro);
    }
}
