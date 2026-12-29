/* crt_gl.h  The picture as a CRT shows it (crt_gl.c): the RG DS Plus builds' */
#ifndef CRT_GL_H
#define CRT_GL_H

#include <SDL3/SDL.h>

void crt_read(void);            /* the setting's crt_look: off, light or strong */
void crt_turn(int way);         /* the next one, or the one before, and saved */
const char* crt_word(void);
/* t drawn in the window's rectangle r (pixels), on the thread that has the renderer; 0: not drawn, by SDL then */
int crt_draw(SDL_Renderer* renderer, SDL_Texture* t, const SDL_FRect* r);

#endif
