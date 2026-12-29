# Tama Habit

A free pixel art pet that grows when a child keeps a good habit, for the FoloToy AI Passport (ESP32-C3, three
buttons, 240 x 320 screen).

**[Play it, install it, support it](https://lpyy3307.github.io/tama-habit/)**

![Screens of the app: picking an egg, home, calendar, garden, marble jar, collection, arcade and rooms](sim/screens.png)

> Test version: the pixel art version passed its tests in an emulator and has not been tried on a real
> device yet. Tama Habit is a home-made project. It is not made, checked or supported by
> FoloToy, and it has nothing to do with Bandai or Tamagotchi.

## How it plays

- **Pick an egg by its riddle.** There are eight: hamster, cat, bunny, dragon, otter, fox, panda and
  axolotl.
- **Choose the habit.** Hold OK at home and open Habit: reading, exercise, math, homework, music,
  languages, writing, art, clean teeth, tidy up, helping, early bed, fruit and veg, no screens, morning,
  or your own. The words and questions follow it, and a change keeps every tick.
- **Do it, then tick the day.** Down opens the calendar, OK puts a green tick on today. Only ticks make
  a monster grow: it hatches after 3 days, is big at 7 and super at 14. All eight take 112.
- **Four rooms.** Up walks to the next one, and OK plays there: ball, dance or a hello in the living
  room, a snack or soup in the kitchen, a bath or clean teeth in the bathroom, a story or a nap in the
  bedroom.
- **Four languages.** English, 简体中文, 繁體中文 and 日本語, chosen at the first start or in the menu.
- **Your own names.** Type them on the website, in any of these languages; they travel with Install or Update.
- **Presents.** Three for every monster, on days nobody knows in advance: 24 hats, glasses, scarves
  and more.
- **Garden.** Every week is a flower pot, and its plant grows with every tick. All seven days make a golden flower.
- **Marble jar.** Every tick drops a marble in the colour of the monster it fed.
- **Arcade.** Every tick brings 3 coins, and one coin plays one of six games for a minute: Snack Catch, Book Tower,
  Puddle Hop, Marble Cups, Monster Band and Missing Letter. At most 9 coins are saved, so playing always ends.
- **A missed day never takes anything away.**
- **One question after each tick** that fits the habit, such as "What do you think will happen next?", to talk over
  with someone at home.

| Screen | UP / DOWN | OK | Hold OK |
| --- | --- | --- | --- |
| Home | Next room (hold: collection) / Calendar (hold: arcade) | Play | Menu |
| Pick an egg | Other eggs | Choose it | |
| Calendar | A day; hold for a month; DOWN from today: garden, marble jar, arcade | Ticks today. Also adds a tick up to six days back; on a tick it asks: hold UP to take it away, OK to keep it | Back |
| Garden | Calendar / Marble jar | Choose a week: UP/DOWN move (hold: four weeks), OK opens its days, hold OK when done | Back |
| Arcade | Choose a game; UP from the first: marble jar | Open it, OK again pays a coin and starts | Home |
| In a game | Play | Play | Stop: the game waits, going on is free |
| Collection | Move; hold for the next page | Open a monster; put clothes on or off | Back |

## Install

Open the [website](https://lpyy3307.github.io/tama-habit/#install) in Chrome or Edge on a computer,
connect the device with USB-C and press **Install**, or **Update** when Tama Habit is already on it. Neither
button erases the ticks.

The first installation replaces the app that came with the device. Before you start, scan the QR code on
the device and keep its private link: FoloToy says that link restores the default app. We have not tried
it. Never share the link.

By hand, with any ESP32 flash tool:

| File | Flash address | Ticks |
| --- | --- | --- |
| `docs/install/tama-habit.bin` | `0x10000` | kept; only for a device that already runs Tama Habit |
| `docs/install/tama-habit-full.bin` | `0x0` | **erased** |

## Clock, backup and privacy

- The device forgets the time when it is switched off. **Menu > Wi-Fi clock** connects it once to the
  home Wi-Fi; after that it asks a public time server (`ntp.aliyun.com`, `pool.ntp.org` or
  `time.cloudflare.com`). The time zone is GMT+8. The Wi-Fi password stays in the device's flash,
  unencrypted, and is not part of a backup.
- **Menu > Backup** shows the whole record as a QR code. A photo of it is the backup, and the
  [backup reader](https://lpyy3307.github.io/tama-habit/play.html#backup) puts the ticks back
  on a connected device. The photo stays on your own computer.
- Tama Habit was called Book Monsters at first. The record on the device and the backup codes still use that
  name, so older ticks and photos keep working.
- No account, no ads. The app sends the reading record nowhere.

## Build

```bash
tools/test.sh                                  # tests on this computer
make -C sim test LVGL_DIR=<lvgl 9.5.0>         # plays the whole app through its keys
make -C sim web  LVGL_DIR=<lvgl 9.5.0>         # browser version, needs Emscripten
tools/test.sh firmware                         # device file, needs ESP-IDF 5.5.3
tools/make_site.sh                             # puts the website together in docs/
```

- `main/bd_games.*` the arcade: coins and games. To add a game, write its functions and one row of `BD_GAMES`
- `main/bd_core.*` rules, calendar and growth; `main/bd_pet.*` the monster at home, rooms and games
- `main/bd_habit.*` the sixteen habits and their words
- `tools/lang/words.txt` every text in the four languages; `tools/lang/words.py` makes `main/assets/bd_words.c` and the
  Chinese and Japanese fonts from it, also `site/fonts/names.bin` for typed names, and `main/bd_lang.*` looks them up
- `main/bd_ui.*` screens, drawn on 120 x 160 dots; `main/bd_pixels.*` makes each dot 2 x 2 pixels
- `main/bd_own.*` names typed on the website; `site/names.js` puts them into the app file, `sim/names_test.mjs` checks it
- `main/bd_net.*`, `main/bd_portal.*` Wi-Fi clock and phone set-up; `main/bd_backup.*` the QR record
- `tools/art/` draws every monster, room and thing in code and generates `main/assets/`: `body.mjs` is the body all pets
  share, `moves.mjs` holds every movement, and `main/bd_art.*` unpacks one picture at a time
- [`tools/art/MOTION.md`](tools/art/MOTION.md) is the standard for pets and movements. Read it before you draw or change one
- `site/` the website; the donation settings are in `site/config.js`

## Licences

The code is under the [MIT licence](LICENSE). It builds on
[FoloToy/ai-passport](https://github.com/FoloToy/ai-passport) (MIT), whose board support is in
`components/bsp`. The drawings and characters are free for personal use and may not be sold; see
[ART-LICENSE.md](ART-LICENSE.md). Other people's work in this repository is listed in
[THIRD-PARTY.md](THIRD-PARTY.md).
