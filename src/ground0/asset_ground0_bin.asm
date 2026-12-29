; sp.py asset: data/ground0.bin
; symbol: ground0_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove ground0_bin ground0
; ground0_bin is the first byte of data/ground0.bin. No length is stored after the data.

SECTION BANK_100

PUBLIC _ground0_bin

_ground0_bin:
    BINARY "../../data/ground0.bin"
