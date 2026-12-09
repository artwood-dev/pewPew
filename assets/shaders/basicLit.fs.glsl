#version 330

in vec2 uv_coord;

uniform sampler2D emitMap;

out vec4 finalColor;

void main() {
	finalColor = texture(emitMap, uv_coord*10);
	//finalColor = vec4(uv_coord,1,1);
}
