// Input on its own clock. A small task on core 0 wakes every 10 ms, whatever the frame is doing: it reads the IMU
// every tick and the touch screen and buttons every other tick, integrates the turn over the real time between
// readings (sim.cpp's v27 filters), and turns touches into taps and holds with real millisecond timing. The game loop
// takes whatever has happened since its last frame. Nothing is lost to a slow frame. (On the host the same tick runs
// once per frame, from the loop.)
#pragma once
#include <stdint.h>

namespace mantis {

enum : uint8_t { IN_TAP = 1, IN_HOLD = 2 };          // a short tap; a press held still for 650 ms (it fires while held)
struct InputEvent { uint8_t kind; int16_t x, y; };

void inputBegin();                                    // after M5.begin and the IMU's start: the task begins (host: nothing)
void inputService();                                  // one tick (the task calls it; the host loop calls it each frame)
bool inputNextEvent(InputEvent& e);                   // the next tap or hold since you last asked
void inputTouchNow(bool& down, int& x, int& y);       // the finger right now (the map pans under it)
void inputButtons(bool& bHold, bool& bClick, bool& cPress, bool& aPress);   // the buttons' presses since you last asked
void inputBusLock();                                  // the internal I2C bus (touch, IMU, power/vibration, clock) is shared:
void inputBusUnlock();                                // anything else that uses it takes this first

}
