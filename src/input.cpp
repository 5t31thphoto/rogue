// Input on its own clock (see input.h).
#include "input.h"
#include "sim.h"
#include "mem.h"
#include <M5Unified.h>

#ifndef HOST
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
static SemaphoreHandle_t s_bus = nullptr;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
#define IN_LOCK() portENTER_CRITICAL(&s_mux)
#define IN_UNLOCK() portEXIT_CRITICAL(&s_mux)
#else
#define IN_LOCK()
#define IN_UNLOCK()
#endif

namespace mantis {

static InputEvent s_ev[16];
static volatile uint8_t s_evHead = 0, s_evTail = 0;
static volatile bool s_down = false;
static volatile int16_t s_x = 0, s_y = 0;
static volatile bool s_bHold = false, s_bClick = false, s_cPress = false, s_aPress = false;
// the touch, followed at its own pace
static uint32_t s_touchAt = 0;            // when the finger went down (0: not a candidate any more)
static int16_t s_x0 = 0, s_y0 = 0;
static bool s_longFired = false;
static uint8_t s_tick = 0;

static void push(uint8_t kind, int x, int y) {
    IN_LOCK();
    uint8_t n = (uint8_t)((s_evHead + 1) & 15);
    if (n != s_evTail) { s_ev[s_evHead] = {kind, (int16_t)x, (int16_t)y}; s_evHead = n; }   // (sixteen deep: if the game is that far behind, the oldest stand)
    IN_UNLOCK();
}

void inputBusLock() {
#ifndef HOST
    if (s_bus) xSemaphoreTake(s_bus, portMAX_DELAY);
#endif
}
void inputBusUnlock() {
#ifndef HOST
    if (s_bus) xSemaphoreGive(s_bus);
#endif
}

void inputService() {
    const bool touchTick = (s_tick++ & 1) == 0
#ifdef HOST
        || true                                        // (the host runs one tick a frame: everything, every time)
#endif
        ;
    inputBusLock();
    if (touchTick) M5.update();                        // touch and the buttons (every 20 ms)
    controlsService();                                 // the IMU (every 10 ms)
    inputBusUnlock();
    if (!touchTick) return;
    auto td = M5.Touch.getDetail();
    const uint32_t now = millis();
    if (td.wasPressed()) { s_touchAt = now ? now : 1; s_x0 = (int16_t)td.x; s_y0 = (int16_t)td.y; s_longFired = false; }
    else if (td.isPressed() && s_touchAt) {
        if (abs(td.x - s_x0) + abs(td.y - s_y0) > 14) s_touchAt = 0;                          // a drag, not a tap or a hold
        else if (!s_longFired && now - s_touchAt > 650) { s_longFired = true; push(IN_HOLD, s_x0, s_y0); }
    }
    if (td.wasReleased()) {
        if (s_touchAt && !s_longFired && now - s_touchAt < 500 && s_y0 < 240) push(IN_TAP, s_x0, s_y0);   // a short tap on the screen
        s_touchAt = 0;
    }
    IN_LOCK();
    s_down = td.isPressed(); s_x = (int16_t)td.x; s_y = (int16_t)td.y;
    s_bHold = s_bHold || M5.BtnB.wasHold(); s_bClick = s_bClick || M5.BtnB.wasClicked();
    s_cPress = s_cPress || M5.BtnC.wasPressed(); s_aPress = s_aPress || M5.BtnA.wasPressed();
    IN_UNLOCK();
}

bool inputNextEvent(InputEvent& e) {
    bool got = false;
    IN_LOCK();
    if (s_evTail != s_evHead) { e = s_ev[s_evTail]; s_evTail = (uint8_t)((s_evTail + 1) & 15); got = true; }
    IN_UNLOCK();
    return got;
}
void inputTouchNow(bool& down, int& x, int& y) { IN_LOCK(); down = s_down; x = s_x; y = s_y; IN_UNLOCK(); }
void inputButtons(bool& bHold, bool& bClick, bool& cPress, bool& aPress) {
    IN_LOCK();
    bHold = s_bHold; bClick = s_bClick; cPress = s_cPress; aPress = s_aPress;
    s_bHold = s_bClick = s_cPress = s_aPress = false;
    IN_UNLOCK();
}

#ifndef HOST
static void inputTask(void*) {
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        inputService();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(10));
    }
}
#endif

void inputBegin() {
#ifndef HOST
    if (s_bus) return;
    s_bus = xSemaphoreCreateMutex();
    memReleaseTask();                                  // (its stack, kept since the start of setup)
    xTaskCreatePinnedToCore(inputTask, "input", 6144, nullptr, 3, nullptr, 0);   // above the LCD push (2), below audio (4); (6 KB: the bias it learns is saved to NVS from here)
#endif
}

}   // namespace mantis
