#include "striker.h"
#include <librac4/moby.h>
#include <librac4/interop.h>

#define WORD(address) (*(volatile u32*)(address))

/* Verified Catacrom native MB_SwapMasterFile and GetMobySkinBase. */
static VariableAddress_t vaSwapMasterFile = {
#if RAC4_NTSCU
	.Catacrom = 0x00544c78
#endif
};

static VariableAddress_t vaSkinBase = {
#if RAC4_NTSCU
	.Catacrom = 0x0051b558
#endif
};

static VariableAddress_t vaModelIndices = {
#if RAC4_NTSCU
	.Catacrom = 0x00268110
#endif
};

static VariableAddress_t vaModels = {
#if RAC4_NTSCU
	.Catacrom = 0x002675c0
#endif
};

/*
 * NAME : strikerIsLegs
 * DESCRIPTION : Recognize native Striker roots and their model swaps.
 * NOTES : Qwark uses the same root updater with a different class.
 * ARGS : Native class ID.
 * RETURN : Nonzero for a Striker root.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int strikerIsLegs(u16 oClass)
{
	return oClass == MOBY_ID_ENEMY_DZ_STRIKER_LEGS ||
	    oClass == MOBY_ID_ENEMY_GHOST_DZ_STRIKER_LEGS ||
	    oClass == MOBY_ID_ENEMY_CAPTAIN_QWARK_DZ_STRIKER_LEGS;
}

/*
 * NAME : strikerIsTorso
 * DESCRIPTION : Recognize the visual child classes created by Striker roots.
 * NOTES : Children are identified through their local parent, never spawn order.
 * ARGS : Native class ID.
 * RETURN : Nonzero for a Striker torso.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int strikerIsTorso(u16 oClass)
{
	return oClass == MOBY_ID_ENEMY_DZ_STRIKER_TORSO_RED ||
	    oClass == MOBY_ID_ENEMY_GHOST_DZ_STRIKER_TORSO ||
	    oClass == MOBY_ID_ENEMY_CAPTAIN_QWARK_DZ_STRIKER_TORSO;
}

/*
 * NAME : strikerSameClass
 * DESCRIPTION : Keep one native lifetime across supported cosmetic swaps.
 * NOTES : A torso can never become a root or another enemy family.
 * ARGS : Previous and current class IDs.
 * RETURN : Nonzero for the same supported family.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int strikerSameClass(u16 first, u16 second)
{
	return first == second || (strikerIsLegs(first) && strikerIsLegs(second)) ||
	    (strikerIsTorso(first) && strikerIsTorso(second));
}

/*
 * NAME : strikerGetTorso
 * DESCRIPTION : Resolve the child saved by the native legs initializer.
 * NOTES : Catacrom init 0x003f4cb0 stores its created torso at PVar+0x5f0.
 * ARGS : Local root and validated moby pool bounds.
 * RETURN : Valid local torso, or zero before native initialization completes.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
u32 strikerGetTorso(u32 legs, u32 start, u32 end)
{
	u32 vars, torso;
	if (legs < start || legs >= end || ((legs - start) & 255) ||
	    !strikerIsLegs(*(u16*)(legs + 0xbc)))
		return 0;
	vars = WORD(legs + 0xac);
	if (vars < 0x00100000 || vars > 0x01fff9c0)
		return 0;
	torso = WORD(vars + 0x5f0);
	if (torso < start || torso >= end || ((torso - start) & 255) ||
	    !strikerIsTorso(*(u16*)(torso + 0xbc)) || *(s8*)(torso + 0x20) < 0)
		return 0;
	return torso;
}

/*
 * NAME : strikerApplyClass
 * DESCRIPTION : Apply the host's model variant through the native swap routine.
 * NOTES : Called only in the native moby update pass, not packet receipt.
 * ARGS : Local instance and desired supported class.
 * RETURN : Nonzero when the requested model is ready.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int strikerApplyClass(u32 moby, u16 oClass)
{
	u32 swap, skin, indices, models, model;
	u16 current = *(u16*)(moby + 0xbc);
	if (current == oClass)
		return 1;
	if (!strikerSameClass(current, oClass))
		return 0;
	/* Use the Cooperative model tables read by MB_SwapMasterFile itself.
	 * The multiplayer library's loaded-class list is not valid in this overlay. */
	indices = GetAddressImmediate(&vaModelIndices);
	models = GetAddressImmediate(&vaModels);
	if (!indices || !models)
		return 0;
	model = WORD(models + *(u8*)(indices + oClass) * 4);
	if (model < 0x00100000 || model > 0x01fffb00)
		return 0;
	swap = GetAddressImmediate(&vaSwapMasterFile);
	skin = GetAddressImmediate(&vaSkinBase);
	if (!swap || !skin || WORD(swap) != 0x27bdffe0)
		return 0;
	/* Native Qwark toggling preserves the old class's skin while replacing its master file. */
	((int (*)(void*, int, int))swap)((void*)moby, oClass, ((int (*)(int))skin)(current));
	return *(u16*)(moby + 0xbc) == oClass;
}
