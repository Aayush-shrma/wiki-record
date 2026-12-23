#pragma once
#include <array>
#include <functional>
#include <string>

namespace wr {

struct Hotkey {
  const char* action;   // application action, also used as the config key suffix
  const char* label;
  const char* accel;    // default, in GTK accelerator syntax
};

inline constexpr std::array<Hotkey, 5> kHotkeys = {{
    {"start", "Start recording", "<Primary><Alt>b"},
    {"pause-toggle", "Pause / Resume", "<Primary><Alt>p"},
    {"stop", "Stop recording", "<Primary><Alt>q"},
    {"screenshot-region", "Screenshot region", "<Primary><Alt>s"},
    {"show", "Show window", "<Primary><Alt>r"},
}};

// One accelerator per entry of kHotkeys; empty = disabled.
using HotkeyAccels = std::array<std::string, kHotkeys.size()>;

// Global hotkeys. Works on X11 sessions (XGrabKey). Wayland has no portable
// global-hotkey API, so bind() grabs nothing there; use the
// `wiki-record --start|--pause-toggle|--stop|--screenshot-region|--show` commands
// bound to custom keyboard shortcuts in the desktop settings instead.
class Shortcuts {
 public:
  using Callback = std::function<void(const char* action)>;
  using Failed = std::array<bool, kHotkeys.size()>;

  static bool supported();
  void set_callback(Callback cb);
  // Replaces all current grabs. Returns which hotkeys another program already owns.
  Failed bind(const HotkeyAccels& accels);
};

}  // namespace wr
