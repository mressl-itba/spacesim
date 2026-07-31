/**
 * SPACESIM!
 * Orbital rendering module
 *
 * @author The glitched engineers
 */

#include "renderer.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "body.h"
#include "camera.h"
#include "grid.h"
#include "hud.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "skysphere.h"

// Target frames per second for rendering
#define TARGET_FPS 60

// Render parameters
#define SKYSPHERE_TEXTURE_PATH "resources/textures/2k_stars_milky_way.png"

// Camera offset from the ship when tracking it, in meters
#define SHIP_CAMERA_OFFSET (DVector3{0.0, 1e6, 2e7})

// Clipping planes, in meters
#define CAMERA_NEAR_CLIP_DISTANCE \
  1e5f  // 100 km: get close to the ship without clipping
#define CAMERA_FAR_CLIP_DISTANCE \
  1e13f  // ~67 AU: covers Neptune's orbit and the full grid

// Skysphere cube size, in meters: sits comfortably between the clip planes
// (faces at 5e8 m, corners at ~8.7e8 m)
#define SKYSPHERE_SIZE 1e9f

// Camera velocity parameters
#define CAMERA_VELOCITY_INITIAL 1e7f
#define CAMERA_VELOCITY_MIN 1e6f
#define CAMERA_VELOCITY_MAX 1e12f
#define CAMERA_SPEED_BOOST 3.0f
#define CAMERA_VELOCITY_WHEEL_SENSITIVITY 0.25f

// Sensitivity constants for rotation
#define ROTATION_KEY_SENSITIVITY \
  60.0f  // Degrees per second for arrow key rotation
#define ROTATION_MOUSE_SENSITIVITY 2.0f  // Degrees per pixel for mouse rotation

typedef struct {
  OrbitalSim* sim;  // Pointer to the underlying simulation data

  uint32_t time_speed_index;  // Index for controlling simulation speed
  bool paused;                // Whether the simulation is currently paused

  bool tracking_ship;  // Whether the camera is currently tracking the ship
                       // (first body in the simulation)
  DVector3 previous_ship_position;  // Last known position of the ship for
                                    // smooth tracking

  Camera3D camera;                  // The camera used for rendering the scene
  float camera_velocity_magnitude;  // The base magnitude of the velocity for
                                    // camera movement

  int collided_body;  // Body the ship is in contact with, or -1. Once set, the
                      // simulation is frozen and the HUD shows MISSION
                      // FINISHED.
} OrbitalRenderer;

static OrbitalRenderer orbital_renderer;

// Display names of the named bodies, indexed by BodyIndex
static const char* kBodyNames[kNamedBodyCount] = {
    "the Starship", "the Sun", "Mercury", "Venus",   "the Earth", "Mars",
    "Jupiter",      "Saturn",  "Uranus",  "Neptune", "the Moon"};

/**
 * @brief Checks whether the ship (body 0) is in contact with any other named
 * body.
 *
 * The check samples the current state only: with a large time step the ship
 * can cross a body between two steps without ever being inside it at a
 * sampled instant, and no contact is detected.
 *
 * @param sim Pointer to the OrbitalSim structure containing the simulation
 * data.
 *
 * @return The BodyIndex of the contacted body, or -1 if there is no contact.
 */
static int DetectShipCollision(const OrbitalSim* sim) {
  uint32_t last = sim->num_bodies < kNamedBodyCount ? sim->num_bodies
                                                    : (uint32_t)kNamedBodyCount;
  for (uint32_t i = 1; i < last; i++) {
    double dx = (double)sim->bodies[kStarship].position[0] -
                (double)sim->bodies[i].position[0];
    double dy = (double)sim->bodies[kStarship].position[1] -
                (double)sim->bodies[i].position[1];
    double dz = (double)sim->bodies[kStarship].position[2] -
                (double)sim->bodies[i].position[2];
    double radius = sim->bodies[i].mean_radius;
    if (dx * dx + dy * dy + dz * dz < radius * radius) return (int)i;
  }
  return -1;
}

/**
 * @brief Computes the camera placement for tracking the ship (first body):
 * target on the ship, position at a fixed offset.
 *
 * @param sim Pointer to the OrbitalSim structure containing the simulation
 * data.
 * @param camera_position Output parameter for the computed camera position.
 * @param camera_target Output parameter for the computed camera target.
 */
static void GetShipCameraPlacement(const OrbitalSim* sim,
                                   DVector3* camera_position,
                                   DVector3* camera_target) {
  *camera_target = GetOrbitalBodyPosition(sim, 0);
  *camera_position = DVector3Add(*camera_target, SHIP_CAMERA_OFFSET);
}

/**
 * @brief Initializes the orbital renderer, including setting up the window,
 * camera, and loading resources.
 *
 * @param sim Pointer to the OrbitalSim structure containing the simulation data
 * to be rendered, it is the caller's responsibility to manage the memory of the
 * simulation and ensure it remains valid for the duration of the rendering.
 */
static void LoadOrbitalRenderer(OrbitalSim* sim) {
  // Initialize window and OpenGL context
  // SetTraceLogLevel(LOG_ERROR);
  InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE);
  SetWindowState(FLAG_VSYNC_HINT);
  SetTargetFPS(TARGET_FPS);

  // ESC releases the mouse instead of closing the window (close with the
  // window's X button)
  SetExitKey(KEY_NULL);

  // Clipping planes sized for the solar system scene
  rlSetClipPlanes(CAMERA_NEAR_CLIP_DISTANCE, CAMERA_FAR_CLIP_DISTANCE);

  // Initialize orbital visualization state
  orbital_renderer.sim = sim;

  orbital_renderer.time_speed_index = 0;
  orbital_renderer.paused = false;
  orbital_renderer.collided_body = -1;

  orbital_renderer.tracking_ship = true;

  DVector3 camera_position, camera_target;
  GetShipCameraPlacement(sim, &camera_position, &camera_target);
  orbital_renderer.previous_ship_position = camera_target;

  // The rendering camera stays at the origin; the camera module tracks the
  // absolute position in double precision and all geometry is drawn relative to
  // it
  orbital_renderer.camera =
      Camera3D{Vector3{0.0f, 0.0f, 0.0f}, Vector3{0.0f, 0.0f, 1.0f},
               Vector3{0.0f, 1.0f, 0.0f}, 60.0f, CAMERA_PERSPECTIVE};
  orbital_renderer.camera_velocity_magnitude = CAMERA_VELOCITY_INITIAL;
  SetOrbitalCameraPositionAndTarget(camera_position, camera_target);

  // Write the initial orientation into the Camera3D (a zero delta_time applies
  // no smoothing), so the first frame's movement input is resolved against the
  // real camera axes
  UpdateOrbitalCamera(&orbital_renderer.camera, 0.0f, DVector3{0.0, 0.0, 0.0},
                      Vector3{0.0f, 0.0f, 0.0f});

  LoadSkysphere(SKYSPHERE_TEXTURE_PATH, SKYSPHERE_SIZE);

  LoadOrbitalBodyRenderer();
}

/**
 * @brief Unloads the orbital renderer's resources and closes the window.
 */
static void UnloadOrbitalRenderer() {
  UnloadOrbitalBodyRenderer();
  UnloadSkysphere();

  CloseWindow();
}

#define SECOND 1
#define MINUTE (60 * SECOND)
#define HOUR (60 * MINUTE)
#define DAY (24 * HOUR)

/**
 * @brief A selectable simulation speed: simulated seconds per real second, with
 * its HUD label.
 */
typedef struct {
  uint32_t seconds;   // Simulated seconds per real second
  const char* label;  // Label shown on the HUD
} TimeSpeed;

// Simulation speeds selectable with the J/K keys
static const TimeSpeed time_speeds[] = {
    {1 * SECOND, "1 s/s"},     {2 * SECOND, "2 s/s"},
    {5 * SECOND, "5 s/s"},     {10 * SECOND, "10 s/s"},
    {30 * SECOND, "30 s/s"},   {1 * MINUTE, "1 min/s"},
    {2 * MINUTE, "2 min/s"},   {5 * MINUTE, "5 min/s"},
    {10 * MINUTE, "10 min/s"}, {30 * MINUTE, "30 min/s"},
    {1 * HOUR, "1 h/s"},       {3 * HOUR, "3 h/s"},
    {6 * HOUR, "6 h/s"},       {12 * HOUR, "12 h/s"},
    {1 * DAY, "1 d/s"},        {2 * DAY, "2 d/s"},
    {5 * DAY, "5 d/s"},        {10 * DAY, "10 d/s"},
    {30 * DAY, "30 d/s"}};

#define TIME_SPEEDS_COUNT (sizeof(time_speeds) / sizeof(time_speeds[0]))

/**
 * @brief Updates the orbital renderer's state based on user input and elapsed
 * time, including camera movement, rotation, and simulation speed control.
 *
 * @param on_frame A callback function that takes a pointer to the OrbitalSim
 * and a delta time in seconds, it is called every frame to update the
 * simulation state, it is the caller's responsibility to implement the function
 * and update the simulation accordingly.
 */
static void UpdateOrbitalRenderer(OnFrame on_frame) {
  // Capture mouse on click, release with ESC
  if (!IsCursorHidden() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    DisableCursor();
  else if (IsCursorHidden() && IsKeyPressed(KEY_ESCAPE))
    EnableCursor();

  // Update parameters
  float delta_time = GetFrameTime();
  Vector3 camera_velocity = {0.0f, 0.0f, 0.0f};
  Vector3 camera_angular_velocity = {
      0.0f, 0.0f, 0.0f};  // Pitch, yaw, roll (degrees per second)

  // Velocity magnitude control with mouse wheel/IM keys
  float velocity_magnitude_control = GetMouseWheelMove();
  if (IsKeyPressed(KEY_I)) velocity_magnitude_control += 1.0f;
  if (IsKeyPressed(KEY_M)) velocity_magnitude_control -= 1.0f;
  orbital_renderer.camera_velocity_magnitude *= powf(
      10.0f, velocity_magnitude_control * CAMERA_VELOCITY_WHEEL_SENSITIVITY);
  orbital_renderer.camera_velocity_magnitude =
      Clamp(orbital_renderer.camera_velocity_magnitude, CAMERA_VELOCITY_MIN,
            CAMERA_VELOCITY_MAX);

  // Velocity control with WASD (forward/strafe) and RF (up/down) keys, Shift
  // for speed boost
  float key_velocity_magnitude = orbital_renderer.camera_velocity_magnitude;
  if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))
    key_velocity_magnitude *= CAMERA_SPEED_BOOST;  // Speed boost with Shift key
  if (IsKeyDown(KEY_W)) camera_velocity.z += key_velocity_magnitude;
  if (IsKeyDown(KEY_S)) camera_velocity.z -= key_velocity_magnitude;
  if (IsKeyDown(KEY_D)) camera_velocity.x += key_velocity_magnitude;
  if (IsKeyDown(KEY_A)) camera_velocity.x -= key_velocity_magnitude;
  if (IsKeyDown(KEY_R)) camera_velocity.y += key_velocity_magnitude;
  if (IsKeyDown(KEY_F)) camera_velocity.y -= key_velocity_magnitude;

  // Pitch/yaw with arrow keys/mouse movement, roll with QE keys
  if (IsKeyDown(KEY_UP)) camera_angular_velocity.x -= ROTATION_KEY_SENSITIVITY;
  if (IsKeyDown(KEY_DOWN))
    camera_angular_velocity.x += ROTATION_KEY_SENSITIVITY;
  if (IsKeyDown(KEY_RIGHT))
    camera_angular_velocity.y -= ROTATION_KEY_SENSITIVITY;
  if (IsKeyDown(KEY_LEFT))
    camera_angular_velocity.y += ROTATION_KEY_SENSITIVITY;
  if (IsKeyDown(KEY_E)) camera_angular_velocity.z += ROTATION_KEY_SENSITIVITY;
  if (IsKeyDown(KEY_Q)) camera_angular_velocity.z -= ROTATION_KEY_SENSITIVITY;
  if (IsCursorHidden()) {
    Vector2 mouse_delta = GetMouseDelta();
    camera_angular_velocity.x += mouse_delta.y * ROTATION_MOUSE_SENSITIVITY;
    camera_angular_velocity.y += -mouse_delta.x * ROTATION_MOUSE_SENSITIVITY;
  }

  // Time speed control with J/K keys
  if (IsKeyPressed(KEY_J))
    if (orbital_renderer.time_speed_index > 0)
      orbital_renderer.time_speed_index--;
  if (IsKeyPressed(KEY_K))
    if (orbital_renderer.time_speed_index < (TIME_SPEEDS_COUNT - 1))
      orbital_renderer.time_speed_index++;

  // Track ship toggle with T key
  if (IsKeyPressed(KEY_T)) {
    orbital_renderer.tracking_ship = !orbital_renderer.tracking_ship;
    orbital_renderer.camera_velocity_magnitude = CAMERA_VELOCITY_INITIAL;

    if (orbital_renderer.tracking_ship) {
      DVector3 camera_position, camera_target;
      GetShipCameraPlacement(orbital_renderer.sim, &camera_position,
                             &camera_target);
      SetOrbitalCameraPositionAndTarget(camera_position, camera_target);
    }
  }

  // Toggle fullscreen with F11 key
  if (IsKeyPressed(KEY_F11)) ToggleFullscreen();

  // Pause/resume with SPACE key
  if (IsKeyPressed(KEY_SPACE))
    orbital_renderer.paused = !orbital_renderer.paused;

  // Update simulation state if not paused or if SPACE was just pressed to
  // unpause. A ship in contact with a body freezes the simulation for good:
  // the mission is over, but the scene can still be explored.
  if ((!orbital_renderer.paused || IsKeyPressed(KEY_ENTER)) &&
      orbital_renderer.collided_body < 0) {
    double dt = (double)delta_time *
                time_speeds[orbital_renderer.time_speed_index].seconds;

    on_frame(orbital_renderer.sim, dt);

    orbital_renderer.collided_body = DetectShipCollision(orbital_renderer.sim);
  }

  // Update camera position
  Vector3 velocity =
      GetAbsoluteVelocity(&orbital_renderer.camera, camera_velocity);
  DVector3 position_delta =
      DVector3FromVector3(Vector3Scale(velocity, delta_time));

  Vector3 rotation_delta = Vector3Scale(camera_angular_velocity, delta_time);

  DVector3 ship_position = GetOrbitalBodyPosition(orbital_renderer.sim, 0);
  DVector3 ship_position_delta =
      DVector3Subtract(ship_position, orbital_renderer.previous_ship_position);
  orbital_renderer.previous_ship_position = ship_position;
  if (orbital_renderer.tracking_ship) {
    // Move the camera rigidly with the ship, bypassing smoothing: smoothing
    // then only acts on user input, so a fast-moving ship is tracked without
    // lagging behind the filter
    TranslateOrbitalCamera(ship_position_delta);
  }

  UpdateOrbitalCamera(&orbital_renderer.camera, delta_time, position_delta,
                      rotation_delta);
}

/**
 * @brief Draws the orbital simulation scene, including the skysphere, orbital
 * grid, and orbital bodies, as well as the 2D HUD.
 */
static void DrawOrbitalRenderer() {
  // Start drawing
  BeginDrawing();

  ClearBackground(BLACK);

  // 3D scene
  BeginMode3D(orbital_renderer.camera);

  DrawSkysphere(orbital_renderer.camera.position);

  DrawOrbitalGrid(30, GRID_SPACING, GetOrbitalCameraPosition());

  OrbitalSim* sim = orbital_renderer.sim;
  for (uint32_t i = 0; i < sim->num_bodies; i++)
    DrawOrbitalBody(&orbital_renderer.camera, sim, i);

  EndMode3D();

  // 2D HUD
  DrawOrbitalHUD(orbital_renderer.paused, orbital_renderer.tracking_ship,
                 orbital_renderer.sim->time,
                 time_speeds[orbital_renderer.time_speed_index].label,
                 orbital_renderer.camera_velocity_magnitude);

  if (orbital_renderer.collided_body >= 0)
    DrawMissionEndedBanner(
        TextFormat("The Starship collided with %s",
                   kBodyNames[orbital_renderer.collided_body]));

  EndDrawing();
}

void RenderOrbitalSim(OrbitalSim* sim, OnFrame on_frame) {
  LoadOrbitalRenderer(sim);

  while (!WindowShouldClose()) {
    UpdateOrbitalRenderer(on_frame);

    DrawOrbitalRenderer();
  }

  UnloadOrbitalRenderer();
}
