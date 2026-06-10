; binary asset data linked into the fixed bank

    .export _bg_chr, _bg_chr_size
    .export _spr_chr, _spr_chr_size

.segment "RODATA"

_bg_chr:
    .incbin "bg.chr"
bg_chr_end:
_bg_chr_size:
    .word bg_chr_end - _bg_chr

_spr_chr:
    .incbin "sprites.chr"
spr_chr_end:
_spr_chr_size:
    .word spr_chr_end - _spr_chr
