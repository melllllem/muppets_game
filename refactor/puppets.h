#pragma once

#include <stdint.h>
#include <raylib/raylib.h>

#define GAME_NAME "Puppets"

#define WINDOW_SIZE_X 1080
#define WINDOW_SIZE_Y 720

#define WORLD_SIZE_X 2048
#define WORLD_SIZE_Y 16512

#define TILE_RES 16

struct World;

typedef enum {
    ERR_OK,
    ERR_PROC_NOT_FOUND,
    ERR_IMG_SIZE_INVALID,
    ERR_MEM,
    ERR_IMG_INVALID,
    ERR_TEXTURE_INVALID
} Err;

#define ____STRIFY(TOK) #TOK
#define TOSTR(TOK) ____STRIFY(TOK) 
#define THROW(ERR) do {printf(__FILE__"("TOSTR(__LINE__)"): ERROR: " TOSTR(ERR) "\n"); return (ERR);} while (0)

typedef struct {
    uint32_t x;
    uint32_t y;
} Coord;

typedef uint32_t TextureID;
typedef TextureID (*TileProc)(struct World *world, Coord coord, void *data);

typedef struct {
    TileProc proc;
    void *data;
} Tile;

typedef struct {
    Texture *textures;
    uint32_t ntextures;
} Resources;

typedef struct {
    Tile tiles[WORLD_SIZE_X][WORLD_SIZE_Y];
    Resources resources;

    Camera2D camera;
} World;

void init();
World *newWorld(TileProc defaultProc);
Err load_res(World *world, const char *path);
Tile *getTile(World *world, Coord coord);
int shouldQuit();
int isOnScreen(World *world, Coord coord);
void proc_start(World *world);
Err proc(World *world, Coord coord);
void proc_end();
void freeWorld(World *world);
void quit();
