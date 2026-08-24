#ifndef _sdl_compat_h
#define _sdl_compat_h

#include <SDL3/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

SDL_Surface *FD_SetVideoMode(int width, int height, int bpp, Uint32 flags);
SDL_Window *FD_GetWindow(void);
bool FD_UpdateWindowSurface(SDL_Window *window);
bool FD_UpdateWindowSurfaceRects(SDL_Window *window, const SDL_Rect *rects, int numrects);
void FD_DestroyWindow(void);

#ifdef __cplusplus
}
#endif

#ifdef ANDROID
#define SDL_UpdateWindowSurface(window) FD_UpdateWindowSurface(window)
#define SDL_UpdateWindowSurfaceRects(window, rects, numrects) FD_UpdateWindowSurfaceRects(window, rects, numrects)
#endif

#ifndef SDL_FULLSCREEN
#define SDL_FULLSCREEN 0x80000000u
#endif

#ifndef SDL_SRCCOLORKEY
#define SDL_SRCCOLORKEY 0x00001000u
#endif

#ifndef SDL_SRCALPHA
#define SDL_SRCALPHA 0x00010000u
#endif

#ifndef SDLK_KP0
#define SDLK_KP0 SDLK_KP_0
#define SDLK_KP1 SDLK_KP_1
#define SDLK_KP2 SDLK_KP_2
#define SDLK_KP3 SDLK_KP_3
#define SDLK_KP4 SDLK_KP_4
#define SDLK_KP5 SDLK_KP_5
#define SDLK_KP6 SDLK_KP_6
#define SDLK_KP7 SDLK_KP_7
#define SDLK_KP8 SDLK_KP_8
#define SDLK_KP9 SDLK_KP_9
#endif

typedef SDL_Keymod SDLMod;

#endif
