/* movelist.h  The command list on the RG DS Plus's lower screen (movelist.c) */
#ifndef MOVELIST_H
#define MOVELIST_H

void movelist_start(SDL_Window* w);     /* once the window is up */
void movelist_frame(void);              /* after each of the game's frames */
void movelist_stop(void);               /* before SDL ends */
const char* movelist_word(void);        /* the menu's row: ON or OFF */
void movelist_turn(void);

#endif
