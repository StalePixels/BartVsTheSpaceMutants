; sp.py asset: data/figures4b.bin
; symbol: figures4b_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures4b_bin fig4b
; figures4b_bin is the first byte of data/figures4b.bin. No length is stored after the data.

SECTION BANK_39

PUBLIC _figures4b_bin

_figures4b_bin:
    BINARY "../../data/figures4b.bin"
