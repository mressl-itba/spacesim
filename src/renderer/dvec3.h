/**
 * SPACESIM!
 * Double-precision 3D vector for absolute render coordinates
 *
 * @author The glitched engineers
 */

#ifndef ORBITAL_DVEC3_H_
#define ORBITAL_DVEC3_H_

#include "raylib.h"

/**
 * @brief 3D vector with double-precision components.
 *
 * Absolute positions in render units are on the order of 1e3 (solar system scale), where
 * float precision is only ~1e-4 render units (~10 km of world space). Absolute positions
 * are therefore kept in double, and only small camera-relative offsets are cast to float.
 */
typedef struct
{
    double x;
    double y;
    double z;
} DVector3;

static inline DVector3 DVector3Add(DVector3 a, DVector3 b)
{
    return DVector3{a.x + b.x, a.y + b.y, a.z + b.z};
}

static inline DVector3 DVector3Subtract(DVector3 a, DVector3 b)
{
    return DVector3{a.x - b.x, a.y - b.y, a.z - b.z};
}

static inline DVector3 DVector3FromVector3(Vector3 v)
{
    return DVector3{v.x, v.y, v.z};
}

static inline Vector3 DVector3ToVector3(DVector3 v)
{
    return Vector3{(float)v.x, (float)v.y, (float)v.z};
}

#endif // ORBITAL_DVEC3_H_
