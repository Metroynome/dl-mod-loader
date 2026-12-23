/* Retail multiplayer. Keep the original template's level filter. */
.set noreorder
.text
	.word 0, 0x991a, 0x1b58, 0x1c
	.word 0, 0, 0, 1
	.word 0xffff, 0, 0, 0x30
	.word 0x00138d70, 8, 0, 0
	j cardStart
	nop
	.org 0x80
.globl cardStart
cardStart:
	addiu $sp, $sp, -32
	sd $ra, 16($sp)
	sd $s0, 0($sp)
	li $s0, 0x00138d70
	/* Restore the native entry on any conflict. */
	li $t0, 0x27bdffe0
	sw $t0, 0($s0)
	li $t0, 0xffb00000
	sw $t0, 4($s0)
	/* Match the retail ParsePatch load before reading its pointer. */
	li $t0, 0x00157890
	lw $t1, 0($t0)
	li $t2, 0x8ce7dd70
	li $t0, 0x0021dd70
	beq $t1, $t2, checkBuffer
	nop
	li $t2, 0x8ce7ddf8
	li $t0, 0x0021ddf8
	beq $t1, $t2, checkBuffer
	nop
	li $t0, 0x00157830
	lw $t1, 0($t0)
	li $t2, 0x8ce78578
	li $t0, 0x00238578
	bne $t1, $t2, done
	nop
checkBuffer:
	move $t5, $t0
	lw $t1, 0($t0)
	li $t2, 0x01dff000
	bne $t1, $t2, done
	nop
	/* Consume this RAM copy only. Avoid reinstalling on later loads. */
	sw $zero, 0x1c($t1)
	/* A resident PNACH owns both hooks. Its next frame reinstalls the
	 * multiplayer entry overwritten by the retail card reader. */
	li $t0, 0x000a0000
	lw $t2, 4($t0)
	li $t3, 0x444c4c44
	bne $t2, $t3, checkOpl
	lw $t2, 8($t0)
	li $t3, 1
	bne $t2, $t3, checkOpl
	lw $t2, 12($t0)
	li $t3, 48
	bne $t2, $t3, checkOpl
	lw $t2, 16($t0)
	beqz $t2, done
	nop
checkOpl:
	/* OPL EECoreConfig_t in ram84. Require both magic words, the
	 * current disc ID and a plausible aligned module storage interval. */
	li $t3, 0x0021dd70
	li $t6, 0x00171838
	beq $t5, $t3, discReady
	nop
	li $t3, 0x0021ddf8
	beq $t5, $t3, discReady
	addiu $t6, $t6, 128
	addiu $t6, $t6, -256
discReady:
	move $t7, $zero
	li $t4, 0x00084000
	li $t5, 0x00096c88
	li $v1, 0x4d614730
scan:
	lw $t0, 0($t4)
	bne $t0, $v1, next
	lw $t0, 4($t4)
	li $t1, 0x4d616731
	bne $t0, $t1, next
	lw $t0, 0x16c($t4)
	/* An unfamiliar OPL configuration must keep the conservative base. */
	li $t7, -1
	lw $t1, 0($t6)
	bne $t0, $t1, next
	lw $t0, 0x170($t4)
	lw $t1, 4($t6)
	bne $t0, $t1, next
	lw $t0, 0x174($t4)
	lw $t1, 8($t6)
	sll $t1, $t1, 8
	srl $t1, $t1, 8
	bne $t0, $t1, next
	lw $t0, 0x164($t4)
	lw $t1, 0x168($t4)
	li $t2, 0x00097000
	sltu $t3, $t0, $t2
	bnez $t3, selectBase
	sltu $t3, $t0, $t1
	beqz $t3, selectBase
	or $t2, $t0, $t1
	andi $t2, $t2, 63
	bnez $t2, selectBase
	nop
	la $t2, _loader_start
	sltu $t3, $t2, $t1
	bnez $t3, done
	nop
	li $t2, 0x000c8000
	sltu $t3, $t2, $t1
	bnez $t3, selectBase
	nop
	b selectBase
	ori $t7, $zero, 0x8000
next:
	sltu $t3, $t4, $t5
	bnez $t3, scan
	addiu $t4, $t4, 4
#ifndef DL_USB
	bnez $t7, selectBase
	nop
	li $v1, 0x7f
	syscall
	li $t0, 0x02000000
	bne $v0, $t0, selectBase
	move $t7, $zero
	li $t7, 0x00030000
#endif
selectBase:
	bltz $t7, occupied
	nop
	la $t0, _loader_start
	la $t1, _loader_end
	/* Check the entire additional range before using either lower base. */
	movn $t1, $t0, $t7
	subu $t0, $t0, $t7
	/* A return via ExecPS2 can preserve low RAM. Reuse this loader only
	 * when the campaign hook and the resident module table agree. */
	lw $t2, 4($t0)
	li $t3, 0x444c4c44
	bne $t2, $t3, check
	nop
	la $t2, moduleTable
	subu $t2, $t2, $t7
	lw $t3, 0($t0)
	bne $t2, $t3, done
	nop
	lw $t3, 0($t2)
	li $t4, 0x444d5442 /* DL_MODULE_TABLE_MAGIC */
	bne $t3, $t4, done
	nop
	la $t2, campaignEntry
	subu $t2, $t2, $t7
	srl $t2, $t2, 2
	lui $t3, 0x0800
	or $t2, $t2, $t3
	li $t3, 0x001399e0
	lw $t4, 0($t3)
	bne $t2, $t4, done
	lw $t4, 4($t3)
	beqz $t4, install
	nop
	b done
	nop
check:
	lw $t2, 0($t0)
	addiu $t0, $t0, 4
	bnez $t2, occupied
	sltu $t3, $t0, $t1
	bnez $t3, check
	nop
	la $t0, image
	la $t1, imageEnd
	la $t2, _loader_start
	subu $t2, $t2, $t7
copy:
	lw $t3, 0($t0)
	addiu $t0, $t0, 4
	sw $t3, 0($t2)
	nop
	nop
	nop
	bne $t0, $t1, copy
	addiu $t2, $t2, 4
	bnez $t7, lowDelta
	nop
	/* The low copy is complete. Reuse the consumed source as scratch
	 * for the expanded link so we only store one full image. */
	la $t2, image
	addiu $t2, $t2, -1
	b fixup
	li $t6, 2
lowDelta:
	la $t2, _loader_start
	subu $t2, $t2, $t7
	addiu $t2, $t2, -1
	ori $t3, $zero, 0x8000
	xor $t6, $t7, $t3
	sltu $t6, $zero, $t6
fixup:
	/* Columns are OPL, 32 MB HostFS and expanded memory. */
	la $t0, delta
	la $t1, deltaEnd
	addu $t6, $t6, $t0
	addiu $t0, $t0, 48
applyByte:
	lbu $t3, 0($t0)
	addiu $t0, $t0, 1
	srl $t4, $t3, 4
	addu $t2, $t2, $t4
	addiu $t2, $t2, 1
	andi $t3, $t3, 15
	sll $t4, $t3, 1
	addu $t4, $t4, $t3
	addu $t4, $t4, $t6
	lbu $t3, 0($t4)
	lbu $t4, 0($t2)
	addu $t3, $t3, $t4
	bne $t0, $t1, applyByte
	sb $t3, 0($t2)
	bnez $t7, install
	nop
tryExpanded:
	/* Run the BIOS compatibility check from the verified low image. */
	jal 0x00126e20
	move $a0, $zero
	jal 0x00126e20
	li $a0, 2
	la $a0, image
	la $a1, imageEnd
	jal cardExpandedBase
	subu $a1, $a1, $a0
	beqz $v0, install
	move $t7, $zero
	la $t0, _loader_start
	la $t1, _loader_end
	subu $t7, $t0, $v0
clearTemporary:
	sw $zero, 0($t0)
	addiu $t0, $t0, 4
	bne $t0, $t1, clearTemporary
	nop
install:
	la $t0, cardEntry
	subu $t0, $t0, $t7
	srl $t0, $t0, 2
	lui $t1, 0x0800
	or $t0, $t0, $t1
	sw $t0, 0($s0)
	b done
	sw $zero, 4($s0)
occupied:
	bnez $t7, selectBase
	move $t7, $zero
done:
	jal 0x00126e20
	move $a0, $zero
	jal 0x00126e20
	li $a0, 2
	move $t0, $s0
	ld $ra, 16($sp)
	ld $s0, 0($sp)
	jr $t0
	addiu $sp, $sp, 32
	.balign 64
image:
	.incbin "build/card/mod-loader.bin"
imageEnd:
delta:
	.incbin "build/card/links.delta"
deltaEnd:
	/* 0x01dff000 + 0xa800. Assembly fails if the loader grows into it. */
	.org 0xa800
	.incbin "src/usbhdfsd.lz"
