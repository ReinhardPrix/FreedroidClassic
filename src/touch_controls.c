/*
 * Native SDL touchscreen controls for the Android port.
 */

#include "system.h"

#include "defs.h"
#include "touch_controls.h"

#define TOUCH_MAX_CONTROLS 5
#define CIRCLE_SEGMENTS 32
#define TOUCH_DEAD_ZONE 0.22f

typedef enum
{
  TOUCH_MOVE = 0,
  TOUCH_FIRE,
  TOUCH_ACTIVATE,
  TOUCH_TAKEOVER,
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
  if (targets[TOUCH_ACTIVATE].active)
    commands |= command_bit (CMD_ACTIVATE);
  if (targets[TOUCH_TAKEOVER].active)
    commands |= command_bit (CMD_TAKEOVER);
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
    TOUCH_MENU, TOUCH_ACTIVATE, TOUCH_TAKEOVER, TOUCH_FIRE, TOUCH_MOVE
  };
  int i;

  for (i = 0; i < (int) NUM_ELEM (priority); i++)
    {
      int target = priority[i];
      float hit_scale = (target == TOUCH_MOVE) ? 1.35f : 1.18f;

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
  float radius;
  float small_radius;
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
  radius = clampf (safe_rect->h * 0.105f, 48.0f, 128.0f);
  small_radius = radius * 0.48f;
  margin = clampf (safe_rect->h * 0.025f, 12.0f, 32.0f);
  left_space = game_rect->x - safe_rect->x;
  right_space = safe_rect->x + safe_rect->w - game_rect->x - game_rect->w;

  if (left_space >= radius * 2.0f + margin)
    left_x = safe_rect->x + left_space * 0.5f;
  else
    left_x = safe_rect->x + radius + margin;

  if (right_space >= radius * 2.0f + margin)
    right_x = game_rect->x + game_rect->w + right_space * 0.5f;
  else
    right_x = safe_rect->x + safe_rect->w - radius - margin;

  center_y = safe_rect->y + safe_rect->h * 0.5f;

  targets[TOUCH_MOVE].center = (SDL_FPoint) { left_x, center_y };
  targets[TOUCH_MOVE].radius = radius;
  targets[TOUCH_FIRE].center = (SDL_FPoint) { right_x, center_y };
  targets[TOUCH_FIRE].radius = radius * 0.82f;
  targets[TOUCH_ACTIVATE].center =
    (SDL_FPoint) { right_x - radius * 0.72f, center_y + radius * 1.62f };
  targets[TOUCH_ACTIVATE].radius = small_radius;
  targets[TOUCH_TAKEOVER].center =
    (SDL_FPoint) { right_x + radius * 0.54f, center_y + radius * 1.82f };
  targets[TOUCH_TAKEOVER].radius = small_radius;
  targets[TOUCH_MENU].center = (SDL_FPoint) {
    safe_rect->x + safe_rect->w - small_radius - margin,
    safe_rect->y + small_radius + margin
  };
  targets[TOUCH_MENU].radius = small_radius;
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
render_a (SDL_Renderer *renderer, SDL_FPoint center, float size)
{
  SDL_FPoint lines[] = {
    { center.x - size, center.y + size },
    { center.x, center.y - size },
    { center.x + size, center.y + size },
    { center.x + size * 0.55f, center.y + size * 0.05f },
    { center.x - size * 0.55f, center.y + size * 0.05f }
  };

  SDL_RenderLines (renderer, lines, (int) NUM_ELEM (lines));
}

static void
render_t (SDL_Renderer *renderer, SDL_FPoint center, float size)
{
  SDL_RenderLine (renderer, center.x - size, center.y - size,
                  center.x + size, center.y - size);
  SDL_RenderLine (renderer, center.x, center.y - size,
                  center.x, center.y + size);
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

  render_circle (renderer, targets[TOUCH_ACTIVATE].center,
                 targets[TOUCH_ACTIVATE].radius,
                 targets[TOUCH_ACTIVATE].active ? pressed : idle);
  set_line_color (renderer, 220);
  render_a (renderer, targets[TOUCH_ACTIVATE].center,
            targets[TOUCH_ACTIVATE].radius * 0.38f);

  render_circle (renderer, targets[TOUCH_TAKEOVER].center,
                 targets[TOUCH_TAKEOVER].radius,
                 targets[TOUCH_TAKEOVER].active ? pressed : idle);
  set_line_color (renderer, 220);
  render_t (renderer, targets[TOUCH_TAKEOVER].center,
            targets[TOUCH_TAKEOVER].radius * 0.38f);

  render_circle (renderer, targets[TOUCH_MENU].center,
                 targets[TOUCH_MENU].radius,
                 targets[TOUCH_MENU].active ? pressed : idle);
  set_line_color (renderer, 220);
  render_menu (renderer, targets[TOUCH_MENU].center,
               targets[TOUCH_MENU].radius * 0.38f);
}
