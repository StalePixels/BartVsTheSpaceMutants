; sp.py asset: data/figures2a.bin
; symbol: figures2a_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures2a_bin fig2a
; figures2a_bin is the first byte of data/figures2a.bin. No length is stored after the data.

SECTION BANK_33

PUBLIC _figures2a_bin

_figures2a_bin:
    BINARY "../../data/figures2a.bin"
