/*
* TODO
* - clean this up somehow (have a main loop function to make it emscripten-proof)
* - player movement
* - player collision
* - player limited to level bounds
*/

#include "raylib.h"
#include "raymath.h"

#include "resource_dir.h"

#include <cstdio>

#define MIN(a, b) ((a)<(b)? (a) : (b))
#define MAX(a, b) ((a)>(b)? (a) : (b))

// initial screen size
int gameScreenWidth = 1280;
int gameScreenHeight = 720;

// 4k resolution world (common divisors: 1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 16, 20, 24, 30, 40, 48, 60, 80, 120, and 240)
int gameWorldWidth = 3840;
int gameWorldHeight = 2160;

struct Player {
	Vector2 pos = { 0, 0 };
	Vector2 size = { 60, 60 };
	Vector2 vel = { 0, 0 };
	float speed = 20.0;

	Rectangle to_rect() { return { pos.x, pos.y, size.x, size.y }; }
};
Player p;
void TickPlayer();

void Tick();
void DrawBackground();
void DrawWorld();

int main() {
	SearchAndSetResourceDir("resources");

	SetConfigFlags(FLAG_WINDOW_RESIZABLE);

	InitWindow(gameScreenWidth, gameScreenHeight, "game jam time");
	int gswOld = gameScreenWidth;
	int gshOld = gameScreenHeight;

	RenderTexture2D target = LoadRenderTexture(gameScreenWidth, gameScreenHeight);
	SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

	Camera2D cam = { 0 };
	cam.target = { 0, 0 };
	cam.offset = { 0, 0 };
	cam.rotation = 0.0f;

	SetTargetFPS(60);
	//SetExitKey(KEY_NULL);

	while (!WindowShouldClose()) {
		gswOld = gameScreenWidth;
		gshOld = gameScreenHeight;
		float scale = MIN((float)GetScreenWidth() / 16, (float)GetScreenHeight() / 9);
		gameScreenWidth = scale * 16;
		gameScreenHeight = scale * 9;
		if (gswOld != gameScreenWidth or gshOld != gameScreenHeight) {
			UnloadRenderTexture(target);
			target = LoadRenderTexture(gameScreenWidth, gameScreenHeight);
		}

		cam.zoom = MIN((float)gameScreenWidth/gameWorldWidth, (float)gameScreenHeight/gameWorldHeight);

		Tick();

		BeginDrawing();
			DrawBackground();
				BeginTextureMode(target);
					BeginMode2D(cam); 
						DrawWorld();
					EndMode2D();
				EndTextureMode();
			DrawTexture(target.texture, (GetScreenWidth() - gameScreenWidth)/2, (GetScreenHeight() - gameScreenHeight)/2, WHITE);
		EndDrawing();
	}

	CloseWindow();

	return 0;
}

void Tick() {
	TickPlayer();
}

void TickPlayer() {
	if (IsKeyDown(KEY_LEFT)) {
		p.vel.x -= p.speed;
	}
	if (IsKeyDown(KEY_RIGHT)) {
		p.vel.x += p.speed;
	}
	if (IsKeyDown(KEY_UP)) {
		p.vel.y += p.speed;
	}
	if (IsKeyDown(KEY_DOWN)) {
		p.vel.y -= p.speed;
	}
	
	p.pos = Vector2Add(p.pos, p.vel);
	p.pos = Vector2Clamp(p.pos, Vector2Zero(), { gameWorldWidth - p.size.x, gameWorldHeight - p.size.y });
	p.vel = Vector2Zero();
}

void DrawBackground() {
	ClearBackground(BLACK); // TODO: Draw a prettier background for when the aspect ratio doesn't match
}

// Draw the world (Bounds: 3840 * 2160)
void DrawWorld() {
	ClearBackground(DARKPURPLE);
	DrawRectangle(0, 0, 100, 100, YELLOW);
	DrawRectangle(gameWorldWidth - 100, gameWorldHeight - 100, 100, 100, YELLOW);
	for (int x = 0; x < gameWorldWidth; x += 80) {
		DrawLine((float)x, 0, (float)x, (float)gameWorldHeight, RAYWHITE);
	}
	for (int y = 0; y < gameWorldHeight; y += 80) {
		DrawLine(0, (float)y, (float)gameWorldWidth, (float)y, RAYWHITE);
	}

	DrawRectanglePro(p.to_rect(), Vector2Zero(), 0, RED);
}
