# Player Controller

Let's start with defining a Controller and a Character.

```c
typedef struct {
	Vector3 position;
	Vector3 lookDirection;
	float height;
	Vector3 velocity;
	float acceleration;
	float braking;
	float maxSpeed;
	float jumpSpeed;
} Character;

typedef struct {
	Vector2 movementInput;
	Vector2 lookInput;
	void (*jump)(Character* player);
} Controller;
```
And I will add these to my main loop
```c
float deltaTime = GetFrameTime();
InputPolling(&playerController, &player, deltaTime);
TickCamera(&cam, &player);
```
## TickCamera(&cam, &player)
```c
void TickCamera(Camera3D* cam, Character* player) {
	cam->position = player->position;
	cam->position.y += player->height;
	cam->target = Vector3Add(cam->position, player->lookDirection);
}
```
All this funciton does is that makes sure that the camera is synced to the player's movement and look where the player is looking.
## InputPolling
```c
void InputPolling(Controller* controller, Character* player, float deltaTime) {
	controller->movementInput.x = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
	controller->movementInput.y = (IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
	controller->lookInput = GetMouseDelta();

	if(IsKeyPressed(KEY_SPACE)) { controller->jump(player); }

	UpdateMovement(player, controller, deltaTime);
	UpdateLook(player, controller, deltaTime);
}
```
This function is divided into three parts
1. Takes input from gamepad,keyboard etc. and maps it to values in the controller object.
```c
	controller->movementInput.x = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
	controller->movementInput.y = (IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
	controller->lookInput = GetMouseDelta();
```
2. Function callbacks/events. Shooting, Jumping etc. don't need to by synced to input every frame but called once upon an event, so I use a function pointer in the controller object to which is assigned to a function I can later implement.
The funciton pointer or *Action* is `jump`, and it is assigned to `Jump` upon the controller initialization.
```c
	Controller playerController = {0};
	playerController.jump = Jump;
```
3. Implementing the Ticking Events. Actions that are to be called every frame, are also implemented here.

## Implementing the Movement
The position of the player is simply the velocity times unit time added to the previous position.
```c
	character->position = Vector3Add(
			character->position,
			Vector3Scale(
				character->velocity,
				deltaTime)
			);
```
I simply use two variables `targetVelocity` and `acceleration` to calculate the velocity.
```c
	character->velocity = Vector3MoveTowards(
			character->velocity,
			targetVelocity,
			acceleration * deltaTime
			);
```
`acceleration` is equal to the player's `acceleration` if an input is present, other wise it is equal to the player's `braking`
```c
	float acceleration = 0;
	if(controller->movementInput.x != 0 || controller->movementInput.y != 0) {
        ...
		acceleration = character->acceleration;
    } else {
        acceleration = character->braking;
    }
```
The `targetVelocity` is simply the player's `maxSpeed` times the direction it should be moving in depending on the input. To calculate the `targetVelocity`, I need to calculate the direction in which the player is supposed to move which is based on the player's `lookDirection` and the `movementInput`

First, I calculate the `forward` and `right` vectors based on the player's `lookDirection`.
```c
		Vector3 forward = Vector3Normalize((Vector3){
				character->lookDirection.x,
				0,
				character->lookDirection.z
				});

		Vector3 right = Vector3CrossProduct(forward,
				(Vector3){0, 1, 0});
```
`forward * movementInput.y + right movementInput.x` gives us the dierction the player is supposed to be moving in based on the input. This has to be normalized first and then scaled to the `maxSpeed`.
```c
		targetVelocity = Vector3Scale(
				Vector3Normalize(Vector3Add(
						Vector3Scale(forward,
							controller->movementInput.y),
						Vector3Scale(right,
							controller->movementInput.x)
						)), 
				character->maxSpeed
                );
```
## Jumping
The Jump function is very simple
```c
void Jump(Character* player) {
	player->velocity.y = player->jumpSpeed;
}
```
But thanks to our `UpdateMovement` which overwrites out `velocity` based on `targetVelocity` which is based on the input and thus always in the $XZ$ plane, we can't really implement falling. So, after calculating `targetVelocity`, I store the vertical velocity in a new variable `verticalVel` which I then apply gravity over.
Then I apply the `targetVelocity` to the `character->velocity` and then I apply the `verticalVel` to `character->velocity.y` and then check if the character is sinking into the ground, making sure that it doesn't.
```c
	float verticalVel = character->velocity.y;
	verticalVel -= GRAVITY * deltaTime;

	character->velocity = Vector3MoveTowards(
			character->velocity,
			targetVelocity,
			acceleration * deltaTime
			);
	character->velocity.y = verticalVel;
	character->position = Vector3Add(
			character->position,
			Vector3Scale(
				character->velocity,
				deltaTime)
			);
	if(character->position.y < 0) {
		character->position.y = 0;
		character->velocity.y = 0;
	}
```
## Looking
The looking around is incredibly simply compared to everything else. `lookInput.x` rotates the `lookDirection` along the global y-axis. Then I calculate the local `right` axis and rotate the `lookDirection` along the `right` based on `lookInput.y`.
```c
void UpdateLook(Character* character, Controller* controller, float deltaTime) {
	character->lookDirection = Vector3RotateByAxisAngle(
			character->lookDirection,
			(Vector3){0,1,0},
			-controller->lookInput.x * deltaTime
			);
	Vector3 right = Vector3RotateByAxisAngle(
			character->lookDirection,
			(Vector3){0, 1, 0},
			PI/2
			);
	character->lookDirection = Vector3RotateByAxisAngle(
			character->lookDirection,
			right,
			controller->lookInput.y * deltaTime
			);
}
```
