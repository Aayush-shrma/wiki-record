#include "shortcuts.h"
#include <gtk/gtk.h>
#ifdef WR_HAVE_X11
#include <gdk/gdkx.h>
#include <X11/Xlib.h>
#endif

namespace wr {

#ifdef WR_HAVE_X11
namespace {

struct Bind { KeyCode code = 0; unsigned mods = 0; };
std::array<Bind, kHotkeys.size()> g_binds;
Shortcuts::Callback g_cb;

constexpr unsigned kMods = ControlMask | Mod1Mask | ShiftMask | Mod4Mask;
constexpr unsigned kLocks[] = {0, Mod2Mask, LockMask, Mod2Mask | LockMask};   // NumLock / CapsLock variants

GdkFilterReturn filter(GdkXEvent* xe, GdkEvent*, gpointer) {
  auto* e = static_cast<XEvent*>(xe);
  if (e->type != KeyPress) return GDK_FILTER_CONTINUE;
  for (size_t i = 0; i < g_binds.size(); ++i) {
    if (g_binds[i].code && g_binds[i].code == e->xkey.keycode && g_binds[i].mods == (e->xkey.state & kMods)) {
      g_idle_add([](gpointer d) -> gboolean { if (g_cb) g_cb(static_cast<const char*>(d)); return G_SOURCE_REMOVE; },
                 const_cast<char*>(kHotkeys[i].action));
      return GDK_FILTER_REMOVE;
    }
  }
  return GDK_FILTER_CONTINUE;
}

void ungrab(Display* xd, const Bind& b) {
  for (unsigned l : kLocks) XUngrabKey(xd, b.code, b.mods | l, DefaultRootWindow(xd));
}

}  // namespace
#endif

bool Shortcuts::supported() {
#ifdef WR_HAVE_X11
  return GDK_IS_X11_DISPLAY(gdk_display_get_default());
#else
  return false;
#endif
}

void Shortcuts::set_callback(Callback cb) {
#ifdef WR_HAVE_X11
  if (!supported()) return;
  if (!g_cb) gdk_window_add_filter(gdk_get_default_root_window(), filter, nullptr);
  g_cb = std::move(cb);
#else
  (void)cb;
#endif
}

Shortcuts::Failed Shortcuts::bind(const HotkeyAccels& accels) {
  Failed failed{};
#ifdef WR_HAVE_X11
  if (!supported()) return failed;
  GdkDisplay* d = gdk_display_get_default();
  Display* xd = gdk_x11_display_get_xdisplay(d);
  for (auto& b : g_binds) {
    if (b.code) ungrab(xd, b);
    b = Bind();
  }
  for (size_t i = 0; i < accels.size(); ++i) {
    guint key = 0;
    GdkModifierType mods = GdkModifierType(0);
    gtk_accelerator_parse(accels[i].c_str(), &key, &mods);
    if (!key) continue;
    gdk_keymap_map_virtual_modifiers(gdk_keymap_get_for_display(d), &mods);   // Super -> Mod4
    Bind b{XKeysymToKeycode(xd, key), mods & kMods};
    if (!b.code) { failed[i] = true; continue; }
    gdk_x11_display_error_trap_push(d);
    for (unsigned l : kLocks)
      XGrabKey(xd, b.code, b.mods | l, DefaultRootWindow(xd), False, GrabModeAsync, GrabModeAsync);
    failed[i] = gdk_x11_display_error_trap_pop(d) != 0;   // another program already owns this combo
    if (failed[i]) ungrab(xd, b);                         // do not keep a partial grab
    else g_binds[i] = b;
  }
#else
  (void)accels;
#endif
  return failed;
}

}  // namespace wr
