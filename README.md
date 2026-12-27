# Rush Hour Game

![Rush Hour Gameplay](game.png)

**Programming Fundamentals - CS07 - Fall 2026**

- **Name:** SAYYED BILAL SHAH
- **Reg No:** 260201032
- **Section:** BSCS_07_A
- **Instructor:** Muhammad Usman Khan
- **Institute:** Institute of Space Technology, Islamabad

## About This Project

Rush Hour is a 1-player taxi game. The player is a taxi driver.
The taxi must pick up waiting passengers, drive them to their
GREEN destination, and earn points in 3 minutes.

Win condition: Score **100 or more points** in 3 minutes.

The game is built using the starter code given by the instructor
(OpenGL / GLUT). Only `game.cpp` was edited. The drawing functions
come from `util.h` and `util.cpp`.

## How To Run

1. Open terminal in the Starter-Code folder.
2. Install libraries - only needed once:

   bash install-libraries.sh

3. Compile:

   make

4. Run:

   ./game

## Controls

- **Arrow Keys:** Move taxi up, down, left, right
- **Spacebar:** Pick up passenger when next to him / Drop passenger at GREEN destination
- Game ends automatically after 3 minutes

## Game Flow

1. `main()` starts, calls `InitRandomizer()`, `generateBoard()`,
   spawns 4 passengers, loads leaderboard, spawns 3 other cars.
2. Window opens, then `startMenu()` runs in terminal.
3. Player views leaderboard, chooses taxi color, enters name.
4. Player drives with arrow keys, presses Space to pick up,
   drives to GREEN cell, presses Space to drop.
5. `Timer()` counts down from 3:00 and moves other cars.
6. At time 0, final score is saved in `highscores.txt`.

## Features Implemented

- 20x20 board - black buildings and white roads
- Taxi starts at top-left corner (0, 0)
- Yellow taxi and Red taxi - random or player choice
- Player name entry in terminal menu
- Leaderboard top 5 from `highscores.txt`, saved after game
- 3 to 5 passengers always waiting, random positions
- Pickup only when taxi is next to passenger
- Random GREEN destination after pickup
- Drop only at destination, +10 points per delivery
- Other cars move randomly, never Red or Yellow
- Penalties for hitting obstacles, other cars, and people
- Every 2 deliveries: +1 new car, other cars get faster
- 3 minute timer displayed on screen
- Win if score >= 100, otherwise lose

## Scoring Rules

| Action | Points |
| Taxi drops passenger at destination | +10 |
| Hit a person | -5 |
| Yellow taxi hits tree/box | -4 |
| Red taxi hits tree/box | -2 |
| Yellow taxi hits another car | -2 |
| Red taxi hits another car | -3 |

## Global Variables

| Variable | Meaning |
| `board[20][20]` | 1 = building (black), 0 = road (white) |
| `obstacle[20][20]` | 0 = none, 1 = tree, 2 = box |
| `taxiRow, taxiCol` | Current taxi position |
| `taxiColor` | 1 = Yellow, 2 = Red |
| `score` | Player score |
| `timeLeft` | 180 seconds = 3 minutes |
| `passRow[5], passCol[5]` | Waiting passenger positions |
| `passengerCount` | How many passengers are waiting |
| `carrying` | true if passenger is inside taxi |
| `destRow, destCol` | Current GREEN destination |
| `carRowArr[10], carColArr[10]` | Other cars positions |
| `carColorArr[10]` | 1=Blue, 2=Green, 3=Purple, 4=Orange |
| `carCount` | Number of other cars |
| `delivered` | Total successful drop-offs |
| `leaderNames[5], leaderScores[5]` | Top 5 leaderboard |
| `leaderCount` | How many leaderboard entries exist |
| `playerName` | Name entered by player |

## All Functions Explained

### Board and Drawing Functions

- `gridX(col)` and `gridY(row)`
  Convert grid position to pixels. `x = col * 51`,
  `y = (19 - row) * 40`. Row 0 is top, but y=0 is bottom in OpenGL,
  so the row is flipped.

- `generateBoard()`
  Clears board and obstacles. Makes about 20% cells buildings,
  except the 4 corners which are always kept as road.
  Then places 8 obstacles randomly on road cells only.

- `drawBoard()`
  Loops 20x20 and draws black square for building,
  white square for road using `DrawRectangle()`.

- `drawTaxi(row, col, tColor)`
  Car is drawn as 1 rectangle + 2 black circles (wheels).
  Color is YELLOW if taxiColor=1, else RED.
  Uses a pointer: `float* colr = colors[YELLOW]`.

- `drawPassenger(row, col)`
  Stick figure: 1 circle for head + lines for body, arms and legs.

- `drawObstacle(row, col, type)`
  Type 1 = tree (brown trunk + green circle).
  Type 2 = box (orange square + brown cross lines).

- `drawOtherCar(row, col, cColor)`
  Same shape as taxi but color is Blue, Green, Purple or Orange.
  Never Red or Yellow.

- `GameDisplay()`
  Called every frame. Order matters:
  1. Clear screen
  2. Draw board
  3. Draw obstacles
  4. Draw other cars
  5. Draw passengers
  6. Draw GREEN destination if carrying
  7. Draw HUD: Score, Name, Time, Cars
  8. Draw taxi on top
  9. `glutSwapBuffers()` to show screen

### Passenger Logic

- `isFree(r, c)`
  Returns true only if cell is inside board, is road,
  has no obstacle, is not taxi position, and has no passenger.

- `spawnPassenger()`
  Tries 300 random positions. If `isFree()` and
  `passengerCount < 5`, stores it and increments count.
  This keeps 3-5 passengers on board.

- `removePassengerAt(index)`
  Removes one passenger from the array by shifting
  all later passengers one place left. Used after pickup.

- `generateDestination()`
  Tries 500 random positions. Chooses a free road cell
  that is not the taxi position. Sets `destRow` and `destCol`.

### Other Cars Logic

- `isCarAt(r, c)`
  Checks all other cars. Returns true if any car is at that cell.

- `spawnCar()`
  Tries 300 random positions. If `isFree()` and `!isCarAt()`,
  adds a new car with random color 1 to 4. Max 10 cars.

- `moveOtherCars()`
  For each car, picks a random direction with `rand() % 4`:
  up, down, left or right. Car moves only if new cell is
  inside board, road, no obstacle, no taxi, no other car,
  and no passenger. Otherwise car stays for that tick.

### Movement and Input

- `NonPrintableKeys(key, x, y)`
  Called for arrow keys. Calculates `newRow` and `newCol`.
  If outside board: blocked. If building: blocked.
  If obstacle: penalty based on taxi color, taxi does not move.
  If other car: penalty based on taxi color, taxi does not move.
  Otherwise taxi moves. If taxi steps on a passenger, -5 points.

- `PrintableKeys(key, x, y)`
  Called for Spacebar (key 32). If carrying, tries to drop:
  only succeeds if taxi is on destination, then +10, `delivered++`,
  every 2nd delivery spawns a new car and decreases `carSpeed`.
  If not carrying, finds a passenger with distance 1 (next to taxi),
  removes him, sets `carrying=true`, and generates destination.

### Leaderboard and File Handling

File name: `highscores.txt`

Format in file, one entry per line:
`name score`

- `loadLeaderboard()`
  Opens file with `ifstream`. If file does not exist,
  leaderboard is empty (first run). Reads up to 5 entries
  into `leaderNames` and `leaderScores`. Closes file.

- `saveLeaderboard()`
  Opens file with `ofstream` in write mode. Writes all
  entries from arrays. Closes file.

- `insertScore(newScore)`
  Returns if score <= 0. Copies old scores into temp arrays
  of size 6, adds new score, sorts descending, keeps top 5
  using `MIN(5, total)`, then calls `saveLeaderboard()`.

- `startMenu()`
  Prints RUSH HOUR menu in terminal. Asks choice 1 (view
  leaderboard) or 2 (start). If 1, prints top 5 or
  "No scores yet". Then asks taxi choice: 1 Random,
  2 Yellow, 3 Red. Then asks player name with `cin >> playerName`.

### Timer

- `Timer(unused)`
  Called every 100ms. `carTick` moves other cars every
  `carSpeed` ticks. `tick` counts 10 ticks = 1 second,
  then `timeLeft--`. At 0, calls `insertScore(score)`,
  prints WIN if score >= 100 else LOSE, and exits.

### main()

Sets window size 1020 x 840, initializes random, generates
board, spawns passengers and cars, loads leaderboard,
opens window, calls `startMenu()`, registers display,
keyboard, mouse and timer callbacks, then `glutMainLoop()`.

## Screenshots

Game at start:

![Game Start](screenshot.png)

Passenger picked up, GREEN destination shown:

![Pickup](screenshot_pickup.png)

Other cars moving:

![Gameplay](screenshot_gameplay.png)

## Future Improvements

- AUTO mode with BFS shortest path
- Overtake bonus +1
- Yellow taxi moves faster than Red taxi
- 35% buildings with full reachability check

## Submission

File should be named: `260201032_project.cpp`
Every file starts with Name, Student ID and Section in comments.
Submit zip with .cpp files only, no binaries.
