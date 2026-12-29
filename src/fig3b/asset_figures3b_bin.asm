; sp.py asset: data/figures3b.bin
; symbol: figures3b_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures3b_bin fig3b
; figures3b_bin is the first byte of data/figures3b.bin. No length is stored after the data.

SECTION BANK_37

PUBLIC _figures3b_bin

_figures3b_bin:
    BINARY "../../data/figures3b.bin"
