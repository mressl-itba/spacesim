/**
 * SPACESIM!
 * Orbital body rendering module
 *
 * @author The glitched engineers
 */

#include "body.h"
#include "camera.h"
#include "renderer.h"

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

#define SPHERE_RINGS 32
#define SPHERE_SLICES 32

#define ROTATION_EPHEMERIDES_PATH "resources/ephemerides/rotation_axes.csv"

#define J2000_EPOCH_UNIX 946728000.0 // 2000-01-01 12:00:00 UTC, reference epoch for the IAU rotation model
#define SECONDS_PER_DAY 86400.0
#define ECLIPTIC_OBLIQUITY_DEG 23.43928f // Mean obliquity of the ecliptic at J2000

#define MINIMUM_PIXEL_RADIUS 2.0f

#define TRAIL_LENGTH 500 // Number of trail points per body

static const char *massive_body_texture_paths[] = {
    "resources/textures/ship.png",
    "resources/textures/2k_sun.png",
    "resources/textures/2k_mercury.png",
    "resources/textures/2k_venus.png",
    "resources/textures/2k_earth.png",
    "resources/textures/2k_moon.png",
    "resources/textures/2k_mars.png",
    "resources/textures/2k_jupiter.png",
    "resources/textures/2k_saturn.png",
    "resources/textures/2k_uranus.png",
    "resources/textures/2k_neptune.png",
};

#define MASSIVE_BODIES_COUNT (sizeof(massive_body_texture_paths) / sizeof(massive_body_texture_paths[0]))

#if defined(MATERIAL_MAP_ALBEDO)
#define ORBITAL_BODY_TEXTURE_MAP MATERIAL_MAP_ALBEDO
#else
#define ORBITAL_BODY_TEXTURE_MAP MATERIAL_MAP_DIFFUSE
#endif

typedef struct
{
    Vector3 pole_axis;             // North pole direction in render coordinates
    Vector3 node_axis;             // Ascending node of the body equator on the ICRF equator (W reference), render coordinates
    float prime_meridian_deg;      // Prime meridian angle W0 at the J2000 epoch
    float rotation_rate_deg_day;   // Sidereal rotation rate in degrees per day (negative = retrograde)
} BodyRotation;

typedef struct
{
    Texture2D texture;     // Equirectangular surface texture
    BodyRotation rotation; // IAU rotation parameters

    // Trail ring buffer, in absolute render coordinates
    DVector3 trail[TRAIL_LENGTH];
    int trail_index;
    int trail_count;
} MassiveBodyRenderState;

typedef struct
{
    Model unit_sphere_model;
    Texture2D point_sprite;

    MassiveBodyRenderState massive_bodies[MASSIVE_BODIES_COUNT];
} OrbitalBodyRenderCache;

static OrbitalBodyRenderCache body_render_cache;

/**
 * @brief Generates a UV sphere mesh with texture coordinates suitable for equirectangular mapping.
 * 
 * @param radius The radius of the sphere.
 * @param rings The number of horizontal rings (latitude divisions).
 * @param slices The number of vertical slices (longitude divisions).
 * 
 * @return A Mesh struct containing the generated sphere mesh data, ready to be uploaded to the GPU.
 */
static Mesh GenMeshSphereEquirectangular(float radius, int rings, int slices)
{
    Mesh mesh = {0};

    int vertexCount = (rings + 1) * (slices + 1);
    int triangleCount = rings * slices * 2;

    mesh.vertexCount = vertexCount;
    mesh.triangleCount = triangleCount;

    mesh.vertices = (float *)RL_MALLOC(vertexCount * 3 * sizeof(float));
    mesh.texcoords = (float *)RL_MALLOC(vertexCount * 2 * sizeof(float));
    mesh.normals = (float *)RL_MALLOC(vertexCount * 3 * sizeof(float));
    mesh.indices = (unsigned short *)RL_MALLOC(triangleCount * 3 * sizeof(unsigned short));

    int vertexIndex = 0;
    int texcoordIndex = 0;
    int normalIndex = 0;

    // Generate vertices, normals, and texcoords
    for (int ring = 0; ring <= rings; ring++)
    {
        float v = (float)ring / (float)rings; // 0 to 1, bottom to top
        float phi = v * PI;                   // 0 to PI, south pole to north pole

        for (int slice = 0; slice <= slices; slice++)
        {
            float u = (float)slice / (float)slices; // 0 to 1, around the sphere
            float theta = u * 2.0f * PI;            // 0 to 2*PI, around the sphere

            // Spherical to Cartesian coordinates
            float x = radius * sinf(phi) * cosf(theta);
            float y = radius * cosf(phi);
            float z = radius * sinf(phi) * sinf(theta);

            mesh.vertices[vertexIndex++] = x;
            mesh.vertices[vertexIndex++] = y;
            mesh.vertices[vertexIndex++] = z;

            // Normals (pointing outward)
            Vector3 normal = Vector3Normalize(Vector3{x, y, z});
            mesh.normals[normalIndex++] = normal.x;
            mesh.normals[normalIndex++] = normal.y;
            mesh.normals[normalIndex++] = normal.z;

            // Texture coordinates for equirectangular mapping
            mesh.texcoords[texcoordIndex++] = 1.0f - u;
            mesh.texcoords[texcoordIndex++] = v;
        }
    }

    // Generate indices (counter-clockwise from outside)
    int indexCount = 0;
    for (int ring = 0; ring < rings; ring++)
    {
        for (int slice = 0; slice < slices; slice++)
        {
            int current = ring * (slices + 1) + slice;
            int next = current + slices + 1;

            // First triangle (CCW from outside)
            mesh.indices[indexCount++] = current;
            mesh.indices[indexCount++] = current + 1;
            mesh.indices[indexCount++] = next;

            // Second triangle (CCW from outside)
            mesh.indices[indexCount++] = current + 1;
            mesh.indices[indexCount++] = next + 1;
            mesh.indices[indexCount++] = next;
        }
    }

    UploadMesh(&mesh, false);

    return mesh;
}

/**
 * @brief Converts an IAU pole orientation (ICRF equatorial frame) to a unit axis in render coordinates.
 *
 * @param pole_ra_deg Right ascension of the body's north pole, in degrees.
 * @param pole_dec_deg Declination of the body's north pole, in degrees.
 *
 * @return Unit vector pointing along the body's north pole in render coordinates.
 */
static Vector3 PoleAxisToRenderFrame(float pole_ra_deg, float pole_dec_deg)
{
    float ra = DEG2RAD * pole_ra_deg;
    float dec = DEG2RAD * pole_dec_deg;

    // Unit vector in the ICRF equatorial frame
    float x_eq = cosf(dec) * cosf(ra);
    float y_eq = cosf(dec) * sinf(ra);
    float z_eq = sinf(dec);

    // Equatorial -> ecliptic frame (rotation by the obliquity about the +X axis)
    float eps = DEG2RAD * ECLIPTIC_OBLIQUITY_DEG;
    float x = x_eq;
    float y = cosf(eps) * y_eq + sinf(eps) * z_eq;
    float z = -sinf(eps) * y_eq + cosf(eps) * z_eq;

    // Ecliptic (simulation) -> render coordinates, same mapping as GetOrbitalBodyPosition
    return Vector3{-x, z, y};
}

/**
 * @brief Loads per-body rotation parameters (IAU rotation model) from the rotation ephemerides CSV.
 *
 * Expected CSV format (header required), rows in the same order as the massive bodies:
 * name,pole_ra_deg,pole_dec_deg,prime_meridian_deg,rotation_rate_deg_per_day
 *
 * Bodies without a row keep a default identity rotation (Y-up axis, no spin).
 *
 * @param filepath Path to the rotation ephemerides CSV file.
 */
static void LoadBodyRotations(const char *filepath)
{
    // Default: no tilt, no spin (node axis is any direction perpendicular to the pole)
    for (uint32_t i = 0; i < MASSIVE_BODIES_COUNT; i++)
        body_render_cache.massive_bodies[i].rotation = BodyRotation{Vector3{0.0f, 1.0f, 0.0f}, Vector3{-1.0f, 0.0f, 0.0f}, 0.0f, 0.0f};

    std::ifstream file(filepath);
    if (!file.is_open())
    {
        TraceLog(LOG_WARNING, "BODY: Failed to load rotation ephemerides file: %s", filepath);
        return;
    }

    std::string line;
    bool is_header_line = true;
    uint32_t body_index = 0;

    while (std::getline(file, line) && body_index < MASSIVE_BODIES_COUNT)
    {
        // Skip empty lines
        if (line.empty() || line.find_first_not_of(" \t\r\n") == std::string::npos)
            continue;

        // Skip header line
        if (is_header_line)
        {
            is_header_line = false;
            continue;
        }

        std::stringstream ss(line);
        std::string fields[5];
        int field_count = 0;
        while (field_count < 5 && std::getline(ss, fields[field_count], ','))
            field_count++;

        if (field_count < 5)
            continue;

        try
        {
            // fields[0] (name) is informational; rows map to bodies by order
            float pole_ra_deg = std::stof(fields[1]);
            float pole_dec_deg = std::stof(fields[2]);

            BodyRotation *rotation = &body_render_cache.massive_bodies[body_index].rotation;
            rotation->pole_axis = PoleAxisToRenderFrame(pole_ra_deg, pole_dec_deg);
            // IAU convention: W is measured from the ascending node of the body equator
            // on the ICRF equator, located at RA = pole RA + 90, dec = 0
            rotation->node_axis = PoleAxisToRenderFrame(pole_ra_deg + 90.0f, 0.0f);
            rotation->prime_meridian_deg = std::stof(fields[3]);
            rotation->rotation_rate_deg_day = std::stof(fields[4]);

            body_index++;
        }
        catch (const std::exception &e)
        {
            continue;
        }
    }
}

void LoadOrbitalBodyRenderer()
{
    LoadBodyRotations(ROTATION_EPHEMERIDES_PATH);

    body_render_cache.unit_sphere_model = LoadModelFromMesh(GenMeshSphereEquirectangular(1.0f, SPHERE_RINGS, SPHERE_SLICES));

    // Load textures and initialize trail buffers
    for (uint32_t i = 0; i < MASSIVE_BODIES_COUNT; i++)
    {
        MassiveBodyRenderState *state = &body_render_cache.massive_bodies[i];

        state->texture = LoadTexture(massive_body_texture_paths[i]);
        state->trail_index = 0;
        state->trail_count = 0;
    }

    // Create 1x1 white pixel sprite for small bodies
    Image sprite_img = GenImageColor(1, 1, WHITE);
    body_render_cache.point_sprite = LoadTextureFromImage(sprite_img);
    UnloadImage(sprite_img);
}

void UnloadOrbitalBodyRenderer()
{
    for (uint32_t i = 0; i < MASSIVE_BODIES_COUNT; i++)
        UnloadTexture(body_render_cache.massive_bodies[i].texture);

    UnloadTexture(body_render_cache.point_sprite);
    UnloadModel(body_render_cache.unit_sphere_model);
}

DVector3 GetOrbitalBodyPosition(const OrbitalSim *sim, uint32_t body_index)
{
    const Body *body = &sim->bodies[body_index];
    return DVector3{
        -(double)body->position[0],
        (double)body->position[2],
        (double)body->position[1]};
}

/**
 * @brief Computes the world-space radius needed for a body at the given position to span
 *        at least MINIMUM_PIXEL_RADIUS pixels on screen (0 if the camera is at the position).
 *
 * @param camera The camera used for rendering.
 * @param position The body position in render coordinates.
 *
 * @return The minimum world-space radius.
 */
static float GetMinimumRenderRadius(const Camera3D *camera, Vector3 position)
{
    float distance_to_camera = Vector3Distance(camera->position, position);

    return MINIMUM_PIXEL_RADIUS * distance_to_camera / (0.5f * WINDOW_WIDTH);
}

void DrawOrbitalBody(Camera3D *camera, const OrbitalSim *sim, uint32_t body_index)
{
    // Camera-relative render coordinates: the subtraction happens in double, so the
    // small relative offset keeps full precision before the cast to float
    DVector3 camera_position = GetOrbitalCameraPosition();
    DVector3 world_position = GetOrbitalBodyPosition(sim, body_index);
    Vector3 position = DVector3ToVector3(DVector3Subtract(world_position, camera_position));

    if (body_index < MASSIVE_BODIES_COUNT)
    {
        const Body *body = &sim->bodies[body_index];
        MassiveBodyRenderState *state = &body_render_cache.massive_bodies[body_index];

        // Update trail with current position
        state->trail[state->trail_index] = world_position;
        state->trail_index = (state->trail_index + 1) % TRAIL_LENGTH;
        if (state->trail_count < TRAIL_LENGTH)
            state->trail_count++;

        // Draw trail
        if (state->trail_count > 1)
        {
            for (int i = 0; i < state->trail_count - 1; i++)
            {
                int index1 = (state->trail_index - state->trail_count + i + TRAIL_LENGTH) % TRAIL_LENGTH;
                int index2 = (index1 + 1) % TRAIL_LENGTH;

                // Fade trail from transparent to more opaque
                float alpha = (float)(i + 1) / (float)state->trail_count;
                Color trail_color = {150, 150, 200, (unsigned char)(alpha * 100)};

                DrawLine3D(DVector3ToVector3(DVector3Subtract(state->trail[index1], camera_position)),
                           DVector3ToVector3(DVector3Subtract(state->trail[index2], camera_position)),
                           trail_color);
            }
        }

        // Ensure minimum visible size for distant bodies
        float render_radius = fmaxf(body->mean_radius,
                                    GetMinimumRenderRadius(camera, position));

        // Assign texture for this body
        body_render_cache.unit_sphere_model.materials[0].maps[ORBITAL_BODY_TEXTURE_MAP].texture = state->texture;

        // IAU rotation model: W = W0 + rate * days since J2000 (kept in double until reduced mod 360)
        const BodyRotation *rotation = &state->rotation;
        double days_since_j2000 = (sim->time - J2000_EPOCH_UNIX) / SECONDS_PER_DAY;
        double w_deg = fmod(rotation->prime_meridian_deg + rotation->rotation_rate_deg_day * days_since_j2000, 360.0);

        float spin_deg = (float)w_deg;

        // Prime meridian direction: node axis rotated by W about the pole (IAU convention).
        // The mesh's texture prime meridian sits at local -X, pole at local +Y.
        Vector3 meridian = Vector3RotateByAxisAngle(rotation->node_axis, rotation->pole_axis, DEG2RAD * spin_deg);
        Vector3 basis_x = Vector3Negate(meridian);
        Vector3 basis_y = rotation->pole_axis;
        Vector3 basis_z = Vector3CrossProduct(rotation->pole_axis, meridian);

        Matrix orientation_matrix = {
            basis_x.x, basis_y.x, basis_z.x, 0.0f,
            basis_x.y, basis_y.y, basis_z.y, 0.0f,
            basis_x.z, basis_y.z, basis_z.z, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f};

        // Render sphere with one-sided culling; DrawModelEx composes model.transform
        // (the orientation) with its own scale and translation
        body_render_cache.unit_sphere_model.transform = orientation_matrix;
        DrawModelEx(
            body_render_cache.unit_sphere_model,
            position,
            Vector3{0.0f, 1.0f, 0.0f},
            0.0f,
            Vector3{render_radius, render_radius, render_radius},
            WHITE);

        return;
    }

    // Draw small bodies as 1x1 pixel billboard sprite with alpha blending, at a minimum screen-space size
    float billboard_size = GetMinimumRenderRadius(camera, position);
    if (billboard_size <= 0.0f)
        billboard_size = 1.0f; // Degenerate case: camera exactly at the body position

    // WHITE with 30% opacity
    Color billboard_color = {255, 255, 255, 76};
    DrawBillboard(*camera, body_render_cache.point_sprite, position, billboard_size, billboard_color);
}
