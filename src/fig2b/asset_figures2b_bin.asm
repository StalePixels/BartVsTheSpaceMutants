; sp.py asset: data/figures2b.bin
; symbol: figures2b_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures2b_bin fig2b
; figures2b_bin is the first byte of data/figures2b.bin. No length is stored after the data.

SECTION BANK_34

PUBLIC _figures2b_bin

_figures2b_bin:
    BINARY "../../data/figures2b.bin"
