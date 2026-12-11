# LevelCollisions

For the player to be able to climb stairs, slopes etc. I replace the ground condition with a function.
```c
float floorAltitude = HeightMap(character->position);
if(character->position.y < floorAltitude) {
    character->position.y = floorAltitude;
    character->velocity.y = 0;
}
```
There has to be a boundary condition, or the players will teleport on rooftops.
```
         ┴
┴┴      ┴
```
If I check the Heightmap at current position and a small step ahead of the current position in the direction of the player's velocity, I can set a maximum step heigh and anything else reverses any velocity in that direction.
```c
float HeightMap(Vector3 position) {
	//5m inner-radius, 3m height, 10m outerradius, 25m arena.
	position.y = 0;
	float distanceSqr = Vector3DistanceSqr(position, (Vector3){0});
	if(position.x > 25 || position.z > 25 || position.x < -25 || position.z < -25) { return 10; }
	else if(distanceSqr <= 25) return 3;
	else if(distanceSqr > 25 && distanceSqr < 100) {
		float distance = sqrtf(distanceSqr);
		return(6 - 0.6*distance);
	}
	else return 0;
}
```
The new altitude checking logic becomes
```c
	float floorAltitude = HeightMap(character->position);
	float nextStepFloorAltitude = HeightMap(Vector3Add(
				character->position,
				Vector3Scale(
					Vector3Normalize(character->velocity),
					0.01
					)));

	if(nextStepFloorAltitude - floorAltitude > character->stepHeight) {
		character->velocity.x *= -0.1;
		character->velocity.z *= -0.1;
	}

	character->position = Vector3Add(
			character->position,
			Vector3Scale(
				character->velocity,
				deltaTime)
			);

	if(character->position.y < floorAltitude) {
		character->position.y = floorAltitude;
		character->velocity.y = 0;
	}
```
Later, I can make some of the collision areas such that they already have push vectors. For example, colliding with a wall doesn't kill your current velocity which may push you further into the wall but kill only the component of velocity normal to the wall. This should be fairly easy set up given the HeightMap is a function instead of a table, but a lot of work to do now.
