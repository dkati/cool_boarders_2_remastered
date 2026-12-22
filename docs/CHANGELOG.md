# Changelog

What is new in the game and the workshop, newest first.

## Prizes

- **Boss** is won in hard mode now, in the top three. Mirror mode no longer gives him. It still opens hard mode, and its trick contest still gives gold clothes.
- **First place in hard mode** gives Jicchi, Nick and Kelly, and Boss too if you do not have him yet. The game shows the names of the riders you win.
- **Skeleton suit for Boss:** get more than 2600 points for one jump in big air, also in the competition. Switch: workshop, **Settings**, **Gameplay**, **Unlock the skeleton suit**. In `cb2.ini`: `unlock_skeleton_suit`.
- **Fixed:** a Rodeo or Cork that ended in a fall kept all its points. Now it gives none.
- **Fixed:** in the trick contest a Rodeo or Cork counted twice.

## Progress

- **Progress: xx%** at the bottom right of the main menu: how much of all there is to unlock you have won. [From 0% to 100%](100_PERCENT.md) lists it.
- What you switch on in the workshop does not count, and clearing the memory card brings it back to 0%.

## The main menu's new look

- **Paint on the wall:** a dark brush stroke behind every row, and a "/" between FREE STYLE, BIG AIR and their words. The titles stand like steps, with their words close to them.
- **The title you are on** has snow on its letters and white paint behind it.
- The paint is in the game itself. With HD textures it is finer: the files named "menu stroke", "menu splash", "menu snow" and "menu slash".

## The Japanese graffiti menus

- **The menus of Killing Session** are back, with its disc: SBC, ONE MAKE, FREE RIDE and HALFPIPE as graffiti, and RIDER, COURSE and BOARD too.
- **TIME, TRICK, CUPS and ENDLESS:** open SBC, and they are on a panel beside it. Up and down choose, NEW and LOAD are in the balloon.
- **Switch:** workshop, **Settings**, **Menus and videos**, **Japanese menu pictures**. In `cb2.ini`: `killing_session_menus`. Off by default.

## Endless

**COMPETITION**, **ENDLESS** (beside CUPS): one course after the other against one clock.

- **The run:** you ride alone, with the rider and board you choose at the start. The courses come in random order, all ten before one comes again, each with random weather and time of day. The locked ones too.
- **One long ride:** there is no finish line between courses. A little before each course's end stands a big pink kicker: it throws you high into the air, a thick fog comes, and you come out of it on the next course, riding on at the speed you had. The music goes on. If you miss the kicker, the next course comes at the finish line.
- **Which course:** above your speed, "Course 3/10": how far you are towards the ten of the prize.
- **The clock:** it starts at 60 seconds, goes on from course to course, and holds 99 at most.
- **Winning time:** at both checkpoints, at the finish, and with every trick you land: 1 second for a small one, up to 5 for one worth 900 points. Each course gives a little less than the one before.
- **The end:** when the clock is at zero, or when you retire. You see your courses, distance and trick points, and your best run, which stays on the memory card.
- **The prize:** ten courses in one run unlock Gray. The two old ways still work too.
- There are no saved states, ghosts, records or challenges in it.
- **Switch:** Gray is also in the workshop's **Unlock all riders and boards**, as before.

## Version and updates

- **The version** is at the bottom left of the main menu, and that of the HD textures when you use them.
- **New versions:** when the game starts it looks on GitHub for a newer release. If there is one, it asks whether to open the download page. It installs nothing, and without internet nothing happens.
- **Switch:** workshop, **Settings**, **Starting up**, **Tell me about new versions**. In `cb2.ini`: `check_updates`.

## Play any course

- **`cb2pick.exe`:** click one of the ten courses, and the game starts a free ride on it at once, with your saved rider and board. All courses are open in that run; nothing of it is saved.
- The same without it: `cb2.exe --course N`, N from 0 to 9.

## Challenges and ten new boards

Three goals on each of the ten courses, in free style alone: one easy, one medium, one hard.

- **What they ask for:** a time, trick points, a total, one good trick, a spin, a flip, grabs, or no fall.
- **In the run:** they show at the start, and turn green at the finish when you have done them. They need not be done in the same run.
- **The list:** **OPTIONS**, **CHALLENGES** in the main menu, with what is done so far. Also in the workshop's **Guide**.
- **The prize:** all three of a course win its own board, such as firs and bear's paws for Bear in the Forest or rails for Railroad Trip. You find it under CUSTOM.
- Clearing the memory card starts them over.
- **Switch:** workshop, **Settings**, **Gameplay**, **Unlock the courses' boards**. In `cb2.ini`: `unlock_course_boards`.

## Four cups and their prizes

A new competition: **COMPETITION**, **CUPS**.

- **The cups:** Sunny, Night, Snow (at night, light snow) and Rain. Each is five races on random courses, others every time, never one twice in a cup.
- **Who wins a race:** tricks and time together, as TOTAL in the free ride. The list in the race shows the totals so far. A fall costs points.
- You go on to the next race whatever your place. The most points after five races win the cup, and a golden cup shows over it in the menu.
- **All four won:** ice clothes for every rider, the neon board in each style (under CUSTOM; it glows at night), and colours for the snow spray and your tracks.
- **The colours:** **OPTIONS**, **EFFECTS**: Off, Blue, Pink, Green or Rainbow, for SPRAY and TRACKS. Both are off until you choose. Two players share them.
- Clearing the memory card takes the cups and prizes away again.
- **Switch:** workshop, **Settings**, **Gameplay**, **Unlock the cups' prizes**. In `cb2.ini`: `unlock_cup_prizes`.

Put right at the same time: at night and at sunset the empty space behind a course was white.

## Board tracks in the snow

The line that a board draws in the snow stays until the race is over.

- **Whose:** yours, the second player's, the ghost's and those of the rivals near you, so you can see which way they went.
- **How:** a soft groove with light edges. It gets wider when the board slides sideways or you fall, and stops while you are in the air or on a rail.
- **Where:** every mode, the half pipe and Big Air too. A retry starts with fresh snow.
- **Switch:** workshop, **Settings**, **Gameplay**, **Board tracks in the snow** (on from the start). In `cb2.ini`: `board_tracks`.
- For looks only: nobody rides differently on a track. On the PS1 there were none.

## Time of day

Every course can be ridden by day, at sunset or at night, together with any weather.

- **Where:** workshop, **Settings**, **Time of day**: one list for each of the ten courses.
- **Choices:** Random (from the start: another time for every race), Original (as on the PS1), Day, Sunset, Night.
- **Sunset:** warm light, an orange and purple sky and a low sun ahead of the start.
- **Night:** dark blue light, stars and a moon. Heavy snow and rain hide them.
- **Sunset Downhill** and **Freezing Point**, which are at sunset and at night on the PS1, can be ridden by day.
- For looks only: speed, grip and records stay the same. A retry, the replay and a saved state keep the time they had.
- Half pipe, Big Air and the board park stay as they are.
- In `cb2.ini`: `time_white_resort` and nine more, `random`, `original`, `day`, `sunset` or `night`.
