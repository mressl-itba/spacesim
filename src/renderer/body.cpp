/**
 * SPACESIM!
 * Orbital body rendering module
 *
 * @author The glitched engineers
 */

#include "body.h"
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

static const char *massive_bodies_textures[] = {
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

#define MASSIVE_BODIES_COUNT (sizeof(massive_bodies_textures) / sizeof(massive_bodies_textures[0]))

#if defined(MATERIAL_MAP_ALBEDO)
#define ORBITAL_BODY_TEXTURE_MAP MATERIAL_MAP_ALBEDO
#else
#define ORBITAL_BODY_TEXTURE_MAP MATERIAL_MAP_DIFFUSE
#endif

typedef struct
{
    Vector3 pole_axis;             // North pole direction in render coordinates
    float prime_meridian_deg;      // Prime meridian angle W0 at the J2000 epoch
    float rotation_rate_deg_day;   // Sidereal rotation rate in degrees per day (negative = retrograde)
} BodyRotation;

typedef struct
{
    Model unit_sphere_model;
    Texture2D massive_body_textures[MASSIVE_BODIES_COUNT];
    Texture2D point_sprite;

    BodyRotation rotations[MASSIVE_BODIES_COUNT];

    // Trail system
    Vector3 trails[MASSIVE_BODIES_COUNT][TRAIL_LENGTH];
    int trail_index[MASSIVE_BODIES_COUNT];
    int trail_count[MASSIVE_BODIES_COUNT];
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
    // Default: no tilt, no spin
    for (uint32_t i = 0; i < MASSIVE_BODIES_COUNT; i++)
        body_render_cache.rotations[i] = BodyRotation{Vector3{0.0f, 1.0f, 0.0f}, 0.0f, 0.0f};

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
            float pole_ra_deg = stof(fields[1]);
            float pole_dec_deg = stof(fields[2]);

            BodyRotation *rotation = &body_render_cache.rotations[body_index];
            rotation->pole_axis = PoleAxisToRenderFrame(pole_ra_deg, pole_dec_deg);
            rotation->prime_meridian_deg = stof(fields[3]);
            rotation->rotation_rate_deg_day = stof(fields[4]);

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

    // Load and assign textures to model material
    for (uint32_t i = 0; i < MASSIVE_BODIES_COUNT; i++)
        body_render_cache.massive_body_textures[i] = LoadTexture(massive_bodies_textures[i]);

    // Create 1x1 white pixel sprite for small bodies
    Image sprite_img = GenImageColor(1, 1, WHITE);
    body_render_cache.point_sprite = LoadTextureFromImage(sprite_img);
    UnloadImage(sprite_img);

    // Initialize trail buffers
    for (uint32_t i = 0; i < MASSIVE_BODIES_COUNT; i++)
    {
        body_render_cache.trail_index[i] = 0;
        body_render_cache.trail_count[i] = 0;
    }
}

void UnloadOrbitalBodyRenderer()
{
    for (uint32_t i = 0; i < MASSIVE_BODIES_COUNT; i++)
        UnloadTexture(body_render_cache.massive_body_textures[i]);

    UnloadTexture(body_render_cache.point_sprite);
    UnloadModel(body_render_cache.unit_sphere_model);
}

Vector3 GetOrbitalBodyPosition(const OrbitalSim *sim, uint32_t body_index)
{
    const Body *body = &sim->bodies[body_index];
    return Vector3{
        (float)(-body->position[0] * RENDER_SCALE),
        (float)(body->position[2] * RENDER_SCALE),
        (float)(body->position[1] * RENDER_SCALE)};
}

void DrawOrbitalBody(Camera3D *camera, const OrbitalSim *sim, uint32_t body_index)
{
    const Body *body = &sim->bodies[body_index];

    // Convert to render coordinates
    Vector3 position = GetOrbitalBodyPosition(sim, body_index);

    if (body_index < MASSIVE_BODIES_COUNT)
    {
        // Update trail with current position
        int trail_idx = body_render_cache.trail_index[body_index];
        body_render_cache.trails[body_index][trail_idx] = position;
        body_render_cache.trail_index[body_index] = (trail_idx + 1) % TRAIL_LENGTH;
        if (body_render_cache.trail_count[body_index] < TRAIL_LENGTH)
            body_render_cache.trail_count[body_index]++;

        // Draw trail
        int trail_count = body_render_cache.trail_count[body_index];
        if (trail_count > 1)
        {
            for (int i = 0; i < trail_count - 1; i++)
            {
                int index1 = (body_render_cache.trail_index[body_index] - trail_count + i + TRAIL_LENGTH) % TRAIL_LENGTH;
                int index2 = (index1 + 1) % TRAIL_LENGTH;

                // Fade trail from transparent to more opaque
                float alpha = (float)(i + 1) / (float)trail_count;
                Color trail_color = {150, 150, 200, (unsigned char)(alpha * 100)};

                DrawLine3D(
                    body_render_cache.trails[body_index][index1],
                    body_render_cache.trails[body_index][index2],
                    trail_color);
            }
        }

        float render_radius = body->mean_radius * RENDER_SCALE;

        // Ensure minimum visible size for distant bodies
        float distance_to_camera = Vector3Distance(camera->position, position);
        if (distance_to_camera > 0.0f)
        {
            float pixel_factor = (0.5f * WINDOW_WIDTH / distance_to_camera);
            float pixel_radius = render_radius * pixel_factor;
            if (pixel_radius < MINIMUM_PIXEL_RADIUS)
                render_radius = MINIMUM_PIXEL_RADIUS / pixel_factor;
        }

        // Assign texture for this body
        body_render_cache.unit_sphere_model.materials[0].maps[ORBITAL_BODY_TEXTURE_MAP].texture =
            body_render_cache.massive_body_textures[body_index];

        // IAU rotation model: W = W0 + rate * days since J2000 (kept in double until reduced mod 360)
        const BodyRotation *rotation = &body_render_cache.rotations[body_index];
        double days_since_j2000 = (sim->time - J2000_EPOCH_UNIX) / SECONDS_PER_DAY;
        double w_deg = fmod(rotation->prime_meridian_deg + rotation->rotation_rate_deg_day * days_since_j2000, 360.0);

        float spin_deg = (float)w_deg;

        // Tilt the sphere's poles (local Y axis) onto the body's pole axis, then spin about that axis
        Quaternion tilt = QuaternionFromVector3ToVector3(Vector3{0.0f, 1.0f, 0.0f}, rotation->pole_axis);
        Quaternion spin = QuaternionFromAxisAngle(rotation->pole_axis, DEG2RAD * spin_deg);
        Quaternion orientation = QuaternionMultiply(spin, tilt);

        Vector3 rotation_axis;
        float rotation_angle;
        QuaternionToAxisAngle(orientation, &rotation_axis, &rotation_angle);

        // Render sphere with one-sided culling
        DrawModelEx(
            body_render_cache.unit_sphere_model,
            position,
            rotation_axis,
            RAD2DEG * rotation_angle,
            Vector3{render_radius, render_radius, render_radius},
            WHITE);

        return;
    }

    // Draw small bodies as 1x1 pixel billboard sprite with alpha blending
    // Calculate world-space size to ensure minimum screen-space size
    float distance_to_camera = Vector3Distance(camera->position, position);
    float pixel_factor = (0.5f * WINDOW_WIDTH / distance_to_camera);
    float billboard_size = (distance_to_camera > 0.0f)
                               ? MINIMUM_PIXEL_RADIUS / pixel_factor
                               : 1.0f;

    // WHITE with 30% opacity
    Color billboard_color = {255, 255, 255, 76};
    DrawBillboard(*camera, body_render_cache.point_sprite, position, billboard_size, billboard_color);
}
