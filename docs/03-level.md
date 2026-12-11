# level
The heightmap method is good for terrains and areas where a the heightmap
1. May not affect the planar velocity.
2. Even if it does, the heightmap should be mappable i.e. not have any fully vertical walls.

Sadly, our level does have vertical walls.

---
I tried to make colliders for every mesh in the level. The colliders were of three kinds and declared right above `UpdateMovement`
```c
void levelFloor(
        Character* player,
        float height,
        float tolerance,
        Vector2 start,
        Vector2 end
        );
typedef enum {
	MINUS_X,
	PLUS_X,
	MINUS_Z,
	PLUS_Z
} WallNormal;
void levelWall(
        Character* player, 
        WallNormal normal, 
        float tolerance, 
        Vector3 center, 
        Vector2 dimensions
        );
void levelSlopeX(
        Character* player, 
        Vector3 start, 
        Vector3 end, 
        float tolerance
        );
void levelCylinder(
        Character* player,
        Vector3 position, 
        float radius,
        float height,
        float tolerance
        );
void UpdateMovement(Character* character, Controller* controller, float deltaTime) {
    ...
}
```
The collision detection was **not** physics based i.e. while calculating collisons the velocity or *position at previous frame* was not taken into consideration. Instead, the position of the player relative to the collider while inside the collider is used. The results are more stable, since if there is a collision detection but no motion, the phyics based approach simply breaks.
```c
void levelCylinder(Character* player,
        Vector3 position, float radius, float height, float tolerance) {
	Vector3 positionXZ = player->position;
	positionXZ.y = position.y;
	if(
			Vector3Distance(positionXZ, position) < radius + player->radius && 
			player->position.y >= position.y &&
			player->position.y < position.y + height
			) {
		if(player->position.y > position.y + height - tolerance) {
			player->position.y = position.y + height;
			player->velocity.y = 0;
		}
		else {
			Vector3 normal;
			normal = Vector3Normalize(
					Vector3Subtract(position,positionXZ)
					);
			float dot = Vector3DotProduct(player->velocity, normal);
			if(dot>0) {
				Vector3 velNorm = Vector3Scale(
						normal,
						Vector3DotProduct(player->velocity, normal)
						);
				player->velocity = Vector3Subtract(player->velocity, velNorm);
			}
		}
	}
}
```
For the slope, the heightmap method was used...sort of
```c
void levelSlopeX(Character* player, Vector3 start, Vector3 end, float tolerance) {
	float altitude = Remap(player->position.x, start.x, end.x, start.y, end.y);
	if(
			player->position.z + player->radius > start.z &&
			player->position.z - player->radius < end.z &&
			player->position.x + player->radius > start.x &&
			player->position.x - player->radius < end.x &&
			player->position.y < altitude
			) {
		if(player->position.z + player->radius < start.z + tolerance) {
			player->position.z = start.z - player->radius;
			player->velocity.z = 0;
		}
		else if(player->position.z - player->radius > end.z - tolerance) {
			player->position.z = end.z + player->radius;
			player->velocity.z = 0;
		}
		else {
			player->position.y = altitude;
			player->velocity.y = 0;
		}
	}
}
```
## Events
```
0: Begin
1: Stand on pressure plate to open door
    0->1: door opening
2: Stand on pressure plate to activate jump pad
    1->2: jump pad activating
3: Pressure plate on tower
    2->3: Gun Apper
4: Done
    3->4: Gun Appearing
```
