#pragma once

#include <stdint.h>
#include <raylib/raylib.h>

#define GAME_NAME "Puppets"

#define WINDOW_SIZE_X 1080
#define WINDOW_SIZE_Y 720

#define WORLD_SIZE_X 2048
#define WORLD_SIZE_Y 16512

#define TILE_RES 16

#define CAM_SPEED 8.0f
#define CAM_ZOOM_SPEED 0.1f
#define ZOOM_MIN 0.5f
#define ZOOM_MAX 4.0f

#define RES_ATLAS_PATH "res/atlas.png"
#define RES_SELECT_PATH "res/select.png"

#define TARGET_FRAMETIME (1.0f / 60.0f)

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

typedef struct {
    uint16_t originx;
    uint16_t originy;
    uint16_t targetx;
    uint16_t targety;
} Area;


typedef uint32_t TextureID;
typedef TextureID (*TileProc)(struct World *world, Coord coord, void **data);

typedef struct {
    TileProc proc;
    void *data;
    bool updated;
} Tile;

typedef struct {
    Texture *textures;
    uint32_t ntextures;

    Texture select;
} Resources;

typedef struct {
    Tile tiles[WORLD_SIZE_X][WORLD_SIZE_Y];
    Resources resources;
    TileProc defaultProc;

    Camera2D camera;
    Area camArea;

    Coord selected;
    uint16_t framePhase;
} World;

void init();
World *newWorld(TileProc defaultProc);
Err load_res(World *world);
int coordEqu(Coord a, Coord b);
void setTile(World *world, Coord coord, TileProc proc);
Tile *getTile(World *world, Coord coord);
void moveTile(World *world, Coord coord, Coord new);
//does NOT free data, only sets it to NULL
void deleteTile(World *world, Coord tile);
int shouldQuit();
void inputAndUpdate(World *world);
void renderNonTile(World *world);
void proc_start(World *world);
Err proc(World *world, Coord coord);
void proc_end();
void freeWorld(World *world);
void quit();
