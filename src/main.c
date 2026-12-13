#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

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

typedef struct Enemy Enemy;
typedef struct {
	Vector2 movementInput;
	Vector2 lookInput;
	void (*jump)(Character* player);
	void (*shoot)(Character* player, Enemy* enemies[6]);
} Controller;

void UpdateLook(Character* character, Controller* controller, float deltaTime);
void Jump(Character* player);
void Shoot(Character* player, Enemy* enemies[6]);

typedef struct {
	int eventIndex;
	float eventParameter;
	bool running;
	Vector3 doorPositions[4];
	Vector3 gunPosition;
	Matrix gunTransform;
	bool jumpPad;
	float enemyAltitude;

	Camera3D* mainCam;
	Camera3D camValues;
} EventHandler;
void HandleEvents(EventHandler* events, Character* player, float deltaTime);

void UpdateMovement(Character* character, Controller* controller, EventHandler* events, float deltaTime);

void InputPolling(Controller* controller, Character* player, EventHandler* events, Enemy* enemies[6], float deltaTime) {
	if(events->eventIndex != 2 || !events->running) {
		controller->movementInput.x = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
		controller->movementInput.y = (IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
		controller->lookInput = GetMouseDelta();

		if(IsKeyPressed(KEY_SPACE)) { controller->jump(player); }
		if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { controller->shoot(player, enemies); }

		UpdateMovement(player, controller, events, deltaTime);
		UpdateLook(player, controller, deltaTime);
	}
}

void TickCamera(Camera3D* cam, Character* player, EventHandler* events) {
	if(events->eventIndex != 2 || !events->running) {
		cam->position = player->position;
		cam->position.y += player->height;
		cam->target = Vector3Add(cam->position, player->lookDirection);
	}
}

typedef struct Enemy {
	Vector3 position;
	Vector3 up;
	Vector3 tipVelocity;
	float stiffness;
	float damping;
} Enemy;
void DrawEnemy(Enemy* enemy, EventHandler* events, Model* enemyModel, float deltaTime) {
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
	DrawModelEx(*enemyModel, Vector3Add(enemy->position, (Vector3){0,events->enemyAltitude,0}), axis,
			angle*RAD2DEG, (Vector3){1,1,1}, (Color){255,140,0,255});
}

typedef struct {
	bool hit;
	Vector3 position;
	Vector3 normal;
} Raycast;
Raycast RaycastSphere(Vector3 origin, Vector3 direction, Vector3 center, float radius);
Raycast RaycastCapsule(Vector3 origin, Vector3 direction, Vector3 A, Vector3 B, float radius);

static TextureCubemap GenTextureCubemap(Shader shader, Texture2D panorama, int size, int format);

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
	playerController.shoot = Shoot;

	Camera3D cam = {0};
	cam.fovy = 60;
	cam.up = (Vector3){0, 1, 0};
	cam.projection = CAMERA_PERSPECTIVE;

	Texture2D checkerTex =  LoadTexture("assets/textures/checker.png");
	Shader litShader = LoadShader("assets/shaders/lambert.vs.glsl",
			"assets/shaders/lambert.fs.glsl");
	Vector3 sun = (Vector3){0.6124f, 0.5000f, -0.6124f};
	SetShaderValue(litShader,GetShaderLocation(litShader, "sun"), &sun, SHADER_UNIFORM_VEC3);
	litShader.locs[SHADER_LOC_MAP_ALBEDO] = GetShaderLocation(litShader, "albedoMap");

	Model level = LoadModel("assets/models/level_001.glb");
	level.materials[0].shader = litShader;
	level.materials[0].maps[MATERIAL_MAP_ALBEDO].texture = checkerTex;
	
	Model door = LoadModelFromMesh(GenMeshCube(4, 4, 1));
	door.materials[0].shader = litShader;
	Model pressurePlate = LoadModelFromMesh(GenMeshCube(1, 0.1, 1));
	Model jumpPad = LoadModelFromMesh(GenMeshCube(1, 0.1, 1));

	Model gun = LoadModel("assets/models/gun.glb");
	gun.materials[0].shader = litShader;
	Model enemyModel = LoadModel("assets/models/enemy.glb");
	enemyModel.materials[0].shader = litShader;

	EventHandler events = {0};
	events.mainCam = &cam;
	events.jumpPad = false;
	events.doorPositions[0] = (Vector3){15.7, 2, -1};
	events.doorPositions[1] = (Vector3){11.3, 2, -1};
	events.doorPositions[2] = (Vector3){1, 2, -15.7};
	events.doorPositions[3] = (Vector3){1, 2, -11.3};
	events.gunPosition = (Vector3){-17, -1, -6};
	events.enemyAltitude = -2;

	Enemy enemies[6] = {
		{(Vector3){20, 2, 5}, (Vector3){0,1,0}, (Vector3){0}, 10, 5},
		{(Vector3){-20, 2, 22}, (Vector3){0,1,0}, (Vector3){0}, 10, 5},
		{(Vector3){22, 3, 12.5}, (Vector3){0,1,0}, (Vector3){0}, 10, 5},
		{(Vector3){-22, 3, 15.5}, (Vector3){0,1,0}, (Vector3){0}, 10, 5},
		{(Vector3){-20, 0, -20}, (Vector3){0,1,0}, (Vector3){0}, 10, 5},
		{(Vector3){20, 0, -8}, (Vector3){0,1,0}, (Vector3){0}, 10, 5}
	};

	Model skybox = LoadModelFromMesh(GenMeshSphere(100.0f, 64, 64));
	skybox.materials[0].shader = LoadShader("assets/shaders/skybox.vs.glsl","assets/shaders/skybox.fs.glsl");
	SetShaderValue(skybox.materials[0].shader, GetShaderLocation(skybox.materials[0].shader, "viewPos"),&cam.position, SHADER_UNIFORM_VEC3);
	SetShaderValue(skybox.materials[0].shader, GetShaderLocation(skybox.materials[0].shader, "sun"),&sun, SHADER_UNIFORM_VEC3);

	DisableCursor();
	while(!WindowShouldClose()) {
		float deltaTime = GetFrameTime();
		Enemy* enemyPointers[6];

		for(int i = 0; i < 6; i++) {
			enemyPointers[i] = &enemies[i];
		}
		InputPolling(&playerController, &player, &events, enemyPointers, deltaTime);
		for(int i = 0; i < 6; i++) {
			Vector3 position = Vector3Add(enemies[i].position, (Vector3){0,events.enemyAltitude,0});
			Vector3 up = enemies[i].up;
			SetShaderValue(
					litShader,
					GetShaderLocation(litShader, TextFormat("enemies[%i].position", i)),
					&position,
					SHADER_UNIFORM_VEC3
					);
			SetShaderValue(
					litShader,
					GetShaderLocation(litShader, TextFormat("enemies[%i].up", i)),
					&up,
					SHADER_UNIFORM_VEC3
					);
		}
		HandleEvents(&events, &player, deltaTime);
		TickCamera(&cam, &player, &events);

		BeginDrawing();
		BeginMode3D(cam);
		
		ClearBackground(BLACK);
		rlDisableBackfaceCulling();
		DrawModel(skybox, (Vector3){0}, 1.0f, WHITE);
		rlEnableBackfaceCulling();

			SetShaderValue(litShader,GetShaderLocation(litShader, "viewPos"), &cam.position, SHADER_UNIFORM_VEC3);


			DrawModel(level, (Vector3){0}, 1, WHITE);
			DrawModel(pressurePlate, (Vector3){13.5, 0, 1.5}, 1, GRAY);
			DrawModel(pressurePlate, (Vector3){10.5, 0, -14}, 1, GRAY);
			DrawModel(pressurePlate, (Vector3){14, 17, -14}, 1, GRAY);
			DrawModel(jumpPad, (Vector3){17.5, 0, -14}, 1, WHITE);

			DrawModel(door, events.doorPositions[0], 1, RED);
			DrawModel(door, events.doorPositions[1], 1, RED);
			DrawModelEx(door, events.doorPositions[2], 
					(Vector3){0,1,0}, 90, (Vector3){1,1,1}, RED);
			DrawModelEx(door, events.doorPositions[3], 
					(Vector3){0,1,0}, 90, (Vector3){1,1,1}, RED);

			gun.transform = events.gunTransform;
			DrawModel(gun, (Vector3){0}, 1, WHITE);

			for(int i=0; i<6; i++) {
				DrawEnemy(&enemies[i], &events, &enemyModel, deltaTime);
			}

		EndMode3D();
		DrawFPS(10, 10);
		EndDrawing();
	}

	UnloadModel(level);
	UnloadModel(door);
	UnloadModel(gun);
	UnloadModel(enemyModel);
	UnloadModel(skybox);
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
void UpdateMovement(Character* character, Controller* controller, EventHandler* events, float deltaTime) {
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
	levelWall(character, MINUS_X, 0.1, (Vector3){0, 2.5, -5.3125}, (Vector2){10.625, 5});
	levelWall(character, MINUS_X, 0.1, (Vector3){0, 2.5, -20.6875}, (Vector2){8.625, 5});
	levelWall(character, PLUS_X, 0.1, (Vector3){2, 2.5, -20.6875}, (Vector2){8.625, 5});
	levelWall(character, PLUS_X, 0.1, (Vector3){2, 2.5, -6.3125}, (Vector2){8.625, 5});
	levelWall(character, PLUS_Z, 0.1, (Vector3){1, 2.5, -16.375}, (Vector2){2, 5});
	levelWall(character, MINUS_Z, 0.1, (Vector3){1, 2.5, -10.625}, (Vector2){2, 5});

	//Doors
	levelWall(character, PLUS_Z, 0.1,
			Vector3Add(events->doorPositions[0], (Vector3){0,0,0.5}),
			(Vector2){4, 4});
	levelWall(character, PLUS_Z, 0.1,
			Vector3Add(events->doorPositions[1], (Vector3){0,0,0.5}),
			(Vector2){4, 4});
	levelWall(character, PLUS_X, 0.1,
			Vector3Add(events->doorPositions[2], (Vector3){0.5,0,0}),
			(Vector2){4, 4});
	levelWall(character, PLUS_X, 0.1,
			Vector3Add(events->doorPositions[3], (Vector3){0.5,0,0}),
			(Vector2){4, 4});
	levelWall(character, MINUS_X, 0.1,
			Vector3Add(events->doorPositions[2], (Vector3){-0.5,0,0}),
			(Vector2){4, 4});
	levelWall(character, MINUS_X, 0.1,
			Vector3Add(events->doorPositions[3], (Vector3){-0.5,0,0}),
			(Vector2){4, 4});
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

void HandleEvents(EventHandler* events, Character* player, float deltaTime) {
	//events->eventIndex;		int
	//events->eventParameter;	float
	//events->running;		bool
	switch(events->eventIndex) {
		case 0:
			if(
					player->position.x > 13 &&
					player->position.x < 14 &&
					player->position.z < 2 &&
					player->position.z > 1 &&
					player->position.y == 0 &&
					!(events->running)
					) { events->running = true; }
			if(events->running && events->eventParameter < 1) {
				events->eventParameter += deltaTime;
				//Doors Opening
				events->doorPositions[0] = Vector3Lerp(
						(Vector3){15.7, 2, -1},
						(Vector3){19, 2, -1},
						events->eventParameter);
				events->doorPositions[1] = Vector3Lerp(
						(Vector3){11.3, 2, -1},
						(Vector3){8, 2, -1},
						events->eventParameter);
			}
			if(events->running && events->eventParameter >= 1) {
				events->doorPositions[0] = (Vector3){19, 2, -1};
				events->doorPositions[1] = (Vector3){8, 2, -1};
				events->eventIndex = 1;
				events->running = false;
				events->eventParameter = 0;
			}
			break;
		case 1:
			if(
					player->position.x > 10 &&
					player->position.x < 11 &&
					player->position.z < -13.5 &&
					player->position.z > -14.5 &&
					player->position.y == 0 &&
					!(events->running)
					) { events->running = true; }
			if(events->running && events->eventParameter < 1) {
				events->eventParameter += deltaTime;
				//JumpPad Activating
			}
			if(events->running && events->eventParameter>=1) {
				events->eventIndex = 2;
				events->running = false;
				events->eventParameter = 0;
				events->jumpPad = true;
			}
			break;
		case 2:
			if(
					player->position.x > 13.5 &&
					player->position.x < 14.5 &&
					player->position.z < -13.5 &&
					player->position.z > -14.5 &&
					player->position.y == 17 &&
					!(events->running)
					) { 
				events->running = true; 
				events->camValues = *events->mainCam;
			}
			if(events->running && events->eventParameter < 1) {
				events->eventParameter += deltaTime * 0.5;	//Last 2 seconds
				if(events->eventParameter<0.2) {		//First 0.4 seconds, Camera
					float t = Remap(events->eventParameter, 0, 0.2, 0, 1);
					events->mainCam->position = 
						Vector3Lerp(events->camValues.position,
								(Vector3){4, 2, -13.5},
							   t);
					events->mainCam->target = 
						Vector3Lerp(events->camValues.target,
								(Vector3){3, 2, -13.5},
							   t);
				}
				else if(events->eventParameter < 0.4) {		//Next 0.4 seconds, Doors
					events->doorPositions[2] = Vector3Lerp(
							(Vector3){1, 2, -15.7},
							(Vector3){1, 2, -22.5},
							events->eventParameter);
					events->doorPositions[3] = Vector3Lerp(
							(Vector3){1, 2, -11.3},
							(Vector3){1, 2, -4.5},
							events->eventParameter);
				}
				else if(events->eventParameter < 0.6) {		//Next 0.4 seconds, Camera
					float t = Remap(events->eventParameter, 0.4, 0.6, 0, 1);
					events->mainCam->position = 
						Vector3Lerp((Vector3){4, 2, -13.5},
								(Vector3){-13, 1, -5},
							   t);
					events->mainCam->target = 
						Vector3Lerp((Vector3){3, 2, -13.5},
								(Vector3){-14, 1, -5},
							   t);
				}
				else if(events->eventParameter < 0.8) {		//Next 0.4 seconds, Gun Appear
					float t = Remap(events->eventParameter, 0.6, 0.8, 0, 1);
					events->gunPosition = Vector3Lerp((Vector3){-17, -1, -6},
							(Vector3){-17, 1, -6}, t);
					events->gunTransform = MatrixTranslate(events->gunPosition.x,
							events->gunPosition.y,
							events->gunPosition.z);
				}
				else {					//Camera back
					float t = Remap(events->eventParameter, 0, 0.8, 0, 1);
					events->mainCam->position = 
						Vector3Lerp((Vector3){-13, 1, -5},
								events->camValues.position,
							   t);
					events->mainCam->target = 
						Vector3Lerp((Vector3){-14, 1, -5},
								events->camValues.target,
							   t);
				}
			}
			if(events->running && events->eventParameter>=1) {
				events->eventIndex = 3;
				events->running = false;
				events->eventParameter = 0;
			}
			break;
		case 3:
			if(
					player->position.x > -17.5 &&
					player->position.x < -16.5 &&
					player->position.z < -5.5 &&
					player->position.z > -6.5 &&
					player->position.y == 0 &&
					!(events->running)
					) {
				events->eventIndex = 4; 
				events->running = true;
				events->eventParameter = 0;
			}
			break;
		case 4:
			//GunEquip and Enemies Appear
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

			if(events->running) {
				if(events->eventParameter <= 1) {
					events->eventParameter+=deltaTime;
					events->enemyAltitude = 2*events->eventParameter - 2;
				}
				if(events->eventParameter > 1) {
					events->enemyAltitude = 0;
					events->running = false;
				}
			}
			break;
	}

	if(events->jumpPad &&
			player->position.x > 17 &&
			player->position.x < 18 &&
			player->position.z > -14.5 &&
			player->position.z < -13.5 &&
			player->position.y == 0) {
		player->velocity.y = 20;
	}
}

Raycast RaycastSphere(Vector3 origin, Vector3 direction, Vector3 center, float radius) {
	Raycast result = {0};

	Vector3 V = Vector3Subtract(center, origin);
	float t = Vector3DotProduct(V, direction) /
		Vector3LengthSqr(direction);

	t = fmaxf(0, t);

	Vector3 Q = Vector3Add(origin, Vector3Scale(direction, t));

	if (Vector3DistanceSqr(Q, center) <= radius * radius) {
		result.hit = true;

		// Distance from closest point to sphere surface
		float offset = sqrtf(radius * radius -
				Vector3DistanceSqr(Q, center));

		// Find actual intersection
		result.position = Vector3Add(Q,
				Vector3Scale(Vector3Normalize(direction), -offset));

		// Surface normal
		result.normal = Vector3Normalize(
				Vector3Subtract(result.position, center)
				);
	}

	return result;
}

Raycast RaycastCapsule(Vector3 origin, Vector3 direction,
		Vector3 A, Vector3 B, float radius) {
	Raycast result = {0};

	Vector3 ba = Vector3Subtract(B, A);
	Vector3 oa = Vector3Subtract(origin, A);

	float baba = Vector3DotProduct(ba, ba);
	float bard = Vector3DotProduct(ba, direction);
	float baoa = Vector3DotProduct(ba, oa);
	float rdoa = Vector3DotProduct(direction, oa);
	float oaoa = Vector3DotProduct(oa, oa);

	float dd = Vector3DotProduct(direction, direction);

	float a = baba * dd - bard * bard;
	float b = baba * rdoa - baoa * bard;
	float c = baba * oaoa - baoa * baoa - radius * radius * baba;

	float h = b * b - a * c;

	float t = INFINITY;

	// Cylinder intersection
	if (h >= 0 && fabsf(a) > 1e-6f) {
		float candidate = (-b - sqrtf(h)) / a;
		float y = baoa + candidate * bard;

		if (candidate >= 0 && y >= 0 && y <= baba)
			t = candidate;
	}

	// Sphere cap A
	Raycast capA = RaycastSphere(origin, direction, A, radius);

	if (capA.hit) {
		float candidate = Vector3Distance(origin, capA.position) /
			Vector3Length(direction);

		if (Vector3DotProduct(
					Vector3Subtract(capA.position, A), ba) <= 0)
			t = fminf(t, candidate);
	}

	// Sphere cap B
	Raycast capB = RaycastSphere(origin, direction, B, radius);

	if (capB.hit) {
		float candidate = Vector3Distance(origin, capB.position) /
			Vector3Length(direction);

		if (Vector3DotProduct(
					Vector3Subtract(capB.position, B), ba) >= 0)
			t = fminf(t, candidate);
	}

	if (isfinite(t)) {
		result.hit = true;
		result.position = Vector3Add(origin,
				Vector3Scale(direction, t));

		Vector3 closest = Vector3Add(A,
				Vector3Scale(ba,
					fmaxf(0, fminf(1,
							Vector3DotProduct(
								Vector3Subtract(result.position, A), ba) / baba
						      ))
					));

		result.normal = Vector3Normalize(
				Vector3Subtract(result.position, closest)
				);
	}

	return result;
}
