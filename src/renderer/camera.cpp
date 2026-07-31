/**
 * SPACESIM!
 * Orbital camera module
 *
 * @author The glitched engineers
 */

#include "camera.h"

#include <cmath>

#include "raylib.h"
#include "raymath.h"

// Smoothing constants
#define MOVEMENT_SMOOTHNESS_CONSTANT \
  0.2f  // Time constant for smoothing movement (seconds)
#define ROTATION_SMOOTHING_CONSTANT \
  0.2f  // Time constant for smoothing rotation (seconds)

/**
 * @brief Structure holding the orbital camera state: target position and
 * orientation for smoothing, and the current (smoothed) values.
 *
 * Positions are kept in double: absolute render coordinates are far too large
 * for float precision, and smoothing them in float makes the camera dither on
 * the float grid.
 */
typedef struct {
  DVector3 target_position;       // Position the camera is smoothed towards
  Quaternion target_orientation;  // Orientation the camera is smoothed towards

  DVector3 position;       // Current smoothed position
  Quaternion orientation;  // Current smoothed orientation
} OrbitalCamera;

static OrbitalCamera orbital_camera;

/**
 * @brief Computes the orientation quaternion for a camera looking along the
 * given forward direction.
 *
 * @param forward_direction The direction the camera looks along (does not need
 * to be normalized).
 * @param camera_up The camera's up direction, used as the roll reference.
 *
 * @return A quaternion mapping the camera's local axes (+Z forward, +Y up) to
 * world space.
 */
static Quaternion GetLookOrientation(Vector3 forward_direction,
                                     Vector3 camera_up) {
  Vector3 forward = Vector3Normalize(forward_direction);
  Vector3 x_axis = Vector3Normalize(Vector3CrossProduct(camera_up, forward));
  Vector3 y_axis = Vector3CrossProduct(forward, x_axis);

  Matrix basis = {x_axis.x,  y_axis.x, forward.x, 0.0f,     x_axis.y,  y_axis.y,
                  forward.y, 0.0f,     x_axis.z,  y_axis.z, forward.z, 0.0f,
                  0.0f,      0.0f,     0.0f,      1.0f};

  return QuaternionFromMatrix(basis);
}

/**
 * @brief Applies an orientation quaternion to the camera, updating its target
 * and up vector.
 *
 * @param camera Pointer to the Camera3D structure to update; its position must
 * already be set.
 * @param orientation The orientation to apply, mapping the camera's local axes
 * (+Z forward, +Y up) to world space.
 */
static void SetCameraOrientation(Camera3D* camera, Quaternion orientation) {
  Vector3 forward =
      Vector3RotateByQuaternion(Vector3{0.0f, 0.0f, 1.0f}, orientation);

  camera->target = Vector3Add(camera->position, forward);
  camera->up =
      Vector3RotateByQuaternion(Vector3{0.0f, 1.0f, 0.0f}, orientation);
}

void SetOrbitalCameraPositionAndTarget(DVector3 camera_position,
                                       DVector3 camera_target) {
  orbital_camera.position = camera_position;
  orbital_camera.target_position = camera_position;

  // Forward computed in double so the small camera-to-target offset survives
  // the float cast; use the world up as roll reference: the camera starts
  // un-rolled
  Vector3 forward =
      DVector3ToVector3(DVector3Subtract(camera_target, camera_position));
  Quaternion orientation =
      GetLookOrientation(forward, Vector3{0.0f, 1.0f, 0.0f});

  orbital_camera.orientation = orientation;
  orbital_camera.target_orientation = orientation;
}

DVector3 GetOrbitalCameraPosition(void) { return orbital_camera.position; }

void TranslateOrbitalCamera(DVector3 delta) {
  orbital_camera.position = DVector3Add(orbital_camera.position, delta);
  orbital_camera.target_position =
      DVector3Add(orbital_camera.target_position, delta);
}

Vector3 GetAbsoluteVelocity(const Camera3D* camera, Vector3 relative_velocity) {
  // Compute the camera's local axes
  Vector3 forward =
      Vector3Normalize(Vector3Subtract(camera->target, camera->position));
  Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera->up));
  Vector3 up = Vector3Normalize(Vector3CrossProduct(right, forward));

  // Compute the absolute velocity in world space
  Vector3 absolute_velocity = {0};

  absolute_velocity =
      Vector3Add(absolute_velocity, Vector3Scale(forward, relative_velocity.z));
  absolute_velocity =
      Vector3Add(absolute_velocity, Vector3Scale(right, relative_velocity.x));
  absolute_velocity =
      Vector3Add(absolute_velocity, Vector3Scale(up, relative_velocity.y));

  return absolute_velocity;
}

/**
 * @brief Computes the alpha value for an exponential smoothing filter based on
 * the elapsed time and a time constant.
 *
 * @param delta_time Time elapsed since the last frame (in seconds).
 *
 * @param tau The time constant for the smoothing filter (in seconds). A smaller
 * tau results in faster smoothing, while a larger tau results in slower
 * smoothing.
 *
 * @return The alpha value in [0, 1) to blend the target state into the current
 * state.
 */
static float GetFilterAlpha(float delta_time, float tau) {
  return 1.0f - expf(-delta_time / tau);
}

void UpdateOrbitalCamera(Camera3D* camera, float delta_time,
                         DVector3 position_delta, Vector3 rotation_delta) {
  // Update target position based on input
  orbital_camera.target_position =
      DVector3Add(orbital_camera.target_position, position_delta);

  // Update target orientation based on input; rotations compose about the
  // camera's local axes
  Quaternion rotation_increment = QuaternionFromEuler(
      rotation_delta.x * DEG2RAD, rotation_delta.y * DEG2RAD,
      rotation_delta.z * DEG2RAD);
  orbital_camera.target_orientation = QuaternionNormalize(QuaternionMultiply(
      orbital_camera.target_orientation, rotation_increment));

  // Smooth position in double precision
  float movement_alpha =
      GetFilterAlpha(delta_time, MOVEMENT_SMOOTHNESS_CONSTANT);
  orbital_camera.position.x +=
      (orbital_camera.target_position.x - orbital_camera.position.x) *
      movement_alpha;
  orbital_camera.position.y +=
      (orbital_camera.target_position.y - orbital_camera.position.y) *
      movement_alpha;
  orbital_camera.position.z +=
      (orbital_camera.target_position.z - orbital_camera.position.z) *
      movement_alpha;

  // Smooth orientation along the shortest rotational path
  float rotation_alpha =
      GetFilterAlpha(delta_time, ROTATION_SMOOTHING_CONSTANT);
  orbital_camera.orientation = QuaternionNormalize(
      QuaternionSlerp(orbital_camera.orientation,
                      orbital_camera.target_orientation, rotation_alpha));

  // The rendering camera stays at the origin: geometry is drawn relative to the
  // camera (see GetOrbitalCameraPosition), so the view transform never mixes
  // small offsets with large absolute coordinates in float
  camera->position = Vector3{0.0f, 0.0f, 0.0f};
  SetCameraOrientation(camera, orbital_camera.orientation);
}
