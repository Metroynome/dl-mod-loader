#ifndef SURVIVAL_BANKBOX_H
#define SURVIVAL_BANKBOX_H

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

#endif
