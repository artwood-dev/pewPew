# Ratracing
My plan to implement raytracing is to recreate the entire level inside the shader. Or atleast a version of it.

## The ray
Say a light raw from the camera to a point is given by $\vec L_0$, and the normal is $\vec N_0$
If the reflected ray is $\vec L$, then $\vec L - \vec L_0 = 2\vec N$
$$
\vec L = 2\vec N + \vec L_0
$$

## The level
We already have the `fragPosition`, (let's say $P_0$), and we have calculated the light ray, $\vec L$
### floor
$$
P = P_0 + t\vec L
$$
$$
P_y = 0
$$
$$
t = \frac{-P_{0,y}}{\vec L \cdot \hat j}
$$

Using this in the expression to get $P$ gives us the coordinates, which can be
1. Remapped to get UV coordinates
2. Normal is (0,1,0)
3. Shadows will be added manually.
