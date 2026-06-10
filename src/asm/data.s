; binary asset data — CHR blobs live in switchable bank 6 (common CHR).
; Read them only with bank 6 mapped (load_bg_chr/load_spr_chr handle this).

    .export _bg_chr, _bg_chr_size
    .export _spr_chr, _spr_chr_size

.segment "BANK6"

_bg_chr:
    .incbin "bg.chr"
bg_chr_end:

_spr_chr:
    .incbin "sprites.chr"
spr_chr_end:

; sizes stay in the fixed bank so C can read them with any bank mapped
.segment "RODATA"

_bg_chr_size:
    .word bg_chr_end - _bg_chr
_spr_chr_size:
    .word spr_chr_end - _spr_chr
