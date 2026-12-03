
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define W 128
#define H 64

#define JOY_X A0
#define JOY_Y A1
#define JOY_SW 2

#define CELL 4
#define COLS 32
#define ROWS 16
#define MAX_SNAKE 100

Adafruit_SSD1306 display(W, H, &Wire, -1);

// Use byte instead of int to save RAM
byte snakeX[MAX_SNAKE];
byte snakeY[MAX_SNAKE];

byte snakeLength;
byte foodX, foodY;

int dirX, dirY;
int score;

bool gameOver = false;

unsigned long lastMove = 0;
unsigned long lastInput = 0;
unsigned long lastButton = 0;

const int gameSpeed = 160;

// Generate food
void generateFood() {
  bool valid;

  do {
    valid = true;

    foodX = random(COLS);
    foodY = random(ROWS);

    for (byte i = 0; i < snakeLength; i++) {
      if (snakeX[i] == foodX &&
          snakeY[i] == foodY) {
        valid = false;
        break;
      }
    }

  } while (!valid);
}

// Start game
void startGame() {
  snakeLength = 4;

  dirX = 1;
  dirY = 0;

  score = 0;
  gameOver = false;

  for (byte i = 0; i < snakeLength; i++) {
    snakeX[i] = 10 - i;
    snakeY[i] = 8;
  }

  generateFood();
  lastMove = millis();
}

// Draw screen
void drawGame() {
  display.clearDisplay();

  display.drawRect(0, 0, 128, 64, WHITE);

  // Food
  display.fillRect(
    foodX * CELL + 1,
    foodY * CELL + 1,
    3, 3, WHITE
  );

  // Snake
  for (byte i = 0; i < snakeLength; i++) {
    display.fillRect(
      snakeX[i] * CELL + 1,
      snakeY[i] * CELL + 1,
      3, 3, WHITE
    );
  }

  // Score
  display.fillRect(2, 2, 35, 9, BLACK);

  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(3, 3);

  display.print("S:");
  display.print(score);

  display.display();
}

// Joystick
void readJoystick() {
  if (millis() - lastInput < 120) return;

  int x = analogRead(JOY_X);
  int y = analogRead(JOY_Y);

  if (x < 300 && dirX != 1) {
    dirX = -1;
    dirY = 0;
    lastInput = millis();
  }
  else if (x > 700 && dirX != -1) {
    dirX = 1;
    dirY = 0;
    lastInput = millis();
  }
  else if (y < 300 && dirY != 1) {
    dirX = 0;
    dirY = -1;
    lastInput = millis();
  }
  else if (y > 700 && dirY != -1) {
    dirX = 0;
    dirY = 1;
    lastInput = millis();
  }
}

// Move snake
void moveSnake() {

  int nx = snakeX[0] + dirX;
  int ny = snakeY[0] + dirY;

  // Wall collision
  if (nx < 0 || nx >= COLS ||
      ny < 0 || ny >= ROWS) {
    gameOver = true;
    return;
  }

  bool eating = (nx == foodX && ny == foodY);

  // Self collision
  byte checkLength = eating ?
    snakeLength : snakeLength - 1;

  for (byte i = 0; i < checkLength; i++) {
    if (snakeX[i] == nx &&
        snakeY[i] == ny) {
      gameOver = true;
      return;
    }
  }

  // Grow
  if (eating && snakeLength < MAX_SNAKE) {
    snakeLength++;
    score += 10;
    generateFood();
  }

  // Shift body
  for (int i = snakeLength - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }

  snakeX[0] = nx;
  snakeY[0] = ny;
}

// Game over screen
void showGameOver() {
  display.clearDisplay();

  display.setTextColor(WHITE);

  display.setTextSize(2);
  display.setCursor(13, 8);
  display.print("GAME");

  display.setCursor(13, 27);
  display.print("OVER");

  display.setTextSize(1);
  display.setCursor(20, 49);
  display.print("Score:");
  display.print(score);

  display.display();
}

void setup() {
  pinMode(JOY_SW, INPUT_PULLUP);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (1);
  }

  randomSeed(analogRead(A2));

  startGame();
  drawGame();
}

void loop() {

  if (gameOver) {
    showGameOver();

    if (digitalRead(JOY_SW) == LOW &&
        millis() - lastButton > 300) {

      lastButton = millis();
      startGame();
      drawGame();
    }

    return;
  }

  readJoystick();

  if (millis() - lastMove >= gameSpeed) {

    moveSnake();
    lastMove = millis();

    if (!gameOver) {
      drawGame();
    }
  }
}
