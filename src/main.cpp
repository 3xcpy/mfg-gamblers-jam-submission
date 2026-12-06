#include "raylib.h"

#include "resource_dir.h"

#include <cstdio>

#define MIN(a, b) ((a)<(b)? (a) : (b))
#define MAX(a, b) ((a)>(b)? (a) : (b))

int main() {
	SearchAndSetResourceDir("resources");

	SetConfigFlags(FLAG_WINDOW_RESIZABLE);

	int gameScreenWidth = 1280;
	int gameScreenHeight = 720;
	InitWindow(gameScreenWidth, gameScreenHeight, "game jam time");

	RenderTexture2D target = LoadRenderTexture(gameScreenWidth, gameScreenHeight);
	SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

	// 4k resolution world
	int gameWorldWidth = 3840;
	int gameWorldHeight = 2160;

	Camera2D cam = { 0 };
	cam.target = { 0, 0 };
	cam.offset = { 0, 0 };
	cam.rotation = 0.0f;

	SetTargetFPS(60);

	while (!WindowShouldClose()) {
		float scale = MIN((float)GetScreenWidth() / 16, (float)GetScreenHeight() / 9);
		printf("scale: %f\n", scale);
		gameScreenWidth = scale * 16;
		gameScreenHeight = scale * 9;
		printf("x: %i, %i\n", GetScreenWidth(), gameScreenWidth);
		printf("y: %i, %i\n", GetScreenHeight(), gameScreenHeight);
		UnloadRenderTexture(target);
		target = LoadRenderTexture(gameScreenWidth, gameScreenHeight);

		cam.zoom = MIN((float)gameScreenWidth/gameWorldWidth, (float)gameScreenHeight/gameWorldHeight);

		BeginDrawing();
			ClearBackground(BLACK);
				BeginTextureMode(target);
					BeginMode2D(cam);
						ClearBackground(DARKPURPLE);
						DrawRectangle(0, 0, 100, 100, YELLOW);
						DrawRectangle(gameWorldWidth - 100, gameWorldHeight - 100, 100, 100, YELLOW);
					EndMode2D();
				EndTextureMode();
			DrawTexture(target.texture, (GetScreenWidth() - gameScreenWidth)/2, (GetScreenHeight() - gameScreenHeight)/2, WHITE);
		EndDrawing();
	}

	CloseWindow();

	return 0;
}
