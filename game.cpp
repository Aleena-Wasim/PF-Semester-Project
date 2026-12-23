// ============================================================
//  game.cpp  –  Rush Hour Game
//  Department of Computing
//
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
#include <cstdlib>
using namespace std;


// ============================================================
//  GLOBAL VARIABLES
//  Variables declared here are accessible from every function.
//  Think of them as the "memory" of your game.
// ============================================================

// Position of the player's car (x = horizontal, y = vertical).
// (0, 0) is the bottom-left corner of the window.
int gridX=110;
int gridY=20;
// The player's score (increases as the game progresses).
int score = 0;

// Board information (0 = road, 1 = building).
int board[20][20];

// Taxi position on the board.
int taxiRow=19;
int taxiCol=0;

// Passenger positions.
int passengerRow[3];
int passengerCol[3];

// Passenger pickup information.
bool carryingPassenger=false;

// Destination information.
int destinationRow=-1;
int destinationCol=-1;
bool destinationActive=false;

// Index of the passenger currently being delivered.
int passengerIndex=-1;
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


void initializeBoard()
{
    for(int i=0;i<20;i++)
    {
        for(int j=0;j<20;j++)
        {
            int random=GetRandInRange(0,99);

            if(random<35)
                board[i][j]=1;
            else
                board[i][j]=0;
        }
    }

    // Keep all four edges clear so the corners are connected
    for(int i=0;i<20;i++)
    {
        board[0][i]=0;
        board[19][i]=0;
        board[i][0]=0;
        board[i][19]=0;
    }

    // Keep the taxi's starting area clear
    board[0][0]=0;
    board[0][1]=0;
    board[1][0]=0;
    board[1][1]=0;
    board[19][0]=0;
    board[19][1]=0;
    board[18][0]=0;
    board[18][1]=0;
}
bool hasNearbyRoad(int row,int col)
{
    if(row>0 && board[row-1][col]==0)
        return true;

    if(row<19 && board[row+1][col]==0)
        return true;

    if(col>0 && board[row][col-1]==0)
        return true;

    if(col<19 && board[row][col+1]==0)
        return true;

    return false;
}

void initializePassengers()
{
    for(int i=0;i<3;i++)
    {
        bool valid=false;

        while(!valid)
        {
            passengerRow[i]=GetRandInRange(0,19);
            passengerCol[i]=GetRandInRange(0,19);

            valid=(board[passengerRow[i]][passengerCol[i]]==0 &&
            hasNearbyRoad(passengerRow[i],passengerCol[i]));

            if(passengerRow[i]==taxiRow && passengerCol[i]==taxiCol)
                valid=false;

            for(int j=0;j<i;j++)
            {
                if(passengerRow[i]==passengerRow[j] && passengerCol[i]==passengerCol[j])
                    valid=false;
            }
        }
    }
}


void drawTaxi()
{
    int x=gridX+taxiCol*40;
    int y=gridY+taxiRow*40;

    float yellow[]={1.0,0.75,0.0};
    float blue[]={0.1,0.2,0.4};
    float light[]={1.0,1.0,0.5};
    float red[]={1.0,0.0,0.0};

    // Car body
    DrawSquare(x+12,y+4,16,yellow);
    DrawSquare(x+12,y+12,16,yellow);
    DrawSquare(x+12,y+20,16,yellow);

    // Wheels
    DrawSquare(x+6,y+8,6,colors[BLACK]);
    DrawSquare(x+28,y+8,6,colors[BLACK]);
    DrawSquare(x+6,y+26,6,colors[BLACK]);
    DrawSquare(x+28,y+26,6,colors[BLACK]);

    // Front windshield
    DrawSquare(x+14,y+7,12,blue);

    // Back window
    DrawSquare(x+16,y+25,8,blue);

    // Front headlights
    DrawSquare(x+12,y+3,5,light);
    DrawSquare(x+23,y+3,5,light);

    // Back lights
    DrawSquare(x+12,y+32,4,red);
    DrawSquare(x+24,y+32,4,red);
}


void drawPassengers()
{
    for(int i=0;i<3;i++)
    {
        if(passengerRow[i]==-1)
           continue;
        int x=gridX+passengerCol[i]*40;
        int y=gridY+passengerRow[i]*40;

        glColor3f(0.0,0.0,0.0);

        // Head
        glBegin(GL_POLYGON);
        for(int j=0;j<12;j++)
        {
            float angle=2*3.14159*j/12;
            glVertex2f(x+20+4*cos(angle),y+29+4*sin(angle));
        }
        glEnd();

        // Body, arms and legs
        glLineWidth(2.0);
        glBegin(GL_LINES);

        // Body
        glVertex2f(x+20,y+25);
        glVertex2f(x+20,y+13);

        // Arms
        glVertex2f(x+20,y+21);
        glVertex2f(x+12,y+17);

        glVertex2f(x+20,y+21);
        glVertex2f(x+28,y+17);

        // Legs
        glVertex2f(x+20,y+13);
        glVertex2f(x+13,y+5);

        glVertex2f(x+20,y+13);
        glVertex2f(x+27,y+5);

        glEnd();
    }
}
void drawDestination()
{
    if(destinationActive)
    {
        float green[]={0.0,0.8,0.0};

        int x=gridX+destinationCol*40;
        int y=gridY+destinationRow*40;

        DrawSquare(x,y,40,green);
    }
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
void GameDisplay() {

    // --- Set background color (Red, Green, Blue, Alpha) ---
    // All values are between 0.0 (dark) and 1.0 (bright).
    // Currently set to solid black.
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);   // apply the background color

 
  // Display the player's score in the top-left area
   DrawString(110, 825, "Score = " + Num2Str(score), colors[MISTY_ROSE]);

    for(int i=0;i<20;i++)
{
    for(int j=0;j<20;j++)
    {
        if(board[i][j]==0)
            DrawSquare(gridX+j*40,gridY+i*40,40,colors[WHITE]);
        else
            DrawSquare(gridX+j*40,gridY+i*40,40,colors[BLACK]);
    }
}

drawPassengers();
drawDestination();
drawTaxi();

    // Show everything on screen (do not remove this line)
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


void NonPrintableKeys(int key,int x,int y)
{
    int newRow=taxiRow;
    int newCol=taxiCol;

  if(key==GLUT_KEY_UP)
    newRow++;
  else if(key==GLUT_KEY_DOWN)
    newRow--;
  else if(key==GLUT_KEY_RIGHT)
    newCol++;
  else if(key==GLUT_KEY_LEFT)
    newCol--;

    if(newRow>=0 && newRow<20 && newCol>=0 && newCol<20)
    {
        if(board[newRow][newCol]==0)
        {
            taxiRow=newRow;
            taxiCol=newCol;
        }
    }

    glutPostRedisplay();
}

void spawnPassenger(int index)
{
    bool valid=false;

    while(!valid)
    {
        passengerRow[index]=GetRandInRange(0,19);
        passengerCol[index]=GetRandInRange(0,19);

       valid=(board[passengerRow[index]][passengerCol[index]]==0 &&
       hasNearbyRoad(passengerRow[index],passengerCol[index]));

        if(passengerRow[index]==taxiRow && passengerCol[index]==taxiCol)
            valid=false;

        for(int i=0;i<3;i++)
        {
            if(i!=index && passengerRow[i]==passengerRow[index] && passengerCol[i]==passengerCol[index])
                valid=false;
        }
    }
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

void PrintableKeys(unsigned char key,int x,int y)
{
    // Pick up passenger using SPACE
    if(key==32 && carryingPassenger==false)
    {
        for(int i=0;i<3;i++)
        {
            if(passengerRow[i]!=-1)
            {
                int distance=abs(taxiRow-passengerRow[i])+abs(taxiCol-passengerCol[i]);

                if(distance==1)
                {
                    passengerIndex=i;
                    passengerRow[i]=-1;
                    passengerCol[i]=-1;
                    carryingPassenger=true;

                    bool valid=false;
                    while(!valid)
                    {
                        destinationRow=GetRandInRange(0,19);
                        destinationCol=GetRandInRange(0,19);

                        valid=(board[destinationRow][destinationCol]==0 &&
                        hasNearbyRoad(destinationRow,destinationCol));
                        if(destinationRow==taxiRow && destinationCol==taxiCol)
                            valid=false;

                        for(int j=0;j<3;j++)
                        {
                            if(passengerRow[j]==destinationRow && passengerCol[j]==destinationCol)
                                valid=false;
                        }
                    }

                    destinationActive=true;
                    break;
                }
            }
        }
    }

    // Drop passenger at destination
    else if(key==32 && carryingPassenger==true)
    {
        if(taxiRow==destinationRow && taxiCol==destinationCol)
        {
            score=score+10;
            carryingPassenger=false;
            destinationActive=false;
            destinationRow=-1;
            destinationCol=-1;
            spawnPassenger(passengerIndex);
        }
    }

    // Press Escape to close game
    if(key==27)
    {
        exit(0);
    }

    glutPostRedisplay();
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

   

    // Schedule the next Timer call (100 ms = 0.1 seconds from now)
    glutTimerFunc(100, Timer, 0);

    glutPostRedisplay();    // redraw the screen after each timer tick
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

    InitRandomizer();                              // seed the random number generator
    initializeBoard();
    initializePassengers();
    glutInit(&argc, argv);                         // initialize the graphics library
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);  // use double-buffering for smooth animation
    glutInitWindowPosition(50, 50);                // position of the window on screen
    glutInitWindowSize(windowWidth, windowHeight); // size of the window in pixels
    glutCreateWindow("Rush Hour - Department of Computing"); // window title bar text
    SetCanvasSize(windowWidth, windowHeight);      // set up the coordinate system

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
