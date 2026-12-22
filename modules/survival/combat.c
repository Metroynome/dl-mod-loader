#include "game.h"
#include <libdl/game.h>
#include <libdl/guber.h>
#include <libdl/math.h>
#include <libdl/math3d.h>
#include <libdl/gamesettings.h>
#include <libdl/time.h>
#include <libdl/weapon.h>

#define PLAYER_KNOCKBACK_BASE_TICKS (10)

typedef struct mobLocalDamageEventArgs {
	/* 0x00 */ float damage;
	/* 0x04 */ u32 flags;
	/* 0x08 */ Moby* damager;
	/* 0x0c */ Player* player;
} mobLocalDamageEventArgs_t;

/* Horizon survival/mob.c, mobSendDamageEvent. Pass the arguments locally. */
static int populateDamageArgs(Moby* mob, mobLocalDamageEventArgs_t* hit, survivalDamage_t* args)
{
	Player* player = hit->player;
	Moby* source = player && player->PlayerMoby ? player->PlayerMoby : hit->damager;
	float amount = hit->damage;
	args->flags = hit->flags;
	args->sourceClass = hit->damager->OClass;
	args->sourceUid = player ? (int)guberGetUID(source) : -1;
	if (player && player->GadgetBox) {
		int id = damageWeapon(args->sourceClass);
		if (id >= 0) {
			args->power = playerGetWeaponAlphaModCount(player->GadgetBox, id, ALPHA_MOD_IMPACT);
			args->ticks = PLAYER_KNOCKBACK_BASE_TICKS;
			int slot = weaponIdToSlot(id);
			if ((u32)player->PlayerId < GAME_MAX_PLAYERS && slot > 0 && slot < 9)
				amount *= 1 + 2 * state.players[player->PlayerId].prestige[slot];
		}
		if (id == WEAPON_ID_FLAIL) {
			args->power += 4;
		} else if (id == WEAPON_ID_OMNI_SHIELD) {
			args->flags |= 0x40000000;
			amount *= 2 * player->DamageMultiplier;
		} else if (id == WEAPON_ID_ARBITER || id == WEAPON_ID_FUSION_RIFLE) {
			amount *= 2;
		}
	}
	float dx = mob->Position[0] - source->Position[0];
	float dy = mob->Position[1] - source->Position[1];
	if (dx || dy)
		args->angle = (short)(atan2f(dy, dx) * 1000);
	if (args->flags & 0x80000000) {
		args->ticks = 5;
		args->power = 10;
		args->force = 1;
	}
	args->quarters = (u32)(amount * 4);
	if (player && (u32)player->PlayerId < GAME_MAX_PLAYERS && map.beforeDamage &&
	    !map.beforeDamage(player, hit->damager, mob, args))
		return 0;
	return args->quarters > 0;
}

static void applyMobDamage(Moby* mob, survivalMob_t* vars, Player* player, survivalDamage_t* args)
{
	/* mobHandleEvent_Damage needs pre-hit health for flinch and death. */
	((void (*)(Moby*, survivalDamage_t*))mobCallback(vars, 8))(mob, args);
	mobyStartFlash(mob, FT_HIT, 0x800000ff, 0);
	float damage = args->quarters * .25f;
	float applied = damage < vars->health ? damage : vars->health;
	vars->health -= damage;
	vars->targetVars->hitPoints = vars->health;
	if (vars->health <= 0) {
		vars->killerId = player ? player->PlayerId : -1;
		vars->lastHitByClass = args->sourceClass;
		vars->nextAction = -1;
	}
	if (map.afterDamage)
		map.afterDamage(mob, args, applied);
}

void mobHandleDamage(Moby* mob, survivalMob_t* vars)
{
	MobyColDamage* col = mob->CollDamage >= 0 ? mobyGetDamage(mob, 0x80481c40, 0) : 0;
	float damage = col ? col->DamageHp : 0;
	u32 flags = col ? col->DamageFlags : 0;
	/* Retail reaction processing also ticks ongoing weapon effects. */
	mobyProcessDamage(mob, &damage, col);
	mob->CollDamage = -1;
	if (!col || !col->Damager || col->Damager == mob || damage <= 0)
		return;
	Player* player = guberMobyGetPlayerDamager(col->Damager);
	if (player && (!player->IsLocal || (u32)player->LocalPlayerIndex >= GAME_MAX_LOCALS))
		return;
	if (player && player->timers.postHitInvinc > 0)
		damage *= 2;
	mobLocalDamageEventArgs_t hit = {damage, flags, col->Damager, player};
	if (!((int (*)(Moby*, mobLocalDamageEventArgs_t*))mobCallback(vars, 9))(mob, &hit))
		return;
	survivalDamage_t args = {0, 0, 0, 0, {0, 0, 0}, 0, 0, 0, 0};
	if (!populateDamageArgs(mob, &hit, &args))
		return;

	applyMobDamage(mob, vars, player, &args);
}

void reviveKnockback(Player* helper, VECTOR position)
{
	if (!state.allMobsSorted)
		return;
	for (int i = 0; i < MAX_MOBS_ALIVE; ++i) {
		Moby* mob = state.allMobsSorted[i];
		if (!mob || mobyIsDestroyed(mob) || mob->PUpdate != map.updateMob)
			continue;
		survivalMob_t* vars = mob->PVar;
		if (!vars || vars->health <= 0 || mobFlags(vars)->destroy)
			continue;
		VECTOR delta;
		vector_subtract(delta, mob->Position, position);
		if (vector_sqrmag(delta) > 8 * 8)
			continue;
		survivalDamage_t args = {0, 0, 0, 0, {0, 0, 0}, 0, 0, 0, 0};
		args.sourceUid = helper && helper->PlayerMoby ? guberGetUID(helper->PlayerMoby) : 0;
		args.quarters = 4;
		args.force = 1;
		args.power = 14;
		args.ticks = vars->moveStep + 1;
		if (delta[0] || delta[1])
			args.angle = (short)(atan2f(delta[1], delta[0]) * 1000);
		applyMobDamage(mob, vars, helper, &args);
	}
}

static float playerGetArbiterExplosionRadius(Player* player)
{
	if (!player || !player->GadgetBox)
		return 0;
	return playerGetWeaponAlphaModCount(player->GadgetBox, WEAPON_ID_ARBITER, ALPHA_MOD_AREA) * .5f;
}

static float fusionGetBeamHitDistSqr(u128 a0, u128 a1, u128 a2, void* a3)
{
	float sqrDist = ((float (*)(u128, u128, u128, void*))0x003fbb10)(a0, a1, a2, a3);
	void* shot = *(void**)((u8*)a3 + 0x40);
	Player* player = shot ? *(Player**)((u8*)shot + 0x64) : 0;
	if (player && player->GadgetBox && sqrDist > 0) {
		int count = playerGetWeaponAlphaModCount(player->GadgetBox, WEAPON_ID_FUSION_RIFLE, ALPHA_MOD_AREA);
		float dist = sqrtf(sqrDist) - sqrtf(count * .5f);
		return dist > 0 ? dist * dist : 0;
	}
	return sqrDist;
}

static void onV10MagDamageMoby(Moby* target, MobyColDamageIn* hit)
{
	if (hit->Damager) {
		VECTOR delta;
		vector_subtract(delta, target->Position, hit->Damager->Position);
		float falloff = 1 - vector_length(delta) / 32;
		hit->DamageHp *= falloff < .8f ? .8f : falloff;
	}
	mobyCollDamageDirect(target, hit);
}

static void customMineMobyUpdate(Moby* mob)
{
	u8* vars = mob->PVar;
	if (vars && *(int*)(vars + 0x200) > 0) {
		int playerId = *(short*)(vars + 0xc0);
		Player* player = (u32)playerId < GAME_MAX_PLAYERS ? playerGetFromIndex(playerId) : 0;
		int now = gameGetTime();
		int* created = (int*)&mob->Rotation[3];
		if (!*created)
			*created = now;
		if (player && player->IsLocal && now - *created > 5 * TIME_SECOND) {
			*created = now;
			((void (*)(Moby*, Player*, int))0x003c90c0)(mob, player, 0);
			return;
		}
	}
	((void (*)(Moby*))0x003c6c28)(mob);
}

static int playerOnSpawnHoloshield(int playerId)
{
	if ((u32)playerId >= GAME_MAX_PLAYERS)
		return 0;
	Moby** shields = (Moby**)0x003360e0 + 4 * playerId;
	if (shields[0] && shields[1] && shields[2] && shields[3]) {
		guberMobyDestroy(shields[0]);
		for (int i = 0; i < 3; ++i)
			shields[i] = shields[i + 1];
		shields[3] = 0;
	}
	return 0;
}

void updateFlailAmmo(Player* player)
{
	GameOptions* options = gameGetOptions();
	if (!options || options->GameFlags.MultiplayerGameFlags.UnlimitedAmmo || infiniteAmmo ||
	    !player->GadgetBox || player->PlayerState != PLAYER_STATE_FLAIL_ATTACK ||
	    player->timers.state < SURVIVAL_TPS || gameIsAnyStartMenuOpen())
		return;
	GadgetBox* box = player->GadgetBox;
	if (box->Gadgets[WEAPON_ID_FLAIL].Ammo > 0) {
		if (player->timers.state % SURVIVAL_TPS == 0)
			((void (*)(GadgetBox*, int, int))0x00627180)(box, WEAPON_ID_FLAIL, 1);
	} else {
		PlayerVTable* vtable = playerGetVTable(player);
		if (vtable && vtable->UpdateState)
			vtable->UpdateState(player, PLAYER_STATE_IDLE, 1, 1, 1);
	}
}

/* Horizon survival/main.c weapon adjustments, NTSC-U Local Play overlay. */
void updateMineHook(int activeMap)
{
	if (activeMap && EE_WORD(0x002499f4) == 0x003c6c28 && EE_WORD(0x003c90c0) == 0x27bdfe00)
		EE_WORD(0x002499f4) = (u32)customMineMobyUpdate;
	else if (!activeMap && EE_WORD(0x002499f4) == (u32)customMineMobyUpdate)
		EE_WORD(0x002499f4) = 0x003c6c28;
}

void installCombatHooks(void)
{
	if (EE_WORD(0x0044b374) == 0x0c140d02)
		EE_WORD(0x0044b374) = 0x0c000000 | ((u32)onV10MagDamageMoby >> 2);
	if (EE_WORD(0x00400a48) == 0x0c100b4e && EE_WORD(0x003cf04c) == 0x0c100b4e &&
	    EE_WORD(0x005a3830) == 0x8c422f14 && EE_WORD(0x005a3834) == 0x10500018) {
		EE_WORD(0x00400a48) = 0x0c000000 | ((u32)playerOnSpawnHoloshield >> 2);
		EE_WORD(0x003cf04c) = 0x0000102d;
		EE_WORD(0x005a3830) = 0x2402ffff;
		EE_WORD(0x005a3834) = 0x14500018;
	}
	if (EE_WORD(0x005f8a80) == 0x00651026 && EE_WORD(0x005f8a84) == 0x2c420001 &&
	    EE_WORD(0x005f8a88) == 0x0040202d) {
		EE_WORD(0x005f8a80) = 0x10a20002;
		EE_WORD(0x005f8a84) = 0x0000102d;
		EE_WORD(0x005f8a88) = 0x24440001;
	}
	if (EE_WORD(0x003fbd3c) == 0x0c0feec4 && EE_WORD(0x003fbdb8) == 0x0c0feec4 &&
	    EE_WORD(0x003fbc84) == 0x48221800 && EE_WORD(0x003fc2a8) == 0x108200eb &&
	    EE_WORD(0x003f935c) == 0x4bc20868 && EE_WORD(0x003fc5a8) == 0x0c0ff3f2) {
		EE_WORD(0x003fbc84) = 0x3c024200;
		EE_WORD(0x003fbd3c) = EE_WORD(0x003fbdb8) = 0x0c000000 | ((u32)fusionGetBeamHitDistSqr >> 2);
		EE_WORD(0x003fc2a8) = EE_WORD(0x003f935c) = EE_WORD(0x003fc5a8) = 0;
	}
	if (EE_WORD(0x003f595c) == 0x10550004 && EE_WORD(0x003f57f0) == 0xc7a00018 &&
	    EE_WORD(0x003f57f4) == 0x46010002 && EE_WORD(0x003f2e70) == 0x8e421ae0) {
		EE_WORD(0x003f595c) = 0;
		EE_WORD(0x003f57f0) = 0x0c000000 | ((u32)playerGetArbiterExplosionRadius >> 2);
		EE_WORD(0x003f57f4) = 0x8e2400a8;
		EE_WORD(0x003f2e70) = 0x24020000;
	}
	if (EE_WORD(0x00401194) == 0x51000004 && EE_WORD(0x003ffde8) == 0x1483000d &&
	    EE_WORD(0x003ffd98) == 0x1200000b) {
		EE_WORD(0x00401194) = 0;
		EE_WORD(0x003ffde8) = 0x1000000d;
		EE_WORD(0x003ffd98) = 0x120000dd;
	}
}
