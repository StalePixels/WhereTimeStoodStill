; sp.py asset: data/ground2.bin
; symbol: ground2_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove ground2_bin ground2
; ground2_bin is the first byte of data/ground2.bin. No length is stored after the data.

SECTION BANK_102

PUBLIC _ground2_bin

_ground2_bin:
    BINARY "../../data/ground2.bin"
