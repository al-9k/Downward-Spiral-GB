#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "../assets/corridor.h"

void main(void) {
    VBK_REG = VBK_TILES;
    set_bkg_palette(0, 1, corridor_palettes);
    set_bkg_data(0, corridor_TILE_COUNT, corridor_tiles);

    // Tile index 0 in all unused cells
    set_bkg_tiles(0, 0, 20, 18, corridor_map);

    SHOW_BKG;
    DISPLAY_ON;
    while(1) vsync();
}
