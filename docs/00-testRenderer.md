# Test Renderer
Before working on the shaders, shadows, tonemapping, etc. I do want to lock down the mechanics of it all and thus, a basic renderer should do the trick. 

The slightly challenging part would be separating the shaders/renderer from the rest of the code in the C file so that later when I do get to work on the look, the code for the mechanics don't get in the way.

```c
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
	player.lookDirection = (Vector3){0, 1, 0};
	player.height = 1.8;

	Camera3D cam = {0};
	cam.fovy = 60;
	cam.up = (Vector3){0, 0, 1};
	cam.projection = CAMERA_PERSPECTIVE;

	while(!WindowShouldClose()) {
		inputPolling();
		Tick_Camera(&cam, &player);

		BeginDrawing();
		EndDrawing();
	}
	CloseWindow();
	return 0;
}
```

I would like a basic floor
```c
Texture2D checkerTex =  LoadTexture("assets/textures/checker.png");
Shader litShader = LoadShader("assets/shaders/basicLit.vs.glsl",
        "assets/shaders/basicLit.fs.glsl");
litShader.locs[SHADER_LOC_MAP_EMISSION] = GetShaderLocation(litShader, "emitMap");

Model floor = LoadModelFromMesh(GenMeshPlane(50, 50, 1, 1));
floor.materials[0].shader = litShader;
floor.materials[0].maps[MATERIAL_MAP_EMISSION].texture = checkerTex;
```
And then in the main loop
```c
BeginDrawing();
BeginMode3D(cam);

    ClearBackground(BLACK);

    DrawModel(floor, (Vector3){0}, 1, WHITE);

EndMode3D();
EndDrawing();
```
---

For the shader, all I really need from the vertexShader are the *UV-Coordinates*.
```glsl
#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;

uniform mat4 mvp;

out  vec2 uv_coord;

void main() {
	uv_coord = vertexTexCoord;
	gl_Position = mvp * vec4(vertexPosition, 1);
}
```
And the fragment shader is just reading the emission map.
```glsl
#version 330

in vec2 uv_coord;

uniform sampler2D emitMap;

out vec4 finalColor;

void main() {
	finalColor = texture(emitMap, uv_coord*10);
}
```
---

Here is the current filetree
```
.
├── assets
│   ├── shaders
│   │   ├── basicLit.fs.glsl
│   │   └── basicLit.vs.glsl
│   └── textures
│       └── checker.png
├── Makefile
└── src
    └── main.c
```
