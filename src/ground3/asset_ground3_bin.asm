; sp.py asset: data/ground3.bin
; symbol: ground3_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove ground3_bin ground3
; ground3_bin is the first byte of data/ground3.bin. No length is stored after the data.

SECTION BANK_103

PUBLIC _ground3_bin

_ground3_bin:
    BINARY "../../data/ground3.bin"
