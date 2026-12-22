#include "../game.h"
#include <libdl/game.h>
#include <libdl/math3d.h>
#include <libdl/pad.h>
#include <libdl/sound.h>
#include <libdl/stdio.h>
#include <libdl/ui.h>

#define BANK_BOX_AMOUNT (10000)
#define BANK_MAX_BOLTS (99999999)
#define BANK_MAX_VEST (500000)
#define BANK_COOLDOWN (5)

/* Horizon bank rules, using the v51 script-owned bank. */
typedef struct bankBox {
	/* 0x00 */ int total;
	/* 0x04 */ int opening;
	/* 0x08 */ int withdrawn;
	/* 0x0c */ int deposited;
} bankBox_t;

static SoundDef paid = {0, 20, 100, 2000, 0, 0, 0, 0x10, 32, 3};
static int lastStart, vested;
static u8 cooldown[GAME_MAX_LOCALS];
static char prompt[GAME_MAX_LOCALS][72];

static void updateBankRound(bankBox_t* bank)
{
	if (state.roundStart && state.roundStart != lastStart) {
		lastStart = state.roundStart;
		vested = 0;
		bank->opening = bank->total;
		bank->withdrawn = bank->deposited = 0;
	}
	if (!lastStart || !state.roundComplete || vested)
		return;
	vested = 1;
	int eligible = bank->opening - bank->withdrawn;
	if (eligible <= 0)
		return;
	int interest = eligible / 20;
	if (interest > BANK_MAX_VEST)
		interest = BANK_MAX_VEST;
	bank->total += interest;
	if (bank->total > BANK_MAX_BOLTS)
		bank->total = BANK_MAX_BOLTS;
}

static void updateBankPlayer(int local, Player* player, Moby* box, bankBox_t* bank)
{
	int* wallet = &state.players[player->PlayerId].bolts;
	if (cooldown[local])
		--cooldown[local];
	VECTOR delta;
	vector_subtract(delta, player->PlayerPosition, box->Position);
	if (vector_sqrmag(delta) >= 25 || player->timers.noInput || gameIsAnyStartMenuOpen())
		return;

	snprintf(prompt[local], sizeof(prompt[local]), "\x11 Deposit \x13 Withdraw Balance \x0a%d\x08", bank->total);
	uiShowPopup(local, prompt[local]);
	if (cooldown[local])
		return;
	int amount = BANK_BOX_AMOUNT;
	if (padGetButton(local, PAD_SQUARE) > 0 && bank->total > 0) {
		if (amount > bank->total)
			amount = bank->total;
		bank->withdrawn += amount;
		amount = -amount;
	} else if (padGetButton(local, PAD_CIRCLE) > 0 && *wallet > 0 && bank->total < BANK_MAX_BOLTS) {
		if (amount > *wallet)
			amount = *wallet;
		if (amount > BANK_MAX_BOLTS - bank->total)
			amount = BANK_MAX_BOLTS - bank->total;
		bank->deposited += amount;
	} else {
		return;
	}
	*wallet -= amount;
	bank->total += amount;
	cooldown[local] = BANK_COOLDOWN;
	soundPlay(&paid, 0, player->PlayerMoby, 0, 0x400);
}

void resetMountainPass(void)
{
	lastStart = vested = 0;
	for (int i = 0; i < GAME_MAX_LOCALS; ++i)
		cooldown[i] = 0;
}

void updateMountainPass(void)
{
	Moby* box = state.bank;
	if (!box || mobyIsDestroyed(box) || box->OClass != 0x01f7 || !box->PVar || !box->DrawDist)
		return;
	bankBox_t* bank = box->PVar;
	updateBankRound(bank);
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* player = playerGetFromSlot(i);
		if (player && player->IsLocal && player->PlayerMoby && !playerIsDead(player) &&
		    (u32)player->PlayerId < GAME_MAX_PLAYERS && !state.players[player->PlayerId].weaponsMenu &&
		    (u32)player->LocalPlayerIndex < GAME_MAX_LOCALS)
			updateBankPlayer(player->LocalPlayerIndex, player, box, bank);
	}
}
