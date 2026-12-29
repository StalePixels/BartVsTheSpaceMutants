; sp.py asset: data/figures1a.bin
; symbol: figures1a_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove figures1a_bin fig1a
; figures1a_bin is the first byte of data/figures1a.bin. No length is stored after the data.

SECTION BANK_31

PUBLIC _figures1a_bin

_figures1a_bin:
    BINARY "../../data/figures1a.bin"
