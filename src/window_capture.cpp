#include "window_capture.h"
#include <gtk/gtk.h>
#ifdef WR_HAVE_X11
#include <gdk/gdkx.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xcomposite.h>
#endif

namespace wr {

#ifdef WR_HAVE_X11
namespace {

Display* xdisplay() {
  GdkDisplay* d = gdk_display_get_default();
  return GDK_IS_X11_DISPLAY(d) ? gdk_x11_display_get_xdisplay(d) : nullptr;
}

std::string window_title(Display* xd, Window w) {
  std::string title;
  Atom type = None;
  int format = 0;
  unsigned long n = 0, left = 0;
  unsigned char* data = nullptr;
  if (XGetWindowProperty(xd, w, XInternAtom(xd, "_NET_WM_NAME", False), 0, 1024, False,
                         XInternAtom(xd, "UTF8_STRING", False), &type, &format, &n, &left, &data) == Success && data) {
    title.assign(reinterpret_cast<char*>(data), n);
    XFree(data);
  }
  char* name = nullptr;
  if (title.empty() && XFetchName(xd, w, &name) && name) {
    title = name;
    XFree(name);
  }
  gchar* valid = g_utf8_make_valid(title.c_str(), -1);
  title = valid;
  g_free(valid);
  return title.empty() ? "Untitled window" : title;
}

}  // namespace
#endif

std::vector<WindowInfo> list_windows() {
  std::vector<WindowInfo> out;
#ifdef WR_HAVE_X11
  Display* xd = xdisplay();
  if (!xd) return out;
  GdkDisplay* d = gdk_display_get_default();
  GList* stack = gdk_screen_get_window_stack(gdk_screen_get_default());   // bottom to top
  for (GList* l = g_list_last(stack); l; l = l->prev) {
    auto* w = static_cast<GdkWindow*>(l->data);
    if (gdk_window_get_window_type(w) != GDK_WINDOW_FOREIGN) continue;     // one of our own windows
    GdkWindowTypeHint hint = gdk_window_get_type_hint(w);
    if (hint == GDK_WINDOW_TYPE_HINT_DESKTOP || hint == GDK_WINDOW_TYPE_HINT_DOCK) continue;
    gdk_x11_display_error_trap_push(d);                                    // it may close at any moment
    out.push_back({gdk_x11_window_get_xid(w), window_title(xd, gdk_x11_window_get_xid(w))});
    if (gdk_x11_display_error_trap_pop(d)) out.pop_back();
  }
  g_list_free_full(stack, g_object_unref);
#endif
  return out;
}

WindowState window_state(unsigned long xid, Rect& rect) {
#ifdef WR_HAVE_X11
  Display* xd = xdisplay();
  if (!xd || !xid) return WindowState::Gone;
  GdkDisplay* d = gdk_display_get_default();
  XWindowAttributes a;
  int x = 0, y = 0;
  Window child;
  gdk_x11_display_error_trap_push(d);
  bool ok = XGetWindowAttributes(xd, xid, &a) && XTranslateCoordinates(xd, xid, a.root, 0, 0, &x, &y, &child);
  if (gdk_x11_display_error_trap_pop(d) || !ok) return WindowState::Gone;
  rect = Rect{x, y, a.width, a.height};
  return a.map_state == IsViewable ? WindowState::Visible : WindowState::Hidden;
#else
  (void)xid; (void)rect;
  return WindowState::Gone;
#endif
}

void window_redirect(unsigned long xid, bool on) {
#ifdef WR_HAVE_X11
  Display* xd = xdisplay();
  int ev = 0, er = 0;
  if (!xd || !xid || !XCompositeQueryExtension(xd, &ev, &er)) return;
  GdkDisplay* d = gdk_display_get_default();
  gdk_x11_display_error_trap_push(d);
  if (on) XCompositeRedirectWindow(xd, xid, CompositeRedirectAutomatic);
  else XCompositeUnredirectWindow(xd, xid, CompositeRedirectAutomatic);
  gdk_x11_display_error_trap_pop_ignored(d);
#else
  (void)xid; (void)on;
#endif
}

}  // namespace wr
