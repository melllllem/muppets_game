#include "puppets.h"

#include <stdlib.h>
#include <stdio.h>

void init() {
	SetTraceLogLevel(LOG_ERROR);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	SetTargetFPS(60);
	InitWindow(WINDOW_SIZE_X, WINDOW_SIZE_Y, GAME_NAME);
}

World *newWorld(TileProc defaultProc) {
    World *res = calloc(1, sizeof(World));
    res->camera.zoom = 2.0;

    for (uint32_t x=0; x<WORLD_SIZE_X; x++) {
        for (uint32_t y=0; y<WORLD_SIZE_Y; y++) {
            res->tiles[x][y].proc = defaultProc;
        }
    }

    return res;
}

Err load_res(World *world, const char *path) {
    Image img = LoadImage(path);
    if (!IsImageValid(img)) THROW(ERR_IMG_INVALID);
    if (img.width != TILE_RES) THROW(ERR_IMG_SIZE_INVALID);
    if (img.height % TILE_RES != 0) THROW(ERR_IMG_SIZE_INVALID);

    uint32_t ntext = img.height / TILE_RES;
    world->resources.textures = calloc(ntext, sizeof(Texture));
    if (!world->resources.textures) return ERR_MEM;
    world->resources.ntextures = ntext;

    for (uint32_t i=0; i<ntext; i++) {
        Image imgtext = ImageCopy(img);
        ImageCrop(&imgtext, (Rectangle){0, i*TILE_RES, TILE_RES, TILE_RES});
        if (!IsImageValid(imgtext))
            THROW(ERR_IMG_INVALID);

        world->resources.textures[i] = LoadTextureFromImage(imgtext);
        if (!IsTextureValid(world->resources.textures[i]))
            THROW(ERR_TEXTURE_INVALID); 

        UnloadImage(imgtext);
    }
    
    UnloadImage(img);
    return ERR_OK;
}

Tile *getTile(World *world, Coord coord) {
    return &world->tiles[coord.x][coord.y];
}

int shouldQuit() {
    return WindowShouldClose();
}

void handleInput(World *world) {
    if (IsKeyDown(KEY_LEFT)) {
        world->camera.target.x -= CAM_SPEED;
    }
    if (IsKeyDown(KEY_RIGHT)) {
        world->camera.target.x += CAM_SPEED;
    }
    if (IsKeyDown(KEY_UP)) {
        world->camera.target.y -= CAM_SPEED;
    }
    if (IsKeyDown(KEY_DOWN)) {
        world->camera.target.y += CAM_SPEED;
    }

    world->camera.zoom += GetMouseWheelMove() * CAM_ZOOM_SPEED;
	if (world->camera.zoom > ZOOM_MAX) world->camera.zoom = ZOOM_MAX;
	if (world->camera.zoom < ZOOM_MIN) world->camera.zoom = ZOOM_MIN;
    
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

    world->camArea = (Area){
        originx, originy, targetx, targety
    };
}

void proc_start(World *world) {
    BeginDrawing();
    BeginMode2D(world->camera);
    ClearBackground(BLACK);
}

Err proc(World *world, Coord coord) {
    Tile *tile = getTile(world, coord);
    if (!tile->proc) THROW(ERR_PROC_NOT_FOUND);

    TextureID text = tile->proc((struct World *)world, coord, tile->data);
    if (!IsTextureValid(world->resources.textures[text]))
        THROW(ERR_TEXTURE_INVALID);

    DrawTexture(world->resources.textures[text], coord.x * TILE_RES, coord.y * TILE_RES, WHITE);
    
    return ERR_OK;
}

void proc_end() {
    EndMode2D();
    EndDrawing();
}

void freeWorld(World *world) {
    for (uint32_t i=0; i<world->resources.ntextures; i++) {
        UnloadTexture(world->resources.textures[i]);
    }

    free(world->resources.textures);
    free(world);
}

void quit() {
	CloseWindow();
}
