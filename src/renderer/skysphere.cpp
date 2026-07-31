/**
 * SPACESIM!
 * Skysphere module for raylib
 *
 * @author The glitched engineers
 */

#include "skysphere.h"

#include "raymath.h"  // Required for: MatrixPerspective(), MatrixLookAt()
#include "rlgl.h"

#define GLSL_VERSION 330

// IAU definition of the galactic frame, in ICRS equatorial coordinates (J2000)
#define GALACTIC_POLE_RA_DEG 192.85948f
#define GALACTIC_POLE_DEC_DEG 27.12825f
#define GALACTIC_CENTER_RA_DEG 266.40500f
#define GALACTIC_CENTER_DEC_DEG (-28.93617f)

#define ECLIPTIC_OBLIQUITY_DEG \
  23.43928f  // Mean obliquity of the ecliptic at J2000

static Model skysphere_model;

/**
 * @brief Converts an ICRS equatorial direction to a unit vector in render
 * coordinates.
 *
 * Same conversion chain as the body renderer: equatorial -> ecliptic (the
 * simulation frame) -> render coordinates.
 *
 * @param ra_deg Right ascension, in degrees.
 * @param dec_deg Declination, in degrees.
 *
 * @return Unit vector along that direction in render coordinates.
 */
static Vector3 EquatorialToRenderFrame(float ra_deg, float dec_deg) {
  float ra = DEG2RAD * ra_deg;
  float dec = DEG2RAD * dec_deg;

  // Unit vector in the ICRF equatorial frame
  float x_eq = cosf(dec) * cosf(ra);
  float y_eq = cosf(dec) * sinf(ra);
  float z_eq = sinf(dec);

  // Equatorial -> ecliptic frame (rotation by the obliquity about the +X axis)
  float eps = DEG2RAD * ECLIPTIC_OBLIQUITY_DEG;
  float x = x_eq;
  float y = cosf(eps) * y_eq + sinf(eps) * z_eq;
  float z = -sinf(eps) * y_eq + cosf(eps) * z_eq;

  // Ecliptic (simulation) -> render coordinates
  return Vector3{-x, z, y};
}

/**
 * @brief Sends the sky texture's orientation to the equirectangular-to-cubemap
 * shader.
 *
 * The star map is an all-sky panorama in galactic coordinates: the galactic
 * center sits at the center of the image, galactic longitude grows towards the
 * left, and the north galactic pole is at the bottom. The simulation, on the
 * other hand, works in ecliptic coordinates. Baking this rotation into the
 * cubemap once puts the Milky Way where it belongs, crossing the ecliptic at
 * ~60 degrees near Sagittarius (ecliptic longitude 266.8, latitude -5.5).
 *
 * @param shader The equirectangular-to-cubemap shader.
 */
static void SetSkyOrientation(Shader shader) {
  Vector3 pole =
      EquatorialToRenderFrame(GALACTIC_POLE_RA_DEG, GALACTIC_POLE_DEC_DEG);
  Vector3 center =
      EquatorialToRenderFrame(GALACTIC_CENTER_RA_DEG, GALACTIC_CENTER_DEC_DEG);

  // The IAU pole and center are perpendicular by definition, but
  // re-orthogonalize so that rounding in the constants above cannot skew the
  // basis
  center = Vector3Normalize(Vector3Subtract(
      center, Vector3Scale(pole, Vector3DotProduct(center, pole))));

  // atan2(v.z, v.x) grows to the right of the image while galactic longitude
  // grows to the left, so the third axis points at longitude 270, not 90
  Vector3 axis_z = Vector3CrossProduct(center, pole);

  SetShaderValue(shader, GetShaderLocation(shader, "skyAxisX"), &center,
                 SHADER_UNIFORM_VEC3);
  SetShaderValue(shader, GetShaderLocation(shader, "skyAxisY"), &pole,
                 SHADER_UNIFORM_VEC3);
  SetShaderValue(shader, GetShaderLocation(shader, "skyAxisZ"), &axis_z,
                 SHADER_UNIFORM_VEC3);
}

/**
 * @brief Generates a cubemap texture from a panorama (equirectangular) texture
 * using a shader and framebuffer.
 *
 * @param shader The shader to use for the conversion, it should be a shader
 * that converts equirectangular textures to cubemap textures, it is the
 * caller's responsibility to load and unload the shader.
 * @param panorama The equirectangular texture to convert, it is the caller's
 * responsibility to load and unload the texture.
 * @param size The size of the generated cubemap texture, it should be a power
 * of two value (e.g. 512, 1024, 2048), it is the caller's responsibility to
 * choose an appropriate size for the target platform and use case.
 * @param format The format of the generated cubemap texture, it should be a
 * valid pixel format (e.g. PIXELFORMAT_UNCOMPRESSED_R8G8B8A8), it is the
 * caller's responsibility to choose an appropriate format for the target
 * platform and use case.
 *
 * @return TextureCubemap The generated cubemap texture, it is the caller's
 * responsibility to unload the texture when it is no longer needed.
 */
static TextureCubemap GenTextureCubemap(Shader shader, Texture2D panorama,
                                        int size, int format) {
  TextureCubemap cubemap = {0};

  rlDisableBackfaceCulling();  // Disable backface culling to render inside the
                               // cube

  // STEP 1: Setup framebuffer
  //------------------------------------------------------------------------------------------
  unsigned int rbo = rlLoadTextureDepth(size, size, true);
  cubemap.id = rlLoadTextureCubemap(0, size, format, 1);

  unsigned int fbo = rlLoadFramebuffer();
  rlFramebufferAttach(fbo, rbo, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER,
                      0);
  rlFramebufferAttach(fbo, cubemap.id, RL_ATTACHMENT_COLOR_CHANNEL0,
                      RL_ATTACHMENT_CUBEMAP_POSITIVE_X, 0);

  // Check if framebuffer is complete with attachments (valid)
  if (rlFramebufferComplete(fbo))
    TraceLog(LOG_INFO, "FBO: [ID %i] Framebuffer object created successfully",
             fbo);
  //------------------------------------------------------------------------------------------

  // STEP 2: Draw to framebuffer
  //------------------------------------------------------------------------------------------
  // NOTE: Shader is used to convert HDR equirectangular environment map to
  // cubemap equivalent (6 faces)
  rlEnableShader(shader.id);

  // Define projection matrix and send it to shader.
  // The faces are rendered from a unit cube at the origin (rlLoadDrawCube spans
  // +/-1), so the clip planes must be sized for that cube: the scene's clip
  // planes are set for the solar system and would clip the cube away entirely.
  Matrix matFboProjection = MatrixPerspective(90.0 * DEG2RAD, 1.0, 0.01, 10.0);
  rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_PROJECTION],
                     matFboProjection);

  // Define view matrix for every side of the cubemap
  Matrix fboViews[6] = {
      MatrixLookAt(Vector3{0.0f, 0.0f, 0.0f}, Vector3{1.0f, 0.0f, 0.0f},
                   Vector3{0.0f, -1.0f, 0.0f}),
      MatrixLookAt(Vector3{0.0f, 0.0f, 0.0f}, Vector3{-1.0f, 0.0f, 0.0f},
                   Vector3{0.0f, -1.0f, 0.0f}),
      MatrixLookAt(Vector3{0.0f, 0.0f, 0.0f}, Vector3{0.0f, 1.0f, 0.0f},
                   Vector3{0.0f, 0.0f, 1.0f}),
      MatrixLookAt(Vector3{0.0f, 0.0f, 0.0f}, Vector3{0.0f, -1.0f, 0.0f},
                   Vector3{0.0f, 0.0f, -1.0f}),
      MatrixLookAt(Vector3{0.0f, 0.0f, 0.0f}, Vector3{0.0f, 0.0f, 1.0f},
                   Vector3{0.0f, -1.0f, 0.0f}),
      MatrixLookAt(Vector3{0.0f, 0.0f, 0.0f}, Vector3{0.0f, 0.0f, -1.0f},
                   Vector3{0.0f, -1.0f, 0.0f})};

  rlViewport(0, 0, size, size);  // Set viewport to current fbo dimensions

  // Activate and enable texture for drawing to cubemap faces
  rlActiveTextureSlot(0);
  rlEnableTexture(panorama.id);

  for (int i = 0; i < 6; i++) {
    // Set the view matrix for the current cube face
    rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_VIEW], fboViews[i]);

    // Select the current cubemap face attachment for the fbo
    // WARNING: This function by default enables->attach->disables fbo!!!
    rlFramebufferAttach(fbo, cubemap.id, RL_ATTACHMENT_COLOR_CHANNEL0,
                        RL_ATTACHMENT_CUBEMAP_POSITIVE_X + i, 0);
    rlEnableFramebuffer(fbo);

    // Load and draw a cube, it uses the current enabled texture
    rlClearScreenBuffers();
    rlLoadDrawCube();
  }
  //------------------------------------------------------------------------------------------

  // STEP 3: Unload framebuffer and reset state
  //------------------------------------------------------------------------------------------
  rlDisableShader();         // Unbind shader
  rlDisableTexture();        // Unbind texture
  rlDisableFramebuffer();    // Unbind framebuffer
  rlUnloadFramebuffer(fbo);  // Unload framebuffer (and automatically attached
                             // depth texture/renderbuffer)

  // Reset viewport dimensions to default
  rlViewport(0, 0, rlGetFramebufferWidth(), rlGetFramebufferHeight());
  rlEnableBackfaceCulling();
  //------------------------------------------------------------------------------------------

  cubemap.width = size;
  cubemap.height = size;
  cubemap.mipmaps = 1;
  cubemap.format = format;

  return cubemap;
}

void LoadSkysphere(const char* texture_path, float size) {
  // Load skybox model. The size is baked into the mesh because the skybox
  // shader transforms vertexPosition directly and ignores the model matrix, so
  // the scale passed to DrawModel would have no effect.
  Mesh cube = GenMeshCube(size, size, size);
  skysphere_model = LoadModelFromMesh(cube);

  // Load skybox shader and set required locations
  skysphere_model.materials[0].shader = LoadShader(
      TextFormat("resources/shaders/glsl%i/skybox.vs", GLSL_VERSION),
      TextFormat("resources/shaders/glsl%i/skybox.fs", GLSL_VERSION));

  int environmentMap[] = {MATERIAL_MAP_CUBEMAP};
  SetShaderValue(
      skysphere_model.materials[0].shader,
      GetShaderLocation(skysphere_model.materials[0].shader, "environmentMap"),
      environmentMap, SHADER_UNIFORM_INT);
  int doGamma[] = {0};
  SetShaderValue(
      skysphere_model.materials[0].shader,
      GetShaderLocation(skysphere_model.materials[0].shader, "doGamma"),
      doGamma, SHADER_UNIFORM_INT);
  int vflipped[] = {0};
  SetShaderValue(
      skysphere_model.materials[0].shader,
      GetShaderLocation(skysphere_model.materials[0].shader, "vflipped"),
      vflipped, SHADER_UNIFORM_INT);

  // Load cubemap shader and setup required shader locations
  Shader shdrCubemap = LoadShader(
      TextFormat("resources/shaders/glsl%i/cubemap.vs", GLSL_VERSION),
      TextFormat("resources/shaders/glsl%i/cubemap.fs", GLSL_VERSION));

  int equirectangularMap[] = {0};
  SetShaderValue(shdrCubemap,
                 GetShaderLocation(shdrCubemap, "equirectangularMap"),
                 equirectangularMap, SHADER_UNIFORM_INT);

  // Orient the star map: it is drawn in galactic coordinates, the scene is in
  // ecliptic ones
  SetSkyOrientation(shdrCubemap);

  // Load skysphere texture and assign to material
  Texture2D texture = LoadTexture(texture_path);
  skysphere_model.materials[0].maps[MATERIAL_MAP_CUBEMAP].texture =
      GenTextureCubemap(shdrCubemap, texture, 1024,
                        PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  UnloadTexture(texture);
}

void UnloadSkysphere() {
  UnloadShader(skysphere_model.materials[0].shader);
  UnloadTexture(
      skysphere_model.materials[0].maps[MATERIAL_MAP_CUBEMAP].texture);

  UnloadModel(skysphere_model);
}

void DrawSkysphere(Vector3 camera_position) {
  // We are inside the cube, we need to disable backface culling!
  rlDisableBackfaceCulling();
  rlDisableDepthMask();
  DrawModel(skysphere_model, camera_position, 1.0f, WHITE);
  rlEnableBackfaceCulling();
  rlEnableDepthMask();
}
