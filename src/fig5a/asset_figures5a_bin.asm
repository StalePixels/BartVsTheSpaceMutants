; sp.py asset: data/figures5a.bin
; symbol: figures5a_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures5a_bin fig5a
; figures5a_bin is the first byte of data/figures5a.bin. No length is stored after the data.

SECTION BANK_40

PUBLIC _figures5a_bin

_figures5a_bin:
    BINARY "../../data/figures5a.bin"
