/*
* TODO
* - clean this up somehow (have a main loop function to make it emscripten-proof)
* - prerender the bullets to a texture (maybe)
* - sounds
*	- parry (give it a bit more oomph)
*	- damage
*	- parry recharge
*	- shooting sound (some kinda whoosh)
*	- dash (make this one more meaty)
*	- I think I want to go for a very melodic style, with clings and clangs and stuff
* - music
* - art
*	- pretty background
*	- pretty background for when aspect ratio doesn't match
*	- bullets (?)
*	- bloom (?)
*/

#include "raylib.h"
#include "raymath.h"

#include "resource_dir.h"

#include <cstdio>
#include <vector>

#define MIN(a, b) ((a)<(b)? (a) : (b))
#define MAX(a, b) ((a)>(b)? (a) : (b))

bool running = true;
int64_t tickCount = 0;
int score = 0;

// initial screen size
int screenWidth = 1280;
int screenHeight = 720;

// 4k resolution world (common divisors: 1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 16, 20, 24, 30, 40, 48, 60, 80, 120, and 240)
const int worldWidth = 3840;
const int worldHeight = 2160;

int upKey = KEY_UP;
int downKey = KEY_DOWN;
int leftKey = KEY_LEFT;
int rightKey = KEY_RIGHT;
int parryKey = KEY_C;
int dashKey = KEY_X;

struct Player {
	Vector2 pos = { worldWidth/2, worldHeight/2 };
	Vector2 posOld = { 0, 0 }; // used for trail
	Vector2 size = { 160, 160 };
	Vector2 vel = { 0, 0 };
	float speed = 10.0;

	int64_t parryStart = -10000;
	int64_t parryDrawStart = -1000;
	int parryCooldown = 60;
	int parryDrawLength = 16;
	float parryRadius = 240;
	float parryStrength = 10;

	int64_t dashStart = -10000;
	int dashCooldown = 60;
	float dashDistance = 512;

	int64_t hurtStart = -10000;
	int hurtLength = 60;
	bool hurtVisible = false;

	int hp = 5;

	Rectangle to_rect() { return { pos.x - size.x / 2, pos.y - size.y / 2, size.x, size.y }; }
	void restoreParry() { parryStart = -1000; }
	void restoreDash() { dashStart = -1000; }
	bool damageable() { return tickCount > hurtStart + hurtLength; }
};
Player p;
void TickPlayer();

enum BulletType {
	NORMAL,
	PARRY
};

// Circle bullet
struct CBullet {
	Vector2 pos;
	float radius;
	float drawRadius;
	Vector2 vel = { 0, 0 };
	BulletType type;
	bool parriable() { return type == BulletType::PARRY; }
};
std::vector<CBullet> cBullets;
void TickBullets();
void DrawBullets();

void SpawnCBullet(Vector2 pos, Vector2 vel, BulletType type); //TODO: make this more general? May be needed for other bullet types, and I don't want to go through the setup for every bullet type. I think they'll all be circles, though.

void PlayerBulletCollision();

RenderTexture2D trailTex;
float trailThickness = 16;
float trailFade = 0.01;
void DrawTrail();

void Init();
void Tick();
void DrawBackground();
void DrawWorld();
void DrawHUD();

Vector2 atov2(float a) { return { cosf(DEG2RAD * a), sinf(DEG2RAD * a) }; }

int as1 = -90;
int as2 = 20;
int as3 = 12;
Vector2 ap1 = { 80, 80 };
int as4 = 17;
Vector2 ap2 = { worldWidth - 80, 80 };
int as5 = 0;

Sound clackSound;
Sound plingSound;
Sound glorkSound;
Sound hurtSound;
Sound clickSound;


int main() {
	SearchAndSetResourceDir("resources");

	SetConfigFlags(FLAG_WINDOW_RESIZABLE);

	InitWindow(screenWidth, screenHeight, "game jam time");
	int swOld = screenWidth;
	int shOld = screenHeight;

	InitAudioDevice();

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
		if (!running) { break; }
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
			DrawHUD();
		EndDrawing();
	}

	CloseWindow();
	CloseAudioDevice();

	return 0;
}

void Init() {
	clackSound = LoadSound("clack.ogg");
	plingSound = LoadSound("pling.ogg");
	glorkSound = LoadSound("glork.ogg");
	hurtSound = LoadSound("hitHurt.wav");
	clickSound = LoadSound("click(1).wav");
	cBullets.reserve(128);
	trailTex = LoadRenderTexture(worldWidth, worldHeight);
	SetTextureFilter(trailTex.texture, TEXTURE_FILTER_POINT);
}

void Tick() {
	if (IsKeyPressed(KEY_F11)) {
		ToggleBorderlessWindowed();
	}
	if (tickCount % 10 == 0) {
		SpawnCBullet(ap1, Vector2Scale(atov2(as1), 10), BulletType::NORMAL);
		SpawnCBullet(ap2, Vector2Scale(atov2(as1 - 180), 10), BulletType::NORMAL);
		as1 += as2;
		if (as1 >= 90 or as1 <= -90) {
			as2 = -as2;
		}
		ap1.y += as3;
		if (ap1.y <= 80 or ap1.y >= worldHeight - 80) {
			as3 = -as3;
		}
		ap1.y = Clamp(ap1.y, 80, worldHeight - 80);
		ap2.y += as4;
		if (ap2.y <= 80 or ap2.y >= worldHeight - 80) {
			as4 = -as4;
		}
		ap2.y = Clamp(ap2.y, 80, worldHeight - 80);
	}
	if (tickCount % 300 == 0) {
		SpawnCBullet({ 80, 80 }, Vector2Scale(atov2(45 + as5), 10), BulletType::PARRY);
		as5++;
	}
	if (tickCount % 10 == 0) {
		score++;
	}
	TickPlayer();
	TickBullets();
	PlayerBulletCollision();
}

void TickPlayer() {
	Vector2 inputs = Vector2Zero();
	if (IsKeyDown(leftKey)) {
		inputs.x -= 1;
	}
	if (IsKeyDown(rightKey)) {
		inputs.x += 1;
	}
	if (IsKeyDown(upKey)) {
		inputs.y += 1;
	}
	if (IsKeyDown(downKey)) {
		inputs.y -= 1;
	}
	p.vel += Vector2Scale(inputs, p.speed);
	
	p.posOld = p.pos;

	if (IsKeyPressed(dashKey)) {
		if (tickCount - p.dashStart >= p.dashCooldown && inputs != Vector2Zero()) {
			p.dashStart = tickCount;
			p.pos = p.pos + Vector2Scale(Vector2Normalize(inputs), p.dashDistance);
			PlaySound(glorkSound);
		}
	}

	p.pos = Vector2Add(p.pos, p.vel);
	p.pos = Vector2Clamp(p.pos, Vector2Scale(p.size, 0.5), { (float)worldWidth - p.size.x * 0.5f, (float)worldHeight - p.size.y * 0.5f }); // took me embarassingly long to write this
	p.vel = Vector2Zero();

	if (IsKeyPressed(parryKey)) {
		if (tickCount - p.parryStart >= p.parryCooldown) {
			p.parryStart = tickCount;
			p.parryDrawStart = tickCount;
			PlaySound(clickSound);
		}
	}
}

void TickBullets() {
	for (int i = 0; i < cBullets.size(); i++) {
		cBullets[i].pos = Vector2Add(cBullets[i].pos, cBullets[i].vel);
		if (cBullets[i].type == BulletType::PARRY) {
			if (cBullets[i].pos.x < 0 or cBullets[i].pos.x > worldWidth - cBullets[i].radius) {
				cBullets[i].vel.x *= -1;
			}
			if (cBullets[i].pos.y < 0 or cBullets[i].pos.y > worldHeight - cBullets[i].radius) {
				cBullets[i].vel.y *= -1;
			}
		}
		if (!CheckCollisionCircleRec(cBullets[i].pos, cBullets[i].radius, { 0, 0, (float)worldWidth, (float)worldHeight })) {
			cBullets.erase(cBullets.begin() + i);
		}
	}
}

void DrawBackground() {
	ClearBackground(BLACK); // TODO: Draw a prettier background for when the aspect ratio doesn't match
	DrawTrail();
}

void DrawPlayer() {
	if (p.hurtStart + p.hurtLength <= tickCount or p.hurtVisible) {
		DrawRectanglePro(p.to_rect(), Vector2Zero(), 0, MAGENTA);
	}
	if ((tickCount - p.hurtStart) % 10 == 0) { p.hurtVisible = !p.hurtVisible; }
	if (tickCount == p.hurtStart) { p.hurtVisible = false; }
	if (p.parryDrawStart + p.parryDrawLength >= tickCount) {
		DrawCircleGradient(p.pos, (1 - (float)(tickCount - p.parryDrawStart) / p.parryDrawLength) * p.parryRadius, ColorAlpha(WHITE, 0.0), WHITE);
	}
}

// Draw the world (Bounds: 3840 * 2160)
void DrawWorld() {
	ClearBackground(DARKPURPLE);
	BeginBlendMode(BLEND_ADDITIVE);
	DrawTexture(trailTex.texture, 0, 0, WHITE);
	EndBlendMode();
	DrawRectangle(0, 0, 100, 100, YELLOW);
	DrawRectangle(worldWidth - 100, worldHeight - 100, 100, 100, YELLOW);
	Color c = ColorFromHSV(fmodf((float)tickCount, 360.0f), 0.8f, 0.9f); // Rainbow oscillator thing
	for (int x = 0; x < worldWidth; x += 80) {
		DrawLine((float)x, 0, (float)x, (float)worldHeight, c);
	}
	for (int y = 0; y < worldHeight; y += 80) {
		DrawLine(0, (float)y, (float)worldWidth, (float)y, c);
	}
	DrawPlayer();
	DrawBullets();

}

void DrawHUD() {
	float scale = 30;
	DrawText(TextFormat("Score: %i", score), screenWidth / scale, screenWidth / scale, screenWidth / scale, RAYWHITE);
}

void DrawTrail() {
	BeginTextureMode(trailTex);
	DrawRectangle(0, 0, worldWidth, worldHeight, Fade(BLACK, trailFade));
	DrawLineEx({ p.posOld.x, worldHeight - p.posOld.y }, { p.pos.x, worldHeight - p.pos.y }, trailThickness, WHITE);
	EndTextureMode();
}

void DrawBullet(CBullet &b) {
	DrawCircleV(b.pos, b.drawRadius, b.parriable() ? BLUE : GREEN);
	DrawCircleLinesV(b.pos, b.radius, BLACK);
}

void DrawBullets() {
	for (CBullet& b : cBullets) {
		DrawBullet(b);
	}
}

void SpawnCBullet(Vector2 pos, Vector2 vel, BulletType type) {
	cBullets.push_back({ pos, 40, 80, vel, type });
}

void PlayerBulletCollision() {
	bool queueRestoreParry = false;
	bool playParrySound = false;
	for (CBullet& b : cBullets) {
		if (p.parryStart == tickCount && b.parriable()) {
			if (CheckCollisionCircles(b.pos, b.radius, p.pos, p.parryRadius)) {
				b.vel = Vector2Scale(Vector2Normalize(Vector2Subtract(p.pos, b.pos)), -p.parryStrength);
				queueRestoreParry = true;
				playParrySound = true;
			}
		}
		else if ((CheckCollisionCircleRec(b.pos, b.radius, p.to_rect()) || (tickCount == p.dashStart && CheckCollisionCircleLine(b.pos, b.radius, p.posOld, p.pos))) and tickCount > p.hurtStart + p.hurtLength) {
			if (p.damageable()) {
				p.hurtStart = tickCount;
				PlaySound(hurtSound);
				p.hp--;
				if (p.hp == 0) {
					running = false;
				}

			}
		}
	}
	if (queueRestoreParry) { p.restoreParry(); }
	if (playParrySound) { PlaySound(plingSound); score += 20; }
}
