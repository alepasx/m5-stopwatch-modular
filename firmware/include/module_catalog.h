#pragma once
// Optional native pages can be removed at build time without changing the router.
#ifndef STOPWATCH_WITH_IMU
#define STOPWATCH_WITH_IMU 1
#endif
#ifndef STOPWATCH_WITH_SPECTRUM
#define STOPWATCH_WITH_SPECTRUM 1
#endif
#ifndef STOPWATCH_WITH_WHEEL
#define STOPWATCH_WITH_WHEEL 1
#endif
#ifndef STOPWATCH_WITH_GPIO
#define STOPWATCH_WITH_GPIO 1
#endif
#if STOPWATCH_WITH_IMU
#define STOPWATCH_IMU(X) X("imu", "Movimento", 2, Module)
#else
#define STOPWATCH_IMU(X)
#endif
#if STOPWATCH_WITH_SPECTRUM
#define STOPWATCH_SPECTRUM(X) X("fft", "Spettro", 2, Module)
#else
#define STOPWATCH_SPECTRUM(X)
#endif
#if STOPWATCH_WITH_WHEEL
#define STOPWATCH_WHEEL(X) X("wheel", "Ruota", 2, Module)
#else
#define STOPWATCH_WHEEL(X)
#endif
#if STOPWATCH_WITH_GPIO
#define STOPWATCH_GPIO(X) X("gpio", "GPIO", 2, Module)
#else
#define STOPWATCH_GPIO(X)
#endif
#ifdef STOPWATCH_FIDO_LAB
#define STOPWATCH_KEY(X) X("key", "Chiave", 2, SecurityKey)
#else
#define STOPWATCH_KEY(X)
#endif
// Stable IDs are the wire contract; indices are generated, never sent to clients.
#define STOPWATCH_MODULES(X) \
 X("home", "Casa", 0, HomeAssistant) \
 X("notes", "Note", 1, Notes) \
 X("badge", "Badge", 1, Badge) \
 X("clock", "Orologio", 1, ClockMenu) \
 X("media", "Media", 0, Media) \
 X("usb", "Ponte", 2, UsbControl) \
 STOPWATCH_KEY(X) \
 X("system", "Sistema", 2, System) \
 X("focus", "Focus", 1, Focus) \
 X("slides", "Slide", 2, Slides) \
 X("stopwatch", "Cronometro", 1, Stopwatch) \
 X("timer", "Timer", 1, Timer) \
 X("alarms", "Sveglie", 1, Module) \
 STOPWATCH_IMU(X) \
 STOPWATCH_SPECTRUM(X) \
 STOPWATCH_WHEEL(X) \
 STOPWATCH_GPIO(X)
