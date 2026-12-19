# Changelog

What is new in the game and the workshop, newest first. 🟡 = made and tested by scripts, but not yet played by a person.

## Four cups and their prizes 🟡

A new competition: **COMPETITION**, **CUPS**.

- **The cups:** Sunny, Night, Snow (at night, light snow) and Rain. Each is five races on random courses, others every time, never one twice in a cup.
- **Who wins a race:** tricks and time together, as TOTAL in the free ride. The list in the race shows the totals so far. A fall costs points.
- You go on to the next race whatever your place. The most points after five races win the cup, and a golden cup shows over it in the menu.
- **All four won:** ice clothes for every rider, the neon board in each style (under CUSTOM; it glows at night), and colours for the snow spray and your tracks.
- **The colours:** **OPTIONS**, **EFFECTS**: Off, Blue, Pink, Green or Rainbow, for SPRAY and TRACKS. Both are off until you choose. Two players share them.
- Clearing the memory card takes the cups and prizes away again.
- **Switch:** workshop, **Settings**, **Gameplay**, **Unlock the cups' prizes**. In `cb2.ini`: `unlock_cup_prizes`.

Put right at the same time: at night and at sunset the empty space behind a course was white.

## Board tracks in the snow 🟡

The line that a board draws in the snow stays until the race is over.

- **Whose:** yours, the second player's, the ghost's and those of the rivals near you, so you can see which way they went.
- **How:** a soft groove with light edges. It gets wider when the board slides sideways or you fall, and stops while you are in the air or on a rail.
- **Where:** every mode, the half pipe and Big Air too. A retry starts with fresh snow.
- **Switch:** workshop, **Settings**, **Gameplay**, **Board tracks in the snow** (on from the start). In `cb2.ini`: `board_tracks`.
- For looks only: nobody rides differently on a track. On the PS1 there were none.

## Time of day 🟡

Every course can be ridden by day, at sunset or at night, together with any weather.

- **Where:** workshop, **Settings**, **Time of day**: one list for each of the ten courses.
- **Choices:** Random (from the start: another time for every race), Original (as on the PS1), Day, Sunset, Night.
- **Sunset:** warm light, an orange and purple sky and a low sun ahead of the start.
- **Night:** dark blue light, stars and a moon. Heavy snow and rain hide them.
- **Sunset Downhill** and **Freezing Point**, which are at sunset and at night on the PS1, can be ridden by day.
- For looks only: speed, grip and records stay the same. A retry, the replay and a saved state keep the time they had.
- Half pipe, Big Air and the board park stay as they are.
- In `cb2.ini`: `time_white_resort` and nine more, `random`, `original`, `day`, `sunset` or `night`.
