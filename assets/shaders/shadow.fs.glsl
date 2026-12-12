#version 330

in vec3 fragPosition;

uniform vec3 sun;

out vec4 finalColor;

bool ShadowCasterPlaneX(vec3 center, vec2 dimensions) {
	float t = (center.x - fragPosition.x) / sun.x;
	vec3 p = fragPosition + t * sun;

	if (
			t >= 0.0 &&
			p.z <= center.z + dimensions.x / 2.0 &&
			p.z >= center.z - dimensions.x / 2.0 &&
			p.y <= center.y + dimensions.y / 2.0 &&
			p.y >= center.y - dimensions.y / 2.0
	   ) { return true; }
	else return false;
}
bool ShadowCasterPlaneZ(vec3 center, vec2 dimensions) {
	float t = (center.z - fragPosition.z) / sun.z;
	vec3 p = fragPosition + t * sun;

	if (
			t >= 0.0 &&
			p.x <= center.x + dimensions.x / 2.0 &&
			p.x >= center.x - dimensions.x / 2.0 &&
			p.y <= center.y + dimensions.y / 2.0 &&
			p.y >= center.y - dimensions.y / 2.0
	   ) { return true; }
	else return false;
}

void main() {
	vec3 col = fragPosition;
	if (ShadowCasterPlaneX(vec3(25, 2.5, 0), vec2(50, 5))) col *= 0.0;
	if (ShadowCasterPlaneZ(vec3(0, 2.5, -25), vec2(50, 5))) col *= 0.0;

	col = col / (col + 1.0);
	finalColor = vec4(col, 1.0);
}
