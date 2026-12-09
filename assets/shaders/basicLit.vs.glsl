#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;

uniform mat4 mvp;

out  vec2 uv_coord;

void main() {
	uv_coord = vertexTexCoord;
	gl_Position = mvp * vec4(vertexPosition, 1);
}
