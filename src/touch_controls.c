/*
 * Native SDL touchscreen controls for the Android port.
 */

#include "system.h"

#include "defs.h"
#include "struct.h"
#include "global.h"
#include "proto.h"
#include "touch_controls.h"

#define TOUCH_MAX_CONTROLS 3
#define CIRCLE_SEGMENTS 32
#define TOUCH_DEAD_ZONE 0.22f

typedef enum
{
  TOUCH_MOVE = 0,
  TOUCH_FIRE,
  TOUCH_MENU
} touch_control_t;

typedef struct
{
  bool active;
  SDL_FingerID finger_id;
  SDL_FPoint center;
  float radius;
} touch_target_t;

static touch_target_t targets[TOUCH_MAX_CONTROLS];
static int output_width;
static int output_height;
static float stick_x;
static float stick_y;
static Uint32 held_commands;
static Uint32 fresh_commands;
static Uint32 blocked_commands;
static SDL_Texture *control_atlas;
static bool atlas_loaded;

void
TouchControls_DestroyTextures (void)
{
  SDL_DestroyTexture (control_atlas);
  control_atlas = NULL;
  atlas_loaded = false;
}

static void
load_control_atlas (SDL_Renderer *renderer)
{
  const char *path;

  if (atlas_loaded)
    return;

  atlas_loaded = true;
  path = find_file ("touch_controls.png", GRAPHICS_DIR, NO_THEME, IGNORE);
  if (path)
    {
      control_atlas = IMG_LoadTexture (renderer, path);
      if (!control_atlas)
        SDL_Log ("Cannot load touch controls: %s", SDL_GetError ());
      else
        SDL_SetTextureScaleMode (control_atlas, SDL_SCALEMODE_NEAREST);
    }
}

static void
render_control (SDL_Renderer *renderer, int sprite, SDL_FPoint center,
                float radius, bool pressed)
{
  SDL_FRect source = { sprite * 256.0f, 0.0f, 256.0f, 256.0f };
  SDL_FRect dest = { center.x - radius, center.y - radius,
                     radius * 2.0f, radius * 2.0f };
  Uint8 shade = pressed ? 190 : 255;

  SDL_SetTextureColorMod (control_atlas, shade, shade, shade);
  SDL_RenderTexture (renderer, control_atlas, &source, &dest);
}

static float
clampf (float value, float low, float high)
{
  if (value < low)
    return low;
  if (value > high)
    return high;
  return value;
}

static Uint32
command_bit (int cmd)
{
  return (cmd >= 0 && cmd < 32) ? ((Uint32) 1 << cmd) : 0;
}

static bool
point_in_target (const touch_target_t *target, float x, float y,
                 float hit_scale)
{
  float dx = x - target->center.x;
  float dy = y - target->center.y;
  float radius = target->radius * hit_scale;

  return dx * dx + dy * dy <= radius * radius;
}

static void
update_command_state (void)
{
  Uint32 commands = 0;
  Uint32 released;

  if (targets[TOUCH_MOVE].active)
    {
      if (stick_x < -TOUCH_DEAD_ZONE)
        commands |= command_bit (CMD_LEFT);
      if (stick_x > TOUCH_DEAD_ZONE)
        commands |= command_bit (CMD_RIGHT);
      if (stick_y < -TOUCH_DEAD_ZONE)
        commands |= command_bit (CMD_UP);
      if (stick_y > TOUCH_DEAD_ZONE)
        commands |= command_bit (CMD_DOWN);
    }

  if (targets[TOUCH_FIRE].active)
    commands |= command_bit (CMD_FIRE);
  if (targets[TOUCH_MENU].active)
    commands |= command_bit (CMD_MENU) | command_bit (CMD_BACK);

  fresh_commands |= commands & ~held_commands;
  released = held_commands & ~commands;
  blocked_commands &= ~released;
  fresh_commands &= ~released;
  held_commands = commands;
}

static void
update_stick (float x, float y)
{
  float dx = x - targets[TOUCH_MOVE].center.x;
  float dy = y - targets[TOUCH_MOVE].center.y;
  float distance = sqrtf (dx * dx + dy * dy);
  float radius = targets[TOUCH_MOVE].radius;

  if (distance > radius && distance > 0.0f)
    {
      dx *= radius / distance;
      dy *= radius / distance;
    }

  stick_x = dx / radius;
  stick_y = dy / radius;
}

static int
find_finger_target (SDL_FingerID finger_id)
{
  int i;

  for (i = 0; i < TOUCH_MAX_CONTROLS; i++)
    if (targets[i].active && targets[i].finger_id == finger_id)
      return i;

  return -1;
}

static int
find_hit_target (float x, float y)
{
  static const int priority[] = {
    TOUCH_MENU, TOUCH_FIRE, TOUCH_MOVE
  };
  int i;

  for (i = 0; i < (int) NUM_ELEM (priority); i++)
    {
      int target = priority[i];
      float hit_scale = (target == TOUCH_MOVE) ? 2.0f : 1.18f;

      if (!targets[target].active &&
          point_in_target (&targets[target], x, y, hit_scale))
        return target;
    }

  return -1;
}

void
TouchControls_Init (void)
{
  SDL_SetHint (SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
  TouchControls_Reset ();
}

void
TouchControls_Reset (void)
{
  int i;

  for (i = 0; i < TOUCH_MAX_CONTROLS; i++)
    {
      targets[i].active = false;
      targets[i].finger_id = 0;
    }

  stick_x = 0.0f;
  stick_y = 0.0f;
  held_commands = 0;
  fresh_commands = 0;
  blocked_commands = 0;
}

bool
TouchControls_HandleEvent (const SDL_Event *event)
{
  int target;
  float x;
  float y;

  if (event->type != SDL_EVENT_FINGER_DOWN &&
      event->type != SDL_EVENT_FINGER_MOTION &&
      event->type != SDL_EVENT_FINGER_UP &&
      event->type != SDL_EVENT_FINGER_CANCELED)
    return false;

  if (output_width <= 0 || output_height <= 0)
    return false;

  x = event->tfinger.x * output_width;
  y = event->tfinger.y * output_height;
  target = find_finger_target (event->tfinger.fingerID);

  if (event->type == SDL_EVENT_FINGER_DOWN)
    {
      if (target < 0)
        target = find_hit_target (x, y);
      if (target < 0)
        return false;

      targets[target].active = true;
      targets[target].finger_id = event->tfinger.fingerID;
      if (target == TOUCH_MOVE)
        update_stick (x, y);
    }
  else if (target < 0)
    {
      return false;
    }
  else if (event->type == SDL_EVENT_FINGER_MOTION)
    {
      if (target == TOUCH_MOVE)
        update_stick (x, y);
    }
  else
    {
      targets[target].active = false;
      targets[target].finger_id = 0;
      if (target == TOUCH_MOVE)
        {
          stick_x = 0.0f;
          stick_y = 0.0f;
        }
    }

  update_command_state ();
  return true;
}

bool
TouchControls_CommandIsActive (int cmd)
{
  Uint32 bit = command_bit (cmd);

  return (held_commands & bit) != 0 && (blocked_commands & bit) == 0;
}

bool
TouchControls_CommandIsActiveR (int cmd)
{
  Uint32 bit = command_bit (cmd);

  if ((held_commands & bit) == 0 || (blocked_commands & bit) != 0)
    return false;

  blocked_commands |= bit;
  fresh_commands &= ~bit;
  return true;
}

int
TouchControls_PopPressedCommand (void)
{
  int cmd;

  for (cmd = 0; cmd < CMD_LAST; cmd++)
    {
      Uint32 bit = command_bit (cmd);
      if ((fresh_commands & bit) != 0 && (blocked_commands & bit) == 0)
        {
          fresh_commands &= ~bit;
          blocked_commands |= bit;
          return cmd;
        }
    }

  return -1;
}

bool
TouchControls_ConsumeAnyPressed (void)
{
  Uint32 available = held_commands & ~blocked_commands;
  int cmd;

  if (available == 0)
    return false;

  for (cmd = 0; cmd < CMD_LAST; cmd++)
    {
      Uint32 bit = command_bit (cmd);
      if ((available & bit) != 0)
        {
          blocked_commands |= bit;
          fresh_commands &= ~bit;
          return true;
        }
    }

  return false;
}

void
TouchControls_SetLayout (int width, int height, const SDL_FRect *game_rect,
                         const SDL_FRect *safe_rect)
{
  float move_radius;
  float fire_radius;
  float menu_radius;
  float margin;
  float left_space;
  float right_space;
  float left_x;
  float right_x;
  float center_y;

  if (width <= 0 || height <= 0 || game_rect == NULL || safe_rect == NULL)
    return;

  if (output_width != width || output_height != height)
    TouchControls_Reset ();

  output_width = width;
  output_height = height;
  move_radius = clampf (safe_rect->h * 0.24f, 96.0f, 300.0f);
  fire_radius = clampf (safe_rect->h * 0.086f, 48.0f, 112.0f);
  menu_radius = clampf (safe_rect->h * 0.05f, 32.0f, 64.0f);
  margin = clampf (safe_rect->h * 0.025f, 12.0f, 32.0f);
  left_space = game_rect->x;
  right_space = safe_rect->x + safe_rect->w - game_rect->x - game_rect->w;

  if (left_space > 0.0f)
    {
      left_x = left_space * 0.5f;
      move_radius = fminf (move_radius, left_space * 0.48f);
    }
  else
    {
      left_x = safe_rect->x + move_radius + margin;
    }

  if (right_space >= fire_radius * 2.0f + margin)
    right_x = game_rect->x + game_rect->w + right_space * 0.5f;
  else
    right_x = safe_rect->x + safe_rect->w - fire_radius - margin;

  center_y = safe_rect->y + safe_rect->h * (2.0f / 3.0f);

  targets[TOUCH_MOVE].center = (SDL_FPoint) { left_x, center_y };
  targets[TOUCH_MOVE].radius = move_radius;
  targets[TOUCH_FIRE].center = (SDL_FPoint) { right_x, center_y };
  targets[TOUCH_FIRE].radius = fire_radius;
  targets[TOUCH_MENU].center = (SDL_FPoint) {
    safe_rect->x + safe_rect->w - menu_radius - margin,
    safe_rect->y + menu_radius + margin
  };
  targets[TOUCH_MENU].radius = menu_radius;
}

static void
set_line_color (SDL_Renderer *renderer, Uint8 alpha)
{
  SDL_SetRenderDrawColor (renderer, 255, 255, 255, alpha);
}

static void
render_circle (SDL_Renderer *renderer, SDL_FPoint center, float radius,
               SDL_FColor color)
{
  SDL_Vertex vertices[CIRCLE_SEGMENTS + 1];
  int indices[CIRCLE_SEGMENTS * 3];
  int i;

  vertices[0].position = center;
  vertices[0].color = color;
  vertices[0].tex_coord = (SDL_FPoint) { 0.0f, 0.0f };

  for (i = 0; i < CIRCLE_SEGMENTS; i++)
    {
      float angle = (float) (2.0 * M_PI * i / CIRCLE_SEGMENTS);
      vertices[i + 1].position = (SDL_FPoint) {
        center.x + cosf (angle) * radius,
        center.y + sinf (angle) * radius
      };
      vertices[i + 1].color = color;
      vertices[i + 1].tex_coord = (SDL_FPoint) { 0.0f, 0.0f };
      indices[i * 3] = 0;
      indices[i * 3 + 1] = i + 1;
      indices[i * 3 + 2] = ((i + 1) % CIRCLE_SEGMENTS) + 1;
    }

  SDL_RenderGeometry (renderer, NULL, vertices, CIRCLE_SEGMENTS + 1,
                      indices, CIRCLE_SEGMENTS * 3);
}

static void
render_menu (SDL_Renderer *renderer, SDL_FPoint center, float size)
{
  int i;

  for (i = -1; i <= 1; i++)
    SDL_RenderLine (renderer, center.x - size, center.y + i * size * 0.7f,
                    center.x + size, center.y + i * size * 0.7f);
}

static void
render_fire (SDL_Renderer *renderer, SDL_FPoint center, float size)
{
  render_circle (renderer, center, size * 0.23f,
                 (SDL_FColor) { 1.0f, 1.0f, 1.0f, 0.85f });
  SDL_RenderLine (renderer, center.x - size, center.y,
                  center.x - size * 0.38f, center.y);
  SDL_RenderLine (renderer, center.x + size * 0.38f, center.y,
                  center.x + size, center.y);
  SDL_RenderLine (renderer, center.x, center.y - size,
                  center.x, center.y - size * 0.38f);
  SDL_RenderLine (renderer, center.x, center.y + size * 0.38f,
                  center.x, center.y + size);
}

static void
render_move_arrows (SDL_Renderer *renderer, SDL_FPoint center, float size)
{
  SDL_FPoint horizontal[] = {
    { center.x - size * 0.75f, center.y },
    { center.x - size * 0.45f, center.y - size * 0.22f },
    { center.x - size * 0.45f, center.y + size * 0.22f },
    { center.x - size * 0.75f, center.y },
    { center.x + size * 0.75f, center.y },
    { center.x + size * 0.45f, center.y - size * 0.22f },
    { center.x + size * 0.45f, center.y + size * 0.22f }
  };
  SDL_FPoint vertical[] = {
    { center.x, center.y - size * 0.75f },
    { center.x - size * 0.22f, center.y - size * 0.45f },
    { center.x + size * 0.22f, center.y - size * 0.45f },
    { center.x, center.y - size * 0.75f },
    { center.x, center.y + size * 0.75f },
    { center.x - size * 0.22f, center.y + size * 0.45f },
    { center.x + size * 0.22f, center.y + size * 0.45f }
  };

  SDL_RenderLines (renderer, horizontal, (int) NUM_ELEM (horizontal));
  SDL_RenderLines (renderer, vertical, (int) NUM_ELEM (vertical));
}

void
TouchControls_Draw (SDL_Renderer *renderer)
{
  SDL_FPoint knob;
  SDL_FColor idle = { 0.08f, 0.10f, 0.12f, 0.48f };
  SDL_FColor pressed = { 0.18f, 0.55f, 0.72f, 0.68f };
  float radius;

  if (renderer == NULL || output_width <= 0 || output_height <= 0)
    return;

  load_control_atlas (renderer);
  if (control_atlas)
    {
      radius = targets[TOUCH_MOVE].radius;
      knob = (SDL_FPoint) {
        targets[TOUCH_MOVE].center.x + stick_x * radius * 0.43f,
        targets[TOUCH_MOVE].center.y + stick_y * radius * 0.43f
      };
      render_control (renderer, 0, targets[TOUCH_MOVE].center, radius, false);
      render_control (renderer, 1, knob, radius * 0.53f, false);
      render_control (renderer, targets[TOUCH_FIRE].active ? 4 : 2,
                      targets[TOUCH_FIRE].center, targets[TOUCH_FIRE].radius, false);
      render_control (renderer, 3, targets[TOUCH_MENU].center,
                      targets[TOUCH_MENU].radius, targets[TOUCH_MENU].active);
      return;
    }

  SDL_SetRenderDrawBlendMode (renderer, SDL_BLENDMODE_BLEND);

  render_circle (renderer, targets[TOUCH_MOVE].center,
                 targets[TOUCH_MOVE].radius,
                 targets[TOUCH_MOVE].active ? pressed : idle);
  set_line_color (renderer, 175);
  render_move_arrows (renderer, targets[TOUCH_MOVE].center,
                      targets[TOUCH_MOVE].radius);

  radius = targets[TOUCH_MOVE].radius;
  knob = (SDL_FPoint) {
    targets[TOUCH_MOVE].center.x + stick_x * radius * 0.58f,
    targets[TOUCH_MOVE].center.y + stick_y * radius * 0.58f
  };
  render_circle (renderer, knob, radius * 0.30f,
                 (SDL_FColor) { 0.72f, 0.82f, 0.86f, 0.64f });

  render_circle (renderer, targets[TOUCH_FIRE].center,
                 targets[TOUCH_FIRE].radius,
                 targets[TOUCH_FIRE].active ? pressed : idle);
  set_line_color (renderer, 220);
  render_fire (renderer, targets[TOUCH_FIRE].center,
               targets[TOUCH_FIRE].radius * 0.53f);

  render_circle (renderer, targets[TOUCH_MENU].center,
                 targets[TOUCH_MENU].radius,
                 targets[TOUCH_MENU].active ? pressed : idle);
  set_line_color (renderer, 220);
  render_menu (renderer, targets[TOUCH_MENU].center,
               targets[TOUCH_MENU].radius * 0.38f);
}
