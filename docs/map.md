# The map of the original

`Where Time Stood Still.dsk`, 155648 bytes: Where Time Stood Still, Denton Designs for Ocean, 1988, for a 128K Spectrum. This page says what is in the file and how the game plays. Addresses are those of the running game. `3:0xC100` is address 0xC100 with bank 3 in. `tools/map/memory.py` gives that memory with the place of every byte in the file.

The engine is that of The Great Escape. A published disassembly of that game, [dpt/The-Great-Escape](https://github.com/dpt/The-Great-Escape), explains many of its ideas.

## The disk

Track 0 has the boot sector and a protected loader. From track 1 on, each track has 5 sectors of 1024 bytes with plain data. T is a place in that data, without the track headers.

| T | Length | In memory |
|---|---|---|
| 0 | 0x1C00 | 0x4000: the loading screen, then 256 zeros |
| 7168 | 0x4000 | bank 0 |
| 23552 | 0x4000 | bank 1. The first 0x1000 are zero |
| 39936 | 0x57FB | 0x6805 to 0xBFFF |
| 62464 | 0x4000 | bank 3 |
| 78848 | 0x4000 | bank 4. The game's data starts at 0xC2D0 |
| 95232 | 0x4000 | bank 6 |
| 111616 | 0x2500 | bank 7, from 0xDB00. Below it is the second screen |

The tape version has the same data at the same addresses. It has digits at 0xBF86 that are zero here. No code uses them there: the start copies the game's own data over them.

## Memory in use

| Address | What |
|---|---|
| 0x5B00 | 24 columns of a text window that is drawn here first |
| 0x6505 | 24 rows of 32: the cells of the whole screen, with the panel. A copy of 0:0xC000 |
| 0x6811 | the reader of the chosen controls, 71 bytes, copied there by the menu |
| 0x7000 | the player of music and effects |
| 0x8000 | each byte mirrored, for pictures that face the other way. 0x8100, 0x8200: the edge of a mask for each byte |
| 0x8300 | 8 records of 32 bytes: who is near the window. The first is the leader |
| 0x8501 | a record for the parts of an animal, and for a thing on the ground |
| 0x8521 | the mask of a picture, 4 bytes in 48 rows. Also a buffer for unpacking |
| 0x8CFB | a buffer of 8 bytes |
| 0x8D04 | the state of the game, see below |
| 0x8D5D | the screen address of each of 144 rows of the window |
| 0xAE10 | the picture of the window: 28 bytes in 144 rows, and 8 more. The menu's code is here before that |

## The order of a pass

The main loop is 0x86A2 to 0x8712. The counter of passes is at 0x8D1C.

1. 3:0xD603, on every 32nd pass: hunger, thirst and strength of the four.
2. 3:0xDCB9: who is too far from the window leaves the records. The limit is 13 cells before it, 41 after it across and 31 down.
3. 3:0xDC0B: who is within 8 cells comes into a free record.
4. 3:0xE187, twice: the next one of the 46 who is not in a record goes one step on his way.
5. 3:0xDED5: everyone in a record thinks.
6. 0x8B81: the controls.
7. 3:0xFB9B: the bomb, then the nine places where something happens.
8. 0x8ED8: everyone moves by one step of his movement.
9. 0x98FF: the window moves with the leader, and the picture goes to the screen.
10. 0:0xF5DD: the Spectrum's colours for a part of the scenery on three maps. 0x8C47: the colour of the window.
11. 3:0xE6B3, 3:0xC21B: arrows, spears and bullets.
12. 0xA6F4: all people, things and shots from back to front.
13. 0:0xF2AB: the panel. 3:0xC8D4: the menu of actions.
14. 0xAA94: the box with a message.

When the leader's movement is 8 or more (dead), the game ends its pass with a choice of the next leader.

## The state

| Address | What |
|---|---|
| 0x8D04 | the score, 5 digits |
| 0x8D0A | who is the leader, 0 to 3 |
| 0x8D0B | the count of the bomb. Bit 7: at the right place |
| 0x8D0C | who was taken prisoner. Bit 7: he is free |
| 0x8D0D to 0x8D0F | the states of the places: 0xFF is over |
| 0x8D10 | the end of the game was reached |
| 0x8D11 | the turns of the rope that was cut |
| 0x8D14, 0x8D15 | the day of the month and the month. 0x8D15 is used by a place too |
| 0x8D1B | passes with no key. 0xFF after 0x41 of them: the leader is asleep on his feet |
| 0x8D1E | the last byte for port 0x7FFD. Bit 3: which screen shows |
| 0x8D1F | the map, 0 to 15 |
| 0x8D20 | the controls: 0 to 8 a direction, +9 with fire |
| 0x8D22 | the menu: 1 opens, 2 closes, 3 is open; 8, 0x10, 0x18 the same for the things |
| 0x8D23 | the pointer, x and y |
| 0x8D25 to 0x8D3A | messages that wait: number and who, 8 at most |
| 0x9630 | where the window is in the picture buffer |
| 0x9631 | the window is 4 pixels off |
| 0x9632 | rows from 0 to 7 inside a cell |
| 0x9633, 0x9634 | the window's cell, across and down |
| 0xBF2A | the clock, in frames. It turns at 0x3000 |
| 0xBF2E | the colour of the window. Bits 6 and 7: it is to change |

A record at 0x8300:

| Byte | What |
|---|---|
| 0 | who, 0 to 45. Bit 7: being worked on |
| 1 | what he does: an index of 3:0xDF46. 8 and more: he does not think. Bit 6: he cannot turn |
| 2, 3 | his aim, x and y |
| 4 | passes until he thinks again |
| 5 | whom he fights: the low byte of that record. 0xFF: nobody |
| 6 | |
| 7, 8 | the table of movements, in bank 1 |
| 9, 10 | the movement |
| 11 | the step of the movement. Bit 7: it plays backwards |
| 12 | what he wants to do now. Bit 7: from the start |
| 13 | bits 0 and 1 the direction: 0 up, 1 right, 2 down, 3 left of the map's axes. Bits 2 and 3 the way he moves: 4 crawls, 8 climbs or swims, 12 falls, 16 is in deep ground |
| 14 to 19 | x, y and height, as words |
| 20 to 23 | the place in the picture, across and down |
| 24 | bit 7: to be drawn. Bit 6: blocked. Bit 5: which way he turns |
| 25, 26 | the table of his pictures |
| 27 | the picture. Bit 7: mirrored |
| 28, 29 | width in bytes + 1, and height |
| 30 | the map |
| 31 | the bank of his pictures |

## Place and picture

A place x, y, height is at pixel 2 * (0x200 + y - x), 0x607 - x - y - height of the map: 0xC362. The window has 28 x 18 cells. The picture buffer moves by 4 pixels across and 2, 4, 6 or 8 rows, by the leader's movement: the table at 0x9963.

There are 13 maps in 4 rows of 4: 1 to 11, 13 and 14. The corners 0, 12 and 15 are empty. Together they are one picture of the whole plateau. Each has 256 x 128 cells less the window. At x cell 228 the next map begins, at 242 and more the one before; at y cell 108 and 128 the one below and above. 3:0xDB0B moves everyone by the size of a map: 0x1C8 for each axis across, 0x1B0 down.

| Table | What |
|---|---|
| 1:0xD000 | for each map: address of the plan of its ground, then what is added to x and y before the look-up. The plan is packed: bit 7 is a count for the byte after it. It fills 64 x 64 bytes at 1:0xC000, by rows of y, one for each 16 x 16 units: a height or a kind of ground |
| 0:0xE8A3 | for each map, 4 bytes: a word with the address of a list, and one of the same list the other way round. The list gives each of 256 numbers a large tile. First byte: the last number with a large tile below 256, the ones after it have 256 added. Then pairs of first tile and count (0 is 256), until count 0xFF. The first number always gets tile 4 |
| 4:0xC2C0 | the large tiles of masks, 16 numbers each |
| 0:0xC8F0 | the large tiles of the scenery, 4 x 4 numbers of small tiles, by rows |
| 0:0xE840, 0:0xE864 | where the small tiles of a large tile start: limit and first number, for large tiles below and above 256. 0xFF counts as 0xFE |
| 4:0xCD40 | the small tiles, 8 bytes |
| 7:0xDB00 | for each map: the masks and the walls, ready to use, and the map of large tiles, packed (0xFF, count, number) |
| 6:0xC76A | for each map: the trees and rocks that are put on it. A count, then column, row (both signed), a height with bit 7 if there is one, and the number of the group |
| 6:0xD482 | the addresses of the groups: count and numbers of masks (8 bytes each at 6:0xDDD4), count and numbers of walls (4 bytes each at 6:0xDF24), the map that has its large tiles, width, height, numbers by rows. 0 is no tile |
| 4:0xF678 | the tiles of masks, 8 bytes |
| 4:0xFE28 | the addresses of the masks: width, then tiles |

A mask in use (4:0xC000) has 8 bytes: number, low and high column, low and high row, x, y, height. It hides a thing as in The Great Escape. A wall in use (3:0xC000) has 4: low and high x, low and high y, in units of 4.

## The ground

0x9133 compares the height of the ground with that of the feet. Numbers below 0x72 are heights.

| Number | What it does |
|---|---|
| below 0x72 | up to 1 above or below: he walks on. 2 to 6 lower: the leader jumps down. 7 and more lower: he falls. Higher: it blocks |
| 0x72 | a ledge: it goes on at certain x only |
| 0x73 | only the leader can go here |
| 0x74 | only animals |
| 0x75 | the bridge of rope: it breaks under Clive |
| 0x76 | the others turn round |
| 0x77 | the place where a man is taken |
| 0x78 | an edge: the first 28 people turn back, others fall |
| 0x79, 0x7A | a place to climb, for two directions |
| 0x7B | swamp: the leader sinks slowly |
| 0x7C | shallow water |
| 0x7D | flat again |
| 0x7E, 0x7F | deep water and its bank |

## The four

Each has 8 bytes at 3:0xD5C4 + 8 * number: strength, food, water, shots, not used, patience. The limits are 32 bytes on. The byte before the strength is what a wound takes from. Every 32nd pass each value rises or falls by 1, by what he does. At 32 and at 16 above a limit a message says so, and with no food or water left the strength goes down. At strength 0 he dies.

- Strength: the first byte. A wound takes 12 from the bar, an arrow 2.
- A bar in the panel is strength, food or water of the leader: value * 8 / 256.
- The others follow the leader. One who is weak, hungry or afraid says so, and leaves when his patience is over: his state is then a walk along the paths, as the natives do.

## People

There are 46 in 3:0xEB05, 8 bytes each: number and flags, state and flags, map, x, y, height, path and step.

| Number | |
|---|---|
| 0 to 3 | Jarret, Gloria, Dirk, Clive |
| 4 to 15 | natives of three tribes |
| 16 to 19 | |
| 20 to 27 | large animals, in three parts |
| 28 to 39 | small animals |
| 40 to 44 | what cannot be pushed |
| 45 | the one at the bridge |

A path (3:0xED68) has a first number and a count. A step is 3 bytes at 3:0xEDB0: map, x, y. Someone who is not near goes up to 4 units towards it, twice in 46 calls.

## Things

There are 20 in 3:0xECD9, 7 bytes each: map and flags, x, y, height, column, row, and one more. Bit 5 of the first byte: someone carries it, and the low bits say who. The bag shows four of the leader's things, and what lies near.

A thing can be taken, dropped, given and used. What a thing does is in 3:0xF866, below.

## Nine places

3:0xFB1E has 5 bytes for each: map, low and high x, low and high y. 3:0xFB4B has what happens there.

| | |
|---|---|
| 0 | the gift to the chief: thing 11 gives points and more |
| 1, 2 | on the bridge, and before it: the one there wants thing 9. He pushes the leader off |
| 3 | one of the four is taken prisoner |
| 4 | he is put to death, unless thing 10 is given. There are messages at 0x40, 0x80 and 0xC0 |
| 5 | where the bomb is to go: thing 16 |
| 6 to 8 | the leader does not want to go on: at y 0x9C, 0x2A and 0x96 |

## Score

| Points | For |
|---|---|
| 5, then 100 | the first visit to the chief, and his gift |
| 50 | after that |
| 5 | one is taken |
| 100 | he is free, or the bridge is open |
| 100 | the bomb went off at its place |
| 15 | someone hit by a shot |
| 40, 20 | a large and a small animal killed |

At the end each of the four who is there adds a number for the days that it took.

## Time

The clock counts frames in the interrupt. A day has 0x3000 frames, 245 seconds. So it has 24 hours of 512 frames. At 6 the day begins, at 20 the night. 0:0xF465 turns the date with four pictures.

Nothing else paces the main loop. The time of a pass, in T-states of the 128K, measured and rounded:

| | |
|---|---|
| each one in the window | 113500 |
| each other one who is near | 18000 |
| the window moves | 149000 |
| from the sum | -57000 |

So the four alone in the window make about 8 passes a second, and 6 when they walk.

## Controls

The menu has 1 the keys that the player chooses, 2 Kempston, 3 Sinclair, 4 cursor, and 0 the start. SPACE opens the actions. With the menu open, the directions move a pointer by 6 pixels and fire presses what is under it.

## Pictures of people

3:0xEAC8 has 5 bytes for each of 12 kinds: the bank, the table of pictures, the table of movements. A picture has 6 bytes: width in bytes + 1, height, address of its pixels, address of its mask. Rows go from the top. In a mask, 1 is what is behind. A picture of 2 bytes across has no mask, and its fourth word is not used: the game makes one from the first and the last pixel of each row, with the tables at 0x8100 and 0x8200. All face one way; bit 7 of the number mirrors them.

| Kind | Who | Bank |
|---|---|---|
| 0 to 3 | the four | 1, 6, 1, 0 |
| 4 | natives | 6 |
| 5 | the snake of the swamp | 6 |
| 6 | the flying one | 1 |
| 7 | the large animals, front and tail as two pictures | 6 |
| 8, 9 | the two small animals | 6 |
| 10 | rocks that roll | 0 |
| 11 | the rope of the bridge | 1 |

## Texts

0x7B7D has the addresses of 37 messages. A letter is a number: 0 is O, then 1 to 9, A to N from 10, P to Z, 0x23 a space, 0x24 a full stop, 0x25 an apostrophe. 0xFE is a new line, 0xFF ends, 0xF8 to 0xFD move the start of the line. The messages have a font of 4 x 6 pixels at 3:0xDA8A, 3 bytes each. The menu has 8 x 8 pixels at 0xB131. The panel is 32 x 24 numbers at 0:0xC000, with tiles of 9 bytes at 0:0xED25: 8 of pixels and the colour.

## What someone does

Byte 1 of a record is an index of 3:0xDF46:

| | |
|---|---|
| 0 | goes along his path. The small animals start again at its end |
| 1 | follows the leader, 6 units away. Now and then he stands still |
| 2 | walks round the leader |
| 3 | goes to a thing, takes it, or leaves it |
| 4 | goes to the end of the rope |
| 5 | swings on the rope |
| 6 | holds the rope |
| 7 | goes the way that byte 6 says |
| 8 | dead |
| 9 | stands still |

## What the things do

| | |
|---|---|
| 0 | the rucksack: it opens, with four places |
| 1 to 4 | bottles: water for all four |
| 5 | food for all. Beside deep water its owner then goes there |
| 6 | half fills each empty bottle that the owner has |
| 7 | fills them |
| 8 | shots for all |
| 9 | water for all, and it is gone |
| 10, 11, 15 | nothing: they are given at a place |
| 12 | the watch: says the hour |
| 13 | the rope: someone goes to its end |
| 14 | the first value of all: what a wound takes |
| 16 | the bomb: 127 passes |

## Faults of the original

- Whoever leads, his strength falls by the hunger and thirst of number 0.
- Someone who looks along x and sees nobody looks once more from a place that is read from the leader's aim.
- The bomb in the rucksack goes off where the rucksack is, and only the first pass knows it.
- When the chief takes a gift and is not near, a byte of an empty record changes.
- The plan of map 14 goes over the end of memory. The last 412 numbers come from the ROM. They are at the lower edge, which nobody sees.

## Sound

The interrupt plays three voices on the AY, 50 times in a second. A request at 0x7002 starts a part of the music: 1 for the first page, 14 for the game, 4 for no music. Effects are heard only in part 4. A request at 0x7006, 0x701F or 0x7038 starts one in voice 0, 1 or 2.

| Address | What |
|---|---|
| 0x7003 | the three voices, 25 bytes each: frames to the next effect, that effect, the request, the aim of the pitch, the pitch, its speed, what the envelope adds, the period, the age of the note, then the instrument |
| 0x70BF | the routine of each part. Parts 5 to 14 set the instruments, 15 to 25 play, 26 goes back to 14. Parts 2 and 3 repeat for the first page |
| 0x70FB | the steps of each part. A step is 10 frames |
| 0x71B2 to 0x7590 | the patterns, one byte for a step. 0: nothing. Bit 7: the pitch slides there. In voice 0 the high four bits choose the envelope |
| 0x777D | the instruments, 8 bytes: speed, when the envelope begins, one more, the envelope of the pitch, that of the volume, frames for each step of it, the mixer |
| 0x7795 | the effects, 16 bytes: frames, the next effect, aim, pitch, speed, then as an instrument |
| 0x7995 | envelopes of the pitch, 16 steps |
| 0x7A45 | envelopes of the volume, 16 steps |
| 0x7AA5 | 48 periods: an octave in quarters of a semitone |

## Menus

| Address | What |
|---|---|
| 3:0xC899, 3:0xC8A6 | the two windows, 13 bytes: width and height of what shows, column, where it begins, full width and height, then addresses |
| 3:0xD088, 3:0xD0B0 | their entries, 8 and 10 of 5 bytes: picture, x in bytes, y in rows, who may press it, what it does |
| 3:0xD106 | the pictures that are made of tiles: colour, then 3 x 3 tiles for a face or 3 x 2 |
| 3:0xD218 | the tiles |
| 0:0xF57E, 0:0xF586 | the calendar of the panel: two tiles for the name of each month, then 3 rows of 4 |
| 3:0xCD0F | what each action does |
| 6:0xF1B1 | the pictures of the things, 6 bytes each like those of people |
| 3:0xEA58 | the texts of the last page, with places for days and score |

## Not yet clear

- The use of the byte 6 of a person's 8 values, and of the ones that are 0xFF.
- The jumps out of the program that `tools/map/trace.py` prints as low jumps.
- What `tools/map/check.py` still lists.
