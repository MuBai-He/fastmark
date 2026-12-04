"""XTest keyboard and pointer input for the isolated benchmark display."""

import ctypes as C


def binding(lib, name, result, *types):
    fn = getattr(lib, name)
    fn.argtypes = types
    fn.restype = result
    return fn


class Screen:
    def __init__(self):
        x = C.CDLL("libX11.so.6")
        t = C.CDLL("libXtst.so.6")
        ptr, num, delay = C.c_void_p, C.c_int, C.c_ulong
        self.display = binding(x, "XOpenDisplay", ptr, C.c_char_p)(None)
        if not self.display:
            raise RuntimeError("No X11 display")
        self.keysym = binding(x, "XStringToKeysym", delay, C.c_char_p)
        self.keycode = binding(x, "XKeysymToKeycode", num, ptr, delay)
        self.key = binding(t, "XTestFakeKeyEvent", num, ptr, C.c_uint, num, delay)
        self.button = binding(t, "XTestFakeButtonEvent", num, ptr, C.c_uint, num, delay)
        self.motion = binding(t, "XTestFakeMotionEvent", num, ptr, num, num, num, delay)
        self.flush = binding(x, "XFlush", num, ptr)
        self.root = binding(x, "XDefaultRootWindow", delay, ptr)(self.display)
        self.atom = binding(x, "XInternAtom", delay, ptr, C.c_char_p, num)
        self.property = binding(
            x,
            "XGetWindowProperty",
            num,
            ptr,
            delay,
            delay,
            C.c_long,
            C.c_long,
            num,
            delay,
            C.POINTER(delay),
            C.POINTER(num),
            C.POINTER(delay),
            C.POINTER(delay),
            C.POINTER(ptr),
        )
        self.free = binding(x, "XFree", num, ptr)

    def root_has_items(self, name):
        atom = self.atom(self.display, name.encode(), 1)
        if not atom:
            return False
        actual, count, rest = C.c_ulong(), C.c_ulong(), C.c_ulong()
        form, data = C.c_int(), C.c_void_p()
        code = self.property(
            self.display,
            self.root,
            atom,
            0,
            1,
            0,
            0,
            C.byref(actual),
            C.byref(form),
            C.byref(count),
            C.byref(rest),
            C.byref(data),
        )
        if data:
            self.free(data)
        return code == 0 and count.value > 0

    def press(self, name, down):
        code = self.keycode(self.display, self.keysym(name.encode()))
        self.key(self.display, code, down, 0)
        self.flush(self.display)

    def click(self, x, y, button=1):
        self.motion(self.display, -1, x, y, 0)
        self.button(self.display, button, 1, 0)
        self.button(self.display, button, 0, 0)
        self.flush(self.display)

    def move(self, x, y):
        self.motion(self.display, -1, x, y, 0)
        self.flush(self.display)

    def drag_down(self, x, height):
        self.button(self.display, 1, 1, 0)
        self.motion(self.display, -1, x, height - 1, 0)
        self.button(self.display, 1, 0, 0)
        self.flush(self.display)
