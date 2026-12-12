# Physics
## Raycasting
```c
typedef struct {
	bool hit;
	Vector3 position;
	Vector3 normal;
} Raycast;
Raycast RaycastSphere(Vector3 origin, Vector3 direction, Vector3 center, float radius);
Raycast RaycastCapsule(Vector3 origin, Vector3 direction, Vector3 A, Vector3 B, float radius);
```
I am not going to go over the code inside RaycastSphere or RaycastCapsule. It's not worth it.

But, the enemies have evolved
```c
typedef struct Enemy {
	Model model;
	Vector3 position;
	Vector3 up;
	Vector3 tipVelocity;
	float stiffness;
	float damping;
} Enemy;
```
I also added some physics into the draw function, which, while is a little weird, works still.
```c
void DrawEnemy(Enemy* enemy, EventHandler* events, float deltaTime) {
	Vector3 force = Vector3Scale((Vector3){enemy->up.x, 0, enemy->up.z},-1 * enemy->stiffness);
	enemy->tipVelocity = Vector3Add(enemy->tipVelocity,Vector3Scale(force, deltaTime));
	enemy->tipVelocity = Vector3Scale(enemy->tipVelocity, expf(-enemy->damping * deltaTime));
	enemy->up = Vector3Add(enemy->up,Vector3Scale(enemy->tipVelocity, deltaTime));

	Vector3 axis;
	float angle;
	Quaternion q = QuaternionFromVector3ToVector3(
			(Vector3){0, 1, 0},
			Vector3Normalize(enemy->up)
			);
	QuaternionToAxisAngle(q, &axis, &angle);
	DrawModelEx(enemy->model, Vector3Add(enemy->position, (Vector3){0,events->enemyAltitude,0}), axis,
			angle*RAD2DEG, (Vector3){1,1,1}, WHITE);
}
```
And added the shooting in the controller object
```c
typedef struct {
	Vector2 movementInput;
	Vector2 lookInput;
	void (*jump)(Character* player);
	void (*shoot)(Character* player, Enemy* enemies[6]);
} Controller;
```
And finally the implementation in `InputPolling`
```c
void InputPolling(Controller* controller, Character* player, EventHandler* events, Enemy* enemies[6], float deltaTime) {
    ...
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { controller->shoot(player, enemies); }
    ...
	}
}
```
And the initialization inside `main`
```c
int main() {
    ...
	Controller playerController = {0};
	playerController.jump = Jump;
	playerController.shoot = Shoot;
    ...
}
```
---
The Shoot function looks something like this
```c
void Shoot(Character* player, Enemy* enemies[6]) {
	for(int i = 0; i < 6; i++) {
		Raycast headshot = RaycastSphere(
				Vector3Add(player->position, (Vector3){0,player->height, 0}), 
				player->lookDirection,
				Vector3Add(enemies[i]->position, (Vector3){0, 1.7, 0}), 
				0.3);
		Raycast bodyshot =  RaycastCapsule(
				Vector3Add(player->position, (Vector3){0,player->height, 0}), 
				player->lookDirection, 
				Vector3Add(enemies[i]->position, (Vector3){0, 0.3, 0}), 
				Vector3Add(enemies[i]->position, (Vector3){0, 1, 0}), 
				0.3);

		if(headshot.hit) {
			enemies[i]->tipVelocity = (Vector3){-headshot.normal.x*5, 0, -headshot.normal.z*5};
		}
		else if(bodyshot.hit) {
			enemies[i]->tipVelocity = (Vector3){-bodyshot.normal.x*2, 0, -bodyshot.normal.z*2};
		}
	}
}
```
---
I don't know how to pass an array of pointers as a parameter so I did this
```c
	while(!WindowShouldClose()) {
		float deltaTime = GetFrameTime();
		Enemy* enemyPointers[6];

		for(int i = 0; i < 6; i++) {
			enemyPointers[i] = &enemies[i];
		}
		InputPolling(&playerController, &player, &events, enemyPointers, deltaTime);
        ...
```
I will add the health system, what happens when an enemy dies, etc. in the polish section.
