# Cool Boarders 2 Remastered

**Cool Boarders 2** (PlayStation, 1997, UEP Systems; US release **SCUS-94358**) as a Windows program, made from
C source code that was written from the original game by decompiling it.

- The game is ordinary C code in `src/`, with no emulator under it.
- What the PS1 did (graphics, sound, disc, controllers, memory card) is done by PC code in `port/`.
- A second build makes the PS1 files again, byte for byte the same as the original. It uses the C that matches exactly,
  and the original's assembly for the rest (much of the C is written to work, not to match).

This repository contains **no game data**. You need your own copy of the game. Put the disc image of the
US version (the `.cue` and all `.bin` files) into the folder `original_rom` next to the game. Without a disc the
game shows a window that opens this folder, and begins when the disc is there. [How to copy your disc](docs/COPY_YOUR_DISC.md)

## What this Cool Boarders 2 version has

> **Disclaimer:** nothing of the core game is hacked or edited. The physics, the competition logic and all the other
> riding modes remain the same as in the original. Any unlockable is accessable from the workshop app.
> 
> **All Riders explanation:** When i say 'ALL RIDERS' i mean Yaggi, Jin, Cindy, Irin, Jicchi, Nick, Kelly, Boss, Snowman, Gray
> **All Boards explanation:** When i say 'ALL BOARDS' i mean, all customs, all types and specials
> **All outfits explanation:** When i say 'ALL OUTFITS' i mean, the stock ones+cheat code ones for Cindy and Irin+Boss skeleton

**Graphics**

- ✅ High resolution, full screen and widescreen everywhere: the race panels sit at the real screen edges and the award scenes are wide too
- ✅ 60 FPS in races, with the same speed, physics and records as the PS1. High quality: smooth textures and edges, smooth moves and a smooth half turn
- ✅ HD pictures, made by an AI from your own disc: menus, race screen, riders and courses ([how](#hd-pictures), [see the picture](#pictures))
- ✅ PS1 flaws fixed: rider parts overlap in the right order, no white lines across sprites, boots no longer show through the board, and soft snow spray and shadows instead of white blocks ([see the picture](#pictures))
- ✅ The original PS1 look one key away, and an old television effect

**Features**

- ✅ Runs on Windows from your own disc image, no emulator. Keyboard, PlayStation, Xbox and other controllers, fast forward, save state in the pause menu and no loading times
- ✅ The American, Japanese and European versions in one: their boards, music, sounds, title screens and the Japanese graffiti menus
- ✅ ALL RIDERS, ALL BOARDS and ALL OUTFITS in every mode (competition, free ride, half pipe, big air; Master is still Yaggi only). Boss, Jicchi, Nick and Kelly are won in the competition in hard mode, the skeleton suit for Boss in big air
- ✅ [The workshop](#the-workshop): your own boards (up to 12 for each style), jackets and pants for every rider with your own pictures and logos, all sharable; your own music next to the game's songs; every setting and unlockable ([see the picture](#pictures))
- ✅ New tricks for every rider: four grabs (Japan Air, Rocket Air, Roast Beef, Crail), Nose Press, Tail Press and Butter 360 on the snow, and Rodeo and Cork spins up to Triple Rodeo and Double Cork in big air (in the half pipe too). The workshop's Guide shows them all ([see the picture](#pictures))
- ✅ Trick contest: a new competition on the same slopes, won by the most trick points, with computer riders that grab, spin and flip. COMPETITION has TIME and TRICK, each saved apart. In mirror mode too, won in first place for gold clothes for every rider. Kickers of your own on its courses, painted pink as in big air: F4 in the race marks one where you are, and `kickers.txt` sets its size
- ✅ Four cups (sunny, night, snow, rain): five random courses each, tricks and time together. Win all four for ice clothes, a neon board and coloured snow spray and tracks
- ✅ Endless: all ten courses in random order as one long ride against one clock. Checkpoints and tricks win you time. Ten courses in one run unlock Gray
- ✅ Three challenges on each course. All three win the course's own board, ten in all
- ✅ Your progress in percent on the main menu ([from 0% to 100%](docs/100_PERCENT.md))
- ✅ Half pipe list of your tricks (the latest in green, FS and BS spins apart, since the judges mark down a trick done twice in a row), and the FAKIE sign in every camera view
- ✅ Weather for each of the ten courses: sunny, light snow, heavy snow or rain, or a new one for every race. For looks and sounds only: speed and records stay the same ([see the picture](#pictures)). The time of day too: day, sunset with a low sun, or night with a moon and stars. The boards' tracks stay in the snow for the whole race, the rivals' too
- ✅ Feet and miles or metres and kilometres. OPTIONS in the main menu: the records, the challenges, the colours won with the cups, and clearing the memory card to start over

**Todo list, aka upcoming changes:** [here →](docs/TODO.md)

## Pictures

**In the game**

| Kelly as a rider | More boards |
| --- | --- |
| ![Kelly as a rider](images/rider_select_kelly.png) | ![More boards](images/board_select.png) |
| One of the three riders that you could not choose on the PS1 | Boards of the American and Japanese versions in one ring, and your own under CUSTOM |

| Gray wins | The ceremony |
| --- | --- |
| ![Gray wins](images/podium_gray_wins.png) | ![The ceremony](images/podium_riders_waiting.png) |
| Secret riders can ride in the competition too, here with Boss in the skeleton suit | The first three of the competition, about to step up |

**A Cork 720 wins the Big Air contest**

![A Cork 720 wins the Big Air contest](images/cork.png)

Held in the crouch with X + Circle + Left/Right, landed upright, with a Shifty to Mute Grab while it turned: 1072 points.

| Double Rodeo 1080 | Triple Rodeo 1620 |
| --- | --- |
| ![A Double Rodeo 1080 with a Japan Air](images/rodeo_japan.png) | ![A Triple Rodeo 1620 with a Japan Air](images/triple_rodeo.png) |
| A Double Rodeo with a Japan Air wins the Big Air contest on Titan's Toe: 1514 points | Then a Triple Rodeo with a Japan Air beats it: 2231 points |

**Weather**

| Light snow | Heavy snow | Rain |
| --- | --- | --- |
| ![Light snow](images/lightsnow.png) | ![Heavy snow](images/snow.png) | ![Rain](images/rain.png) |
| Small flakes under a blue sky | Big flakes, wind, and a haze over what is far away | Dark sky, with the sound of rain |

**The workshop**

| Draw a board | Its other side |
| --- | --- |
| ![Draw a board](images/workshop_board_top.png) | ![Its other side](images/workshop_board_bottom.png) |
| Import a picture or draw it yourself. The board turns in 3D at the bottom right | Top and bottom each have their own drawing |

**Make clothes for any rider, and wear them in the game**

![Make clothes for any rider](images/clothes_editor.png)

Left: the Clothes tab of the workshop. Right: the same jacket and pants on Snowman in the game.

| Gameplay | Starting up |
| --- | --- |
| ![Gameplay](images/workshop_settings_gameplay.png) | ![Starting up](images/workshop_settings_starting_up.png) |
| Units, fast forward, riders and clothes | Skip the loading times, logos and videos |

**HD course pictures**

![Before and after](images/hd_course_before_after.png)

Top: the original course pictures. Bottom: the same moment with the HD pictures, made by an AI from your own disc.

![Riding with HD course pictures](images/hd_course_ride.png)

**Fixed graphics**

![Before and after](images/graphics_fixes_before_after.png)

Top: boots and legs no longer show through the board. Bottom: no more white lines between the rocks and the snow.

| A leg in front of the body | An arm in front of the shirt |
| --- | --- |
| ![A leg in front of the body](images/fix_graphics_1.png) | ![An arm in front of the shirt](images/fix_graphics_2.png) |
| Left: before. Right: the rider's parts now overlap in the right order, with soft snow spray and shadows | Left: before. Right: the arm stays in front instead of being cut by the shirt |

---

<a name="keyboard"></a>
<details>
<summary><b>Keyboard and controllers</b></summary>

**Playing** (change them in the workshop, under Controls)

| Key | PS1 button |
| --- | --- |
| Arrows | D-pad |
| Z | Cross |
| X | Circle |
| A | Square |
| S | Triangle (together with Circle: change the view) |
| Q / W | L1 / R1 |
| 1 / 2 | L2 / R2 |
| Enter | Start |
| Space | Select |

**Game window**

| Key | What it does |
| --- | --- |
| Tab (hold) | Fast forward |
| F2 | Save state (while a race is paused) |
| F3 | Load state |
| F4 | In the trick contest: a kicker here, facing the way you go, from the next race on (in `kickers.txt`) |
| F5 | Modern or PS1 graphics |
| F6 | High quality |
| F7 | Screen effect |
| F8 | Widescreen |
| F9 | In the competition: straight to the finish line of Snow Ruins (for testing; the workshop can switch it off, under Controls) |
| F11 | Full screen |
| Alt+F4 | Quit |

**Controllers**

Fast forward: hold the touchpad button (PlayStation) or the right stick button (others). All buttons can be changed in the
workshop too; the left stick always steers.

</details>

<a name="two-players"></a>
<details>
<summary><b>Two players</b></summary>

Connect a controller and choose the two-player mode in the menu. With two controllers each player has one, and
player 1 can use the keyboard too. With one controller, player 1 plays on the keyboard and player 2 with the
controller. The window's title says who has what. Select puts the two views side by side or one above the other.

</details>

<a name="the-workshop"></a>
<details>
<summary><b>The workshop</b></summary>

`cb2workshop.exe`, next to the game, has five tabs: **Settings**, **Boards**, **Clothes**, **Controls** and **Guide**, which
explains all tricks and how to unlock everything. Click a trick there to see a rider do it. Restart the game after
changing settings. For your own music choose **My playlist** under **Settings**, **Music and voices**. Your boards are in the folder `boards` (**File**, **Open boards folder**) and under CUSTOM in the game's board choice, each in its own style.

`cb2pick.exe` shows the ten courses. Click one, and the game starts a free ride on it at once, with your saved rider and board, also on a course not yet won.

</details>

<a name="killing-session"></a>
<details>
<summary><b>Killing Session and the European version</b></summary>

Put your own disc image of Cool Boarders 2 - Killing Session (the `.cue` and all `.bin` files) into the folder
`original_rom` next to the game, like the US version; the game sees which is which. Its boards come after the game's own in each style. What else to take from
it is in the workshop, in the tab **Settings**.

The disc image of the European version goes into the same folder, for its music and
its title screen. The music then plays in place of the game's own; **Music and voices** in the same tab changes that. The title
screen of each version and the graffiti menus of Killing Session (**Japanese menu pictures**) are under **Menus and videos**.

</details>

<a name="hd-pictures"></a>
<details>
<summary><b>HD pictures</b></summary>

The game uses finer versions of its pictures when they are in the folder `textures` next to it (setting **High quality**
in the workshop). They are made from your own disc, so they are not in the download: with
[Python](https://www.python.org/) and the disc images in `original_rom`, run in the repo's folder

```
pip install -r tools/hd/requirements.txt
python tools/hd/make_hd.py
```

An AI ([Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN)) makes the menus, the race screen and the riders sharp,
and the snow and rock of the courses finer. It takes about half an hour; its two models (85 MB) are downloaded the first
time. `python tools/hd/make_hd.py courses` makes only one part (`menus`, `riders`, `rivals`, `courses`, `dump`); pictures that are
there already are kept, so you can stop it and go on later, or put your own in their place.

The rest of the game's pictures (the menus before a race, the pause menu, the words of the tricks, the riders' faces)
are made from what you have seen: turn on **Save the game's pictures** in the workshop, play a while, turn it off, then
run `python tools/hd/make_hd.py dump`.

</details>

## Problems?

If the game crashes, it writes `crash_log.txt` in its folder. Please send it to me: open an
[issue](https://github.com/dkati/cool_boarders_2_decompile/issues), attach the file and say what you were doing (mode, course,
rider).

## Development

To build the game and the workshop in Windows you need [Git](https://git-scm.com/download/win) and `make`:

```
make setup
make
```

The first command gets the compiler and is needed once. `make help` lists the others.

More about building, and about decompiling: [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Third-party code

- `port/libgte_atan.h`: arc tangent table from [PsyCross](https://github.com/OpenDriver2/PsyCross)
  (MIT licence, copyright 2020 REDRIVER2 Project; the notice is in the file).
- `tools/hd/ai.py`: the network of [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) (BSD 3-clause licence, copyright
  2021 Xintao Wang); its models are downloaded from there, not kept here.
