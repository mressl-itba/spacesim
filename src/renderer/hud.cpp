/**
 * SPACESIM!
 * Orbital HUD rendering module
 *
 * @author The glitched engineers
 */

#include "hud.h"

#include <ctime>

#include "raylib.h"

#define FONT_SIZE 20

// Keyboard controls help, one line per entry
static const char* help_lines[] = {
    "WASD: forward/strafe",
    "RF: up/down",
    "QE: roll",
    "ARROWS/MOUSE: pitch/yaw",
    "IM/WHEEL: camera velocity",
    "JK: time speed",
    "SPACE: pause/resume",
    "ENTER: single step (when paused)",
    "T: toggle ship track",
    "F11: toggle fullscreen",
};

#define HELP_LINES_COUNT (sizeof(help_lines) / sizeof(help_lines[0]))

void DrawOrbitalHUD(bool paused, bool tracking_ship, double time,
                    const char* speed_label, float camera_velocity_magnitude) {
  // Get effective simulation time for display (simulation time is UTC)
  time_t sim_time = (time_t)time;
  struct tm* tm_info = gmtime(&sim_time);
  int year = tm_info->tm_year + 1900;
  int month = tm_info->tm_mon + 1;
  int day = tm_info->tm_mday;
  int hour = tm_info->tm_hour;
  int minute = tm_info->tm_min;
  int second = tm_info->tm_sec;

  // Get activity color
  Color activity_color = paused ? RED : GREEN;

  // Metrics
  int text_top = 10;
  int text_bottom = GetScreenHeight() - 10;

  // Keyboard controls
  for (int i = 0; i < (int)HELP_LINES_COUNT; i++)
    DrawText(help_lines[i], 10, text_top + FONT_SIZE * i, FONT_SIZE, WHITE);

  // Status information, top to bottom
  DrawText(TextFormat("%s%s", paused ? "PAUSED" : "RUNNING",
                      tracking_ship ? " | TRACKING SHIP" : ""),
           10, text_bottom - FONT_SIZE * 5, FONT_SIZE, activity_color);
  DrawText(TextFormat("Time: %04d-%02d-%02d %02d:%02d:%02d", year, month, day,
                      hour, minute, second),
           10, text_bottom - FONT_SIZE * 4, FONT_SIZE, activity_color);
  DrawText(TextFormat("Time speed: %s", speed_label), 10,
           text_bottom - FONT_SIZE * 3, FONT_SIZE, activity_color);
  DrawText(TextFormat("Velocity: %.2e m/s", camera_velocity_magnitude), 10,
           text_bottom - FONT_SIZE * 2, FONT_SIZE, activity_color);
  DrawText(TextFormat("FPS: %d", GetFPS()), 10, text_bottom - FONT_SIZE * 1,
           FONT_SIZE, activity_color);
}

#define BANNER_FONT_SIZE 60
#define BANNER_SUBTITLE_FONT_SIZE 24

void DrawMissionEndedBanner(const char* subtitle) {
  const char* title = "MISSION FINISHED";
  int center_x = GetScreenWidth() / 2;
  int title_y = GetScreenHeight() / 3;

  DrawText(title, center_x - MeasureText(title, BANNER_FONT_SIZE) / 2, title_y,
           BANNER_FONT_SIZE, GOLD);
  DrawText(subtitle,
           center_x - MeasureText(subtitle, BANNER_SUBTITLE_FONT_SIZE) / 2,
           title_y + BANNER_FONT_SIZE + 10, BANNER_SUBTITLE_FONT_SIZE, WHITE);
}
