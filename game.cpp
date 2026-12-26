// ============================================================
// Name:Aleena Wasim
// Roll no:260201060
// Class/Section: CS 07-A
//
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
#include <fstream>
using namespace std;

// ============================================================
//  GLOBAL VARIABLES
//  Variables declared here are accessible from every function.
//  Think of them as the "memory" of your game.
// ============================================================

// Bottom-left corner of the board.
// (0, 0) is the bottom-left corner of the window.
int gridX=40;
int gridY=20;

bool showMenu=true;
bool showLeaderboard=false;
bool enteringName=false;
bool scoreSaved=false;

int score=0;
int board[20][20];

int taxiRow=19;
int taxiCol=0;

int passengerRow[5];    // 3 to 5 passengers
int passengerCol[5];

bool carryingPassenger=false;

int destinationRow=-1;
int destinationCol=-1;
bool destinationActive=false;

bool isYellow=true;
bool taxiSelected=false;

int carCount=3;
int* carRow=new int[carCount];
int* carCol=new int[carCount];
int* carDirection=new int[carCount];
bool* carOvertaken=new bool[carCount];   // point already given for this car

int carMoveInterval=16;   // cars move after this many timer calls
int carMoveCounter=0;
bool carsInitialized=false;

const int TREE_COUNT=8;
const int BOX_COUNT=8;

int treeRow[TREE_COUNT],treeCol[TREE_COUNT];
int boxRow[BOX_COUNT],boxCol[BOX_COUNT];

int timeLeft=180;
int timerCount=0;

bool gameOver=false;
bool gameWon=false;

string playerName="Player";

int deliveredCount=0;
bool autoMode=false;

string gameMessage="Pick up a passenger!";

int lastMoveTime=0;          // for taxi speed
int visited[20][20];         // boxes visited by auto mode

int highScores[5];           // leaderboard arrays of size 5
string highNames[5];
int highCount=0;

void resetGame();
bool isObstacle(int row,int col);
bool isMainRoad(int row,int col);
bool hasFreeRoad(int row,int col);
void spawnPassenger(int index);
void generateDestination(int pickupRow,int pickupCol);
void saveScore();
void loadScores();           
void clearVisited();         
bool findNextMove(int targetRow,int targetCol,int &nextRow,int &nextCol);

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
// BOARD GENERATION
// ============================================================

// the middle rows/columns of each block
bool isMiddle(int n)
{
    return n==4 || n==5 || n==9 || n==10 || n==14 || n==15;
}

void initializeBoard()
{
    // exactly 140 buildings (35% of 400)
    int buildings=0;

    // first a building in the middle of every block
    for(int i=0;i<20;i++)
    {
        for(int j=0;j<20;j++)
        {
            board[i][j]=0;

            if(isMiddle(i) && isMiddle(j))
            {
                board[i][j]=1;
                buildings++;
            }
        }
    }

    // then random buildings beside the main roads
    while(buildings<140)
    {
        int r=GetRandInRange(0,20);
        int c=GetRandInRange(0,20);

        bool edge=(r==0 || r==19 || c==0 || c==19);
        bool start=(r==18 && c==1);

        if(board[r][c]==0 && !isMainRoad(r,c) && !edge && !start)
        {
            board[r][c]=1;
            buildings++;
        }
    }

    // Keep all four edges clear
    for(int i=0;i<20;i++)
    {
        board[0][i]=0;
        board[19][i]=0;
        board[i][0]=0;
        board[i][19]=0;
    }

    // Create connected main roads
    for(int i=0;i<20;i++)
    {
        board[2][i]=0;
        board[7][i]=0;
        board[12][i]=0;
        board[17][i]=0;

        board[i][2]=0;
        board[i][7]=0;
        board[i][12]=0;
        board[i][17]=0;
    }

    // Taxi starting area
    board[19][0]=0;
    board[19][1]=0;
    board[18][0]=0;
    board[18][1]=0;
}

// ============================================================
// ROAD CHECKING
// ============================================================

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

bool isMainRoad(int row,int col)
{
    return row==2 || row==7 || row==12 || row==17 ||
           col==2 || col==7 || col==12 || col==17;
}

bool hasFreeRoad(int row,int col)
{
    if(row>0 && board[row-1][col]==0 &&
       !isObstacle(row-1,col))
        return true;

    if(row<19 && board[row+1][col]==0 &&
       !isObstacle(row+1,col))
        return true;

    if(col>0 && board[row][col-1]==0 &&
       !isObstacle(row,col-1))
        return true;

    if(col<19 && board[row][col+1]==0 &&
       !isObstacle(row,col+1))
        return true;

    return false;
}

// ============================================================
// OBSTACLE CHECKING
// ============================================================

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

// ============================================================
// OBSTACLE GENERATION
// ============================================================

void initializeObstacles()
{
    // Clear old obstacle positions before making a new board
    for(int i=0;i<TREE_COUNT;i++)
    {
        treeRow[i]=-1;
        treeCol[i]=-1;
    }

    for(int i=0;i<BOX_COUNT;i++)
    {
        boxRow[i]=-1;
        boxCol[i]=-1;
    }

    for(int i=0;i<TREE_COUNT;i++)
    {
        bool valid=false;
        int attempts=0;

        while(!valid && attempts<1000)
        {
            int r=GetRandInRange(1,19);
            int c=GetRandInRange(1,19);

            valid=true;

            if(board[r][c]!=0)
                valid=false;

            if(isMainRoad(r,c))
                valid=false;

            if(isObstacle(r,c))
                valid=false;

            if(r==taxiRow && c==taxiCol)
                valid=false;

            if(valid)
            {
                treeRow[i]=r;
                treeCol[i]=c;
            }

            attempts++;
        }
    }

    for(int i=0;i<BOX_COUNT;i++)
    {
        bool valid=false;
        int attempts=0;

        while(!valid && attempts<1000)
        {
            int r=GetRandInRange(1,19);
            int c=GetRandInRange(1,19);

            valid=true;

            if(board[r][c]!=0)
                valid=false;

            if(isMainRoad(r,c))
                valid=false;

            if(isObstacle(r,c))
                valid=false;

            if(r==taxiRow && c==taxiCol)
                valid=false;

            if(valid)
            {
                boxRow[i]=r;
                boxCol[i]=c;
            }

            attempts++;
        }
    }
}

// ============================================================
// PASSENGER GENERATION
// ============================================================

void spawnPassenger(int index)
{
    if(index<0 || index>=5)          // no empty place (already 5)
        return;

    bool valid=false;
    int attempts=0;

    passengerRow[index]=-1;
    passengerCol[index]=-1;

    while(!valid && attempts<2000)
    {
        int r=GetRandInRange(1,19);
        int c=GetRandInRange(1,19);

        // passengers can wait on any road box
       valid=(board[r][c]==0 &&
       !isObstacle(r,c));

        if(r==taxiRow && c==taxiCol)
            valid=false;

        if(destinationActive &&
           r==destinationRow && c==destinationCol)
            valid=false;

        for(int i=0;i<5;i++)
        {
            if(i!=index &&
               passengerRow[i]==r &&
               passengerCol[i]==c)
                valid=false;
        }

        // Check cars only after their positions have been initialized
        if(carsInitialized)
        {
            for(int i=0;i<carCount;i++)
            {
                if(carRow[i]==r && carCol[i]==c)
                    valid=false;
            }
        }

        if(valid)
        {
            passengerRow[index]=r;
            passengerCol[index]=c;
        }

        attempts++;
    }
}

// an empty place in the passenger arrays, or -1
int freeSlot()
{
    for(int i=0;i<5;i++)
        if(passengerRow[i]==-1)
            return i;

    return -1;
}

int countPassengers()
{
    int count=0;

    for(int i=0;i<5;i++)
        if(passengerRow[i]!=-1)
            count++;

    return count;
}


void initializePassengers()
{
    for(int i=0;i<5;i++)
    {
        passengerRow[i]=-1;
        passengerCol[i]=-1;
    }

    int amount=GetRandInRange(3,6);

    for(int i=0;i<amount;i++)
    {
        spawnPassenger(i);

        // Retry if a passenger could not be placed
        if(passengerRow[i]==-1)
        {
            spawnPassenger(i);
        }
    }
}


// ============================================================
// CAR GENERATION
// ============================================================

void initializeCars()
{
    carsInitialized=false;

    for(int i=0;i<carCount;i++)
    {
        bool valid=false;
        int attempts=0;

        while(!valid && attempts<2000)
        {
            int r=GetRandInRange(1,19);
            int c=GetRandInRange(1,19);

            valid=true;

            if(board[r][c]!=0)
                valid=false;

            if(isObstacle(r,c))
                valid=false;

            if(!isMainRoad(r,c))     // start on a main road
                valid=false;

            if(abs(r-taxiRow)+abs(c-taxiCol)<4)   // not next to taxi
                valid=false;

            for(int j=0;j<5;j++)
            {
                if(r==passengerRow[j] && c==passengerCol[j])
                    valid=false;
            }

            for(int j=0;j<i;j++)
            {
                if(r==carRow[j] && c==carCol[j])
                    valid=false;
            }

            if(valid)
            {
                carRow[i]=r;
                carCol[i]=c;
            }

            attempts++;
        }

        // If no suitable position was found, put the car off the board
        if(!valid)
        {
            carRow[i]=-1;
            carCol[i]=-1;
        }

        carDirection[i]=GetRandInRange(0,4);
        carOvertaken[i]=false;     
    }

    carsInitialized=true;
}
// ============================================================
// DRAW TAXI
// ============================================================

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

// ============================================================
//  drawCar
//
//  Draws one of the other cars at position (x,y).
//  To change the car's appearance, modify what's inside here.
// ============================================================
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
        // Do not draw cars that could not get a valid position
        if(carRow[i]==-1 || carCol[i]==-1)
            continue;

        int x=gridX+carCol[i]*40;
        int y=gridY+carRow[i]*40;

        drawCar(x,y,carColors[i%3]);
    }
}

// ============================================================
// DRAW TREES AND BOXES
// ============================================================

void drawObstacles()
{
    for(int i=0;i<TREE_COUNT;i++)
    {
        if(treeRow[i]==-1 || treeCol[i]==-1)
            continue;

        int x=gridX+treeCol[i]*40;
        int y=gridY+treeRow[i]*40;

        DrawRectangle(x+17,y+5,6,15,colors[BROWN]);
        DrawCircle(x+20,y+25,12,colors[GREEN]);
    }

    for(int i=0;i<BOX_COUNT;i++)
    {
        if(boxRow[i]==-1 || boxCol[i]==-1)
            continue;

        int x=gridX+boxCol[i]*40;
        int y=gridY+boxRow[i]*40;

        DrawSquare(x+7,y+7,26,colors[ORANGE]);

        DrawLine(x+7,y+7,x+33,y+33,2,colors[BLACK]);
        DrawLine(x+7,y+33,x+33,y+7,2,colors[BLACK]);
    }
}

// ============================================================
// DRAW PASSENGERS
// ============================================================

void drawPassengers()
{
    for(int i=0;i<5;i++)
    {
        if(passengerRow[i]!=-1 && passengerCol[i]!=-1)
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

// ============================================================
// DRAW DESTINATION
// ============================================================

void drawDestination()
{
    if(destinationActive)
    {
        float green[]={0.0,0.8,0.0};

        int x=gridX+destinationCol*40;
        int y=gridY+destinationRow*40;

        DrawSquare(x,y,40,green);

        // Draw a visible marker in the destination cell
        DrawCircle(x+20,y+20,9,colors[WHITE]);
        DrawCircle(x+20,y+20,5,green);
    }
}

// ============================================================
// TIME DISPLAY
// ============================================================

string getTimeString()
{
    int minutes=timeLeft/60;
    int seconds=timeLeft%60;

    string result="";

    if(minutes<10)
        result="0";

    result=result+Num2Str(minutes)+":";

    if(seconds<10)
        result=result+"0";

    result=result+Num2Str(seconds);

    return result;
}

// ============================================================
// SIDE INFORMATION PANEL
// ============================================================

void drawSidePanel()
{
    float panelColor[]={0.09,0.08,0.14};
    float yellow[]={1.0,0.85,0.0};

    DrawRectangle(840,20,365,800,panelColor);

    DrawString(870,780,"RUSH HOUR",yellow);

    DrawString(870,735,"Player: "+playerName,colors[WHITE]);
    DrawString(870,695,"Score: "+Num2Str(score),colors[WHITE]);
    DrawString(870,655,"Time: "+getTimeString(),colors[WHITE]);
    DrawString(870,615,"Delivered: "+Num2Str(deliveredCount),colors[WHITE]);
    DrawString(870,575,"Cars: "+Num2Str(carCount),colors[WHITE]);

    if(autoMode)
        DrawString(870,535,"Auto mode: ON",colors[GREEN]);
    else
        DrawString(870,535,"Auto mode: OFF",colors[WHITE]);

    DrawString(870,465,gameMessage, yellow);

    DrawString(870,365,"Arrows: drive",colors[WHITE]);
    DrawString(870,330,"Space: pick / drop",colors[WHITE]);
    DrawString(870,295,"A: auto mode",colors[WHITE]);
    DrawString(870,260,"Esc: end game",colors[WHITE]);

    DrawString(870,180,"Goal: 100 points",yellow);
}

// ============================================================
// TAXI PREVIEW
// ============================================================

void drawTaxiPreview(int x,int y,float* color)
{
    DrawRectangle(x+3,y+10,30,12,color);
    DrawRectangle(x+9,y+21,18,8,color);

    DrawRectangle(x+12,y+22,5,5,colors[LIGHT_CYAN]);
    DrawRectangle(x+19,y+22,5,5,colors[LIGHT_CYAN]);

    DrawCircle(x+10,y+9,5,colors[BLACK]);
    DrawCircle(x+26,y+9,5,colors[BLACK]);

    DrawRectangle(x+14,y+29,8,5,colors[BLACK]);
}

// ============================================================
// LEADERBOARD
// ============================================================

void drawLeaderboard()
{
    loadScores();    // read into arrays of size 5

    DrawString(480,650,"TOP 5 PLAYERS",colors[GREEN]);

    for(int i=0;i<highCount;i++)
    {
        DrawString(400,570-i*65,
                   Num2Str(i+1)+". "+highNames[i]+" - "+Num2Str(highScores[i]),
                   colors[WHITE]);
    }

    if(highCount==0)
        DrawString(450,550,"No scores yet!",colors[WHITE]);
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

    // ==================== MAIN MENU ====================

    if(showMenu && !showLeaderboard)
    {
        DrawString(480,650,"RUSH HOUR",colors[YELLOW]);
        DrawString(480,550,"1. START GAME",colors[WHITE]);
        DrawString(480,480,"2. VIEW LEADERBOARD",colors[WHITE]);
        DrawString(480,410,"3. EXIT",colors[WHITE]);

        glutSwapBuffers();
        return;
    }

    // ==================== LEADERBOARD ====================

    if(showLeaderboard)
    {
        drawLeaderboard();
        DrawString(480,100,"Press B to go back",colors[WHITE]);

        glutSwapBuffers();
        return;
    }

    // ==================== ENTER PLAYER NAME ====================

    if(enteringName)
    {
        DrawString(400,550,"ENTER YOUR NAME",colors[WHITE]);
        DrawString(400,480,playerName,colors[GREEN]);
        DrawString(400,400,"Press ENTER to continue",colors[WHITE]);

        glutSwapBuffers();
        return;
    }

    // ==================== TAXI SELECTION ====================

    if(!taxiSelected)
    {
        float yellow[]={1.0,0.85,0.0};

        DrawString(450,700,"CHOOSE YOUR TAXI",yellow);
        DrawString(425,640,"Select your ride to start the game",colors[WHITE]);

        DrawRectangle(130,300,270,270,colors[WHITE]);
        DrawString(195,520,"YELLOW TAXI",colors[BLACK]);
        drawTaxiPreview(245,420,yellow);
        DrawString(205,350,"Press Y",colors[BLACK]);

        DrawRectangle(480,300,270,270,colors[WHITE]);
        DrawString(560,520,"RED TAXI",colors[BLACK]);
        drawTaxiPreview(595,420,colors[RED]);
        DrawString(555,350,"Press R",colors[BLACK]);

        DrawRectangle(830,300,270,270,colors[WHITE]);
        DrawString(895,520,"RANDOM TAXI",colors[BLACK]);
        drawTaxiPreview(930,420,yellow);
        drawTaxiPreview(975,420,colors[RED]);
        DrawString(910,350,"Press X",colors[BLACK]);

        DrawString(420,200,"Choose Y, R or X to continue",colors[WHITE]);

        glutSwapBuffers();
        return;
    }

    // ==================== DRAW GAME BOARD ====================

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

    // ==================== DRAW GAME OBJECTS ====================

    drawObstacles();
    drawPassengers();
    drawDestination();
    drawCars();
    drawTaxi();
    drawSidePanel();

    // ==================== GAME OVER SCREEN ====================

    if(gameOver)
    {
        float background[]={0.03,0.03,0.08};
        float panel[]={0.12,0.12,0.18};

        DrawRectangle(0,0,1230,840,background);
        DrawRectangle(280,250,670,340,panel);

        if(gameWon)
            DrawString(490,510,"YOU WIN!",colors[GREEN]);
        else
            DrawString(480,510,"GAME OVER!",colors[RED]);

        DrawString(475,430,"Final Score: "+Num2Str(score),colors[WHITE]);
        DrawString(390,350,"Press M to return to Main Menu",colors[WHITE]);
    }
    // Show everything on screen (do not remove this line)
    glutSwapBuffers();
}


// ============================================================
// TAXI MOVEMENT
// ============================================================

// yellow taxi is faster (time between two moves)
int taxiDelay()
{
    if(isYellow)
        return 80;

    return 160;
}

// +1 if the car in this box is going the same way
void checkOvertake(int row,int col,int direction)
{
    for(int i=0;i<carCount;i++)
    {
        if(carRow[i]==row && carCol[i]==col &&
           carDirection[i]==direction && !carOvertaken[i])
        {
            carOvertaken[i]=true;
            score+=1;
            gameMessage="Overtake! +1";
        }
    }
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
    if(showMenu || enteringName || !taxiSelected || gameOver || autoMode)
        return;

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

    // wait until the taxi is ready to move again
    int now=glutGet(GLUT_ELAPSED_TIME);

    if(now-lastMoveTime<taxiDelay())
        return;

    lastMoveTime=now;

    // Check that the new position is inside the board
    if(newRow>=0 && newRow<20 && newCol>=0 && newCol<20)
    {
        bool carFound=false;
        bool passengerFound=false;
        bool obstacleFound=isObstacle(newRow,newCol);

        for(int i=0;i<carCount;i++)
        {
            if(carRow[i]!=-1 &&
               carCol[i]!=-1 &&
               newRow==carRow[i] &&
               newCol==carCol[i])
                carFound=true;
        }

        for(int i=0;i<5;i++)
        {
            if(passengerRow[i]!=-1 &&
               newRow==passengerRow[i] &&
               newCol==passengerCol[i])
                passengerFound=true;
        }

        if(passengerFound)
        {
            score-=5;
            gameMessage="Passenger hit! -5";
        }
        else if(obstacleFound)
        {
            if(isYellow)
                score-=4;
            else
                score-=2;

            gameMessage="Obstacle hit!";
        }
        else if(carFound)
        {
            if(isYellow)
                score-=2;
            else
                score-=3;

            gameMessage="Traffic collision!";
        }

        // stop for a moment after a crash, so it counts once
        if(passengerFound || obstacleFound || carFound)
            lastMoveTime=now+400;
        else if(board[newRow][newCol]==0)
        {
            // cars beside the taxi are overtaken
            // (car directions: 0 = right, 1 = left, 2 = up, 3 = down)
            if(key==GLUT_KEY_RIGHT || key==GLUT_KEY_LEFT)
            {
                int direction=(key==GLUT_KEY_RIGHT) ? 0 : 1;
                checkOvertake(taxiRow+1,taxiCol,direction);
                checkOvertake(taxiRow-1,taxiCol,direction);
            }
            else
            {
                int direction=(key==GLUT_KEY_UP) ? 2 : 3;
                checkOvertake(taxiRow,taxiCol+1,direction);
                checkOvertake(taxiRow,taxiCol-1,direction);
            }

            taxiRow=newRow;
            taxiCol=newCol;
        }
    }

    glutPostRedisplay();    // redraw the screen after the key press
}

// ============================================================
// TAXI SELECTION
// ============================================================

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
    else if(key=='x' || key=='X')
    {
        int choice=GetRandInRange(0,2);

        if(choice==0)
            isYellow=true;
        else
            isYellow=false;

        taxiSelected=true;
    }
}

// ============================================================
// DESTINATION GENERATION
// ============================================================

void generateDestination(int pickupRow,int pickupCol)
{
    bool valid=false;
    int attempts=0;

    destinationActive=false;
    destinationRow=-1;
    destinationCol=-1;

    while(!valid && attempts<2000)
    {
        int r=GetRandInRange(0,20);   // anywhere on the roads
        int c=GetRandInRange(0,20);

        valid=(board[r][c]==0 &&
               !isObstacle(r,c) &&
               hasFreeRoad(r,c));

        if(r==pickupRow && c==pickupCol)
            valid=false;

        if(r==taxiRow && c==taxiCol)
            valid=false;

        for(int i=0;i<5;i++)
        {
            if(passengerRow[i]==r &&
               passengerCol[i]==c)
                valid=false;
        }

        for(int i=0;i<carCount;i++)
        {
            if(carRow[i]==r && carCol[i]==c)
                valid=false;
        }

        if(valid)
        {
            destinationRow=r;
            destinationCol=c;
            destinationActive=true;
        }

        attempts++;
    }

    if(!destinationActive)
        gameMessage="No destination found. Try again!";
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
    // MAIN MENU
    if(showMenu)
    {
        if(showLeaderboard)
        {
            if(key=='b' || key=='B')
                showLeaderboard=false;
        }
        else
        {
            if(key=='1')
            {
                showMenu=false;
                showLeaderboard=false;

                playerName="";
                taxiSelected=false;
                enteringName=false;

                score=0;
                timeLeft=180;
                deliveredCount=0;
                scoreSaved=false;
                gameOver=false;
                gameWon=false;
                carryingPassenger=false;
                destinationActive=false;
                            autoMode=false;

                taxiRow=19;
                taxiCol=0;

                gameMessage="Pick up a passenger!";
            }
            else if(key=='2')
            {
                showLeaderboard=true;
            }
            else if(key=='3')
            {
                delete[] carRow;         // free memory
                delete[] carCol;
                delete[] carDirection;
                delete[] carOvertaken;
                exit(0);
            }
        }

        glutPostRedisplay();
        return;
    }

    // PLAYER NAME
    if(enteringName)
    {
        if(key==13 && playerName.length()>0)
        {
            enteringName=false;
        }
        else if(key==8 && playerName.length()>0)
        {
            playerName.erase(playerName.length()-1);
        }
        else if(key>=32 && key<=126 && playerName.length()<15)
        {
            playerName=playerName+char(key);
        }

        glutPostRedisplay();
        return;
    }

    // GAME OVER
    if(gameOver)
    {
        if(key=='m' || key=='M')
            resetGame();

        glutPostRedisplay();
        return;
    }

    // TAXI SELECTION
    if(!taxiSelected)
    {
        selectTaxi(key);

        if(taxiSelected)
        {
            enteringName=true;
            playerName="";
        }

        glutPostRedisplay();
        return;
    }

    // ESCAPE
    if(key==27)
    {
        gameOver=true;
        glutPostRedisplay();
        return;
    }

    // AUTO MODE
    if(key=='a' || key=='A')
    {
        autoMode=!autoMode;

        if(autoMode)
            gameMessage="Auto mode ON";
        else
            gameMessage="Auto mode OFF";
    }

    // PICK UP PASSENGER
    if(key==32 && !carryingPassenger)
    {
        for(int i=0;i<5;i++)
        {
            if(passengerRow[i]!=-1)
            {
                int distance=abs(taxiRow-passengerRow[i])+
                             abs(taxiCol-passengerCol[i]);

                if(distance==1)
                {
                    int pickupRow=passengerRow[i];
                    int pickupCol=passengerCol[i];

                    passengerRow[i]=-1;
                    passengerCol[i]=-1;

                    carryingPassenger=true;
                    gameMessage="Deliver passenger!";

                    generateDestination(pickupRow,pickupCol);

                    if(!destinationActive)
                    {
                        carryingPassenger=false;
                        passengerRow[i]=pickupRow;
                        passengerCol[i]=pickupCol;
                    }
                    else
                    {
                        // allow new overtake points, keep 3 passengers
                        for(int j=0;j<carCount;j++)
                            carOvertaken[j]=false;

                        clearVisited();

                        if(countPassengers()<3)
                            spawnPassenger(freeSlot());
                    }

                    break;
                }
            }
        }
    }

    // DROP PASSENGER
    else if(key==32 && carryingPassenger)
    {
        if(destinationActive &&
           taxiRow==destinationRow &&
           taxiCol==destinationCol)
        {
            score+=10;
            deliveredCount++;

            carryingPassenger=false;
            destinationActive=false;

            destinationRow=-1;
            destinationCol=-1;

            gameMessage="Passenger delivered!";

            spawnPassenger(freeSlot());   
            clearVisited();
        }
    }

    glutPostRedisplay();    // redraw the screen after the key press
}
// ==================== SAVE SCORE ====================

// read highscores.txt into the arrays
void loadScores()
{
    highCount=0;

    ifstream fin("highscores.txt");

    while(highCount<5 && fin>>highScores[highCount])
    {
        getline(fin,highNames[highCount]);

        while(highNames[highCount].length()>0 && highNames[highCount][0]==' ')
            highNames[highCount].erase(0,1);

        highCount++;
    }

    fin.close();
}

void saveScore()
{
    if(playerName.length()==0)
        return;

    loadScores();

    // find the place of the new score
    int position=0;

    while(position<highCount && highScores[position]>=score)
        position++;

    if(position==5)
        return;            // not in the top 5

    if(highCount<5)
        highCount++;

    // move lower scores down (the lowest one is removed)
    for(int i=highCount-1;i>position;i--)
    {
        highScores[i]=highScores[i-1];
        highNames[i]=highNames[i-1];
    }

    highScores[position]=score;
    highNames[position]=playerName;

    ofstream fout("highscores.txt");

    for(int i=0;i<highCount;i++)
    {
        fout<<highScores[i]<<" "<<highNames[i]<<endl;
    }

    fout.close();
}


// ==================== ADD TRAFFIC CAR ====================

void addTrafficCar()
{
    int newRow=-1;
    int newCol=-1;
    bool valid=false;

    // Find an empty road cell for the new car
    for(int attempts=0;attempts<2000 && !valid;attempts++)
    {
        int r=GetRandInRange(0,20);
        int c=GetRandInRange(0,20);

      valid=(board[r][c]==0 &&
       !isObstacle(r,c) &&
       isMainRoad(r,c));

        if(r==taxiRow && c==taxiCol)
            valid=false;

        if(destinationActive &&
           r==destinationRow && c==destinationCol)
            valid=false;

        for(int i=0;i<5;i++)
        {
            if(r==passengerRow[i] && c==passengerCol[i])
                valid=false;
        }

        for(int i=0;i<carCount;i++)
        {
            if(r==carRow[i] && c==carCol[i])
                valid=false;
        }

        if(valid)
        {
            newRow=r;
            newCol=c;
        }
    }

    if(!valid)
        return;

    // Make larger arrays for the extra car
    int* newCarRow=new int[carCount+1];
    int* newCarCol=new int[carCount+1];
    int* newCarDirection=new int[carCount+1];
    bool* newCarOvertaken=new bool[carCount+1];  

    for(int i=0;i<carCount;i++)
    {
        newCarRow[i]=carRow[i];
        newCarCol[i]=carCol[i];
        newCarDirection[i]=carDirection[i];
        newCarOvertaken[i]=carOvertaken[i];
    }

    newCarRow[carCount]=newRow;
    newCarCol[carCount]=newCol;
    newCarDirection[carCount]=GetRandInRange(0,4);
    newCarOvertaken[carCount]=false;

    delete[] carRow;
    delete[] carCol;
    delete[] carDirection;
    delete[] carOvertaken;

    carRow=newCarRow;
    carCol=newCarCol;
    carDirection=newCarDirection;
    carOvertaken=newCarOvertaken;

    carCount++;
}


// ==================== AUTOMATIC TAXI MOVEMENT ====================

// forget the visited boxes when there is a new target
void clearVisited()
{
    for(int i=0;i<20;i++)
        for(int j=0;j<20;j++)
            visited[i][j]=0;
}

bool findNextMove(int targetRow,int targetCol,int &nextRow,int &nextCol)
{
    int queueRow[400];
    int queueCol[400];

    bool visitedBFS[20][20]={false};
    int firstStepRow[20][20];
    int firstStepCol[20][20];

    int front=0;
    int rear=0;

    int rowChange[4]={1,-1,0,0};
    int colChange[4]={0,0,1,-1};

    queueRow[rear]=taxiRow;
    queueCol[rear]=taxiCol;
    rear++;

    visitedBFS[taxiRow][taxiCol]=true;

    while(front<rear)
    {
        int currentRow=queueRow[front];
        int currentCol=queueCol[front];
        front++;

       if(carryingPassenger &&
   currentRow==targetRow && currentCol==targetCol)
{
    nextRow=firstStepRow[currentRow][currentCol];
    nextCol=firstStepCol[currentRow][currentCol];
    return true;
}

if(!carryingPassenger &&
   abs(currentRow-targetRow)+abs(currentCol-targetCol)==1)
{
    nextRow=firstStepRow[currentRow][currentCol];
    nextCol=firstStepCol[currentRow][currentCol];
    return true;
}

        for(int i=0;i<4;i++)
        {
            int r=currentRow+rowChange[i];
            int c=currentCol+colChange[i];

            if(r<0 || r>=20 || c<0 || c>=20)
                continue;

            if(visitedBFS[r][c])
                continue;

            if(board[r][c]!=0 || isObstacle(r,c))
                continue;

            bool blocked=false;

            for(int j=0;j<carCount;j++)
            {
                if(carRow[j]==r && carCol[j]==c)
                    blocked=true;
            }

            for(int j=0;j<5;j++)
            {
                if(passengerRow[j]==r && passengerCol[j]==c)
                    blocked=true;
            }

            if(blocked)
                continue;

            visitedBFS[r][c]=true;

            if(currentRow==taxiRow && currentCol==taxiCol)
            {
                firstStepRow[r][c]=r;
                firstStepCol[r][c]=c;
            }
            else
            {
                firstStepRow[r][c]=firstStepRow[currentRow][currentCol];
                firstStepCol[r][c]=firstStepCol[currentRow][currentCol];
            }

            queueRow[rear]=r;
            queueCol[rear]=c;
            rear++;
        }
    }

    return false;
}


void autoDrive()
{
    if(!autoMode || gameOver || !taxiSelected)
        return;

    if(glutGet(GLUT_ELAPSED_TIME)-lastMoveTime<taxiDelay())
        return;

    lastMoveTime=glutGet(GLUT_ELAPSED_TIME);

    int targetRow=-1;
    int targetCol=-1;

    // Find nearest passenger
    if(!carryingPassenger)
    {
        int nearest=-1;
        int shortestDistance=1000;

        for(int i=0;i<5;i++)
        {
            if(passengerRow[i]!=-1)
            {
                int distance=abs(taxiRow-passengerRow[i])+
                             abs(taxiCol-passengerCol[i]);

                if(distance<shortestDistance)
                {
                    shortestDistance=distance;
                    nearest=i;
                }
            }
        }

        if(nearest==-1)
            return;

        if(shortestDistance==1)
        {
            int pickupRow=passengerRow[nearest];
            int pickupCol=passengerCol[nearest];

            passengerRow[nearest]=-1;
            passengerCol[nearest]=-1;

            carryingPassenger=true;

            generateDestination(pickupRow,pickupCol);

            if(!destinationActive)
            {
                carryingPassenger=false;
                passengerRow[nearest]=pickupRow;
                passengerCol[nearest]=pickupCol;
                return;
            }

            for(int j=0;j<carCount;j++)
                carOvertaken[j]=false;

            clearVisited();

            if(countPassengers()<3)
                spawnPassenger(freeSlot());

            gameMessage="Deliver passenger!";
            return;
        }

        targetRow=passengerRow[nearest];
        targetCol=passengerCol[nearest];
    }
    else
    {
        targetRow=destinationRow;
        targetCol=destinationCol;

        if(taxiRow==targetRow && taxiCol==targetCol)
        {
            score+=10;
            deliveredCount++;

            carryingPassenger=false;
            destinationActive=false;

            destinationRow=-1;
            destinationCol=-1;

            spawnPassenger(freeSlot());
            clearVisited();

            gameMessage="Passenger delivered!";
            return;
        }
    }

    // Find shortest route using BFS
    int nextRow=-1;
    int nextCol=-1;

  if(findNextMove(targetRow,targetCol,nextRow,nextCol))
{
    if(nextRow==taxiRow)        // moving right or left
    {
        int direction=(nextCol>taxiCol) ? 0 : 1;
        checkOvertake(taxiRow+1,taxiCol,direction);
        checkOvertake(taxiRow-1,taxiCol,direction);
    }
    else                        // moving up or down
    {
        int direction=(nextRow>taxiRow) ? 2 : 3;
        checkOvertake(taxiRow,taxiCol+1,direction);
        checkOvertake(taxiRow,taxiCol-1,direction);
    }

    taxiRow=nextRow;
    taxiCol=nextCol;
    visited[taxiRow][taxiCol]++;
}
}



// ==================== RESET GAME ====================

void resetGame()
{
    score=0;
    timeLeft=180;
    timerCount=0;

    deliveredCount=0;
    carryingPassenger=false;

    destinationRow=-1;
    destinationCol=-1;
    destinationActive=false;

    gameOver=false;
    gameWon=false;
    scoreSaved=false;

    autoMode=false;

    taxiRow=19;
    taxiCol=0;

    taxiSelected=false;
    enteringName=false;

    showMenu=true;
    showLeaderboard=false;

    playerName="Player";

    carMoveInterval=16;
    clearVisited();       
    carMoveCounter=0;

    // Return to the original three cars
    delete[] carRow;
    delete[] carCol;
    delete[] carDirection;
    delete[] carOvertaken;

    carCount=3;

    carRow=new int[carCount];
    carCol=new int[carCount];
    carDirection=new int[carCount];
    carOvertaken=new bool[carCount];

    carsInitialized=false;

    gameMessage="Pick up a passenger!";

    // Generate a fresh city
    initializeBoard();
    initializeObstacles();
    initializePassengers();
    initializeCars();
}


// ============================================================
//  Timer
//
//  Called automatically at a regular interval (every 50 ms,
//  which is about 20 times per second).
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
void Timer(int unused)
{
    if(gameOver)
    {
        gameWon=(score>=100);

        if(!scoreSaved)
        {
            saveScore();
            scoreSaved=true;
        }

        glutPostRedisplay();
        glutTimerFunc(50,Timer,0);
        return;
    }

    if(!showMenu && !enteringName && taxiSelected)
    {
        // twenty timer calls equal approximately one second
        timerCount++;

        if(timerCount>=20)
        {
            timeLeft--;
            timerCount=0;
        }

        if(timeLeft<=0)
        {
            timeLeft=0;
            gameOver=true;
        }

        // Increase traffic after every two deliveries
        int nextDelivery=2+(carCount-3)*2;

        if(deliveredCount>=nextDelivery)
        {
            int oldCarCount=carCount;

            addTrafficCar();

            if(carCount>oldCarCount && carMoveInterval>1)
                carMoveInterval--;
        }

        // Move traffic cars at a controlled speed
        carMoveCounter++;

        if(carMoveCounter>=carMoveInterval)
        {
            carMoveCounter=0;

            for(int i=0;i<carCount;i++)
            {
                if(carRow[i]==-1 || carCol[i]==-1)
                    continue;

                // find all the directions this car can go
                int possibleDirections[4];
                int possibleCount=0;

                for(int direction=0;direction<4;direction++)
                {
                    int newRow=carRow[i];
                    int newCol=carCol[i];

                    if(direction==0)
                        newCol++;
                    else if(direction==1)
                        newCol--;
                    else if(direction==2)
                        newRow++;
                    else if(direction==3)
                        newRow--;

                    bool valid=(newRow>=0 && newRow<20 &&
                                newCol>=0 && newCol<20 &&
                                board[newRow][newCol]==0 &&
                                !isObstacle(newRow,newCol));

                    if(newRow==taxiRow && newCol==taxiCol)
                        valid=false;

                    if(destinationActive &&
                       newRow==destinationRow &&
                       newCol==destinationCol)
                        valid=false;

                    for(int j=0;j<5;j++)
                    {
                        if(passengerRow[j]==newRow &&
                           passengerCol[j]==newCol)
                            valid=false;
                    }

                    for(int j=0;j<carCount;j++)
                    {
                        if(j!=i &&
                           carRow[j]==newRow &&
                           carCol[j]==newCol)
                            valid=false;
                    }

                    if(valid)
                        possibleDirections[possibleCount++]=direction;
                }

                if(possibleCount>0)
                {
                    // go straight if possible, but turn sometimes
                    bool straight=false;

                    for(int k=0;k<possibleCount;k++)
                        if(possibleDirections[k]==carDirection[i])
                            straight=true;

                    if(!straight || GetRandInRange(0,5)==0)
                        carDirection[i]=possibleDirections[GetRandInRange(0,possibleCount)];

                    if(carDirection[i]==0)
                        carCol[i]++;
                    else if(carDirection[i]==1)
                        carCol[i]--;
                    else if(carDirection[i]==2)
                        carRow[i]++;
                    else
                        carRow[i]--;
                }
            }
        }

        // Automatic taxi movement
        if(autoMode)
            autoDrive();
    }

    glutPostRedisplay();    // redraw the screen after each timer tick
    glutTimerFunc(50,Timer,0);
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

    int windowWidth  = 1230;
    int windowHeight = 840;
   

    InitRandomizer();                              // seed the random number generator
    initializeBoard();
    initializeObstacles();
    initializePassengers();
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
    glutTimerFunc(50, Timer, 0);          

    // Hand control to the library – it will call our functions as needed.
    // This line never returns.
    glutMainLoop();

    return 0;
}    