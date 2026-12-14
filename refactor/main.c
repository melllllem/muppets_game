#include "puppets.h"

#include <stdlib.h>
#include <stdio.h>

#define RESOURCE_PATH "res/atlas.png"

#define MUPPET_FRAMEUPDATE 5

#define INITIAL_CAM_Y (128 * TILE_RES)
#define INITIAL_CAM_X (WORLD_SIZE_X/2 * TILE_RES)

enum : TextureID {
    TX_DBG,
    TX_AIR,
    TX_DIRT,
    TX_MUPPET,
};

typedef struct {
    bool isSelected;
    Coord target;
} Muppet;

TextureID air_proc(struct World *world, Coord coord, void **data) {
    return TX_AIR;
}

TextureID dirt_proc(struct World *world, Coord coord, void **data) {
    return TX_DIRT;
}

TextureID muppet_proc(struct World *_world, Coord coord, void **data) {
    World *world = (World *)_world;
    if (!*data) {
        *data = calloc(1, sizeof(Muppet));
        ((Muppet *)*data)->target = coord;
    }

    if (world->framePhase % MUPPET_FRAMEUPDATE != 0)
        return TX_MUPPET;

    Muppet *self = (Muppet *)*data;

    if (coordEqu(world->selected, coord)) {
        self->isSelected = true;
    } else if (self->isSelected) {
        self->target = world->selected;
        self->isSelected = false;
    }

    if (coord.x > self->target.x) {
        moveTile(world, coord, (Coord){coord.x-1, coord.y});
    
    } else if (coord.x < self->target.x) {
        moveTile(world, coord, (Coord){coord.x+1, coord.y});
    
    } else if (coord.y > self->target.y) {
        moveTile(world, coord, (Coord){coord.x, coord.y-1});

    } else if (coord.y < self->target.y) {
        moveTile(world, coord, (Coord){coord.x, coord.y+1});
    }

    return TX_MUPPET;
}

void handleCheats(World *world) {
    if (IsKeyDown(KEY_RIGHT_CONTROL) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        float zoomLevel = world->camera.zoom;

        uint16_t x = (GetMouseX() / zoomLevel + world->camera.target.x) / TILE_RES;
        uint16_t y = (GetMouseY() / zoomLevel + world->camera.target.y) / TILE_RES;

        if (IsKeyDown(KEY_P)) {
            setTile(world, (Coord){x, y}, muppet_proc);
        }
    }
}

void worldGen(World *world) {
    //data
    uint32_t airlayer = INITIAL_CAM_Y/TILE_RES + 18;

    //camera
    world->camera.target.x = INITIAL_CAM_X;
    world->camera.target.y = INITIAL_CAM_Y;

    //initial filling
    for (uint32_t x=0; x<WORLD_SIZE_X; x++) {
        for (uint32_t y=0; y<WORLD_SIZE_Y; y++) {
            setTile(world, (Coord){x, y}, dirt_proc);
        }
    }

    //air layer
    for (uint32_t x=0; x<WORLD_SIZE_X; x++) {
        for (uint32_t y=0; y<airlayer; y++) {
            setTile(world, (Coord){x, y}, world->defaultProc);
        }
    }

    //spawn muppets
    setTile(world, (Coord){INITIAL_CAM_X / TILE_RES + 1, airlayer - 1}, muppet_proc);
    setTile(world, (Coord){INITIAL_CAM_X / TILE_RES - 1, airlayer - 1}, muppet_proc);
}

int main() {
    init();
    World *world = newWorld(air_proc);
    if(load_res(world) != ERR_OK) {
        printf("cannot load res\n");
        return 1;
    }

    worldGen(world);

    while (!WindowShouldClose()) {
        handleCheats(world);

        inputAndUpdate(world);
        proc_start(world);

        for (uint32_t x=world->camArea.originx; x<world->camArea.targetx; x++)
        for (uint32_t y=world->camArea.originy; y<world->camArea.targety; y++) {

            if (proc(world, (Coord){x, y}) != ERR_OK) {
                printf("ERROR!\n");
                return 1;
            }
        }

        for (uint32_t x=world->camArea.originx; x<world->camArea.targetx; x++)
        for (uint32_t y=world->camArea.originy; y<world->camArea.targety; y++) {
            getTile(world, (Coord){x, y})->updated = false;
        }
            
        renderNonTile(world);
        proc_end();
    }

    freeWorld(world);
    quit();
}
