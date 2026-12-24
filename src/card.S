.set noreorder
.section .card,"ax",@progbits
.globl cardEntry
cardEntry:
	addiu $sp, $sp, -32
	sd $s0, 0($sp)
	sd $ra, 16($sp)
	jal cardShouldUnload
	nop
	ld $ra, 16($sp)
	beqz $v0, run
	ld $s0, 0($sp)
	/* Finish outside the image being erased. Native memset returns to
	 * sceGsSyncV immediately after its three saved prologue instructions. */
	la $a0, _loader_start
	la $a2, _loader_end
	subu $a2, $a2, $a0
	li $ra, 0x00138d7c
	j 0x0011a518
	move $a1, $zero
run:
	j multiplayerEntry
	addiu $sp, $sp, 32

/* The disc stub returns the unpacked game entry in v0. */
.globl cardBootHandoff
cardBootHandoff:
	addiu $sp, $sp, -32
	sd $v0, 16($sp)
	jal cardBootCampaign
	nop
	ld $v0, 16($sp)
	jr $v0
	addiu $sp, $sp, 32

/* Relocated into the spent disc unpacker. Restore only cleared words
 * in the original allocation and retire this shim on its first call. */
.globl cardRestore
.globl cardRestoreEnd
cardRestore:
	addiu $sp, $sp, -32
	sd $ra, 0($sp)
	sd $a0, 16($sp)
	li $t0, 0x001399e0
	li $t1, 0x27bdffc0
	sw $t1, 0($t0)
	li $t1, 0xffb10010
	sw $t1, 4($t0)
	li $t1, 0x00807ff0
	lw $t2, 0($t1)
	lw $t3, 4($t1)
	li $t4, 0x00810000
	lw $t5, 4($t4)
	li $t6, 0x444c4c44
	bne $t5, $t6, 4f
	nop
1:
	lw $t5, 0($t2)
	beqz $t5, 2f
	lw $t6, 0($t4)
	bne $t5, $t6, 4f
	nop
2:
	addiu $t2, $t2, 4
	bne $t2, $t3, 1b
	addiu $t4, $t4, 4
	lw $t2, 0($t1)
	li $t4, 0x00810000
3:
	lq $t5, 0($t4)
	sq $t5, 0($t2)
	addiu $t2, $t2, 16
	bne $t2, $t3, 3b
	addiu $t4, $t4, 16
	lw $t5, 8($t1)
	sw $t5, 0($t0)
	sw $zero, 4($t0)
4:
	jal 0x00126e20
	move $a0, $zero
	jal 0x00126e20
	li $a0, 2
	ld $ra, 0($sp)
	ld $a0, 16($sp)
	j 0x001399e0
	addiu $sp, $sp, 32
cardRestoreEnd:

#ifdef DL_DISC_BOOT
.section .rodata.usb,"a",@progbits
.balign 16
.globl discUsbDriver
discUsbDriver:
	.incbin "src/usbhdfsd.lz"
#endif
