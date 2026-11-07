#ifndef _touch_controls_h
#define _touch_controls_h

#include "system.h"

void TouchControls_Init (void);
void TouchControls_Reset (void);
void TouchControls_DestroyTextures (void);
bool TouchControls_HandleEvent (const SDL_Event *event);
bool TouchControls_CommandIsActive (int cmd);
bool TouchControls_CommandIsActiveR (int cmd);
int TouchControls_PopPressedCommand (void);
bool TouchControls_ConsumeAnyPressed (void);
void TouchControls_SetLayout (int output_width, int output_height,
                              const SDL_FRect *game_rect,
                              const SDL_FRect *safe_rect);
void TouchControls_Draw (SDL_Renderer *renderer);

#endif
