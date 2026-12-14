#pragma once
#include <stdlib.h>
#include <string.h>
#ifndef HOST
#include <esp_heap_caps.h>
#endif
// Runtime buffers. The ESP32's static RAM segment is small (the linker overflows if big arrays are
// declared static), so large buffers are allocated once at runtime instead:
//   memSlow: big, rarely touched -> PSRAM first
//   memFast: on a hot path       -> internal RAM first
namespace mantis {
inline void* memSlow(size_t n) {
#ifdef HOST
    return calloc(1, n);
#else
    void* p = heap_caps_calloc(1, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : calloc(1, n);
#endif
}
// The input and audio tasks are made last in setup(), and a task's stack must come from internal RAM. memFast() and
// the audio buffers fill internal RAM greedily before then, so whether two 6 KB stacks still fit was luck (0.7.0:
// they didn't, and the game ran on with no touch, no IMU and no sound). One stack's worth each is held from the
// start of setup() and let go just before its task is made.
inline void*& memTaskSlot(int i) { static void* s[2] = {nullptr, nullptr}; return s[i]; }
inline void memReserveTasks() {
#ifndef HOST
    for (int i = 0; i < 2; i++) if (!memTaskSlot(i)) memTaskSlot(i) = heap_caps_malloc(7 * 1024, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#endif
}
inline void memReleaseTask() {                         // one block: call right before xTaskCreate
#ifndef HOST
    for (int i = 1; i >= 0; i--) if (memTaskSlot(i)) { heap_caps_free(memTaskSlot(i)); memTaskSlot(i) = nullptr; return; }
#endif
}
inline void* memFast(size_t n) {
#ifdef HOST
    return calloc(1, n);
#else
    void* p = heap_caps_calloc(1, n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return p ? p : heap_caps_calloc(1, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#endif
}
}
