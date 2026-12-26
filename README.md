# Rush Hour – Taxi Game

## Project Description
Rush Hour is a single-player taxi game developed in C++ using OpenGL and FreeGLUT. The player controls a taxi, picks up passengers, and drops them at their assigned destinations while navigating through a randomly generated city.

The objective is to earn points by completing deliveries and following the game rules within the given time.

## Screenshots

### Main Menu
![Main Menu](main-menu.jpeg)

### Taxi Selection
![Taxi Selection](Taxi-selection.jpeg)

### Leaderboard
![Leaderboard](leaderboard.jpeg)

### Gameplay
![Gameplay](game-output.jpeg)

## Features
- Start menu and game interface.
- Yellow, red or random taxi selection.
- Randomly generated city with buildings and roads.
- Trees, boxes, and other obstacles.
- Multiple passengers with random destinations.
- Passenger pickup and drop-off system.
- Moving traffic cars.
- Auto mode
- Score system with rewards and penalties.
- Timer-based gameplay.
- Leaderboard to save the top five scores.
- Game-over screen.
  
 ## Controls
- **Arrow keys:** move the taxi
- **Space:** pick up or drop a passenger
- **A:** auto mode on/off
- **Esc:** end the game

## Winning
Score 100 or more points in 3 minutes. 

## Technologies Used
- C++
- OpenGL
- FreeGLUT

## Project Structure
- `game.cpp` – Main game logic and functionality.
- `util.h` – Header file containing drawing utilities and definitions.
- `util.cpp` – Implementation of drawing and utility functions.
- `highscores.txt` – Stores leaderboard scores.

## How to Run

### Requirements
- C++ compiler (g++)
- OpenGL
- FreeGLUT
- GLEW

### Steps
1. Clone or download this repository.
2. Open the project directory in the terminal.
3. Install the required libraries if they are not already installed.
4. Run the following commands:

```bash
bash install-libraries.sh
make
./game
```

## Game Objective
Drive the taxi around the city, pick up passengers, and deliver them to their destinations. Earn points through successful deliveries and other game activities while avoiding obstacles and traffic.

## Developer
**Name:** Aleena Wasim  
**Project:** Programming Fundamentals Semester Project  
**Language:** C++
