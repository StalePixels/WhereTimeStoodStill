# Where Time Stood Still Enhancer

A mod of the Ocean and Denton Designs Spectrum game Where Time Stood Still for the ZX Spectrum Next, with 256-colour pictures. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE). It needs a Next with 2 MB of RAM.

<img src="docs/screenshots/dinosaur.png" width="256" height="192" alt="A large green dinosaur comes at the four under a cliff"> <img src="docs/screenshots/attack.png" width="256" height="192" alt="A flying reptile and a native at the wreck of the plane"> <img src="docs/screenshots/night.png" width="256" height="192" alt="The four sleep at night, with the menu open">

## Get the game

The game is on SPUN, the Next's package manager: [Where Time Stood Still Enhancer](https://spun.nextbestnetwork.com/catalogue/pb5qzv). On a Next with SPUN:

```
.spun get pb5qzv
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/pb5qzv/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/where_time_stood_still](https://www.stalepixels.com/dev/spooge/where_time_stood_still/).

## The game

A plane has come down on a plateau where dinosaurs still live. Jarret, the pilot, has to bring Clive, Gloria and Dirk home. They follow him, but they get hungry, thirsty and tired, and they have minds of their own.

## The original file

The first run downloads the original disk image through the Next's WiFi and saves it as `Where Time Stood Still.dsk`, beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

## Run it

Put `WhereTimeStoodStill.nex` on the SD card and open it in the browser of NextZXOS. The start takes about 20 seconds, because the program paints all the scenery from the original's pictures.

## Controls

The first page has the choice: 1 for keys that you choose, 2 for a Kempston joystick, 3 for the Sinclair keys, 4 for the cursor keys. 0 and then Y starts the game. With 1 you then press five keys, for left, right, up, down and fire.

| | |
|---|---|
| directions | the leader walks |
| fire | the leader shoots the way he looks |
| nothing | after a few seconds the four sit down and rest |
| SPACE | the menu |

In the menu the directions move the pointer, and fire presses what is under it. The four faces open the things of that person. There you use a thing, take what lies near, or pick a thing up with the pointer and put it down somewhere else. Fire beside the pictures, with a direction, moves the menu. The other entries of the first menu close it, pause the game, change between music and effects, and end the game.

When the leader dies the menu opens, and you choose who leads from then on.

## What is new

- The plateau, the people and the animals are in colour, by day, at dusk and at night.
- The window glides from step to step. The game itself keeps the speed and the rules of the original.
- The panel, the menus and the messages stand over the picture in colours of their own.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/WhereTimeStoodStill.nex` and `make release` builds `build/release/WhereTimeStoodStill.nex`. The build does not need the original disk image.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
