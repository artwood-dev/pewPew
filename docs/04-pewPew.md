# Gun

There really was nothing impressinve here. I parented a gun to a socket in the player.
You use the `Matrix transform` to do so.
```c
			Vector3 forward = Vector3Normalize(player->lookDirection);
			Vector3 right   = Vector3Normalize(Vector3CrossProduct(forward, (Vector3){ 0, 1, 0 }));
			Vector3 up      = Vector3CrossProduct(right, forward);
			events->gunPosition = Vector3Add(player->position, (Vector3){ 0, player->height, 0 });
			events->gunPosition = Vector3Add(events->gunPosition, Vector3Scale(forward, 0.3f));
			events->gunPosition = Vector3Add(events->gunPosition, Vector3Scale(right, 0.1f));
			events->gunPosition = Vector3Add(events->gunPosition, Vector3Scale(up, -0.1f));
			Matrix basisRot = {
				right.x,    up.x,   -forward.x,  0.0f,
				right.y,    up.y,   -forward.y,  0.0f,
				right.z,    up.z,   -forward.z,  0.0f,
				0.0f,       0.0f,    0.0f,       1.0f
			};
			Matrix modelAlign = MatrixRotateY(PI);
			Matrix finalRot  = MatrixMultiply(modelAlign, basisRot);
			Matrix trans = MatrixTranslate(events->gunPosition.x, events->gunPosition.y, events->gunPosition.z);
			events->gunTransform = MatrixMultiply(MatrixMultiply(modelAlign, basisRot), trans);
```
And then during Drawing
```c
			gun.transform = events.gunTransform;
			DrawModel(gun, (Vector3){0}, 1, WHITE);
```
