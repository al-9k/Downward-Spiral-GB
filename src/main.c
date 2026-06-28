#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <stdio.h>


int main(void)
{
    const palette_color_t my_pal[] = { RGB_RED, RGB_GREEN, RGB_BLUE, RGB_YELLOW };

    // First we set up a background color

    set_bkg_palette( 0, 1, &my_pal[0] );
    // set_bkg_palette( BKGF_CGB_PAL6, 1, &my_pal[0] );
    // set_bkg_palette( BKGF_CGB_PAL5, 1, &my_pal[0] );
    // set_bkg_palette( BKGF_CGB_PAL4, 1, &my_pal[0] );
    // set_bkg_palette( BKGF_CGB_PAL3, 1, &my_pal[0] );
    // set_bkg_palette( BKGF_CGB_PAL2, 1, &my_pal[0] );
    // set_bkg_palette( BKGF_CGB_PAL1, 1, &my_pal[0] );
    // set_bkg_palette( BKGF_CGB_PAL0, 1, &my_pal[0] );

    printf("DOWNWARD SPIRAL");


    SHOW_BKG;
    enable_interrupts();
    DISPLAY_ON;
    // Loop forever
    //while(1) {


		// Game main loop processing goes here


		// Done processing, yield CPU and wait for start of next frame
        //vsync();
        //}
    return 0;
}
