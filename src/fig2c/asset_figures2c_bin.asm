; sp.py asset: data/figures2c.bin
; symbol: figures2c_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures2c_bin fig2c
; figures2c_bin is the first byte of data/figures2c.bin. No length is stored after the data.

SECTION BANK_35

PUBLIC _figures2c_bin

_figures2c_bin:
    BINARY "../../data/figures2c.bin"
