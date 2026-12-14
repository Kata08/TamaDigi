// The ball game and the reaction test count a touch the instant it LANDS.
// They used to resolve it on release, testing the finger's landing point
// against where the ball or target was when it came UP -- by which time a
// falling ball had moved out of reach and a target could have expired, so
// taps that were on target did not register. Drives the REAL loop() and
// handleTouch() with the same touch globals the SDL layer pokes, holding the
// finger down across frames the way a person does.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include <chrono>
#include <thread>
#include <cstdio>

uint32_t g_seed = 0xC0FFEE;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }

void setup();
void loop();
extern Pet pet;
extern bool gameOpen, spdOpen;
extern uint8_t gameScore;
extern float ballX, ballY, ballVX, ballVY;
extern int16_t spdX, spdY;
extern uint16_t spdHits;
void startGame();
void startSpeedGame();

static int bad = 0;
static void ck(bool ok, const char *w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w); if (!ok) bad++; }
static void pump(int times) {
  for (int i = 0; i < times; i++) {
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    loop();
  }
}
static void down(int x, int y) { g_touchX = x; g_touchY = y; g_touchDown = true; emuFireInterrupt(); }
static void up() { g_touchDown = false; emuFireInterrupt(); }

int main() {
  setup();
  for (int i = 0; i < 4; i++) loop();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(25, false);
  pet.sleeping = false;
  pet.energy = pet.fullness = pet.joy = pet.hygiene = 100;
  pump(3);

  // --- the ball game: a falling ball, touched where it IS -----------------
  startGame();
  ck(gameOpen, "the ball game is open");
  ballX = 233; ballY = 240; ballVX = 0; ballVY = 3;   // falling
  const int tx = (int)ballX, ty = (int)ballY;
  down(tx, ty);
  pump(1);                                          // finger landed, still down
  ck(gameScore == 1, "the hit counts while the finger is still down");
  pump(5);                                          // a normal ~150 ms tap
  up();
  pump(3);
  ck(gameScore == 1, "and lifting the finger does not count it a second time");
  ck(gameOpen, "a tap on the ball does not leave the game");

  // a touch that misses the ball scores nothing
  ballX = 120; ballY = 300; ballVX = 0; ballVY = 0;
  down(340, 300); pump(2); up(); pump(3);
  ck(gameScore == 1, "a touch away from the ball scores nothing");

  // swiping down still leaves the game: the press scores (or misses) on
  // landing, and the gesture still resolves on release
  ballX = 120; ballY = 120; ballVX = 0; ballVY = 0;
  down(330, 250); pump(2);
  g_touchY = 380; emuFireInterrupt(); pump(2);
  up(); pump(3);
  ck(!gameOpen, "a downward swipe still leaves the ball game");

  // --- the reaction test: a target touched where it is ------------------
  startSpeedGame();
  pump(2);
  ck(spdOpen, "the reaction test is open");
  const uint16_t h0 = spdHits;
  const int sx = spdX, sy = spdY;
  down(sx, sy);
  pump(1);
  ck(spdHits == h0 + 1, "a target counts the moment it is touched");
  pump(5);
  up();
  pump(3);
  ck(spdHits == h0 + 1, "and the release does not count it again");

  printf("%s\n", bad ? "FAILURES" : "touches in the ball game and the reaction test land when the finger does");
  return bad ? 1 : 0;
}
