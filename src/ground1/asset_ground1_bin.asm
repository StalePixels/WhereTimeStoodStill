; sp.py asset: data/ground1.bin
; symbol: ground1_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove ground1_bin ground1
; ground1_bin is the first byte of data/ground1.bin. No length is stored after the data.

SECTION BANK_101

PUBLIC _ground1_bin

_ground1_bin:
    BINARY "../../data/ground1.bin"
