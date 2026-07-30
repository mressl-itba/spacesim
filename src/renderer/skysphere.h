/**
 * SPACESIM!
 * Skysphere module for raylib
 * 
 * @author The glitched engineers
 */

#ifndef SKYSPHERE_H_
#define SKYSPHERE_H_

#include "raylib.h"

/**
 * @brief Loads a skysphere model with the specified texture.
 *
 * The skysphere is a cube centered on the camera and drawn without depth writes, so its
 * size only has to place it between the clip planes: its faces sit at size/2 from the
 * camera and its corners at about 0.87 * size, so keep size/2 well beyond the near plane
 * and the corners inside the far plane.
 *
 * @param texture_path Path to the texture image to use for the skysphere.
 * @param size The edge length of the skysphere cube, in render units.
 */
void LoadSkysphere(const char *texture_path, float size);

/**
 * @brief Unloads the resources associated with a skysphere model.
 */
void UnloadSkysphere();

/**
 * @brief Draws the skysphere centered on the camera position.
 *
 * @param camera_position The camera position in render coordinates.
 */
void DrawSkysphere(Vector3 camera_position);

#endif // SKYSPHERE_H_
