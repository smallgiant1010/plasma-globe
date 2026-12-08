#version 330 core
layout(lines) in;
layout(triangle_strip, max_vertices = 64) out;

out float T;

const int n = 32;
const int WAVE_MODE = 0;
const int VALUE_MODE = 1;
const int PERLIN_MODE = 2;

uniform float amplitude;
uniform float frequency;
uniform float phase;
uniform float spatialScale;
uniform float temporalScale;
uniform float PI;
uniform float t;
uniform int mode;
uniform float width;
uniform vec3 cameraPosition;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// -------------Wave-------------

// 1D randomness from codestudy.net
float random(float x) // x is the seed
{
  return fract(sin(x) * 43758.5453123);
}

vec3 generatePointUsingWaves(vec3 p0, vec3 p3, vec3 U, vec3 V, int i)
{
  float u = float(i) / float(n - 1); // how far along the line from p0 to p3 are we
  vec3 basePoint = mix(p0, p3, u); // lerp
  float envelope = sin(PI * u); // correction function to prevent p0 and p3 from changing

  // random wave values
  float amplitudeU = amplitude * random(float(i));
  float amplitudeV = amplitude * random(float(i) + 100.0);
  float phaseU = phase + random(float(i)) * 2.0 * PI;
  float phaseV = phase + random(float(i) + 100.0) * 2.0 * PI;

  // wave function
  vec3 offsetU = U * (amplitudeU * sin(frequency * t + phaseU));
  vec3 offsetV = V * (amplitudeV * cos(frequency * t + phaseV));

  // standard 3d point function
  vec3 point = basePoint + envelope * (offsetU + offsetV);
  return point;
}

// -------------Value Noise-------------

// 2D randomness from gameidea.org
float randomV2(vec2 v)
{
  return fract(sin(dot(v.xy, vec2(12.9898, 78.233))) * 43758.5453123);
}

float valueNoise(vec2 uv)
{
  vec2 i = floor(uv); // coordinates in integers
  vec2 f = fract(uv); // decimal part of each coordinate

  // 4 corners of the cell
  float a = randomV2(i);
  float b = randomV2(i + vec2(1.0, 0.0));
  float c = randomV2(i + vec2(0.0, 1.0));
  float d = randomV2(i + vec2(1.0, 1.0));

  // Hermite Curve (smoothstep)
  vec2 u = f * f * (3.0 - 2.0 * f);

  // interpolate along x and y
  return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

vec3 generatePointUsingValueNoise(vec3 p0, vec3 p3, vec3 U, vec3 V, int i)
{
  float u = float(i) / float(n - 1); // how far along the line from p0 to p3 are we
  vec3 basePoint = mix(p0, p3, u); // lerp
  float envelope = sin(PI * u); // correction function to prevent p0 and p3 from changing

  // value noise
  float noiseRadius = valueNoise(vec2(u * spatialScale, t * temporalScale));
  float noiseAngle = valueNoise(vec2(u * spatialScale + 100.0, t * temporalScale)) * 2.0 * PI;
  float radius = amplitude * noiseRadius;

  vec3 point = basePoint + envelope * radius * (U * cos(noiseAngle) + V * sin(noiseAngle));
  return point;
}

// --------------Perlin Noise--------------
const int tableSize = 256;
const int tableSizeMask = tableSize - 1;
layout(std140) uniform PerlinNoiseData {
  vec4 gradients[tableSize];
  ivec4 permutationTable[tableSize / 2];
};

int getPermutation(int idx)
{
  int group = idx >> 2;
  int component = idx % 4;
  return permutationTable[group][component];
}

int hash(int x, int y)
{
  x &= tableSizeMask;
  y &= tableSizeMask;
  return getPermutation(getPermutation(x) + y);
}

float fade(float t)
{
  // 6t^5 - 15t^4 + 10t^3
  return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

float perlinNoise(vec2 uv)
{
  vec2 i = floor(uv); // coordinates in integers
  vec2 f = fract(uv); // decimal part of each coordinate

  // assign random gradient to 4 corners of cell
  vec2 bottomLeftG = gradients[hash(int(i.x), int(i.y))].xy;
  vec2 bottomRightG = gradients[hash(int(i.x) + 1, int(i.y))].xy;
  vec2 topLeftG = gradients[hash(int(i.x), int(i.y) + 1)].xy;
  vec2 topRightG = gradients[hash(int(i.x) + 1, int(i.y) + 1)].xy;

  // corner to point
  vec2 bottomLeftToP = f;
  vec2 bottomRightToP = f + vec2(-1.0, 0.0);
  vec2 topLeftToP = f + vec2(0.0, -1.0);
  vec2 topRightToP = f + vec2(-1.0, -1.0);

  // dot products
  float pBottomLeft = dot(bottomLeftG, bottomLeftToP);
  float pBottomRight = dot(bottomRightG, bottomRightToP);
  float pTopLeft = dot(topLeftG, topLeftToP);
  float pTopRight = dot(topRightG, topRightToP);

  // smoothstep on fractional
  vec2 u = vec2(fade(f.x), fade(f.y));

  // interpolate along x and y
  float bottom = mix(pBottomLeft, pBottomRight, u.x);
  float top = mix(pTopLeft, pTopRight, u.x);
  return mix(bottom, top, u.y);
}

vec3 generatePointUsingPerlinNoise(vec3 p0, vec3 p3, vec3 U, vec3 V, int i)
{
  float u = float(i) / float(n - 1); // how far along the line from p0 to p3 are we
  vec3 basePoint = mix(p0, p3, u); // lerp
  float envelope = sin(PI * u); // correction function to prevent p0 and p3 from changing

  // value noise
  float noiseRadius = perlinNoise(vec2(u * spatialScale, t * temporalScale)) * 0.5 + 0.5;
  float noiseAngle = perlinNoise(vec2(u * spatialScale + 100.0, t * temporalScale)) * 2.0 * PI;
  float radius = amplitude * noiseRadius;

  vec3 point = basePoint + envelope * radius * (U * cos(noiseAngle) + V * sin(noiseAngle));
  return point;
}

vec3 generatePoints(vec3 p0, vec3 p3, vec3 U, vec3 V, int i)
{
  if (mode == WAVE_MODE)
    return generatePointUsingWaves(p0, p3, U, V, i);
  else if (mode == VALUE_MODE)
    return generatePointUsingValueNoise(p0, p3, U, V, i);
  else if (mode == PERLIN_MODE)
    return generatePointUsingPerlinNoise(p0, p3, U, V, i);
  else
    return vec3(0.0);
}

void emitRibbonVertices(vec3 point, vec3 side)
{
  gl_Position = projection * view * model * vec4(point + side * width, 1.0);
  EmitVertex();

  gl_Position = projection * view * model * vec4(point - side * width, 1.0);
  EmitVertex();
}

void main()
{
  vec3 p0 = gl_in[0].gl_Position.xyz;
  vec3 p3 = gl_in[1].gl_Position.xyz;
  vec3 dir = normalize(p3 - p0);
  vec3 ref = abs(dir.y) > 0.9999 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);
  vec3 U = normalize(cross(ref, dir));
  vec3 V = normalize(cross(dir, U));
  vec3 points[n];
  for (int i = 0; i < n; ++i)
  {
    float u = float(i) / float(n - 1);
    T = u;
    points[i] = generatePoints(p0, p3, U, V, i);
  }

  for (int i = 0; i < n; ++i) {
    float u = float(i) / float(n - 1);
    T = u;
    vec3 tangent; // derivative of point
    vec3 vertexOnLine = points[i];
    if (i == 0)
    {
      vec3 nextPoint = points[i + 1];
      tangent = normalize(nextPoint - vertexOnLine);
    } else if (i == n - 1)
    {
      vec3 prevPoint = points[i - 1];
      tangent = normalize(vertexOnLine - prevPoint);
    } else {
      vec3 nextPoint = points[i + 1];
      vec3 prevPoint = points[i - 1];
      tangent = normalize(nextPoint - prevPoint);
    }
    // we calculate everything almost the same as standard filament
    vec3 viewDir = normalize(cameraPosition - vertexOnLine);
    vec3 side = normalize(cross(viewDir, tangent));
    emitRibbonVertices(vertexOnLine, side);
  }
  EndPrimitive();
}
