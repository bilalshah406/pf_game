// ============================================================
//  game.cpp  –  Rush Hour Game
//  Department of Computing



//  SAYYED BILAL SHAH
//   BSCS_07_A
// Reg no : 260201032




//  HOW TO BUILD AND RUN:
//    1. bash install-libraries.sh   (only needed once)
//    2. make
//    3. ./game
//
//  This is the main file you will edit to build your game.
//  Read the comments carefully – every section is explained.
// ============================================================

#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for cos, sin, sqrt, etc.
#include <fstream> // for file handling (leaderboard)
#include <cstdlib> // for rand()
using namespace std;


// ============================================================
//  GLOBAL VARIABLES
//  Variables declared here are accessible from every function.
//  Think of them as the "memory" of your game.
// ============================================================

// Position of the player's car (x = horizontal, y = vertical).
// (0, 0) is the bottom-left corner of the window.
int carX = 400;
int carY = 400;

// The player's score (increases as the game progresses).
int score = 0;

// Controls which direction the demo car is moving.
// true  -> moving left
// false -> moving right
bool movingLeft = true;




// ---- MY GAME VARIABLES ----
int board[20][20];      // 1 = building (black), 0 = road (white)
int taxiRow = 0;        // taxi starts at top-left corner
int taxiCol = 0;
int taxiColor = 1;      // 1 = yellow, 2 = red
int obstacle[20][20]; // 0 = none, 1 = tree, 2 = box
// ---- LEADERBOARD + PLAYER ----
string playerName;
string leaderNames[5];  // top 5 names
int leaderScores[5];    // top 5 scores
int leaderCount = 0;   // how many scores we have
// ---- PASSENGERS ----
int passRow[5];      // row of each passenger
int passCol[5];      // col of each passenger
bool passPicked[5];  // true = passenger is in taxi
int passengerCount = 0;

bool carrying = false; // is passenger in taxi?
int destRow = -1;      // destination, -1 = none
int destCol = -1;
// ---- OTHER CARS ----
int carRowArr[10];   // row of other cars
int carColArr[10];   // col of other cars
int carColorArr[10]; // 1=blue, 2=green, 3=purple, 4=orange
int carCount = 0;
int delivered = 0;   // how many passengers dropped
int carSpeed = 2;    // move other cars every 2 ticks
int timeLeft = 180;  // 3 minutes

// ============================================================
//  SetCanvasSize
//
//  Sets up the coordinate system for the game window.
//  After this call, positions go from (0,0) at the
//  bottom-left to (width-1, height-1) at the top-right.
//
//  You do NOT need to change this function.
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);  // map pixels to screen coordinates
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}


// ============================================================
//  drawCar
//
//  Draws the player's car as a white square at (carX, carY).
//  To change the car's appearance, modify what's inside here.
// ============================================================
void drawCar() {
    DrawSquare(carX, carY, 20, colors[WHITE]);
}


// ============================================================
//  moveDemoCar
//
//  Automatically bounces the car left and right across the
//  screen to demonstrate the Timer function.
//  This is just an example – you can replace it with your
//  own movement logic.
// ============================================================
void moveDemoCar() {
    if (movingLeft) {
        carX -= 10;             // move left by 10 pixels
        if (carX < 100) {
            movingLeft = false; // reverse direction at the left edge
        }
    } else {
        carX += 10;             // move right by 10 pixels
        if (carX > 900) {
            movingLeft = true;  // reverse direction at the right edge
        }
    }
}

int gridX(int col) { return col * 51; }
int gridY(int row) { return (19 - row) * 40; }
// row 0 is TOP, but y=0 is BOTTOM, so we flip it.

void drawBoard() {
    for (int r = 0; r < 20; r++) {
        for (int c = 0; c < 20; c++) {
            int x = gridX(c);
            int y = gridY(r);
            if (board[r][c] == 1)
                DrawRectangle(x, y,50, 40, colors[BLACK]);
            else
                DrawRectangle(x, y,50, 40, colors[WHITE]);
        }
    }
}

void drawTaxi(int row, int col, int tColor) {
    int x = gridX(col);
    int y = gridY(row);
    float* colr = (tColor == 1) ? colors[YELLOW] : colors[RED];

    DrawRectangle(x + 6, y + 12, 38, 20, colr);   // car body
    DrawCircle(x + 14, y + 9, 7, colors[BLACK]);  // wheel 1
    DrawCircle(x + 37, y + 9, 7, colors[BLACK]);  // wheel 2
}

void drawPassenger(int row, int col) {
    int x = gridX(col) + 20;
    int y = gridY(row);
    DrawCircle(x, y + 30, 7, colors[ORANGE]);             // head
    DrawLine(x, y + 23, x, y + 12, 3, colors[BLACK]);     // body
    DrawLine(x, y + 19, x - 10, y + 12, 3, colors[BLACK]); // arm
    DrawLine(x, y + 19, x + 10, y + 12, 3, colors[BLACK]); // arm
    DrawLine(x, y + 12, x - 8, y + 2, 3, colors[BLACK]);   // leg
    DrawLine(x, y + 12, x + 8, y + 2, 3, colors[BLACK]);   // leg
}
// ============================================================
//  GameDisplay
//
//  This function is called automatically every frame to draw
//  everything on screen.
//
//  ORDER MATTERS: things drawn later appear on top of things
//  drawn earlier (like layers of paper).
//
//  To add new objects, call drawing functions from util.h here.
// ============================================================

void generateBoard() {
    for (int r = 0; r < 20; r++)
        for (int c = 0; c < 20; c++) {
            board[r][c] = 0;
            obstacle[r][c] = 0;
        }

    // ~35% buildings, but keep all 4 corners and taxi start as road
    for (int r = 0; r < 20; r++) {
        for (int c = 0; c < 20; c++) {
            bool corner = (r == 0 && c == 0) || (r == 0 && c == 19) ||
                          (r == 19 && c == 0) || (r == 19 && c == 19);
            if (!corner && GetRandInRange(1, 100) <= 20)
                board[r][c] = 1;
        }
    }

    // a few obstacles (trees and boxes) on roads
    for (int i = 0; i < 8; i++) {
        int r = GetRandInRange(0, 19);
        int c = GetRandInRange(0, 19);
        if (board[r][c] == 0)
            obstacle[r][c] = (i % 2 == 0) ? 1 : 2; // tree / box
    }
}

void drawObstacle(int row, int col, int type) {
    int x = gridX(col);
    int y = gridY(row);
    if (type == 1) { // tree
        DrawRectangle(x + 20, y + 4, 9, 12, colors[BROWN]);
        DrawCircle(x + 25, y + 30, 13, colors[GREEN]);
    } else { // box
        DrawRectangle(x + 12, y + 10, 26,20, colors[DARK_ORANGE]);
        DrawLine(x + 12, y + 10, x + 38, y + 30, 2, colors[BROWN]);
        DrawLine(x + 38, y + 10, x + 12, y + 30, 2, colors[BROWN]);
    }
}
void loadLeaderboard() {
    ifstream fin("highscores.txt");
    if (!fin) return; // file not found = empty leaderboard (first run)
    string name;
    int sc;
    leaderCount = 0;
    while (leaderCount < 5 && fin >> name >> sc) {
        leaderNames[leaderCount] = name;
        leaderScores[leaderCount] = sc;
        leaderCount++;
    }
    fin.close();
}

void saveLeaderboard() {
    ofstream fout("highscores.txt");
    for (int i = 0; i < leaderCount; i++)
        fout << leaderNames[i] << " " << leaderScores[i] << endl;
    fout.close();
}

void insertScore(int newScore) {
    if (newScore <= 0) return;

    // build temp list with new score, sort, keep top 5
    string tempN[6];
    int tempS[6];
    int total = leaderCount;
    for (int i = 0; i < leaderCount; i++) {
        tempN[i] = leaderNames[i];
        tempS[i] = leaderScores[i];
    }
    tempN[total] = playerName;
    tempS[total] = newScore;
    total++;

    // simple sort: highest first
    for (int i = 0; i < total; i++)
        for (int j = i + 1; j < total; j++)
            if (tempS[j] > tempS[i]) {
                swap(tempS[i], tempS[j]);
                swap(tempN[i], tempN[j]);
            }

    leaderCount = MIN(5, total);
    for (int i = 0; i < leaderCount; i++) {
        leaderNames[i] = tempN[i];
        leaderScores[i] = tempS[i];
    }
    saveLeaderboard();
}

      bool isFree(int r, int c) {
    if (r < 0 || r >= 20 || c < 0 || c >= 20) return false;
    if (board[r][c] != 0) return false;    // building
    if (obstacle[r][c] != 0) return false; // tree/box
    if (r == taxiRow && c == taxiCol) return false;
    for (int i = 0; i < passengerCount; i++)
        if (!passPicked[i] && passRow[i] == r && passCol[i] == c)
            return false;
    return true;
}

void spawnPassenger() {
    for (int tries = 0; tries < 300 && passengerCount < 5; tries++) {
        int r = GetRandInRange(0, 19);
        int c = GetRandInRange(0, 19);
        if (isFree(r, c)) {
            passRow[passengerCount] = r;
            passCol[passengerCount] = c;
            passPicked[passengerCount] = false;
            passengerCount++;
            return;
        }
    }
}

void generateDestination() {
    for (int tries = 0; tries < 500; tries++) {
        int r = GetRandInRange(0, 19);
        int c = GetRandInRange(0, 19);
        if (isFree(r, c) && !(r == taxiRow && c == taxiCol)) {
            destRow = r;
            destCol = c;
            return;
        }
    }
}




void removePassengerAt(int index) {
    for (int i = index; i < passengerCount - 1; i++) {
        passRow[i] = passRow[i + 1];
        passCol[i] = passCol[i + 1];
        passPicked[i] = passPicked[i + 1];
    }
    passengerCount--;
}  
   

//=================================================
//=================================================
//    "MOVING OTHERE CARS"



bool isCarAt(int r, int c) {
    for (int i = 0; i < carCount; i++)
        if (carRowArr[i] == r && carColArr[i] == c)
            return true;
    return false;
}

void spawnCar() {
    for (int tries = 0; tries < 300 && carCount < 10; tries++) {
        int r = GetRandInRange(0, 19);
        int c = GetRandInRange(0, 19);
        if (isFree(r, c) && !isCarAt(r, c)) {
            carRowArr[carCount] = r;
            carColArr[carCount] = c;
            carColorArr[carCount] = GetRandInRange(1, 4); // never red/yellow
            carCount++;
            return;
        }
    }
}

void drawOtherCar(int row, int col, int cColor) {
    int x = gridX(col);
    int y = gridY(row);
    float* colr;
    if (cColor == 1) colr = colors[BLUE];
    else if (cColor == 2) colr = colors[GREEN];
    else if (cColor == 3) colr = colors[PURPLE];
    else colr = colors[ORANGE];

    DrawRectangle(x + 6, y + 12, 38, 20, colr);
    DrawCircle(x + 14, y + 9, 7, colors[BLACK]);
    DrawCircle(x + 37, y + 9, 7, colors[BLACK]);
}
void moveOtherCars() {
    for (int i = 0; i < carCount; i++) {
        int dir = rand() % 4 + 1;  // 1=up, 2=down, 3=left, 4=right
        int newR = carRowArr[i];
        int newC = carColArr[i];

        if (dir == 1) newR--;        // up
        else if (dir == 2) newR++;   // down
        else if (dir == 3) newC--;   // left
        else newC++;                 // right

        // check if valid
        if (newR < 0 || newR >= 20 || newC < 0 || newC >= 20)
            continue;
        if (board[newR][newC] != 0)
            continue;
        if (obstacle[newR][newC] != 0)
            continue;
        if (newR == taxiRow && newC == taxiCol)
            continue;
        if (isCarAt(newR, newC))
            continue;

        // check passenger
        bool hasPassenger = false;
        for (int j = 0; j < passengerCount; j++) {
            if (passRow[j] == newR && passCol[j] == newC) {
                hasPassenger = true;
                break;
            }
        }
        if (hasPassenger)
            continue;

        carRowArr[i] = newR;
        carColArr[i] = newC;
    }
}

    // --- Draw game objects ---
void GameDisplay() {
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

  drawBoard();
for (int r = 0; r < 20; r++)
    for (int c = 0; c < 20; c++)
        if (obstacle[r][c] != 0)
            drawObstacle(r, c, obstacle[r][c]);


            for (int i = 0; i < carCount; i++)
    drawOtherCar(carRowArr[i], carColArr[i], carColorArr[i]);

    // draw passengers
for (int i = 0; i < passengerCount; i++)
    if (!passPicked[i])
        drawPassenger(passRow[i], passCol[i]);

// draw destination in GREEN
if (carrying && destRow != -1) {
    int x = gridX(destCol);
    int y = gridY(destRow);
    DrawRectangle(x, y, 50, 40, colors[GREEN]);
}

DrawString(400, 815, "Time: " + Num2Str(timeLeft / 60) + ":" +
    (timeLeft % 60 < 10 ? "0" : "") + Num2Str(timeLeft % 60), colors[WHITE]);
DrawString(600, 815, "Cars: " + Num2Str(carCount), colors[WHITE]);

drawTaxi(taxiRow, taxiCol, taxiColor);
DrawString(10, 815, "Score: " + Num2Str(score), colors[WHITE]);
DrawString(200, 815, "Name: " + playerName, colors[WHITE]);


    glutSwapBuffers();
}

    




// ============================================================
//  NonPrintableKeys
//
//  Called automatically when an arrow key (or similar
//  non-letter key) is pressed.
//
//  key  -> which key was pressed (e.g. GLUT_KEY_LEFT)
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
void NonPrintableKeys(int key, int x, int y) {
    int newRow = taxiRow;
    int newCol = taxiCol;

    if (key == GLUT_KEY_LEFT) newCol--;
    else if (key == GLUT_KEY_RIGHT) newCol++;
    else if (key == GLUT_KEY_UP) newRow--;
    else if (key == GLUT_KEY_DOWN) newRow++;

    if (newRow < 0 || newRow >= 20 || newCol < 0 || newCol >= 20) {
        cout << "Edge of board!" << endl;
    } else if (board[newRow][newCol] == 1) {
        cout << "Building! Blocked." << endl;
    } else if (obstacle[newRow][newCol] != 0) {
        // hit tree/box
        int penalty = (taxiColor == 1) ? -4 : -2; // yellow -4, red -2
        score += penalty;
        cout << "Hit obstacle! " << penalty << " points." << endl;
    } else if (isCarAt(newRow, newCol)) {
        int penalty = (taxiColor == 1) ? -2 : -3; // yellow -2, red -3
        score += penalty;
        cout << "Hit another car! " << penalty << " points." << endl;
    } else {
        // check passenger - hitting person is -5
        for (int i = 0; i < passengerCount; i++) {
            if (passRow[i] == newRow && passCol[i] == newCol) {
                score -= 5;
                cout << "Hit a person! -5 points." << endl;
                break;
            }
        }
        taxiRow = newRow;
        taxiCol = newCol;
    }
    glutPostRedisplay();
}
// ============================================================
//  PrintableKeys
//
//  Called automatically when a regular key (a letter, number,
//  Enter, Escape, etc.) is pressed.
//
//  key  -> ASCII code of the key pressed
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
void PrintableKeys(unsigned char key, int x, int y) {
   if (key == 32) {          // Spacebar
    if (carrying) {
        if (taxiRow == destRow && taxiCol == destCol) {
            carrying = false;
            destRow = -1; destCol = -1;
            score += 10;
            delivered++;
if (delivered % 2 == 0) {
    spawnCar();          // +1 car
    if (carSpeed > 1) carSpeed--; // faster
    cout << "New car added! Cars are faster now." << endl;
}
            cout << "Dropped! +10. Score = " << score << endl;
            spawnPassenger(); // new passenger appears
        } else {
            cout << "Not destination! Go to GREEN." << endl;
        }
    } else {
        // find passenger NEXT to taxi
        int found = -1;
        for (int i = 0; i < passengerCount; i++) {
            int dist = ABS(passRow[i] - taxiRow) + ABS(passCol[i] - taxiCol);
            if (dist == 1) {
                found = i;
                break;
            }
        }
        if (found != -1) {
            removePassengerAt(found); // remove from board
            carrying = true;
            generateDestination();
            cout << "Picked up! Go to GREEN." << endl;
        } else {
            cout << "No passenger next to you." << endl;
        }
    }
}
}
// ============================================================
//  Timer
//
//  Called automatically at a regular interval (every 100 ms
//  by default, which is about 10 times per second).
//
//  Use this function to:
//    - Move objects automatically
//    - Check for collisions
//    - Update the score
//    - Spawn enemies
//
//  Do NOT remove the glutTimerFunc call at the bottom –
//  it schedules the next Timer call.
// ============================================================
void Timer(int unused) {
    static int tick = 0;
    tick++;

    static int carTick = 0;    // separate counter for the cars
carTick++;
if (carTick >= carSpeed) {
    carTick = 0;
    moveOtherCars();
}
    
    if (tick >= 10) { // 100ms * 10 = 1 second
        tick = 0;
        timeLeft--;
        if (timeLeft <= 0) {
            insertScore(score);
            cout << "\nTime's up! Final score: " << score << endl;
            if (score >= 100) cout << "YOU WIN!\n";
            else cout << "You need 100+ to win.\n";
            exit(0);
        }
    }
    glutTimerFunc(100, Timer, 0);
    glutPostRedisplay();
}


// ============================================================
//  MouseMoved
//
//  Called automatically when the mouse moves inside the window
//  WITHOUT any button being held down.
//
//  x, y -> current mouse position in window pixels
//  Note: y = 0 is the TOP of the window (opposite of drawing coords)
// ============================================================
void MouseMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Mouse at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MousePressedAndMoved
//
//  Called automatically when the mouse moves inside the window
//  WITH a button held down (i.e. click-and-drag).
//
//  x, y -> current mouse position in window pixels
// ============================================================
void MousePressedAndMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Dragging at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MouseClicked
//
//  Called automatically when a mouse button is pressed or
//  released inside the game window.
//
//  button -> which button: GLUT_LEFT_BUTTON or GLUT_RIGHT_BUTTON
//  state  -> GLUT_DOWN (pressed) or GLUT_UP (released)
//  x, y   -> mouse position when the click happened (pixels)
// ============================================================
void MouseClicked(int button, int state, int x, int y) {

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        cout << "Left click at (" << x << ", " << y << ")" << endl;
    }
    else if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        cout << "Right click at (" << x << ", " << y << ")" << endl;
    }

    glutPostRedisplay();
}

void startMenu() {
    int choice;
    cout << "==============================\n";
    cout << "       RUSH HOUR GAME         \n";
    cout << "==============================\n";
    cout << "1. View Leaderboard\n";
    cout << "2. Start Game\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice == 1) {
        cout << "\n----- TOP 5 -----\n";
        if (leaderCount == 0) {
            cout << "No scores yet. Play first!\n";
        } else {
            for (int i = 0; i < leaderCount; i++)
                cout << i + 1 << ". " << leaderNames[i]
                     << " - " << leaderScores[i] << endl;
        }
        cout << "-----------------\n\n";
    }

    // Taxi choice: random or user picks
    int taxiChoice;
    cout << "Choose taxi:\n";
    cout << "1. Random\n2. Yellow (faster)\n3. Red\n";
    cout << "Enter choice: ";
    cin >> taxiChoice;

    if (taxiChoice == 2)
        taxiColor = 1; // yellow
    else if (taxiChoice == 3)
        taxiColor = 2; // red
    else
        taxiColor = GetRandInRange(1, 2); // random

    cout << "Enter your name: ";
    cin >> playerName;

    cout << "\nWelcome " << playerName << "!\n";
    cout << "You are driving the " << (taxiColor == 1 ? "YELLOW" : "RED")
         << " taxi.\nScore 100+ in 3 minutes to win. Good luck!\n\n";
}
// ============================================================
//  main
//
//  This is where the program starts.
//  It sets up the window and registers all the callback
//  functions above so the library knows which function to call
//  for drawing, key presses, mouse events, and the timer.
//
//  You generally do NOT need to change this function.
// ============================================================
int main(int argc, char* argv[]) {

    int windowWidth  = 1020;
    int windowHeight = 840;




    InitRandomizer(); 
     generateBoard();
     passengerCount = 0;
for (int i = 0; i < 4; i++){
spawnPassenger();   // start with 4 passengers
                           }
    loadLeaderboard(); // read highscores.txt (or empty if first run)
for (int i = 0; i < 3; i++)
    spawnCar();   // start with 3 other cars


         // ask leaderboard / taxi / name   
                            // seed the random number generator

    glutInit(&argc, argv);                         // initialize the graphics library
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);  // use double-buffering for smooth animation
    glutInitWindowPosition(50, 50);                // position of the window on screen
    glutInitWindowSize(windowWidth, windowHeight); // size of the window in pixels
    glutCreateWindow("Rush Hour - Department of Computing"); // window title bar text
    SetCanvasSize(windowWidth, windowHeight);      // set up the coordinate system
     
    
    startMenu();  //menu after window is ready 



    // Tell the library which functions to call for each event:
    glutDisplayFunc(GameDisplay);           // draw the scene
    glutSpecialFunc(NonPrintableKeys);      // arrow keys, F-keys, etc.
    glutKeyboardFunc(PrintableKeys);        // letters, numbers, Escape, etc.
    glutMouseFunc(MouseClicked);            // mouse button clicks
    glutPassiveMotionFunc(MouseMoved);      // mouse movement (no button held)
    glutMotionFunc(MousePressedAndMoved);   // mouse movement (button held down)
    glutTimerFunc(100, Timer, 0);           // start the timer (fires every 100 ms)

    // Hand control to the library – it will call our functions as needed.
    // This line never returns.
    glutMainLoop();

    return 0;
}
