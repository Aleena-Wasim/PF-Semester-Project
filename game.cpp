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
bool isYellow=true;
bool taxiSelected=false;
int carCount=3;
int* carRow=new int[carCount];
int* carCol=new int[carCount];
int* carDirection=new int[carCount];
bool carHitTaxi[3]={false,false,false};
const int TREE_COUNT=8;
const int BOX_COUNT=8;

int treeRow[TREE_COUNT],treeCol[TREE_COUNT];
int boxRow[BOX_COUNT],boxCol[BOX_COUNT];
int timeLeft=180;
int timerCount=0;
bool gameOver=false;
bool gameWon=false;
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
void initializeCars()
{
    for(int i=0;i<carCount;i++)
    {
        bool valid=false;

        while(!valid)
        {
            carRow[i]=GetRandInRange(1,18);
            carCol[i]=GetRandInRange(1,18);

            valid=true;

            if(board[carRow[i]][carCol[i]]!=0)
                valid=false;

            if(carRow[i]==taxiRow && carCol[i]==taxiCol)
                valid=false;

            for(int j=0;j<3;j++)
            {
                if(carRow[i]==passengerRow[j] && carCol[i]==passengerCol[j])
                    valid=false;
            }

            for(int j=0;j<i;j++)
            {
                if(carRow[i]==carRow[j] && carCol[i]==carCol[j])
                    valid=false;
            }
        }

        carDirection[i]=GetRandInRange(0,3);
    }
}
bool isObstacle(int row,int col)
{
    for(int i=0;i<TREE_COUNT;i++)
    {
        if(treeRow[i]==row && treeCol[i]==col)
            return true;
    }

    for(int i=0;i<BOX_COUNT;i++)
    {
        if(boxRow[i]==row && boxCol[i]==col)
            return true;
    }

    return false;
}
void initializeObstacles()
{
    for(int i=0;i<TREE_COUNT;i++)
    {
        bool valid=false;

        while(!valid)
        {
            int r=GetRandInRange(1,19);
            int c=GetRandInRange(1,19);

            valid=true;

            if(board[r][c]!=0)
                valid=false;

            if(isObstacle(r,c))
                valid=false;

            if(r==taxiRow && c==taxiCol)
                valid=false;

            for(int j=0;j<3;j++)
            {
                if(r==passengerRow[j] && c==passengerCol[j])
                    valid=false;
            }

            if(valid)
            {
                treeRow[i]=r;
                treeCol[i]=c;
            }
        }
    }

    for(int i=0;i<BOX_COUNT;i++)
    {
        bool valid=false;

        while(!valid)
        {
            int r=GetRandInRange(1,19);
            int c=GetRandInRange(1,19);

            valid=true;

            if(board[r][c]!=0)
                valid=false;

            if(isObstacle(r,c))
                valid=false;

            if(r==taxiRow && c==taxiCol)
                valid=false;

            for(int j=0;j<3;j++)
            {
                if(r==passengerRow[j] && c==passengerCol[j])
                    valid=false;
            }

            if(valid)
            {
                boxRow[i]=r;
                boxCol[i]=c;
            }
        }
    }
}
void drawTaxi()
{
    int x=gridX+taxiCol*40;
    int y=gridY+taxiRow*40;

    float yellow[]={1.0,0.85,0.0};
    float* color;

    if(isYellow)
        color=yellow;
    else
        color=colors[RED];

    DrawRectangle(x+3,y+10,30,12,color);
    DrawRectangle(x+9,y+21,18,8,color);
    DrawRectangle(x+12,y+22,5,5,colors[LIGHT_CYAN]);
    DrawRectangle(x+19,y+22,5,5,colors[LIGHT_CYAN]);
    DrawCircle(x+10,y+9,5,colors[BLACK]);
    DrawCircle(x+26,y+9,5,colors[BLACK]);
    DrawRectangle(x+14,y+29,8,5,colors[BLACK]);

    if(carryingPassenger)
        DrawCircle(x+14,y+24,3,colors[BLACK]);
}
void drawCar(int x,int y,float* color)
{
    DrawRectangle(x+3,y+10,30,12,color);
    DrawRectangle(x+9,y+21,18,8,color);
    DrawRectangle(x+12,y+22,5,5,colors[LIGHT_CYAN]);
    DrawRectangle(x+19,y+22,5,5,colors[LIGHT_CYAN]);
    DrawCircle(x+10,y+9,5,colors[BLACK]);
    DrawCircle(x+26,y+9,5,colors[BLACK]);
}

void drawCars()
{
    float carColors[3][3]={
        {0.1,0.3,0.9},
        {0.0,0.7,0.9},
        {0.55,0.2,0.7}
    };

    for(int i=0;i<carCount;i++)
    {
        int x=gridX+carCol[i]*40;
        int y=gridY+carRow[i]*40;

        drawCar(x,y,carColors[i%3]);
    }
}
void drawObstacles()
{
    for(int i=0;i<TREE_COUNT;i++)
    {
        int x=gridX+treeCol[i]*40;
        int y=gridY+treeRow[i]*40;

        DrawRectangle(x+17,y+5,6,15,colors[BROWN]);
        DrawCircle(x+20,y+25,12,colors[GREEN]);
    }

    for(int i=0;i<BOX_COUNT;i++)
    {
        int x=gridX+boxCol[i]*40;
        int y=gridY+boxRow[i]*40;

        DrawSquare(x+7,y+7,26,colors[ORANGE]);
        DrawLine(x+7,y+7,x+33,y+33,2,colors[BLACK]);
        DrawLine(x+7,y+33,x+33,y+7,2,colors[BLACK]);
    }
}
void drawPassengers()
{
    for(int i=0;i<3;i++)
    {
        if(passengerRow[i]!=-1)
        {
            int x=gridX+passengerCol[i]*40;
            int y=gridY+passengerRow[i]*40;

            DrawCircle(x+20,y+29,5,colors[BLACK]);
            DrawLine(x+20,y+24,x+20,y+13,2,colors[BLACK]);
            DrawLine(x+20,y+20,x+10,y+16,2,colors[BLACK]);
            DrawLine(x+20,y+20,x+30,y+16,2,colors[BLACK]);
            DrawLine(x+20,y+13,x+13,y+5,2,colors[BLACK]);
            DrawLine(x+20,y+13,x+27,y+5,2,colors[BLACK]);
        }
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
void GameDisplay()
{
    glClearColor(0.0,0.0,0.0,1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    if(!taxiSelected)
    {
        DrawString(300,450,"Choose Taxi: Y = Yellow, R = Red",colors[WHITE]);
        glutSwapBuffers();
        return;
    }

    DrawString(110,825,"Score = "+Num2Str(score),colors[MISTY_ROSE]);
    DrawString(650,825,"Time = "+Num2Str(timeLeft),colors[WHITE]);

    for(int i=0;i<20;i++)
{
    for(int j=0;j<20;j++)
    {
        int x=gridX+j*40;
        int y=gridY+i*40;

        if(board[i][j]==0)
            DrawSquare(x,y,40,colors[WHITE]);
        else
        {
            DrawSquare(x,y,40,colors[BLACK]);

            DrawSquare(x+8,y+8,7,colors[WHITE]);
            DrawSquare(x+24,y+8,7,colors[WHITE]);
            DrawSquare(x+8,y+24,7,colors[WHITE]);
            DrawSquare(x+24,y+24,7,colors[WHITE]);
        }
    }
}
drawObstacles();
    drawPassengers();
    drawDestination();
    drawCars();
    drawTaxi();
    if(gameOver)
{
    if(gameWon)
        DrawString(400,450,"YOU WIN!",colors[GREEN]);
    else
        DrawString(400,450,"GAME OVER!",colors[RED]);
}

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
            bool carFound=false;
            bool passengerFound=false;
            bool obstacleFound=isObstacle(newRow,newCol);

            for(int i=0;i<carCount;i++)
            {
                if(newRow==carRow[i] && newCol==carCol[i])
                    carFound=true;
            }

            for(int i=0;i<3;i++)
            {
                if(newRow==passengerRow[i] && newCol==passengerCol[i])
                    passengerFound=true;
            }

            if(passengerFound || obstacleFound)
{
    // Do not enter passenger or obstacle cell
}
else if(carFound)
            {
                if(isYellow)
                    score-=2;
                else
                    score-=3;
            }
            else
            {
                taxiRow=newRow;
                taxiCol=newCol;
            }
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
void selectTaxi(unsigned char key)
{
    if(key=='y' || key=='Y')
    {
        isYellow=true;
        taxiSelected=true;
    }
    else if(key=='r' || key=='R')
    {
        isYellow=false;
        taxiSelected=true;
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
    if(!taxiSelected)
    {
        selectTaxi(key);
        glutPostRedisplay();
        return;
    }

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

                        // Check passenger positions
                        for(int j=0;j<3;j++)
                        {
                            if(passengerRow[j]==destinationRow && passengerCol[j]==destinationCol)
                                valid=false;
                        }

                        // Check car positions
                        for(int j=0;j<carCount;j++)
                        {
                            if(carRow[j]==destinationRow && carCol[j]==destinationCol)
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
// ============================================================
void Timer(int unused)
{
    if(taxiSelected && !gameOver)
    {
        if(timeLeft<=0)
            gameOver=true;

        if(score>=100)
        {
            gameOver=true;
            gameWon=true;
        }
    }

    if(gameOver)
    {
        glutPostRedisplay();
        glutTimerFunc(300,Timer,0);
        return;
    }

    timerCount++;

    if(taxiSelected && timerCount==4)
    {
        timeLeft--;
        timerCount=0;
    }

    for(int i=0;i<carCount;i++)
    {
        int nextRow=carRow[i];
        int nextCol=carCol[i];

        if(carDirection[i]==0)
            nextCol++;
        else if(carDirection[i]==1)
            nextCol--;
        else if(carDirection[i]==2)
            nextRow++;
        else if(carDirection[i]==3)
            nextRow--;

        bool freeCell=true;

        if(nextRow<0 || nextRow>=20 || nextCol<0 || nextCol>=20)
            freeCell=false;
        else if(board[nextRow][nextCol]!=0)
            freeCell=false;
else if(isObstacle(nextRow,nextCol))
    freeCell=false;
        if(nextRow==taxiRow && nextCol==taxiCol)
        {
            freeCell=false;

            if(!carHitTaxi[i])
            {
                if(isYellow)
                    score-=2;
                else
                    score-=3;

                carHitTaxi[i]=true;
            }
        }
        else
            carHitTaxi[i]=false;

        for(int j=0;j<carCount;j++)
        {
            if(i!=j && nextRow==carRow[j] && nextCol==carCol[j])
                freeCell=false;
        }

        for(int j=0;j<3;j++)
        {
            if(nextRow==passengerRow[j] && nextCol==passengerCol[j])
                freeCell=false;
        }

        if(destinationActive && nextRow==destinationRow && nextCol==destinationCol)
            freeCell=false;

        if(freeCell)
        {
            carRow[i]=nextRow;
            carCol[i]=nextCol;
        }
        else
        {
            int newDirection=GetRandInRange(0,3);

            for(int j=0;j<4;j++)
            {
                int r=carRow[i];
                int c=carCol[i];

                if(newDirection==0)
                    c++;
                else if(newDirection==1)
                    c--;
                else if(newDirection==2)
                    r++;
                else
                    r--;

                if(r>=0 && r<20 && c>=0 && c<20 && board[r][c]==0 && !isObstacle(r,c))
                {
                    bool occupied=false;

                    for(int k=0;k<carCount;k++)
                    {
                        if(k!=i && r==carRow[k] && c==carCol[k])
                            occupied=true;
                    }

                    for(int k=0;k<3;k++)
                    {
                        if(r==passengerRow[k] && c==passengerCol[k])
                            occupied=true;
                    }

                    if(destinationActive && r==destinationRow && c==destinationCol)
                        occupied=true;

                    if(!occupied && !(r==taxiRow && c==taxiCol))
                    {
                        carDirection[i]=newDirection;
                        break;
                    }
                }

                newDirection=(newDirection+1)%4;
            }
        }
    }

    glutTimerFunc(300,Timer,0);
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
    initializeObstacles();
    initializeCars();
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
