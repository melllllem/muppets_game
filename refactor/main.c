#include "puppets.h"

#include <stdlib.h>
#include <stdio.h>

#define RESOURCE_PATH "res/atlas.png"

enum : TextureID {
    TX_DBG,
    TX_AIR,
    TX_DIRT
};

TextureID dirt_proc(struct World *world, Coord coord, void *data) {
    return TX_DIRT;
}

int main() {
    init();
    World *world = newWorld(dirt_proc);
    if(load_res(world, RESOURCE_PATH) != ERR_OK) {
        printf("cannot load res\n");
        return 1;
    }

    while (!WindowShouldClose()) {
        handleInput(world);
        proc_start(world);

        for (uint32_t x=world->camArea.originx; x<world->camArea.targetx; x++)
        for (uint32_t y=world->camArea.originy; y<world->camArea.targety; y++) {

            if(proc(world, (Coord){x, y}) != ERR_OK) {
                printf("ERROR!\n");
                return 1;
            }
        }
            
        proc_end();
    }

    freeWorld(world);
    quit();
}
