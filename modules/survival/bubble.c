/* Horizon survival/bubble.c, local HUD only. */
#include "include/game.h"
#include <libdl/camera.h>
#include <libdl/color.h>
#include <libdl/graphics.h>
#include <libdl/hud.h>
#include <libdl/math.h>
#include <libdl/math3d.h>
#include <libdl/random.h>
#include <libdl/stdio.h>
#include <libdl/time.h>

#define BUBBLE_LIFE_TICKS (SURVIVAL_TPS * 2)
#define DAMAGE_BUBBLE_MAX_COUNT (16)
#define BUBBLE_MAX_NONLOCAL_DIST (50.f)

typedef struct survivalDamageBubble {
	/* 0x00 */ VECTOR position;
	/* 0x10 */ u32 damage;
	/* 0x14 */ u8 life;
	/* 0x15 */ u8 isLocal;
	/* 0x16 */ u8 team;
} survivalDamageBubble_t;

static survivalDamageBubble_t damageBubbles[DAMAGE_BUBBLE_MAX_COUNT];

void bubbleInit(void)
{
	for (int i = 0; i < DAMAGE_BUBBLE_MAX_COUNT; ++i)
		damageBubbles[i].life = 0;
}

static u32 bubbleGetColor(int life, int team)
{
	u32 from = hudGetTeamColor(team, 1);
	float t = life <= 10 ? 1 : 1 - (life - 10) / (float)BUBBLE_LIFE_TICKS;
	u32 color = colorLerp(from, colorScale(from, 2), t);
	u32 opacity = life <= 10 ? life * 12 : 0x80;
	return (color & 0x00ffffff) | (opacity << 24);
}

void bubblePush(VECTOR position, float radius, float damage, int isLocal, int team)
{
	survivalDamageBubble_t* slot = 0;
	for (int i = 0; i < DAMAGE_BUBBLE_MAX_COUNT; ++i) {
		survivalDamageBubble_t* b = &damageBubbles[i];
		if (!b->life) {
			slot = b;
			break;
		}
		if (isLocal >= b->isLocal && (!slot || b->life < slot->life))
			slot = b;
	}
	if (!slot)
		return;
	VECTOR offset;
	vector_fromyaw(offset, randRadian());
	vector_scale(offset, offset, randRange(0, radius));
	vector_add(slot->position, position, offset);
	slot->life = BUBBLE_LIFE_TICKS;
	slot->damage = (int)ceilf(damage);
	slot->team = team;
	slot->isLocal = isLocal;
}

void bubbleTick(void)
{
	GameCamera* camera = cameraGetGameCamera(0);
	if (!camera || playerGetNumLocals() > 1)
		return;
	for (int i = 0; i < DAMAGE_BUBBLE_MAX_COUNT; ++i) {
		survivalDamageBubble_t* b = &damageBubbles[i];
		if (!b->life)
			continue;
		--b->life;
		b->position[2] += MATH_DT;
		if (!b->isLocal) {
			VECTOR delta;
			vector_subtract(delta, b->position, camera->pos);
			if (vector_sqrmag(delta) > BUBBLE_MAX_NONLOCAL_DIST * BUBBLE_MAX_NONLOCAL_DIST)
				continue;
		}
		int x, y;
		if (gfxWorldSpaceToScreenSpace(b->position, &x, &y)) {
			char text[16];
			snprintf(text, sizeof(text), "%d", b->damage);
			float scale = .2f + b->life / (float)BUBBLE_LIFE_TICKS;
			gfxScreenSpaceText(x, y, scale, scale, bubbleGetColor(b->life, b->team), text, -1, 4);
		}
	}
}
