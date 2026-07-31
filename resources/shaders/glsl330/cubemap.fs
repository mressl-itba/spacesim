#version 330

// Input vertex attributes (from vertex shader)
in vec3 fragPosition;

// Input uniform values
uniform sampler2D equirectangularMap;

// Orthonormal basis of the sky texture's own frame, expressed in render
// coordinates. The star map is drawn in galactic coordinates while the
// simulation works in ecliptic ones, so the sampling direction has to be
// rotated before it is turned into texture coordinates. Without this the Milky
// Way ends up lying in the plane of the planets' orbits instead of crossing it
// at ~60 degrees.
uniform vec3 skyAxisX; // Towards the galactic center (center of the image)
uniform vec3 skyAxisY; // Towards the north galactic pole (bottom of the image)
uniform vec3 skyAxisZ; // Completes the basis (galactic longitude 270)

// Output fragment color
out vec4 finalColor;

vec2 SampleSphericalMap(vec3 v)
{
    vec2 uv = vec2(atan(v.z, v.x), asin(v.y));
    uv *= vec2(0.1591, 0.3183);
    uv += 0.5;
    return uv;
}

void main()
{
    // Normalize local position and rotate it into the sky texture's frame
    vec3 direction = normalize(fragPosition);
    vec3 v = vec3(dot(direction, skyAxisX),
                  dot(direction, skyAxisY),
                  dot(direction, skyAxisZ));

    vec2 uv = SampleSphericalMap(v);

    // Fetch color from texture map
    vec3 color = texture(equirectangularMap, uv).rgb;

    // Calculate final fragment color
    finalColor = vec4(color, 1.0);
}
