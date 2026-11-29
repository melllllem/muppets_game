#include "puppets.h"

#include <stdlib.h>

void init() {
	SetTraceLogLevel(LOG_ERROR);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	SetTargetFPS(60);
	InitWindow(WINDOW_SIZE_X, WINDOW_SIZE_Y, GAME_NAME);
}

World *newWorld(TileProc defaultProc) {
    World *res = calloc(1, sizeof(World));
    res->camera.zoom = 1.0;

    for (uint32_t x=0; x<WORLD_SIZE_X; x++) {
        for (uint32_t y=0; y<WORLD_SIZE_Y; y++) {
            res->tiles[x][y].proc = defaultProc;
        }
    }

    return res;
}

Tile *getTile(World *world, Coord coord) {
    return &world->tiles[coord.x][coord.y];
}

int shouldQuit() {
    return WindowShouldClose();
}

int isOnScreen(World *world, Coord coord) {
    float zoomLevel = world->camera.zoom;

	uint16_t screenwidth = GetScreenWidth();
	uint16_t screenheight = GetScreenHeight();

	uint16_t originx = (uint16_t)((world->camera.target.x) / TILE_RES);
	uint16_t originy = (uint16_t)((world->camera.target.y) / TILE_RES);

	uint16_t targetx = (uint16_t)((world->camera.target.x + screenwidth / zoomLevel) / TILE_RES + 1);
	uint16_t targety = (uint16_t)((world->camera.target.y + screenheight / zoomLevel) / TILE_RES + 1);

	if (originx > WORLD_SIZE_X) originx = 0;
	if (targetx > WORLD_SIZE_X) targetx = 0;
	if (originy > WORLD_SIZE_X) originy = 0;
	if (originx > WORLD_SIZE_X) originx = 0;

    if (coord.x < originx || coord.x > targetx || coord.y < originy || coord.y > targety)
        return 0;
    else
        return 1;
}

void proc_start() {
    BeginDrawing();
    ClearBackground(BLACK);
}

Err proc(World *world, Coord coord) {
    Tile *tile = getTile(world, coord);
    if (!tile->proc) {
        return ERR_PROC_NOT_FOUND;
    }
    
    TextureID text = tile->proc((struct World *)world, coord, tile->data);
    
    return ERR_OK;
}

void proc_end() {
    EndDrawing();
}

void freeWorld(World *world) {
    free(world);
}

void quit() {
	CloseWindow();
}
