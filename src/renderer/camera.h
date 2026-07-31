/**
 * SPACESIM!
 * Orbital camera module
 *
 * @author The glitched engineers
 */

#ifndef ORBITAL_CAMERA_H_
#define ORBITAL_CAMERA_H_

#include "dvec3.h"
#include "raylib.h"

/**
 * @brief Sets the camera's position and target.
 *
 * @param camera_position The desired position of the camera in absolute render
 * coordinates.
 * @param camera_target The desired target point that the camera should look at
 * in absolute render coordinates.
 */
void SetOrbitalCameraPositionAndTarget(DVector3 camera_position,
                                       DVector3 camera_target);

/**
 * @brief Returns the camera's current (smoothed) position in absolute render
 * coordinates.
 *
 * The rendering camera itself stays at the origin: all geometry must be drawn
 * relative to this position (computed in double) so nearby bodies don't lose
 * precision to the large absolute coordinates.
 */
DVector3 GetOrbitalCameraPosition(void);

/**
 * @brief Rigidly translates the camera (both its current and target positions)
 * by the given delta.
 *
 * Unlike the position delta passed to UpdateOrbitalCamera, this bypasses
 * smoothing; use it to move the camera along with a tracked body.
 *
 * @param delta The translation to apply, in render units.
 */
void TranslateOrbitalCamera(DVector3 delta);

/**
 * @brief Converts a relative velocity vector in the camera's local space to an
 absolute velocity vector in world space.
 *
 * @param camera Pointer to the Camera3D structure representing the camera.
 * @param relative_velocity A Vector3 representing the velocity in the camera's
 local space, where x is right, y is up, and z is forward.

 * @return A Vector3 representing the absolute velocity in world space.
 */
Vector3 GetAbsoluteVelocity(const Camera3D* camera, Vector3 relative_velocity);

/**
 * @brief Updates the orbital camera's position and orientation based on user
 * input and elapsed time.
 *
 * The Camera3D is written out with its position at the origin and its target/up
 * set from the smoothed orientation; use GetOrbitalCameraPosition() to place
 * geometry relative to the camera.
 *
 * @param camera Pointer to the Camera3D structure representing the camera to
 * update.
 * @param delta_time Time elapsed since the last frame (in seconds), used for
 * smooth movement and rotation.
 * @param position_delta The desired change in position for the camera, which
 * will be smoothed over time.
 * @param rotation_delta The desired rotation increment in degrees about the
 * camera's local axes (x pitch, y yaw, z roll), which will be smoothed over
 * time.
 */
void UpdateOrbitalCamera(Camera3D* camera, float delta_time,
                         DVector3 position_delta, Vector3 rotation_delta);

#endif  // ORBITAL_CAMERA_H_
