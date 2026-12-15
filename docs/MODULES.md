# Add or remove a page

Native extensions live under `firmware/src/modules/<name>/`. The main loop owns M5 hardware, rendering and shared services; a page must not start another display or I2C driver.

```cpp
#include "core/page.h"
namespace {
class HelloPage final : public modular::Page {
public:
    const char* id() const override { return "hello"; }
    void draw(modular::Context& context) override {
        context.title("Hello");
        context.line("My independent page", 233);
    }
    bool action(modular::Action action, int x, int y) override {
        return action == modular::Action::Select;
    }
};
HelloPage page;
modular::Registration registration(page);
}
```

Add one entry to `STOPWATCH_MODULES` in `firmware/include/module_catalog.h`:

```cpp
X("hello", "Hello", 1, Module)
```

PlatformIO discovers the `.cpp` automatically. The generated catalog supplies IDs, names, groups, defaults, BLE enumeration and launcher routes. Adding a native page does not require adding a case to `main.cpp`.

Groups: 0 Home, 1 Pocket, 2 Tools. Stable string IDs are the wire/storage contract; do not rename a published ID casually. `system` must remain available. Native pages implement `enter`, `leave`, `draw`, `action` and `update` as needed. Release temporary buffers and subscriptions in `leave`. Long work must not block input or BLE.

The original StopWatch screens use compatibility routes so their audio/network/USB behavior remains available during the UI migration. Those views still have specialized handlers in the imported runtime. New pages use the lifecycle registry. A future full migration of each imported view can happen independently, preserving IDs and protocols.

## Shared services

Timer, stopwatch, Focus and persisted alarms belong to `modular::services()`, not to a page. Updating a timer remains the main loop's responsibility when that page is hidden. File transfers, USB and network tasks preserve the upstream resource ownership. The spectrum page yields the microphone during recording/playback.

`update(now, audioBusy)` returns true to request a redraw. Touch and physical buttons arrive through `action`. Holding A navigates back; holding A+B returns home. Keep these system gestures reachable.

## Remove a native module from a build

Use the `stopwatch-minimal` environment or set one or more build flags to zero:

```ini
-DSTOPWATCH_WITH_IMU=0
-DSTOPWATCH_WITH_SPECTRUM=0
-DSTOPWATCH_WITH_FLUID=0
-DSTOPWATCH_WITH_WHEEL=0
```

Both catalog entries and native registrations follow the same flag. Generated arrays adjust automatically. Saved page layouts drop entries absent from the current build and fall back to the launcher if their startup page disappeared. Removing a page does not delete user files or disable unrelated background services.

For your own module, guard the catalog entry and registration with the same build option. Excluding a module removes its code at link time; hiding it in Android affects navigation only.

## Checks

Build full/minimal firmware and run `python3 tools/verify.py`. Verify page entry/exit, memory after repeated navigation, touch on a circular display, global back/home and operation while a timer or recording is active.
