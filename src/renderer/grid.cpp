/**
 * SPACESIM!
 * Orbital grid rendering module
 *
 * @author The glitched engineers
 */

#include "grid.h"

#include "raylib.h"

void DrawOrbitalGrid(uint32_t n, float spacing, DVector3 camera_position) {
  Color color = Fade(WHITE, 0.2f);

  // The grid is anchored at the world origin but drawn relative to the camera;
  // the offsets are computed in double so endpoints keep full precision near
  // the camera
  double extent = (double)n * spacing;
  Vector3 origin = DVector3ToVector3(
      DVector3Subtract(DVector3{0.0, 0.0, 0.0}, camera_position));

  // Draw central axes
  DrawLine3D(DVector3ToVector3(DVector3Subtract(DVector3{-extent, 0.0, 0.0},
                                                camera_position)),
             DVector3ToVector3(
                 DVector3Subtract(DVector3{extent, 0.0, 0.0}, camera_position)),
             color);
  DrawLine3D(DVector3ToVector3(DVector3Subtract(DVector3{0.0, 0.0, -extent},
                                                camera_position)),
             DVector3ToVector3(
                 DVector3Subtract(DVector3{0.0, 0.0, extent}, camera_position)),
             color);

  // Draw concentric circles on the XZ plane
  for (uint32_t i = 1; i <= n; i++) {
    float radius = i * spacing;
    DrawCircle3D(origin, radius, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, color);
  }
}
