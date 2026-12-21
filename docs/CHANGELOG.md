# Changelog

What is new in the game and the workshop, newest first. 🟡 = made and tested by scripts, but not yet played by a person.

## Version and updates 🟡

- **The version** is at the bottom left of the main menu, and that of the HD textures when you use them.
- **New versions:** when the game starts it looks on GitHub for a newer release. If there is one, it asks whether to open the download page. It installs nothing, and without internet nothing happens.
- **Switch:** workshop, **Settings**, **Starting up**, **Tell me about new versions**. In `cb2.ini`: `check_updates`.

## Play any course 🟡

- **`cb2pick.exe`:** click one of the ten courses, and the game starts a free ride on it at once, with your saved rider and board. All courses are open in that run; nothing of it is saved.
- The same without it: `cb2.exe --course N`, N from 0 to 9.

## Challenges and ten new boards 🟡

Three goals on each of the ten courses, in free style alone: one easy, one medium, one hard.

- **What they ask for:** a time, trick points, a total, one good trick, a spin, a flip, grabs, or no fall.
- **In the run:** they show at the start, and turn green at the finish when you have done them. They need not be done in the same run.
- **The list:** **OPTIONS**, **CHALLENGES** in the main menu, with what is done so far. Also in the workshop's **Guide**.
- **The prize:** all three of a course win its own board, such as firs and bear's paws for Bear in the Forest or rails for Railroad Trip. You find it under CUSTOM.
- Clearing the memory card starts them over.
- **Switch:** workshop, **Settings**, **Gameplay**, **Unlock the courses' boards**. In `cb2.ini`: `unlock_course_boards`.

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
