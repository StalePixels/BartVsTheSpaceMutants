; sp.py asset: data/figures1b.bin
; symbol: figures1b_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures1b_bin fig1b
; figures1b_bin is the first byte of data/figures1b.bin. No length is stored after the data.

SECTION BANK_32

PUBLIC _figures1b_bin

_figures1b_bin:
    BINARY "../../data/figures1b.bin"
