; sp.py asset: data/figures5b.bin
; symbol: figures5b_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures5b_bin fig5b
; figures5b_bin is the first byte of data/figures5b.bin. No length is stored after the data.

SECTION BANK_41

PUBLIC _figures5b_bin

_figures5b_bin:
    BINARY "../../data/figures5b.bin"
