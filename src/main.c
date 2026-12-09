#include <raylib.h>
#include <raymath.h>

#define GRAVITY 9.81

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

float HeightMap(Vector3 position);

int main() {
	SetConfigFlags(FLAG_MSAA_4X_HINT);
	InitWindow(1280, 720, "FPS2");

	Character player = {0};
	player.lookDirection = (Vector3){0, 0, -1};
	player.height = 1.8;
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

	Model floor = LoadModelFromMesh(GenMeshPlane(50, 50, 1, 1));
	floor.materials[0].shader = litShader;
	floor.materials[0].maps[MATERIAL_MAP_EMISSION].texture = checkerTex;

	DisableCursor();
	while(!WindowShouldClose()) {
		float deltaTime = GetFrameTime();
		InputPolling(&playerController, &player, deltaTime);
		TickCamera(&cam, &player);

		BeginDrawing();
		BeginMode3D(cam);

			ClearBackground(BLACK);

			DrawModel(floor, (Vector3){0}, 1, WHITE);

		EndMode3D();
		EndDrawing();
	}

	UnloadModel(floor);
	UnloadShader(litShader);
	UnloadTexture(checkerTex);
	CloseWindow();
	return 0;
}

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
	if(character->position.y < HeightMap(character->position)) {
		character->position.y = HeightMap(character->position);
		character->velocity.y = 0;
	}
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

float HeightMap(Vector3 position) {
	//5m inner-radius, 3m height, 10m outerradius, 25m arena.
	position.y = 0;
	float distanceSqr = Vector3DistanceSqr(position, (Vector3){0});
	if(position.x > 25 || position.z > 25 || position.z < -25 || position.z < -25) { return 10; }
	else if(distanceSqr <= 25) return 3;
	else if(distanceSqr > 25 && distanceSqr < 100) {
		float distance = sqrtf(distanceSqr);
		return(6 - 0.6*distance);
	}
	else return 0;
}
