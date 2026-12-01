
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ================= DISPLAY =================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// ================= CONTROLS =================

#define JOY_X A0
#define JOY_Y A1
#define JOY_SW 2

#define TURN_LEFT 3
#define TURN_RIGHT 4

// ================= MAZE =================

#define MAP_W 8
#define MAP_H 8

const char worldMap[8][9] = {
  "########",
  "#......#",
  "#.##...#",
  "#...#..#",
  "#......#",
  "#..##..#",
  "#......#",
  "########"
};

// ================= PLAYER =================

float playerX = 1.5;
float playerY = 1.5;
float playerAngle = 0.0;

const float MOVE_SPEED = 0.065;
const float TURN_SPEED = 0.075;
const float FOV = 1.0;

// ================= MONSTERS =================

struct Monster {
  float x;
  float y;
  bool alive;
};

Monster monsters[3] = {
  {5.5, 1.5, true},
  {5.5, 4.5, true},
  {2.5, 6.5, true}
};

const int MONSTER_COUNT = 3;

int score = 0;
int health = 100;

bool previousShoot = HIGH;
bool shotFlash = false;

unsigned long flashTime = 0;

// ================= WALL DETECTION =================

bool isWall(float x, float y) {

  int mx = (int)x;
  int my = (int)y;

  if (mx < 0 || mx >= MAP_W ||
      my < 0 || my >= MAP_H) {
    return true;
  }

  return worldMap[my][mx] == '#';
}

// ================= ANGLE =================

float normalizeAngle(float angle) {

  while (angle > PI)
    angle -= 2 * PI;

  while (angle < -PI)
    angle += 2 * PI;

  return angle;
}

// ================= PLAYER MOVEMENT =================

void movePlayer(float dx, float dy) {

  if (!isWall(playerX + dx, playerY)) {
    playerX += dx;
  }

  if (!isWall(playerX, playerY + dy)) {
    playerY += dy;
  }
}

// ================= LINE OF SIGHT =================

bool clearShot(float angle, float distance) {

  for (float d = 0.1; d < distance; d += 0.1) {

    float x = playerX + cos(angle) * d;
    float y = playerY + sin(angle) * d;

    if (isWall(x, y)) {
      return false;
    }
  }

  return true;
}

// ================= SHOOTING =================

void shoot() {

  shotFlash = true;
  flashTime = millis();

  int target = -1;
  float nearest = 999;

  for (int i = 0; i < MONSTER_COUNT; i++) {

    if (!monsters[i].alive)
      continue;

    float dx = monsters[i].x - playerX;
    float dy = monsters[i].y - playerY;

    float distance = sqrt(dx * dx + dy * dy);

    float enemyAngle = atan2(dy, dx);

    float difference =
      normalizeAngle(enemyAngle - playerAngle);

    if (fabs(difference) < 0.16 &&
        distance < 5.0 &&
        distance < nearest &&
        clearShot(enemyAngle, distance)) {

      nearest = distance;
      target = i;
    }
  }

  if (target >= 0) {

    monsters[target].alive = false;
    score += 100;
  }
}

// ================= JOYSTICK =================

void handleControls() {

  int xValue = analogRead(JOY_X);
  int yValue = analogRead(JOY_Y);

  // FORWARD

  if (yValue < 400) {

    movePlayer(
      cos(playerAngle) * MOVE_SPEED,
      sin(playerAngle) * MOVE_SPEED
    );
  }

  // BACKWARD

  if (yValue > 620) {

    movePlayer(
      -cos(playerAngle) * MOVE_SPEED,
      -sin(playerAngle) * MOVE_SPEED
    );
  }

  // LEFT STRAFE

  if (xValue < 400) {

    movePlayer(
      sin(playerAngle) * MOVE_SPEED,
      -cos(playerAngle) * MOVE_SPEED
    );
  }

  // RIGHT STRAFE

  if (xValue > 620) {

    movePlayer(
      -sin(playerAngle) * MOVE_SPEED,
      cos(playerAngle) * MOVE_SPEED
    );
  }

  // TURN LEFT

  if (digitalRead(TURN_LEFT) == LOW) {
    playerAngle -= TURN_SPEED;
  }

  // TURN RIGHT

  if (digitalRead(TURN_RIGHT) == LOW) {
    playerAngle += TURN_SPEED;
  }

  playerAngle = normalizeAngle(playerAngle);

  // SHOOT

  bool button = digitalRead(JOY_SW);

  if (previousShoot == HIGH && button == LOW) {
    shoot();
  }

  previousShoot = button;
}

// ================= MONSTER SPRITE =================

void drawMonster(int x, int y, int size) {

  int radius = size / 2;

  // Monster body
  display.fillCircle(
    x, y, radius, SSD1306_WHITE
  );

  // Eyes
  display.fillRect(
    x - radius / 2,
    y - radius / 4,
    2, 2,
    SSD1306_BLACK
  );

  display.fillRect(
    x + radius / 3,
    y - radius / 4,
    2, 2,
    SSD1306_BLACK
  );

  // Mouth
  display.drawLine(
    x - radius / 3,
    y + radius / 3,
    x + radius / 3,
    y + radius / 3,
    SSD1306_BLACK
  );
}

// ================= RENDER MONSTERS =================

void renderMonsters() {

  for (int i = 0; i < MONSTER_COUNT; i++) {

    if (!monsters[i].alive)
      continue;

    float dx = monsters[i].x - playerX;
    float dy = monsters[i].y - playerY;

    float distance = sqrt(dx * dx + dy * dy);

    float enemyAngle = atan2(dy, dx);

    float difference =
      normalizeAngle(enemyAngle - playerAngle);

    if (fabs(difference) > FOV / 2.0)
      continue;

    if (!clearShot(enemyAngle, distance))
      continue;

    int screenX =
      64 + (int)(difference * 128.0 / FOV);

    int size =
      constrain((int)(22.0 / distance), 3, 22);

    if (screenX >= 0 && screenX < 128) {

      drawMonster(screenX, 32, size);
    }
  }
}

// ================= RENDER GAME =================

void renderGame() {

  display.clearDisplay();

  const int RAYS = 32;
  const int COLUMN_WIDTH = 4;

  // RAYCASTING

  for (int i = 0; i < RAYS; i++) {

    float rayAngle =
      playerAngle - FOV / 2.0 +
      FOV * ((float)i / (RAYS - 1));

    float rayX = cos(rayAngle);
    float rayY = sin(rayAngle);

    float distance = 0.05;

    // Find wall
    while (distance < 10.0) {

      float testX =
        playerX + rayX * distance;

      float testY =
        playerY + rayY * distance;

      if (isWall(testX, testY))
        break;

      distance += 0.035;
    }

    // Correct fish-eye effect
    float corrected =
      distance * cos(rayAngle - playerAngle);

    if (corrected < 0.1)
      corrected = 0.1;

    // Wall height
    int wallHeight =
      constrain((int)(48.0 / corrected), 2, 64);

    int wallTop =
      (64 - wallHeight) / 2;

    display.fillRect(
      i * COLUMN_WIDTH,
      wallTop,
      COLUMN_WIDTH,
      wallHeight,
      SSD1306_WHITE
    );
  }

  // MONSTERS
  renderMonsters();

  // CROSSHAIR
  display.drawFastHLine(
    61, 32, 7, SSD1306_INVERSE
  );

  display.drawFastVLine(
    64, 29, 7, SSD1306_INVERSE
  );

  // HEALTH
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print("HP:");
  display.print(health);

  // SCORE
  display.setCursor(80, 0);
  display.print("S:");
  display.print(score);

  // SHOOTING FLASH
  if (shotFlash) {

    display.drawRect(
      55, 22, 18, 20,
      SSD1306_WHITE
    );

    if (millis() - flashTime > 100) {
      shotFlash = false;
    }
  }

  display.display();
}

// ================= GAME INTRO =================

void showIntro() {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(3);
  display.setCursor(19, 15);
  display.println("DOOM");

  display.setTextSize(1);
  display.setCursor(25, 48);
  display.println("Loading...");

  display.display();

  delay(5000);

  display.clearDisplay();
  display.display();
}

// ================= SETUP =================

void setup() {

  pinMode(JOY_SW, INPUT_PULLUP);

  pinMode(TURN_LEFT, INPUT_PULLUP);
  pinMode(TURN_RIGHT, INPUT_PULLUP);

  Wire.begin();

  if (!display.begin(
    SSD1306_SWITCHCAPVCC,
    OLED_ADDR
  )) {

    while (true);
  }

  showIntro();
}

// ================= MAIN GAME LOOP =================

void loop() {

  handleControls();

  renderGame();

  delay(20);
}
