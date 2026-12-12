#include "system.h"

#ifdef ANDROID
#include "touch_controls.h"
#endif

static SDL_Window *fd_window = NULL;

#ifdef ANDROID
static SDL_Renderer *fd_renderer = NULL;
static SDL_Texture *fd_texture = NULL;
static SDL_Surface *fd_screen = NULL;

static bool
FD_CreateAndroidFramebuffer (int width, int height)
{
  fd_renderer = SDL_CreateRenderer (fd_window, NULL);
  if (!fd_renderer)
    return false;

  fd_texture = SDL_CreateTexture (fd_renderer, SDL_PIXELFORMAT_RGB565,
                                  SDL_TEXTUREACCESS_STREAMING, width, height);
  if (!fd_texture)
    return false;

  SDL_SetTextureScaleMode (fd_texture, SDL_SCALEMODE_LINEAR);

  fd_screen = SDL_CreateSurface (width, height, SDL_PIXELFORMAT_RGB565);
  return fd_screen != NULL;
}
#endif

SDL_Surface *
FD_SetVideoMode(int width, int height, int bpp, Uint32 flags)
{
  bool want_fullscreen = ((flags & SDL_FULLSCREEN) != 0);
#ifndef ANDROID
  SDL_DisplayMode fullscreen_mode;
  SDL_DisplayMode *mode = NULL;
  SDL_DisplayID display = 0;
#endif

  (void)bpp;

  if (!fd_window) {
    fd_window = SDL_CreateWindow("Freedroid", width, height, 0);
    if (!fd_window)
      return NULL;
  }

#ifdef ANDROID
  (void) want_fullscreen;
  if (!SDL_SetWindowFullscreen (fd_window, true))
    return NULL;
  if (!fd_screen && !FD_CreateAndroidFramebuffer (width, height))
    return NULL;
  return fd_screen;
#else
  display = SDL_GetDisplayForWindow(fd_window);
  if (!display)
    display = SDL_GetPrimaryDisplay();

  if (want_fullscreen && display) {
    if (SDL_GetClosestFullscreenDisplayMode(display, width, height, 0.0f, false, &fullscreen_mode))
      mode = &fullscreen_mode;
  }

  if (!SDL_SetWindowFullscreenMode(fd_window, mode))
    return NULL;

  if (!want_fullscreen && !SDL_SetWindowSize(fd_window, width, height))
    return NULL;

  if (!SDL_SetWindowFullscreen(fd_window, want_fullscreen))
    return NULL;

  if (!SDL_SyncWindow(fd_window))
    return NULL;

  return SDL_GetWindowSurface(fd_window);
#endif
}

SDL_Window *
FD_GetWindow(void)
{
  return fd_window;
}

bool
FD_UpdateWindowSurface(SDL_Window *window)
{
#ifdef ANDROID
  int output_width;
  int output_height;
  int window_width;
  int window_height;
  float scale;
  float window_scale_x;
  float window_scale_y;
  SDL_Rect window_safe_rect;
  SDL_FRect safe_rect;
  SDL_FRect game_rect;

  if (!fd_renderer || !fd_texture || !fd_screen)
    return false;

  if (!SDL_UpdateTexture (fd_texture, NULL, fd_screen->pixels, fd_screen->pitch))
    return false;
  if (!SDL_GetRenderOutputSize (fd_renderer, &output_width, &output_height))
    return false;

  safe_rect = (SDL_FRect) {
    0.0f, 0.0f, (float) output_width, (float) output_height
  };
  if (SDL_GetWindowSize (window, &window_width, &window_height) &&
      window_width > 0 && window_height > 0 &&
      SDL_GetWindowSafeArea (window, &window_safe_rect))
    {
      window_scale_x = (float) output_width / window_width;
      window_scale_y = (float) output_height / window_height;
      safe_rect.x = window_safe_rect.x * window_scale_x;
      safe_rect.y = window_safe_rect.y * window_scale_y;
      safe_rect.w = window_safe_rect.w * window_scale_x;
      safe_rect.h = window_safe_rect.h * window_scale_y;
    }

  scale = fminf ((float) output_width / fd_screen->w,
                 (float) output_height / fd_screen->h);
  game_rect.w = fd_screen->w * scale;
  game_rect.h = fd_screen->h * scale;
  game_rect.x = (output_width - game_rect.w) * 0.5f;
  game_rect.y = (output_height - game_rect.h) * 0.5f;

  if (!SDL_SetRenderDrawColor (fd_renderer, 0, 0, 0, SDL_ALPHA_OPAQUE))
    return false;
  if (!SDL_RenderClear (fd_renderer))
    return false;
  if (!SDL_RenderTexture (fd_renderer, fd_texture, NULL, &game_rect))
    return false;

  TouchControls_SetLayout (output_width, output_height, &game_rect,
                           &safe_rect);
  TouchControls_Draw (fd_renderer);
  return SDL_RenderPresent (fd_renderer);
#else
  return SDL_UpdateWindowSurface(window);
#endif
}

bool
FD_UpdateWindowSurfaceRects(SDL_Window *window, const SDL_Rect *rects, int numrects)
{
#ifdef ANDROID
  (void) rects;
  (void) numrects;
  return FD_UpdateWindowSurface (window);
#else
  return SDL_UpdateWindowSurfaceRects(window, rects, numrects);
#endif
}

void
FD_DestroyWindow(void)
{
#ifdef ANDROID
  SDL_DestroySurface (fd_screen);
  fd_screen = NULL;
  SDL_DestroyTexture (fd_texture);
  fd_texture = NULL;
  TouchControls_DestroyTextures ();
  SDL_DestroyRenderer (fd_renderer);
  fd_renderer = NULL;
#endif
  if (fd_window)
  {
    SDL_DestroyWindow(fd_window);
    fd_window = NULL;
  }
}
