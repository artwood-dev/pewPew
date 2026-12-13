#version 330

in vec3 fragPosition;

uniform vec3 viewPos;
uniform vec3 sun;

out vec4 finalColor;

const float PI = 3.14159265359;

void main() {
	vec3 viewDir = normalize(fragPosition - viewPos);

	vec2 uv;
	uv.x = atan(viewDir.z, viewDir.x) / (2.0 * PI) + 0.5;
	uv.y = asin(clamp(viewDir.y, 0.0, 1.0)) / (PI * 0.5);

	vec3 col = vec3(0.529,0.809,0.922);
	col += vec3(1,1,1) * pow((1-uv.y),16);

	col += vec3(1,1,1) * pow(max(dot(viewDir,sun),0),128);

	//tonemapping
	col = col/(col + 1);
	finalColor = vec4(col,1);
}
