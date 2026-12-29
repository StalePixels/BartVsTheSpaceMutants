# The map of the original

The Simpsons: Bart vs. the Space Mutants, Ocean, 1991, the Erbe release on a +3 disk with two sides, 216320 bytes each. It is a game for the 128K. Addresses are hexadecimal, and are those of the game when it runs. Where an address is different in each level, the one here is of level 1.

## The disks

Extended images. Track 0 has the boot sector, a Speedlock text and the directory, and track 1 is the protection. Tracks 2 to 39 have 10 sectors of 512 bytes, numbered 81 to 8A, with plain data. `tools/map/orig.py` reads them.

- Sector C8 of track 0 has the names of the files, 8 bytes each.
- Sector CA has a byte for each sector from track 2 on: the number of its file in bits 0 to 5. Bit 7 is a deleted file. The sectors of a file are not always together, and come in the order of the disk.

| File | Loaded at | What |
|---|---|---|
| BOOT | 5B00 | 38D bytes of it go to 8190 and stay |
| 0 | 4000 | the loading screen |
| 7 | bank 1, C000 | music and effects |
| n1 | 5B15 | level n: keys, texts, code of the start, colours of the blocks |
| n2 | 8520 | the program |
| n3 | bank 7, DB00 | pictures of things |
| n4 | bank 3, C000 | things: code, scripts, lists |
| n5 | bank 4, C000 | the level |
| n6 | bank 6, C000 | the level |

Side 1 has levels 1 and 2, side 2 has levels 3 to 5.

## Time

Interrupt mode 2, by a JP at 8181. In a level the interrupt does one pass of the game, 50 in a second, and the main program waits. A turn of the picture holds the game for 10 interrupts. A pass: the other of two screens shows, the keys, then the camera, touch, Bart, the things, and the drawing.

## Controls

Three sets of five keys, each a port and a mask, in the order fire, up, down, left, right: at 5B15 SPACE Q A O P, at 5B24 0 9 8 6 7, at 5B33 5 4 3 1 2. Fire of a set in the title starts the game with that set.

## Bart

He has two parts: the upper one is the thing at B11C and the lower one, 16 lines down, is at B138. x is a word at B129, with a fraction at B128. y is at B12F, with a fraction at B12E. The ground is y = A0.

- He walks 1 pixel in each pass, and 2 when the run flag (AD9F) is set. Up sets that flag and no up clears it, while fire is not held.
- Up starts a jump: speed FC60 (8.8, so 3.6 pixels up), and for the next 10 passes no gravity. When up is let go in the air, the gravity starts at once. The gravity is 60 (8.8) in each pass.
- A new jump needs up to be let go, and Bart on the ground.
- Floors are at BA5B, 6 bytes each, sorted by x: from, to (high byte first), a kind, and y. When he falls, a floor stops him when he would pass it in this pass. In level 1 a kind other than 0 throws him up again, at speed F980. In levels 2 to 4 a floor at the height of the ground stops nothing: with bit 7 in its kind it hurts Bart when he has stood on it for four passes, also when nothing else can.
- With no floor under him he falls, with a start speed of FF in the high byte.

- In level 3 a jump starts at speed FC00.
- Between D78 and 217F of level 1 he is on a skateboard: left and right change his speed.
- Level 2 has stairs from D3E, 1CD0 and 355D, each A0 pixels long, where he goes up a pixel for each pixel to the right.
- In level 4 a cell with colours 38 is a wall and a floor, in level 5 one with colours 78. A cell with 7F in level 5 stops him with its upper part.
- When he is hurt, the game stands still for 50 passes, and he walks back to the last checkpoint. For 100 passes nothing hurts him. The checkpoints are a list of x.

| Level | Time at the start | After it ran out | Goals |
|---|---|---|---|
| 1 | 500 | 500 | 20 |
| 2 | 546 | 300 | 20 |
| 3 | 400 | 300 | 20 |
| 4 | 546 | 300 | 4 |
| 5 | 800 | 800 | 16 |

A unit of time is 50 passes. The time that is left at the end of a level is points, 10 for a unit. When all goals are done, the way to the end of the level is free.

## Things

Nine at most, 28 bytes each, from AF00.

| Offset | What |
|---|---|
| 0 | bit 7 is live, bit 3 hidden, bit 2 looks the other way |
| 1 | bits 0 to 2: how the frames follow x, 0 not, 1 with a copy for 4 pixels, 3 for 2, 7 for 1 |
| 2 | kind |
| 3 | address of its entry in the list, or 0 |
| 5 | passes to the next action |
| 6 | number of a thing that goes with it |
| 7 | address in its script |
| 9 | what is added to the x speed in each pass, with a sign |
| A | x speed, 8.8 |
| C | x: a fraction and a word |
| F | what is added to the y speed |
| 10 | y speed, 8.8 |
| 12 | y: a fraction and a word |
| 15, 16 | passes to the next frame, and where that starts again |
| 17, 18 | frame, and count of frames |
| 19 | address of its frame table |
| 1B | bit 7: Bart can touch it. Bits 0 and 1: hits |

**A frame** is 3 bytes: an address, then height in bits 2 to 7 and width in bytes less 1 in bits 0 and 1. A row has a mask and a pixel byte for each byte of width: screen AND mask OR pixels.

**The list** of a level has 10 bytes for each thing, sorted by x: x, the x to put it, y less 20, two bytes, kind, 0, and flags (bit 5: it is out, bit 7: it comes again). A thing comes when its x is in a window around the camera, and goes when it leaves.

## Scripts

A kind has a script, from the table at CCB9 (CF7E, C431, C3F5 and C410 in levels 2 to 5). A script is a row of actions: a word, then arguments. A word of 0 and a byte is a wait of that many passes. Any other word is the address of the action's code. The five levels have the same actions at other addresses, and `tools/map/scripts.py` knows an action by its code.

| Arguments | What the action does |
|---|---|
| word | go on at that address |
| word | call its own code there |
| word | y speed, and the fraction of y |
| word | x speed |
| byte | y acceleration, or x acceleration |
| word | one frame, or a table with one frame |
| word, byte | a frame table, and how frames follow x |
| word, 2 bytes | a frame table, passes for each frame, count of frames |
| word | when y is above that, wait one pass and look again |
| word | when Bart is to the right, go on, or else jump there |
| x, y, kind | put a new thing beside this one. With bit 7, a thing that Bart cannot touch |
| 3 words | write the spray, at a place and with a size, when it was hit |
| none | Bart can touch it, or cannot |
| none | hide, show, look left, look right, stand still |
| none | go away, or go away and never come again |
| none | one hit less, or set 2 hits |
| byte | become another kind, and keep the height in the list |

## Touch

A thing with bit 7 of 1B has a box, by kind, and an action when Bart is in it. The boxes are 3 bytes and more at D65E, and the first byte finds the action at D62C.

The things are looked at in the order of their places. When one becomes another kind, the original looks at no more of them in this pass. An action that comes from a shot looks at Bart's shot: a thing in the last place in levels 1 and 4, and one of its own, at 9536, in level 3.

## What only one level has

- **1:** three shops, a whistle and a wrench at one place each, and doors for the key. At the end somebody throws bombs. A rocket takes one of his hits.
- **2:** platforms that fall after some jumps, doors that work once, and things that pop up or break when Bart lands on them. A hat falls when he jumps on its owner. At the end a ball drops: Bart jumps against it from below, and it goes up to the guard.
- **3:** a fair. Games at C6CB and C8CA of its scripts cost a coin, which Bart chooses in the menu. In one he throws at smileys, in one at balloons. In the third he turns nine doors, each of which turns others, until all are pink. At the end he jumps on something four times.
- **4:** ground that hurts, with things that carry him over it, and things that leap in one of eight orders at DB34.
- **5:** five floors and a basement. A lift is called with fire and takes some time to come. The doors ask for a number, which is on a sign on the same floor. Bart carries four rods at most, and leaves one in each 32 passes in the basement. The last one ends the game, and the picture with its map at 605B and its cells at 655B stays.

**The helper.** What an alien leaves gives a letter of a name, in levels 1 to 4. With all letters the one with that name helps at the end of the level: in levels 1 and 4 by a place in the list, in 2 and 3 by a script that looks at the count.

## The background

A level is 20 cells high, and a row of columns that `tools/map/level.py` reads: from C000 in bank 4, and a second part in bank 6. In a column, top to bottom, a byte with bit 7 starts a run: bits 0 and 1 and the next byte are the cell, bits 2 to 6 the length less 1. Any other byte and the next one are a cell, high byte first. A run ends with its column.

A cell is 9 bytes: 8 lines, then its colours. The cells are at 5B42, and at 5B5D in level 3. The last room of level 5 has its own at 655B.

The screen does not scroll smoothly. It shows 32 columns, and turns by 21 of them (A8 pixels) when Bart is near an edge. The first 38 screens are in bank 4, the others in bank 6.

## Bart's pictures

The upper part is 3 bytes wide and 16 lines high, the lower part 3 bytes and 15 lines, both as other frames. The program puts the address into entries 0 and 1 of the table at B000, from lists of 8, one for each pixel that he moves: B7CE, B7DE and B7EE for the upper part (with a key, standing, looking about), and for the lower part B7FE (32 to walk), B83E (standing) and B84E (in the air). To look left, the same picture is turned.

## Sound

All in bank 1, for the AY. C000 starts a tune, C003 plays a tick of 1/50 s, C006 is silence, C009 starts an effect. Tune 0 is that of the title and the talk before it. A level has effects only.

A tune is 7 bytes from D0D8: ticks of a step, and the lists of three channels. In a list a byte below 80 is a pattern, with its address at D0E6. FF and a byte: notes up by that. FE and a count: play what follows so many times. FD: from the start. FC and an address: go on there.

In a pattern a byte below 80 is a note, with its period at C4AD. B0 to DF take an arpeggio from C56D, E0 to FF an envelope from C6C4, with its speed in the byte before it. 80 is silence and 8F a hold. 81 to 83 are the vibrato off, on, and at half speed, and 88 sets it. 84 is a slide. 85 and 86 move the note at each step. 87 ends the pattern. 89 moves all notes. 8A to 8C are tone, noise and both. 8D, 90 and 91 are noise at the start of a row. 8E ends the tune. 92: each row has its length after it. 93 and a byte: one length for all.

An effect has 17 bytes, with its address at CA8C: ticks in all, ticks of a part, tone of channel A and of C, high byte of the envelope's period, mask of the mixer, what the tones slide by in each tick, their directions (80 up, 00 none, else down), count of parts, 1 for a random start, and the shape of the envelope.
