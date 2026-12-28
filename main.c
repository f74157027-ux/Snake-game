#include "game.h"
#include <stdlib.h>
#include <time.h>

int main(void) {
    srand((unsigned int)time(NULL));

    GameState game_state;
    init_game_state(&game_state);

    InitWindow(game_state.screen_width, game_state.screen_height, "Snake Adventures - NCKU Final Project");
    
    // Disable automatic application exit on ESC key
    SetExitKey(KEY_NULL);

    InitAudioDevice();
    SetTargetFPS(60);

    load_game_assets(&game_state);

    while (!WindowShouldClose() && !game_state.should_close) {
        float delta_time = GetFrameTime();
        update_game(&game_state, delta_time);
        draw_game(&game_state);
    }

    free_map(&game_state.map);
    unload_game_assets(&game_state);
    CloseAudioDevice();
    CloseWindow();

    return 0;
}
