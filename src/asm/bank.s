; UNROM (mapper 2) bank switching — the ONLY place the mapper register is written.
;
; UNROM has bus conflicts: the CPU and ROM drive the bus together during the
; write, so the value written must equal the ROM byte at the target address.
; banktable[n] == n guarantees this for `sta banktable,x` with A == X == n.
;
; cur_prg_bank is a zeropage shadow of the (write-only) register. The NMI
; handler switches to bank 0 for the music driver and restores from the
; shadow, so main-thread code must write the shadow BEFORE the register.

    .export _set_prg_bank, _get_prg_bank
    .export banktable
    .exportzp cur_prg_bank

.segment "ZEROPAGE"

cur_prg_bank: .res 1

.segment "RODATA"

banktable: .byte 0,1,2,3,4,5,6,7

.segment "CODE"

; void __fastcall__ set_prg_bank(unsigned char bank);
_set_prg_bank:
    and #7
    sta cur_prg_bank    ; shadow first: an NMI landing here restores the new bank
    tax
    sta banktable,x
    rts

; unsigned char __fastcall__ get_prg_bank(void);
_get_prg_bank:
    lda cur_prg_bank
    ldx #0
    rts
