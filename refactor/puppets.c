#include "puppets.h"

#include <stdlib.h>
#include <stdio.h>

static void toggleFullScreen() {
	static int windowWidth = 0;
	static int windowHeight = 0;

	if (IsWindowFullscreen()) {
		ToggleFullscreen();
		SetWindowSize(windowWidth, windowHeight);
	} else {
		windowWidth = GetScreenWidth();
		windowHeight = GetScreenHeight();
		
		int monitor = GetCurrentMonitor();
		SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
		ToggleFullscreen();
	}
}

void init() {
	SetTraceLogLevel(LOG_ERROR);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	SetTargetFPS(60);
	InitWindow(WINDOW_SIZE_X, WINDOW_SIZE_Y, GAME_NAME);
}

World *newWorld(TileProc defaultProc) {
    World *res = calloc(1, sizeof(World));
    res->camera.zoom = 2.0;
    res->defaultProc = defaultProc;

    for (uint32_t x=0; x<WORLD_SIZE_X; x++) {
        for (uint32_t y=0; y<WORLD_SIZE_Y; y++) {
            res->tiles[x][y].proc = defaultProc;
        }
    }

    return res;
}

Err load_res(World *world) {
    {
        Image img = LoadImage(RES_ATLAS_PATH);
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
    }

    {
        Image img = LoadImage(RES_SELECT_PATH);
        if (!IsImageValid(img)) THROW(ERR_IMG_INVALID);
        if (img.width != TILE_RES || img.height != TILE_RES)
            THROW(ERR_IMG_SIZE_INVALID);

        world->resources.select = LoadTextureFromImage(img);
        if (!IsTextureValid(world->resources.select))
            THROW(ERR_TEXTURE_INVALID);

        UnloadImage(img);
    }
    return ERR_OK;
}

int coordEqu(Coord a, Coord b) {
    return (a.x == b.x && a.y == b.y);
}

void setTile(World *world, Coord coord, TileProc proc) {
    free(world->tiles[coord.x][coord.y].data);
    world->tiles[coord.x][coord.y].data = NULL;
    world->tiles[coord.x][coord.y].proc = proc;
    world->tiles[coord.x][coord.y].updated = true;
}

void renderNonTile(World *world) {
    DrawTexture(
        world->resources.select,
        world->selected.x * TILE_RES,
        world->selected.y * TILE_RES,
        WHITE
    );
}

Tile *getTile(World *world, Coord coord) {
    return &world->tiles[coord.x][coord.y];
}

void moveTile(World *world, Coord coord, Coord new) {
    Tile *tile = getTile(world, coord);
    setTile(world, new, tile->proc);
    world->tiles[new.x][new.y].data = tile->data;
    world->tiles[new.x][new.y].updated = true;

    deleteTile(world, coord);
}

void deleteTile(World *world, Coord coord) {
    world->tiles[coord.x][coord.y].data = NULL;
    world->tiles[coord.x][coord.y].proc = world->defaultProc;
    world->tiles[coord.x][coord.y].updated = true;
}

int shouldQuit() {
    return WindowShouldClose();
}

void inputAndUpdate(World *world) {
    float zoomLevel = world->camera.zoom;

    if (IsKeyDown(KEY_LEFT)) {
        world->camera.target.x -= CAM_SPEED/zoomLevel;
    }
    if (IsKeyDown(KEY_RIGHT)) {
        world->camera.target.x += CAM_SPEED/zoomLevel;
    }
    if (IsKeyDown(KEY_UP)) {
        world->camera.target.y -= CAM_SPEED/zoomLevel;
    }
    if (IsKeyDown(KEY_DOWN)) {
        world->camera.target.y += CAM_SPEED/zoomLevel;
    }
    if (IsKeyDown(KEY_F11)) {
        toggleFullScreen();
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        uint16_t x = (GetMouseX() / zoomLevel + world->camera.target.x) / TILE_RES;
		uint16_t y = (GetMouseY() / zoomLevel + world->camera.target.y) / TILE_RES;

        world->selected = (Coord){x, y};
    }

    {
        float camTargetX = world->camera.target.x - world->camera.offset.x / zoomLevel;
        float camTargetY = world->camera.target.y - world->camera.offset.y / zoomLevel;
        float mouseMove = GetMouseWheelMove();

        world->camera.zoom += mouseMove * CAM_ZOOM_SPEED;
        if (world->camera.zoom > ZOOM_MAX) world->camera.zoom = ZOOM_MAX;
        if (world->camera.zoom < ZOOM_MIN) world->camera.zoom = ZOOM_MIN;

        uint16_t screenwidth = GetScreenWidth();
        uint16_t screenheight = GetScreenHeight();

        uint16_t originx = (uint16_t)((camTargetX) / TILE_RES) - 1;
        uint16_t originy = (uint16_t)((camTargetY) / TILE_RES) - 1;

        uint16_t targetx = (uint16_t)((camTargetX + screenwidth / zoomLevel) / TILE_RES + 1) + 1;
        uint16_t targety = (uint16_t)((camTargetY + screenheight / zoomLevel) / TILE_RES + 1) + 1;

        if (originx > WORLD_SIZE_X) originx = 0;
        if (targetx > WORLD_SIZE_X) targetx = 0;
        if (originy > WORLD_SIZE_X) originy = 0;
        if (originx > WORLD_SIZE_X) originx = 0;

        world->camArea = (Area){
            originx, originy, targetx, targety
        };
    }

    world->camera.offset.x = GetRenderWidth()/2.0f;
    world->camera.offset.y = GetRenderHeight()/2.0f;
    world->framePhase++;
}

void proc_start(World *world) {
    BeginDrawing();
    BeginMode2D(world->camera);
    ClearBackground(BLACK);
}

Err proc(World *world, Coord coord) {
    Tile *tile = getTile(world, coord);
    if (!tile->proc) THROW(ERR_PROC_NOT_FOUND);
    if (tile->updated) return ERR_OK;

    TextureID text = tile->proc((struct World *)world, coord, &tile->data);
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

    for (uint32_t x=0; x<WORLD_SIZE_X; x++) {
        for (uint32_t y=0; y<WORLD_SIZE_Y; y++) {
            free(world->tiles[x][y].data);
        }
    }

    free(world->resources.textures);
    free(world);
}

void quit() {
	CloseWindow();
}
