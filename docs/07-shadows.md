# Shadows

My approach for shadows is very similar to collisions. Hard shadows, conditions. Soft shadows SDFs.
This project will only gover over *Hard Shadows*.
The prominent shapes in the Project are
- Planes normal to X axis
- Planes normal to Z axis
- Spheres
- Capsules
- Cylinders

The light from any point $P$ to the sun is $\vec L$

## Planes normal to the X axis
For plane with center, $(C_x, C_y, C_z)$, and dimensions $(d_z, d_y)$ along the $Z$ and $Y$ axes respectively.
The point to check if is in shadow or not is $P_0 \equiv (X_0, Y_0, Z_0)$.

Any point $P$ from $P_0$ in the direction of $\vec L$ is given by
$$
P \equiv P_0 + t\vec L
$$
All points on the plane have the same X coordinate equal to $C_x$. We can calculate t for intersection.
$$
C_x = X_0 + T(\vec L \cdot \hat i)
$$
$$
T = \frac{C_x - X_0}{(\vec L \cdot \hat i)}
$$
$T$ has to be positive, or the plane will cast shadows both above and below.
$P_T$ lies on thhe same plane as the shadow caster. We can simply check if it is in the bounds or not.

if($P_{T,z}$ <= $C_z + \frac{d_z}{2}$ and $P_{T,z}$ >= $C_z - \frac{d_z}{2}$
   $P_{T,y}$ <= $C_y + \frac{d_y}{2}$ and $P_{T,y}$ >= $C_y - \frac{d_y}{2}$ )
then $P_0$ is in shadow.
### The shader
I am going to start by defining a struct for the plane.
```glsl
bool ShadowCasterPlaneX(vec3 center, vec2 dimensions) {
    float t = center.x - fragPosition.x;
    vec3 p = fragPosition + t*light;
    if(
        p.z <= center.z + dimensions.x/2 &&
        p.z >= center.z - dimensions.x/2 &&
        p.y <= center.y + dimensions.y/2 &&
        p.y >= center.y - dimensions.y/2
        ) { return true; }
}
```
Similar functions were written for capsules, cylinders, right triangles, etc.
In the main, they were implemented to add static shadows.
```glsl
void main() {
	vec3 col = vec3(5,5,5);
	bool shadow = false;
	if(ShadowCasterPlaneX(vec3(25, 2.5, 0), vec2(50, 5))) shadow = true;
	if(ShadowCasterPlaneZ(vec3(0, 2.5, -25), vec2(50, 5))) shadow = true;
	if(ShadowCasterPlaneX(vec3(0, 2.5, -12.5), vec2(25, 5))) shadow = true;
	if(ShadowCasterPlaneZ(vec3(12.5, 2.5, 0), vec2(25, 5))) shadow = true;
	if(ShadowCasterPlaneZ(vec3(10, 1.5, 15.5), vec2(30, 3))) shadow = true;
	if(ShadowCasterPlaneZ(vec3(-15, 1.5, 18.5), vec2(20, 3))) shadow = true;
	if(ShadowCasterCylinder(vec3(20,0,5), 2, 2.1)) shadow = true;
	if(ShadowCasterCylinder(vec3(-20,0,22), 2, 2.1)) shadow = true;
	if(ShadowCasterCylinder(vec3(14,0,-14), 17, 2)) shadow = true;
	if(ShadowCasterTriangle(vec3(-5,0,18.5), 3, 15)) shadow = true;

	if(shadow) col *= 0.1;
	col = col / (col + 1.0);
	finalColor = vec4(col, 1.0);
}
```
The enemies move. They appear from the ground and react physically to gunshots, they need dynamic shadows.
Since the enemies are just a capsule and a sphere, the shadow can easily be calculated.
```glsl
struct Enemy {
	vec3 position;
	vec3 up;
};

uniform Enemy enemies[6];
```
The `enemies[i].position`s and `enemies[i].up`s will be given by `main.c`.
I added the following in the main while loop right after InputPolling
```glsl
		for(int i = 0; i < 6; i++) {
			Vector3 position = Vector3Add(enemies[i].position, (Vector3){0,events.enemyAltitude,0});
			Vector3 up = enemies[i].up;
			SetShaderValue(
					litShader,
					GetShaderLocation(litShader, TextFormat("enemies[%i].position", i)),
					&position,
					SHADER_UNIFORM_VEC3
					);
			SetShaderValue(
					litShader,
					GetShaderLocation(litShader, TextFormat("enemies[%i].up", i)),
					&up,
					SHADER_UNIFORM_VEC3
					);
		}
```
