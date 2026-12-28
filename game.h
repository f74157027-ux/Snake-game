#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include <stdbool.h>

#define MAX_SNAKE_LENGTH   1000
#define DEFAULT_MAP_WIDTH  20
#define DEFAULT_MAP_HEIGHT 20
#define MIN_MAP_SIZE       5
#define TILE_SIZE          32
#define BG_FRAME_COUNT     120

typedef enum {
    SCREEN_TITLE,
    SCREEN_OPTIONS,
    SCREEN_MODE_SELECT,
    SCREEN_GAMEPLAY,
    SCREEN_GAMEOVER,
    SCREEN_WINNER
} GameScreen;

typedef enum {
    MODE_CLASSIC,
    MODE_WALLESS,
    MODE_FOG_OF_WAR,
    MODE_PORTAL,
    MODE_REVERSE,
    MODE_TWO_PLAYER,
    MODE_COUNT
} GameMode;

typedef enum {
    RES_1920x1200,
    RES_1920x1080,
    RES_1600x900,
    RES_1280x720,
    RES_900x700,
    RES_COUNT
} ResolutionPreset;

typedef enum {
    BOOSTER_NONE = 0,
    BOOSTER_SPEED,
    BOOSTER_SIZE_REDUCER,
    BOOSTER_EXTRA_LIFE
} BoosterType;

typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

typedef struct {
    int x;
    int y;
} GridPoint;

typedef struct {
    int width;
    int height;
    int **grid;
} Map;

typedef struct {
    GridPoint body[MAX_SNAKE_LENGTH];
    int length;
    Direction dir;
    int lives;
    float move_speed;
    float speed_timer;
    bool is_alive;
    Color color;
} Snake;

typedef struct {
    GridPoint pos;
    BoosterType type;
    bool active;
} Booster;

typedef struct {
    GridPoint p1;
    GridPoint p2;
    bool active;
} Portal;

typedef struct {
    GameScreen current_screen;
    bool should_close;
    int title_menu_selected;
    GameMode selected_mode;
    ResolutionPreset selected_res;
    int screen_width;
    int screen_height;
    int custom_w;
    int custom_h;
    bool is_custom_size;
    float volume;
    bool is_fullscreen;

    int player_count;
    int score_p1;
    int score_p2;
    int winner_player;

    Map map;
    Snake snakes[2];
    GridPoint food;
    Booster booster;
    Portal portal;

    Font font_retro;
    Texture2D bg_frames[BG_FRAME_COUNT];
    int current_bg_frame;
    float bg_frame_timer;
    float bg_frame_speed;
    Texture2D tex_bezel;
    float bg_offset_x;
    float bg_offset_y;
} GameState;

// Dynamic memory management
Map init_map(int width, int height);
void free_map(Map *map);

// Resolution & rendering helpers
void apply_resolution(GameState *state);
void DrawRetroText(const GameState *state, const char *text, float posX, float posY, float baseFontSize, Color color);
void DrawRetroTextCentered(const GameState *state, const char *text, float posY, float baseFontSize, Color color);

// Game lifecycle
void init_game_state(GameState *state);
void start_new_game(GameState *state);
void spawn_food(GameState *state);
void spawn_booster(GameState *state);
void spawn_portals(GameState *state);
void update_game(GameState *state, float delta_time);
void draw_game(const GameState *state);

// Asset management
void load_game_assets(GameState *state);
void unload_game_assets(GameState *state);

#endif
