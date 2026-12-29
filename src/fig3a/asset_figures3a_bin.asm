; sp.py asset: data/figures3a.bin
; symbol: figures3a_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures3a_bin fig3a
; figures3a_bin is the first byte of data/figures3a.bin. No length is stored after the data.

SECTION BANK_36

PUBLIC _figures3a_bin

_figures3a_bin:
    BINARY "../../data/figures3a.bin"
