/**
 * SPACESIM!
 * Orbital grid rendering module
 *
 * @author The glitched engineers
 */

#ifndef ORBITAL_GRID_H_
#define ORBITAL_GRID_H_

#include <cstdint>

#include "dvec3.h"

/**
 * @brief Draws a grid representing the orbital plane using raylib.
 *
 * @param n Number of grid lines to draw in each direction from the center.
 * @param spacing Distance between adjacent grid lines.
 * @param camera_position The camera position in absolute render coordinates;
 * the grid is drawn relative to it.
 */
void DrawOrbitalGrid(uint32_t n, float spacing, DVector3 camera_position);

#endif  // ORBITAL_GRID_H_
