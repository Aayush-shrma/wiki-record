#pragma once
#include <string>
#include <vector>
#include "recorder.h"   // Rect

namespace wr {

// Helpers for recording a single window on X11. On Wayland the portal shows its
// own window picker, so none of this is used there.
struct WindowInfo {
  unsigned long xid = 0;
  std::string title;
};

enum class WindowState { Gone, Hidden, Visible };

// Normal application windows of other programs, topmost first.
std::vector<WindowInfo> list_windows();

// `rect` receives the position and size in device pixels unless the window is gone.
WindowState window_state(unsigned long xid, Rect& rect);

// While redirected, the X server keeps the full contents of a window even where
// other windows cover it. Only makes a difference without a compositor.
void window_redirect(unsigned long xid, bool on);

}  // namespace wr
