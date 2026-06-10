; binary asset data linked into the fixed bank

    .export _font_chr, _font_chr_size

.segment "RODATA"

_font_chr:
    .incbin "font.chr"
font_chr_end:

_font_chr_size:
    .word font_chr_end - _font_chr
