#include <raylib.h>
#include <raymath.h>

#define GRAVITY 9.81

typedef struct {
	Vector3 position;
	Vector3 lookDirection;
	float radius;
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

void UpdateMovement(Character* character, Controller* controller, float deltaTime);
void UpdateLook(Character* character, Controller* controller, float deltaTime);
void Jump(Character* player);

void TickCamera(Camera3D* cam, Character* player) {
	cam->position = player->position;
	cam->position.y += player->height;
	cam->target = Vector3Add(cam->position, player->lookDirection);
}

void InputPolling(Controller* controller, Character* player, float deltaTime) {
	controller->movementInput.x = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
	controller->movementInput.y = (IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
	controller->lookInput = GetMouseDelta();

	if(IsKeyPressed(KEY_SPACE)) { controller->jump(player); }

	UpdateMovement(player, controller, deltaTime);
	UpdateLook(player, controller, deltaTime);
}

int main() {
	SetConfigFlags(FLAG_MSAA_4X_HINT);
	InitWindow(1280, 720, "FPS2");

	Character player = {0};
	player.position = (Vector3){0, 3.5, 14};
	player.lookDirection = (Vector3){0, 0, -1};
	player.height = 1.8;
	player.radius = 0.5;
	player.acceleration = 50;
	player.braking = 75;
	player.maxSpeed = 10;
	player.jumpSpeed = 4.5;

	Controller playerController = {0};
	playerController.jump = Jump;

	Camera3D cam = {0};
	cam.fovy = 60;
	cam.up = (Vector3){0, 1, 0};
	cam.projection = CAMERA_PERSPECTIVE;

	Texture2D checkerTex =  LoadTexture("assets/textures/checker.png");
	Shader litShader = LoadShader("assets/shaders/basicLit.vs.glsl",
			"assets/shaders/basicLit.fs.glsl");
	litShader.locs[SHADER_LOC_MAP_EMISSION] = GetShaderLocation(litShader, "emitMap");

	Model level = LoadModel("assets/models/level_001.glb");
	level.materials[0].shader = litShader;
	level.materials[0].maps[MATERIAL_MAP_EMISSION].texture = checkerTex;

	DisableCursor();
	while(!WindowShouldClose()) {
		float deltaTime = GetFrameTime();
		InputPolling(&playerController, &player, deltaTime);
		TickCamera(&cam, &player);

		BeginDrawing();
		BeginMode3D(cam);

			ClearBackground(BLACK);

			DrawModel(level, (Vector3){0}, 1, WHITE);

		EndMode3D();
		EndDrawing();
	}

	UnloadModel(level);
	UnloadShader(litShader);
	UnloadTexture(checkerTex);
	CloseWindow();
	return 0;
}

void levelFloor(Character* player, float height, float tolerance, Vector2 start, Vector2 end);
typedef enum {
	MINUS_X,
	PLUS_X,
	MINUS_Z,
	PLUS_Z
} WallNormal;
void levelWall(Character* player, WallNormal normal, float tolerance, Vector3 center, Vector2 dimensions);
void levelSlopeX(Character* player, Vector3 start, Vector3 end, float tolerance);
void levelCylinder(Character* player, Vector3 position, float radius, float height, float tolerance);
void UpdateMovement(Character* character, Controller* controller, float deltaTime) {
	Vector3 targetVelocity = {0};
	float acceleration = 0;
	if(controller->movementInput.x != 0 || controller->movementInput.y != 0) {
		Vector3 forward = Vector3Normalize((Vector3){
				character->lookDirection.x,
				0,
				character->lookDirection.z
				});

		Vector3 right = Vector3CrossProduct(forward,
				(Vector3){0, 1, 0});
		targetVelocity = Vector3Scale(
				Vector3Normalize(Vector3Add(
						Vector3Scale(forward,
							controller->movementInput.y),
						Vector3Scale(right,
							controller->movementInput.x)
						)), 
				character->maxSpeed
				);
		acceleration = character->acceleration;
	} else {
		acceleration = character->braking;
	}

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

	//Level
	levelFloor(character, 0, 10, (Vector2){-25, -25}, (Vector2){25, 25});
	levelWall(character, MINUS_Z, 0.1, (Vector3){0, 2.5, 25}, (Vector2){50, 5});
	levelWall(character, PLUS_Z, 0.1, (Vector3){0, 2.5, -25}, (Vector2){50, 5});
	levelWall(character, MINUS_X, 0.1, (Vector3){25, 2.5, 0}, (Vector2){50, 5});
	levelWall(character, PLUS_X, 0.1, (Vector3){-25, 2.5, 0}, (Vector2){50, 5});

	levelFloor(character, 3, 1, (Vector2){-25, 12.5}, (Vector2){25, 15.5});
	levelFloor(character, 3, 1, (Vector2){5, 9.5}, (Vector2){25, 12.5});
	levelFloor(character, 3, 1, (Vector2){-25, 12.5}, (Vector2){-5, 18.5});

	levelWall(character, MINUS_Z, 0.1, (Vector3){15, 1.5, 9.5}, (Vector2){20, 3});
	levelWall(character, MINUS_Z, 0.1, (Vector3){-10, 1.5, 12.5}, (Vector2){30, 3});
	levelWall(character, PLUS_Z, 0.1, (Vector3){-15, 1.5, 18.5}, (Vector2){20, 3});
	levelWall(character, PLUS_Z, 0.1, (Vector3){10, 1.5, 15.5}, (Vector2){30, 3});

	levelSlopeX(character, (Vector3){-10, 0, 9.5}, (Vector3){5, 3, 12.5}, 0.1);
	levelSlopeX(character, (Vector3){-5, 3, 15.5}, (Vector3){10, 0, 18.5}, 0.1);

	levelCylinder(character, (Vector3){-20, 0, 22}, 2.1, 2, 0.1);
	levelCylinder(character, (Vector3){20, 0, 5}, 2.1, 2, 0.1);

	levelCylinder(character, (Vector3){14, 0, -14}, 2, 17, 0.1);
	levelWall(character, PLUS_Z, 0.1, (Vector3){20.6875, 2.5, 0}, (Vector2){8.625, 5});
	levelWall(character, PLUS_Z, 0.1, (Vector3){5.3125, 2.5, 0}, (Vector2){10.625, 5});
	levelWall(character, MINUS_Z, 0.1, (Vector3){20.6875, 2.5, -2}, (Vector2){8.625, 5});
	levelWall(character, MINUS_Z, 0.1, (Vector3){6.3125, 2.5, -2}, (Vector2){8.625, 5});
	levelWall(character, PLUS_X, 0.1, (Vector3){10.625, 2.5, -1}, (Vector2){2, 5});
	levelWall(character, MINUS_X, 0.1, (Vector3){16.375, 2.5, -1}, (Vector2){2, 5});
	levelWall(character, MINUS_X, 0.1, (Vector3){0, 2.5, -6.3125}, (Vector2){10.625, 5});
	levelWall(character, MINUS_X, 0.1, (Vector3){0, 2.5, -20.6875}, (Vector2){8.625, 5});
	levelWall(character, PLUS_X, 0.1, (Vector3){2, 2.5, -20.6875}, (Vector2){8.625, 5});
	levelWall(character, PLUS_X, 0.1, (Vector3){2, 2.5, -6.3125}, (Vector2){8.625, 5});
	levelWall(character, PLUS_Z, 0.1, (Vector3){1, 2.5, -16.375}, (Vector2){8.625, 5});
	levelWall(character, MINUS_Z, 0.1, (Vector3){1, 2.5, -10.625}, (Vector2){8.625, 5});
}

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

void Jump(Character* player) {
	player->velocity.y = player->jumpSpeed;
}

void levelFloor(Character* player, float height, float tolerance, Vector2 start, Vector2 end) {
	if(
			player->position.y <= height && 
			player->position.y > height-tolerance &&
			player->position.x + player->radius > start.x &&
			player->position.x - player->radius < end.x &&
			player->position.z + player->radius > start.y &&
			player->position.z - player->radius < end.y
			) {
		player->position.y = height;
		player->velocity.y = 0;
	}
}

void levelWall(Character* player, WallNormal normal, float tolerance, Vector3 center, Vector2 dimensions) {
	switch(normal) {
		case MINUS_X:
			if(
				player->position.x + player->radius > center.x &&
				player->position.x + player->radius < center.x + tolerance &&
				player->position.y < center.y + dimensions.y / 2 &&
				player->position.y >= center.y - dimensions.y / 2 &&
				player->position.z - player->radius < center.z + dimensions.x / 2 &&
				player->position.z + player->radius > center.z - dimensions.x / 2
				) {
				player->position.x = center.x - player->radius;
				player->velocity.x = 0;
			}
			break;
		case PLUS_X:
			if(
				player->position.x - player->radius < center.x &&
				player->position.x - player->radius > center.x - tolerance &&
				player->position.y < center.y + dimensions.y / 2 &&
				player->position.y >= center.y - dimensions.y / 2 &&
				player->position.z - player->radius < center.z + dimensions.x / 2 &&
				player->position.z + player->radius > center.z - dimensions.x / 2
				) {
				player->position.x = center.x + player->radius;
				player->velocity.x = 0;
			}
			break;
		case MINUS_Z:
			if(
				player->position.z + player->radius > center.z &&
				player->position.z + player->radius < center.z + tolerance &&
				player->position.y < center.y + dimensions.y / 2 &&
				player->position.y >= center.y - dimensions.y / 2 &&
				player->position.x - player->radius < center.x + dimensions.x / 2 &&
				player->position.x + player->radius > center.x - dimensions.x / 2
				) {
				player->position.z = center.z - player->radius;
				player->velocity.z = 0;
			}
			break;
		case PLUS_Z:
			if(
				player->position.z - player->radius < center.z &&
				player->position.z - player->radius > center.z - tolerance &&
				player->position.y < center.y + dimensions.y / 2 &&
				player->position.y >= center.y - dimensions.y / 2 &&
				player->position.x - player->radius < center.x + dimensions.x / 2 &&
				player->position.x + player->radius > center.x - dimensions.x / 2
				) {
				player->position.z = center.z + player->radius;
				player->velocity.z = 0;
			}
			break;
			break;
	}
}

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

void levelCylinder(Character* player, Vector3 position, float radius, float height, float tolerance) {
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
