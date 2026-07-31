/**
 * SPACESIM!
 * Orbital HUD rendering module
 *
 * @author The glitched engineers
 */

#ifndef ORBITAL_HUD_H_
#define ORBITAL_HUD_H_

/**
 * @brief Draws an overlay on top of the orbital simulation visualization,
 * displaying information such as the current simulation time, speed, and pause
 * status.
 *
 * @param paused Boolean indicating whether the simulation is currently paused,
 * to display on the overlay.
 * @param tracking_ship Boolean indicating whether the camera is currently
 * tracking the ship, to display on the overlay.
 * @param time Current simulation time to display on the overlay.
 * @param speed_label Current simulation speed label to display on the overlay.
 * @param camera_velocity_magnitude Current camera velocity magnitude to display
 * on the overlay.
 */
void DrawOrbitalHUD(bool paused, bool tracking_ship, double time,
                    const char* speed_label, float camera_velocity_magnitude);

/**
 * @brief Draws a centered "MISSION FINISHED" banner over the scene.
 *
 * @param subtitle Single line shown below the banner, describing how the
 * mission ended.
 */
void DrawMissionEndedBanner(const char* subtitle);

#endif  // ORBITAL_HUD_H_
