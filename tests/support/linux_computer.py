# SPDX-License-Identifier: GPL-2.0-or-later
"""A simulated Linux PC, driven by the real library that desktops use: libxkbcommon.

The library reads the layouts and the rules of the dead keys installed with X.Org.
"""

import ctypes
from dataclasses import dataclass, field
from functools import cache

from tools.common.keymap_file import keycode_values

from .computer import ALT, CTRL, GUI, SHIFT, Computer, HostLayout, UnicodeInput
from .reference_layouts import keycodes_by_x11_name

# The layouts to choose in the settings: "English (US, intl., with dead keys)", "French (alt.)",
# "French (BEPO)" and "French (Ergo-L)", then "French (AZERTY, AFNOR)",
# "French" and "French (AZERTY)", as (layout, variant).
_VARIANTS = {
    HostLayout.US: ("us", "intl"),
    HostLayout.AZERTY: ("fr", "oss"),
    HostLayout.BEPO: ("fr", "bepo"),
    HostLayout.ERGOL: ("fr", "ergol"),
    HostLayout.AZERTY_STANDARD: ("fr", "afnor"),
    HostLayout.AZERTY_BASIC: ("fr", ""),
    HostLayout.AZERTY_PLAIN: ("fr", "azerty"),
}

_LOCALE = b"en_US.UTF-8"

# X11 names of the modifiers, in the order of their bits in a USB report.
_MODIFIER_NAMES = ("LCTL", "LFSH", "LALT", "LWIN", "RCTL", "RTSH", "RALT", "RWIN")
_OTHER_KEYS = {"KC_NUHS": "BKSL", "KC_ENTER": "RTRN", "KC_CAPS": "CAPS"}

# Values of libxkbcommon.
_KEY_UP, _KEY_DOWN = 0, 1
_STAR = 0xFE12  # XK_ISO_Level5_Latch: how X11 calls the ★ of Ergo-L
_NOTHING, _COMPOSING, _COMPOSED, _CANCELLED = range(4)


class _Names(ctypes.Structure):
    """`struct xkb_rule_names`: the choices made in the settings of a desktop."""

    _fields_ = [(name, ctypes.c_char_p) for name in ("rules", "model", "layout", "variant", "options")]


@cache
def _library():
    """Loads libxkbcommon. Pointers must be declared, or ctypes would cut them in half."""
    library = ctypes.CDLL("libxkbcommon.so.0")
    pointer, number = ctypes.c_void_p, ctypes.c_uint32
    signatures = {
        "xkb_context_new": (pointer, [ctypes.c_int]),
        "xkb_keymap_new_from_names": (pointer, [pointer, ctypes.POINTER(_Names), ctypes.c_int]),
        "xkb_keymap_key_by_name": (number, [pointer, ctypes.c_char_p]),
        "xkb_state_new": (pointer, [pointer]),
        "xkb_state_update_key": (ctypes.c_int, [pointer, number, ctypes.c_int]),
        "xkb_state_key_get_one_sym": (number, [pointer, number]),
        "xkb_keysym_to_utf32": (number, [number]),
        "xkb_compose_table_new_from_locale": (pointer, [pointer, ctypes.c_char_p, ctypes.c_int]),
        "xkb_compose_state_new": (pointer, [pointer, ctypes.c_int]),
        "xkb_compose_state_reset": (None, [pointer]),
        "xkb_compose_state_feed": (ctypes.c_int, [pointer, number]),
        "xkb_compose_state_get_status": (ctypes.c_int, [pointer]),
        "xkb_compose_state_get_utf8": (ctypes.c_int, [pointer, ctypes.c_char_p, ctypes.c_size_t]),
    }
    for name, (result, arguments) in signatures.items():
        getattr(library, name).restype = result
        getattr(library, name).argtypes = arguments
    return library


class _Keyboard:
    """A layout as libxkbcommon runs it, with its dead keys."""

    def __init__(self, layout):
        self.library = _library()
        context = self.library.xkb_context_new(0)
        name, variant = _VARIANTS[layout]
        names = _Names(b"evdev", b"pc105", name.encode(), variant.encode(), b"")
        self.keymap = self.library.xkb_keymap_new_from_names(context, ctypes.byref(names), 0)
        assert self.keymap, f"X.Org has no layout {name}({variant})"
        self.state = self.library.xkb_state_new(self.keymap)
        table = self.library.xkb_compose_table_new_from_locale(context, _LOCALE, 0)
        self.compose = self.library.xkb_compose_state_new(table, 0)

    def code(self, x11_name):
        """Returns the number of a key for the library."""
        return self.library.xkb_keymap_key_by_name(self.keymap, x11_name.encode())

    def move(self, x11_name, is_down):
        """Presses or releases a key, for its effect on the modifiers."""
        self.library.xkb_state_update_key(self.state, self.code(x11_name), _KEY_DOWN if is_down else _KEY_UP)

    def tap(self, x11_name):
        """Presses and releases a key."""
        self.move(x11_name, True)
        self.move(x11_name, False)

    def symbol(self, x11_name):
        """Returns what a key gives under the current modifiers, as a number of X11."""
        return self.library.xkb_state_key_get_one_sym(self.state, self.code(x11_name))

    def symbol_after(self, dead_key, x11_name, shift):
        """Returns what a key gives right after ★."""
        self.tap(dead_key)
        if shift:
            self.move("LFSH", True)
        symbol = self.symbol(x11_name)
        self.tap(x11_name)
        if shift:
            self.move("LFSH", False)
        return symbol

    def character(self, symbol):
        """Converts a number of X11 to a character. Empty for a dead key or a key such as an arrow."""
        code_point = self.library.xkb_keysym_to_utf32(symbol)
        return chr(code_point) if code_point else ""

    def forget_accent(self):
        """Forgets a dead key that waits for its letter."""
        self.library.xkb_compose_state_reset(self.compose)

    def feed(self, symbol):
        """Gives a symbol to the dead keys. Returns (status, text)."""
        self.library.xkb_compose_state_feed(self.compose, symbol)
        status = self.library.xkb_compose_state_get_status(self.compose)
        text = ctypes.create_string_buffer(16)
        if status == _COMPOSED:
            self.library.xkb_compose_state_get_utf8(self.compose, text, len(text))
        if status in (_COMPOSED, _CANCELLED):
            self.forget_accent()
        return status, text.value.decode()


@cache
def _x11_names():
    """Returns {keycode: X11 name of the key}."""
    names = {keycode: name for name, keycode in keycodes_by_x11_name().items()}
    return names | {keycode_values()[keycode]: name for keycode, name in _OTHER_KEYS.items()}


@cache
def linux_characters(layout):
    """Lists the characters that a layout can type, alone or with one dead key."""
    keyboard, names = _Keyboard(layout), keycodes_by_x11_name()

    symbols = set()
    for held in ((), ("LFSH",), ("RALT",), ("LFSH", "RALT")):
        for modifier in held:
            keyboard.move(modifier, True)
        symbols |= {keyboard.symbol(name) for name in names}
        for modifier in held:
            keyboard.move(modifier, False)

    # On an é key without É, Caps Lock gives it.
    keyboard.tap("CAPS")
    symbols |= {keyboard.symbol(name) for name in names}
    keyboard.tap("CAPS")

    # What comes after ★ can be a dead key, but can't follow one.
    after_star = set()
    if star := next((name for name in names if keyboard.symbol(name) == _STAR), None):
        after_star = {keyboard.symbol_after(star, name, shift) for name in names for shift in (False, True)}

    characters = {keyboard.character(symbol) for symbol in symbols | after_star}
    for dead_key in symbols | after_star:
        if not 0xFE50 <= dead_key <= 0xFE8F:
            continue
        for symbol in symbols:
            keyboard.forget_accent()
            keyboard.feed(dead_key)
            status, text = keyboard.feed(symbol)
            characters |= {text} if status == _COMPOSED else set()
    return {character for character in characters if len(character) == 1}


@dataclass
class LinuxComputer(Computer):
    """Linux, with the hexadecimal input of IBus and GTK if chosen."""

    _keyboard: _Keyboard = field(init=False)
    _code: str | None = None  # digits typed since Ctrl + Shift + u

    def __post_init__(self):
        self._keyboard = _Keyboard(self.host.layout)
        if self.caps_lock:
            self._keyboard.tap("CAPS")

    def _change_modifiers(self, modifiers):
        """Tells the library which modifiers moved."""
        for rank, name in enumerate(_MODIFIER_NAMES):
            if (modifiers ^ self.modifiers) >> rank & 1:
                self._keyboard.move(name, modifiers >> rank & 1)

    def _press(self, keycode, modifiers):
        """A key went down."""
        name = _x11_names().get(keycode)
        assert name, f"key {keycode} means nothing in a text on Linux"
        symbol = self._keyboard.symbol(name)
        self._keyboard.move(name, True)
        if name == "CAPS":
            self.caps_lock = not self.caps_lock
            return
        if symbol == _STAR:
            self.pending_accent = "★"  # the library ignores it as an accent: it only opens other levels
            self._keyboard.feed(symbol)
            return
        character = "\n" if name == "RTRN" else self._keyboard.character(symbol)
        if self._code is not None:
            self._continue_code(character)
        elif modifiers & (CTRL | ALT | GUI):
            self._press_shortcut(modifiers, character)
        else:
            self._type(symbol, character)

    def _release(self, keycode):
        """A key went up."""
        self._keyboard.move(_x11_names()[keycode], False)

    def _press_shortcut(self, modifiers, character):
        """Notes a shortcut, or starts a code."""
        starts_code = modifiers & CTRL and modifiers & SHIFT and character == "U"
        if starts_code and self.unicode_input == UnicodeInput.HEX:
            self._code = ""
        else:
            self.shortcuts.append((modifiers, character))

    def _continue_code(self, character):
        """Adds a digit to the code, or ends it with a space."""
        if character == " ":
            self.text += chr(int(self._code, 16))
            self._code = None
        else:
            assert character in "0123456789abcdef", f"{character} in a code"
            self._code += character

    def _type(self, symbol, character):
        """Writes a character, once the dead keys had their say."""
        status, text = self._keyboard.feed(symbol)
        self.pending_accent = "dead key" if status == _COMPOSING else None
        if status == _COMPOSED:
            self.text += text
        elif status == _NOTHING:
            self.text += character
