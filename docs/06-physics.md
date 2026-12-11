# Physics
## Raycasting

Sphere ray collision

```c
bool raycastOnSphere(Vector3 origin, Vector3 direction, Vector3 center, float radius) {
    Vector3 V = Vector3Subtract(center, origin);
    float t = Vector3DotProduct(V, direction) /
        Vector3LengthSqr(direction);
    t = fmaxf(0, t);
    Vector3 Q = Vector3Add(origin, Vector3Scale(direction, t));
    return Vector3DistanceSqr(Q, center) <= radius*radius;
}
```
