; sp.py asset: data/figures4a.bin
; symbol: figures4a_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures4a_bin fig4a
; figures4a_bin is the first byte of data/figures4a.bin. No length is stored after the data.

SECTION BANK_38

PUBLIC _figures4a_bin

_figures4a_bin:
    BINARY "../../data/figures4a.bin"
