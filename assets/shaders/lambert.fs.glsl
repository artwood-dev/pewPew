#version 330

in vec3 fragPosition;
in vec2 uvCoord;
in vec3 fragNormal;

struct Enemy {
	vec3 position;
	vec3 up;
};

uniform Enemy enemies[6];
uniform vec3 sun;
uniform vec3 viewPos;
uniform sampler2D albedoMap;
uniform vec4 colDiffuse;

out vec4 finalColor;

const float SHADOW_EPS = 0.15;
const float PI = 3.14159265359;

bool ShadowCasterPlaneX(vec3 center, vec2 dimensions, vec3 pos) {
	float t = (center.x - pos.x) / sun.x;
	vec3 p = pos + t * sun;

	if (
			t >= 0.0 &&
			p.z <= center.z + dimensions.x / 2.0 &&
			p.z >= center.z - dimensions.x / 2.0 &&
			p.y <= center.y + dimensions.y / 2.0 &&
			p.y >= center.y - dimensions.y / 2.0
	   ) { return true; }
	else return false;
}
bool ShadowCasterPlaneZ(vec3 center, vec2 dimensions, vec3 pos) {
	float t = (center.z - pos.z) / sun.z;
	vec3 p = pos + t * sun;

	if (
			t >= 0.0 &&
			p.x <= center.x + dimensions.x / 2.0 &&
			p.x >= center.x - dimensions.x / 2.0 &&
			p.y <= center.y + dimensions.y / 2.0 &&
			p.y >= center.y - dimensions.y / 2.0
	   ) { return true; }
	else return false;
}
bool ShadowCasterSphere(vec3 center, float radius, vec3 pos) {
	vec3 o = pos - center;
	float a = dot(sun, sun);
	float b = dot(o, sun);
	float c = dot(o, o) - radius * radius;
	float disc = b * b - a * c;

	if (disc < 0.0) return false;

	// The far hit is enough: if it's behind us, the near one is too
	float t = (-b + sqrt(disc)) / a;
	return t > SHADOW_EPS;
}

bool ShadowCasterCylinder(vec3 center, float height, float radius, vec3 pos) {
	vec3 o = pos - center;
	float halfH = height / 2.0;

	// Curved side: ray vs. circle in the XZ plane
	float a = dot(sun.xz, sun.xz);
	if (a > 1e-8) {
		float b = dot(o.xz, sun.xz);
		float c = dot(o.xz, o.xz) - radius * radius;
		float disc = b * b - a * c;

		if (disc < 0.0) return false; // misses the infinite cylinder, so misses the caps too

		float s = sqrt(disc);
		float t0 = (-b - s) / a;
		float t1 = (-b + s) / a;

		if (t0 > SHADOW_EPS && abs(o.y + t0 * sun.y) <= halfH) return true;
		if (t1 > SHADOW_EPS && abs(o.y + t1 * sun.y) <= halfH) return true;
	}

	// Top and bottom caps
	if (abs(sun.y) > 1e-8) {
		float tTop = (halfH - o.y) / sun.y;
		float tBottom = (-halfH - o.y) / sun.y;
		vec2 pTop = o.xz + tTop * sun.xz;
		vec2 pBottom = o.xz + tBottom * sun.xz;

		if (tTop > SHADOW_EPS && dot(pTop, pTop) <= radius * radius) return true;
		if (tBottom > SHADOW_EPS && dot(pBottom, pBottom) <= radius * radius) return true;
	}

	return false;
}
bool ShadowCasterCapsule(vec3 centerA, vec3 centerB, float radius, vec3 pos) {
	// Rounded ends
	if (ShadowCasterSphere(centerA, radius, pos)) return true;
	if (ShadowCasterSphere(centerB, radius, pos)) return true;

	vec3 axis = centerB - centerA;
	float len2 = dot(axis, axis);
	if (len2 < 1e-8) return false; // the capsule is just a sphere

	// Remove the axis component, leaving a 2D ray vs. circle problem
	vec3 o = pos - centerA;
	float oAlong = dot(o, axis) / len2;
	float dAlong = dot(sun, axis) / len2;
	vec3 oPerp = o - oAlong * axis;
	vec3 dPerp = sun - dAlong * axis;

	float a = dot(dPerp, dPerp);
	if (a < 1e-8) return false; // ray parallel to axis: the spheres cover it

	float b = dot(oPerp, dPerp);
	float c = dot(oPerp, oPerp) - radius * radius;
	float disc = b * b - a * c;
	if (disc < 0.0) return false;

	float s = sqrt(disc);
	float t0 = (-b - s) / a;
	float t1 = (-b + s) / a;

	// A side hit only counts if it lies between the two centers (0 to 1)
	float h0 = oAlong + t0 * dAlong;
	float h1 = oAlong + t1 * dAlong;

	return (t0 > SHADOW_EPS && h0 >= 0.0 && h0 <= 1.0) ||
		(t1 > SHADOW_EPS && h1 >= 0.0 && h1 <= 1.0);
}

bool ShadowCasterTriangle(vec3 position, float height, float len, vec3 pos) {
	float t = (position.z - pos.z) / sun.z;
	if (t <= 0) return false;

	vec3 p = pos + t * sun;

	// Hit point as a fraction of each leg
	float u = (p.x - position.x) / len;
	float v = (p.y - position.y) / height;

	// Inside both legs and below the hypotenuse
	return u >= 0.0 && v >= 0.0 && u + v <= 1.0;
}

vec3 Diffuse() {
	return (colDiffuse * texture(albedoMap, uvCoord)).rgb;
}
vec3 Specular() {
	vec3 viewDir = -normalize(fragPosition - viewPos);
	vec3 halfway = normalize(sun + viewDir);
	vec3 col = vec3(1,1,1) * pow(max(dot(halfway, fragNormal),0), colDiffuse.a*255) ;
	return col;
}
float NDotL() {
	return max(dot(fragNormal, sun),0);
}
vec3 BlinnPhong() {
	return (Diffuse() + Specular()) * NDotL();
}

float halfLambert(vec3 lightDirection) {
	return max((dot(normalize(fragNormal), normalize(lightDirection)) + 1.0) * 0.5, 0.0);
}
vec3 GlobalIllumination(vec3 topSkyColor, vec3 groundColor, vec3 horizonColor, vec3 sunDirection) {
	vec3 col = vec3(0,0,0);
	col += topSkyColor * halfLambert(sunDirection);
	col += horizonColor * halfLambert(-sunDirection) * 
		min(fragPosition.y,1) * 0.2;
	col += groundColor * halfLambert(vec3(0,-1,0)) * 
		max((1-fragPosition.y),0) * 0.2;
	col *= colDiffuse.rgb * texture(albedoMap, uvCoord).rgb;
	return col;
}

bool shadows(vec3 pos) {
	bool shadow = false;
		if(ShadowCasterPlaneX(vec3(25, 2.5, 0), vec2(50, 5), pos)) shadow = true;
		if(ShadowCasterPlaneZ(vec3(0, 2.5, -25), vec2(50, 5), pos)) shadow = true;
		if(ShadowCasterPlaneX(vec3(0, 2.5, -12.5), vec2(25, 5), pos)) shadow = true;
		if(ShadowCasterPlaneZ(vec3(12.5, 2.5, 0), vec2(25, 5), pos)) shadow = true;
		if(ShadowCasterPlaneZ(vec3(10, 1.5, 15.5), vec2(30, 3), pos)) shadow = true;
		if(ShadowCasterPlaneZ(vec3(-15, 1.5, 18.5), vec2(20, 3), pos)) shadow = true;
		if(ShadowCasterCylinder(vec3(20,0,5), 2, 2.1, pos)) shadow = true;
		if(ShadowCasterCylinder(vec3(-20,0,22), 2, 2.1, pos)) shadow = true;
		if(ShadowCasterCylinder(vec3(14,0,-14), 17, 2, pos)) shadow = true;
		if(ShadowCasterTriangle(vec3(-5,0,18.5), 3, 15, pos)) shadow = true;

		for(int i = 0; i < 6; i++) {
			if(ShadowCasterCapsule(
						enemies[i].position + 0.3*normalize(enemies[i].up), 
						enemies[i].position + normalize(enemies[i].up), 
						0.3, pos
					       )
			  ) { shadow = true; }
			if(ShadowCasterSphere(enemies[i].position + 1.7*normalize(enemies[i].up),0.3, pos)) {
				shadow = true;
			}
		}
		return shadow;
}

vec3 reflections() {
	vec3 col = vec3(0,0,0);
	//Sky Reflections
	vec3 viewDir = normalize(fragPosition - viewPos);
	vec3 L = reflect(viewDir, normalize(fragNormal));
	vec2 uv;
	uv.x = atan(L.z, L.x) / (2.0 * PI) + 0.5;
	uv.y = asin(clamp(L.y, 0.0, 1.0)) / (PI * 0.5);
	vec3 sky = vec3(0.529,0.809,0.922);
	sky += vec3(1,1,1) * pow((1-uv.y),16);
	col += sky * pow(uv.y,0.5);
	if(shadows(fragPosition) || NDotL() == 0) col = vec3(0,0,0);
	//Floor Reflections

	//Wall Reflections

	return col;
}

float fresnel() {
	vec3 viewDir = normalize(fragPosition - viewPos);
	return pow((1-dot(fragNormal, -viewDir)), 3);
}

void main() {

	vec3 col = BlinnPhong();
	if(shadows(fragPosition)) col *= 0;
	col += GlobalIllumination(vec3(0.529, 0.808, 0.922), vec3(0.5,0.5,0.5), vec3(1,1,1), sun);

	col += reflections() * fresnel();

	//tonemapping
	col = col/(col+1);

	finalColor = vec4(col,1);
}
