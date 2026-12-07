/*
* TODO
* - clean this up somehow (have a main loop function to make it emscripten-proof)
* - find out how to deduplicate the bullet things (I think I'm just gonna remove rect bullets and focus on circular ones as they are centered by default and just nicer to work with
*/

#include "raylib.h"
#include "raymath.h"

#include "resource_dir.h"

#include <cstdio>
#include <vector>

#define MIN(a, b) ((a)<(b)? (a) : (b))
#define MAX(a, b) ((a)>(b)? (a) : (b))

int tickCount = 0;

// initial screen size
int screenWidth = 1280;
int screenHeight = 720;

// 4k resolution world (common divisors: 1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 16, 20, 24, 30, 40, 48, 60, 80, 120, and 240)
int worldWidth = 3840;
int worldHeight = 2160;

struct Player {
	Vector2 pos = { 0, 0 };
	Vector2 size = { 60, 60 };
	Vector2 vel = { 0, 0 };
	float speed = 20.0;

	Rectangle to_rect() { return { pos.x, pos.y, size.x, size.y }; }
};
Player p;
void TickPlayer();

// Circle bullet
struct CBullet {
	Vector2 pos;
	float radius;
	Vector2 vel = { 0, 0 };
};
std::vector<CBullet> cBullets;
void TickBullets();
void DrawBullets();

void SpawnRBullet(Vector2 pos, Vector2 vel); // TODO: add multiple bullet types? spawn with angle?
void SpawnCBullet(Vector2 pos, Vector2 vel);

void PlayerBulletCollision();

void Init();
void Tick();
void DrawBackground();
void DrawWorld();

Vector2 atov2(float a) { return { cosf(DEG2RAD * a), sinf(DEG2RAD * a) }; }

int main() {
	SearchAndSetResourceDir("resources");

	SetConfigFlags(FLAG_WINDOW_RESIZABLE);

	InitWindow(screenWidth, screenHeight, "game jam time");
	int swOld = screenWidth;
	int shOld = screenHeight;

	RenderTexture2D target = LoadRenderTexture(screenWidth, screenHeight);
	SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

	Camera2D cam = { 0 };
	cam.target = { 0, 0 };
	cam.offset = { 0, 0 };
	cam.rotation = 0.0f;

	SetTargetFPS(60);
	//SetExitKey(KEY_NULL);

	Init();
	while (!WindowShouldClose()) {
		swOld = screenWidth;
		shOld = screenHeight;
		float scale = MIN((float)GetScreenWidth() / 16, (float)GetScreenHeight() / 9);
		screenWidth = scale * 16;
		screenHeight = scale * 9;
		if (swOld != screenWidth or shOld != screenHeight) {
			UnloadRenderTexture(target);
			target = LoadRenderTexture(screenWidth, screenHeight);
		}

		cam.zoom = MIN((float)screenWidth/worldWidth, (float)screenHeight/worldHeight);

		tickCount++;
		Tick();

		BeginDrawing();
			DrawBackground();
				BeginTextureMode(target);
					BeginMode2D(cam); 
						DrawWorld();
					EndMode2D();
				EndTextureMode();
			DrawTexture(target.texture, (GetScreenWidth() - screenWidth)/2, (GetScreenHeight() - screenHeight)/2, WHITE);
		EndDrawing();
	}

	CloseWindow();

	return 0;
}

void Init() {
	cBullets.reserve(128);
	for (int a = 0; a < 360; a += 12) {
		SpawnCBullet({ (float)worldWidth / 2, (float)worldHeight / 2 }, Vector2Scale(atov2(a), 10));
	}
}

void Tick() {
	if (IsKeyPressed(KEY_F11)) {
		ToggleBorderlessWindowed();
	}
	TickPlayer();
	TickBullets();
	PlayerBulletCollision();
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
	p.pos = Vector2Clamp(p.pos, Vector2Zero(), { worldWidth - p.size.x, worldHeight - p.size.y });
	p.vel = Vector2Zero();
}

void TickBullets() {
	for (int i = 0; i < cBullets.size(); i++) {
		cBullets[i].pos = Vector2Add(cBullets[i].pos, cBullets[i].vel);
		if (!CheckCollisionCircleRec(cBullets[i].pos, cBullets[i].radius, { 0, 0, (float)worldWidth, (float)worldHeight })) {
			cBullets.erase(cBullets.begin() + i);
		}
	}
}

void DrawBackground() {
	ClearBackground(BLACK); // TODO: Draw a prettier background for when the aspect ratio doesn't match
}

// Draw the world (Bounds: 3840 * 2160)
void DrawWorld() {
	ClearBackground(DARKPURPLE);
	DrawRectangle(0, 0, 100, 100, YELLOW);
	DrawRectangle(worldWidth - 100, worldHeight - 100, 100, 100, YELLOW);
	Color c = ColorFromHSV(fmodf((float)tickCount, 360.0f), 0.8f, 0.9f); // Rainbow oscillator thing
	for (int x = 0; x < worldWidth; x += 80) {
		DrawLine((float)x, 0, (float)x, (float)worldHeight, c);
	}
	for (int y = 0; y < worldHeight; y += 80) {
		DrawLine(0, (float)y, (float)worldWidth, (float)y, c);
	}

	DrawRectanglePro(p.to_rect(), Vector2Zero(), 0,	MAGENTA);
	DrawBullets();
}

void DrawBullets() {
	for (CBullet& b : cBullets) {
		DrawCircle(b.pos.x, b.pos.y, b.radius, GREEN);
	}
}

void SpawnCBullet(Vector2 pos, Vector2 vel) {
	cBullets.push_back({ pos, 30, vel });
}

void PlayerBulletCollision() {
	for (CBullet& b : cBullets) {
		if (CheckCollisionCircleRec(b.pos, b.radius, p.to_rect())) {
			//TODO: damage player
			printf("DAMAGED PLAYER BUT CIRCULAR\n");
		}
	}
}
