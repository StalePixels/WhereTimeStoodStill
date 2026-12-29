; The loops of the view. view.h says what each is for.

SECTION BANK_17

PUBLIC _b_src, _b_dst, _b_shift, _b_flip, _b_cover
PUBLIC _cell_copy, _cover_and, _tile_cover

_b_src:   defw 0
_b_dst:   defw 0
_b_cover: defw 0
_b_shift: defb 0
_b_flip:  defb 0

; for (y = 8; y; --y, dst += 248) for (x = 8; x; --x) *dst++ = *src++;
; dst is a multiple of 8, so a row stays in its page of 256.
_cell_copy:
    ld hl, (_b_src)
    ld de, (_b_dst)
    ld a, 8
cell_row:
    push de
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    pop de
    inc d
    dec a
    jr nz, cell_row
    ret

; for (n = 8; n; --n) *dst++ &= *src++;
_cover_and:
    pop hl
    pop de
    ex (sp), hl
    ld b, 8
cover_byte:
    ld a, (de)
    and (hl)
    ld (de), a
    inc de
    inc hl
    djnz cover_byte
    ret

; For each of 16 rows: 16 bits of the cover, from bit b_shift of the column at b_cover on.
; The columns are 64 bytes apart. A 0 makes its pixel 3, which is no colour. With b_flip the
; hardware mirrors the sprite, so the bits are mirrored first.
_tile_cover:
    ld hl, (_b_src)
    ld de, (_b_dst)
    exx
    ld hl, (_b_cover)
    exx
    ld a, 16
tile_row:
    push af
    exx
    push hl
    ld d, (hl)
    add hl, 64
    ld e, (hl)
    add hl, 64
    ld c, (hl)
    ld a, (_b_shift)
    ld b, a
    push de
    ld d, 0
    ld e, c
    bsla de, b
    ld c, d
    pop de
    bsla de, b
    ld a, e
    or c
    ld e, a
    ld a, (_b_flip)
    or a
    jr z, tile_as_is
    ld a, e
    mirror a
    ld c, a
    ld a, d
    mirror a
    ld e, a
    ld d, c
tile_as_is:
    pop hl
    inc hl
    ld a, d
    and e
    inc a
    jr nz, tile_mixed
    exx
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    pop af
    dec a
    jr nz, tile_row
    ret
tile_mixed:
    ld b, 8
tile_pair:
    xor a
    rl e
    rl d
    jr nc, tile_low
    or 0xF0
tile_low:
    rl e
    rl d
    jr nc, tile_put
    or 0x0F
tile_put:
    exx
    ld c, a
    and (hl)
    ld b, a
    ld a, c
    cpl
    and 0x33
    or b
    ld (de), a
    inc hl
    inc de
    exx
    djnz tile_pair
    exx
    pop af
    dec a
    jr nz, tile_row
    ret
