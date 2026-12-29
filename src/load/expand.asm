; The loops of the start. load.c says what each is for.

SECTION BANK_18

PUBLIC _x_dst, _p_bits, _p_floor, _p_grain, _p_looks, _paint_cell
PUBLIC _f_pix, _f_mask, _f_was, _f_colour, _figure8

_x_dst:     defw 0
_p_bits:    defw 0
_p_floor:   defw 0
_p_grain:   defw 0
_p_looks:   defw 0
_rows_left: defb 0

; 8 rows of 8 pixels of the scenery. The bits have 5 bytes in a row, with an empty row above
; them and an empty byte before each row, so that the pixel above and left is always there.
; The floor has 4 bytes in a row, the grain 8. The five bits of a pixel are its place in
; `looks`, which starts on a page of 256:
; for (y = 8; y; --y, bits += 5, floor += 4, grain += 8) for (x = 8; x; --x)
;     *dst++ = looks[floor bit << 4 | bit << 3 | bit above and left << 2 | 2 bits of grain];
_paint_cell:
    ld a, 8
    ld (_rows_left), a
    exx
    ld a, (_p_looks + 1)
    ld h, a
    ld de, (_x_dst)
    exx
pc_row:
    ld hl, (_p_bits)
    ld e, (hl)                  ; E this row
    ld bc, -6
    add hl, bc
    ld a, (hl)
    rra
    inc hl
    ld a, (hl)
    rra
    ld d, a                     ; D the row above, one pixel to the right
    add hl, 10
    ld (_p_bits), hl
    ld hl, (_p_grain)
    ld b, (hl)
    inc hl
    ld c, (hl)
    add hl, 7
    ld (_p_grain), hl
    ld hl, (_p_floor)
    ld a, (hl)
    add hl, 4
    ld (_p_floor), hl
    ld h, a                     ; H the floor
    ld l, 8
pc_pixel:
    xor a
    sla h
    rla
    sla e
    rla
    sla d
    rla
    sla c
    rl b
    rla
    sla c
    rl b
    rla
    exx
    ld l, a
    ld a, (hl)
    ld (de), a
    inc de
    exx
    dec l
    jr nz, pc_pixel
    ld a, (_rows_left)
    dec a
    ld (_rows_left), a
    jr nz, pc_row
    exx
    ld (_x_dst), de
    exx
    ret

_f_pix:     defb 0
_f_mask:    defb 0
_f_was:     defb 0
_f_colour:  defb 0

; 8 pixels of someone, 4 bits each. A pixel that is set has the colour, or the one after it when
; the pixel before it is not set. One that is not is 3 when the mask has it, else 0.
; for (x = 8; x; --x) { nibble = pix bit ? was ? colour : colour + 1 : mask bit ? 3 : 0; was = pix bit; }
_figure8:
    ld a, (_f_pix)
    ld e, a                     ; E the pixels
    ld hl, _f_was
    ld a, (hl)
    ld (hl), e                  ; bit 0 is the last pixel, for the next 8
    rra
    ld a, e
    rra
    cpl
    and e
    ld d, a                     ; D the pixels with nothing before them
    ld a, (_f_mask)
    ld c, a                     ; C the mask
    ld a, (_f_colour)
    ld b, a                     ; B the colour
    ld hl, (_x_dst)
    ld a, 4
f8_pair:
    push af
    call f8_one
    swapnib
    ld (hl), a
    call f8_one
    or (hl)
    ld (hl), a
    inc hl
    pop af
    dec a
    jr nz, f8_pair
    ld (_x_dst), hl
    ret
f8_one:
    sla c
    sbc a, a                    ; 0xFF when the mask has it
    and 3
    sla e
    jr nc, f8_empty
    ld a, b
    sla d
    ret nc
    inc a
    ret
f8_empty:
    sla d
    ret
