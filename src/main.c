#include <raylib.h>
#include <raymath.h>

typedef struct {
	Vector3 position;
	Vector3 lookDirection;
	float height;
} Character;

void Tick_Camera(Camera3D* cam, Character* player) {
	cam->position = player->position;
	cam->position.y += player->height;
	cam->target = Vector3Add(cam->position, player->lookDirection);
}

void inputPolling() {}

int main() {
	SetConfigFlags(FLAG_MSAA_4X_HINT);
	InitWindow(1280, 720, "FPS2");

	Character player = {0};
	player.lookDirection = (Vector3){0, 0, -1};
	player.height = 1.8;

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

	while(!WindowShouldClose()) {
		inputPolling();
		Tick_Camera(&cam, &player);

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
