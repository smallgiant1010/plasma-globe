#version 330 core
layout (lines) in;
layout (triangle_strip, max_vertices = 24) out;

out float T;

const int n = 12;

uniform float amplitude;
uniform float frequency;
uniform float phase;
uniform float PI;
uniform float t;
uniform float width;
uniform vec3 cameraPosition;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// 1D randomness from codestudy.net
float random(float x) // x is the seed
{
	return fract(sin(x) * 43758.5453123);
}

vec3 generatePoint(vec3 p0, vec3 p3, vec3 U, vec3 V, int i)
{
	float u = float(i) / float(n - 1); // how far along the line from p0 to p3 are we
	vec3 basePoint = mix(p0, p3, u); // lerp
	float envelope = sin(PI * u); // correction function to prevent p0 and p3 from changing

	// random phase
	float phaseU = phase + random(float(i)) * 2.0 * PI;
	float phaseV = phase + random(float(i) + 100.0) * 2.0 * PI;

	// wave function
	vec3 offsetU = U * (amplitude * sin(frequency * t + phaseU));
	vec3 offsetV = V * (amplitude * cos(frequency * t + phaseV));

	// standard 3d point function
	vec3 point = basePoint + envelope * (offsetU + offsetV);
	return point;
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
	for(int i = 0;i < n;++i) 
	{
		float u = float(i) / float(n - 1);
		T = u;
		vec3 vertexOnLine = generatePoint(p0, p3, U, V, i);
		vec3 tangent; // derivative of point
		if(i == 0) 
		{
			vec3 nextPoint = generatePoint(p0, p3, U, V, i + 1);
			tangent = normalize(nextPoint - vertexOnLine);
		} else if(i == n - 1) 
		{
			vec3 prevPoint = generatePoint(p0, p3, U, V, i - 1);
			tangent = normalize(vertexOnLine - prevPoint);
		} else {
			vec3 prevPoint = generatePoint(p0, p3, U, V, i - 1);
			vec3 nextPoint = generatePoint(p0, p3, U, V, i + 1);
			tangent = normalize(nextPoint - prevPoint);
		}
		// we calculate everything almost the same as standard filament
		vec3 viewDir = normalize(cameraPosition - vertexOnLine);
		vec3 side = normalize(cross(viewDir, tangent));
		emitRibbonVertices(vertexOnLine, side);	
	}
	EndPrimitive();
}
