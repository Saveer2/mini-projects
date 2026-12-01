
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define W 128
#define H 64

Adafruit_SSD1306 display(W, H, &Wire, -1);

#define COLS 10
#define ROWS 16
#define B 4

#define JX A0
#define JY A1
#define JS 2

byte board[ROWS][COLS] = {};

const byte shapes[7][4][4] = {
  {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
  {{0,0,0,0},{0,1,1,0},{0,1,1,0},{0,0,0,0}},
  {{0,0,0,0},{1,1,1,0},{0,1,0,0},{0,0,0,0}},
  {{0,0,0,0},{1,1,0,0},{0,1,1,0},{0,0,0,0}},
  {{0,0,0,0},{0,1,1,0},{1,1,0,0},{0,0,0,0}},
  {{0,0,0,0},{1,0,0,0},{1,1,1,0},{0,0,0,0}},
  {{0,0,0,0},{0,0,1,0},{1,1,1,0},{0,0,0,0}}
};

byte p[4][4];
int px, py;
int score = 0;
bool over = false;

unsigned long fallTime = 0;
unsigned long moveTime = 0;
unsigned long buttonTime = 0;

bool collision(int x, int y) {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (!p[r][c]) continue;

      int xx = x + c;
      int yy = y + r;

      if (xx < 0 || xx >= COLS || yy >= ROWS)
        return true;

      if (yy >= 0 && board[yy][xx])
        return true;
    }
  }
  return false;
}

void spawn() {
  byte t = random(7);

  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++)
      p[r][c] = shapes[t][r][c];

  px = 3;
  py = 0;

  if (collision(px, py)) over = true;
}

void rotate() {
  byte temp[4][4];

  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++)
      temp[c][3-r] = p[r][c];

  byte old[4][4];

  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++) {
      old[r][c] = p[r][c];
      p[r][c] = temp[r][c];
    }

  if (collision(px, py)) {
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 4; c++)
        p[r][c] = old[r][c];
  }
}

void clearLines() {
  for (int r = ROWS - 1; r >= 0; r--) {
    bool full = true;

    for (int c = 0; c < COLS; c++)
      if (!board[r][c]) full = false;

    if (full) {
      score += 10;

      for (int y = r; y > 0; y--)
        for (int c = 0; c < COLS; c++)
          board[y][c] = board[y-1][c];

      for (int c = 0; c < COLS; c++)
        board[0][c] = 0;

      r++;
    }
  }
}

void lockPiece() {
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++)
      if (p[r][c]) {
        int x = px + c;
        int y = py + r;

        if (y >= 0 && y < ROWS && x >= 0 && x < COLS)
          board[y][x] = 1;
      }

  clearLines();
  spawn();
}

void drawGame() {
  display.clearDisplay();

  // Board border
  display.drawRect(0, 0, 42, 64, SSD1306_WHITE);

  for (int r = 0; r < ROWS; r++)
    for (int c = 0; c < COLS; c++)
      if (board[r][c])
        display.fillRect(c*B+1, r*B+1, 3, 3, SSD1306_WHITE);

  // Falling piece
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++)
      if (p[r][c])
        display.fillRect((px+c)*B+1, (py+r)*B+1,
                         3, 3, SSD1306_WHITE);

  display.drawLine(45, 0, 45, 63, SSD1306_WHITE);

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(52, 8);
  display.print("TETRIS");

  display.setCursor(52, 25);
  display.print("SCORE");

  display.setCursor(52, 38);
  display.print(score);

  display.display();
}

void setup() {
  pinMode(JS, INPUT_PULLUP);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    while (1);

  randomSeed(analogRead(A2));

  spawn();
  drawGame();
}

void loop() {
  if (over) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(10, 12);
    display.print("GAME");
    display.setCursor(10, 32);
    display.print("OVER");
    display.display();

    if (digitalRead(JS) == LOW) {
      delay(250);
      memset(board, 0, sizeof(board));
      score = 0;
      over = false;
      spawn();
    }
    return;
  }

  unsigned long now = millis();

  int x = analogRead(JX);
  int y = analogRead(JY);

  if (now - moveTime > 160) {
    if (x < 350 && !collision(px-1, py)) {
      px--;
      moveTime = now;
    }
    else if (x > 700 && !collision(px+1, py)) {
      px++;
      moveTime = now;
    }
  }

  if (digitalRead(JS) == LOW && now-buttonTime > 250) {
    rotate();
    buttonTime = now;
  }

  int speed = (y > 700) ? 100 : 500;

  if (now - fallTime > speed) {
    if (!collision(px, py+1))
      py++;
    else
      lockPiece();

    fallTime = now;
  }

  drawGame();
}
