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
