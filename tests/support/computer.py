# SPDX-License-Identifier: GPL-2.0-or-later
"""Simulated computers: they read the reports of the keyboard and write the text these produce.

This module holds what they have in common. Each system has its own module.
"""

from dataclasses import dataclass, field
from enum import Enum, IntEnum

# Bits of the modifiers in a USB report.
CTRL, ALT, RIGHT_ALT = 0x11, 0x04, 0x40
SHIFT, GUI = 0x22, 0x88


class System(IntEnum):
    """Systems of the computer. Same values as `host_system_t`."""

    WINDOWS = 0
    LINUX = 1
    MACOS = 2


class HostLayout(IntEnum):
    """Layouts of the computer. Same values as `host_layout_t`."""

    US = 0
    AZERTY = 1
    BEPO = 2
    ERGOL = 3
    AZERTY_STANDARD = 4
    AZERTY_BASIC = 5
    AZERTY_PLAIN = 6

    @property
    def is_azerty(self):
        """Tells whether the digits need Shift, and A and Q trade places."""
        return self == HostLayout.AZERTY or self >= HostLayout.AZERTY_STANDARD


class UnicodeInput(IntEnum):
    """What to do with rare characters. Same values as `unicode_input_t`."""

    OFF = 0
    WINCOMPOSE = 1
    HEX = 2


class Host(Enum):
    """Every computer the keyboard knows, as (system, layout)."""

    WINDOWS_US = (System.WINDOWS, HostLayout.US)
    WINDOWS_AZERTY = (System.WINDOWS, HostLayout.AZERTY)
    WINDOWS_AZERTY_STANDARD = (System.WINDOWS, HostLayout.AZERTY_STANDARD)
    WINDOWS_BEPO = (System.WINDOWS, HostLayout.BEPO)
    WINDOWS_ERGOL = (System.WINDOWS, HostLayout.ERGOL)
    LINUX_US = (System.LINUX, HostLayout.US)
    LINUX_AZERTY = (System.LINUX, HostLayout.AZERTY)
    LINUX_AZERTY_STANDARD = (System.LINUX, HostLayout.AZERTY_STANDARD)
    LINUX_AZERTY_BASIC = (System.LINUX, HostLayout.AZERTY_BASIC)
    LINUX_AZERTY_PLAIN = (System.LINUX, HostLayout.AZERTY_PLAIN)
    LINUX_BEPO = (System.LINUX, HostLayout.BEPO)
    LINUX_ERGOL = (System.LINUX, HostLayout.ERGOL)
    MACOS_US = (System.MACOS, HostLayout.US)
    MACOS_AZERTY = (System.MACOS, HostLayout.AZERTY)
    MACOS_BEPO = (System.MACOS, HostLayout.BEPO)
    MACOS_ERGOL = (System.MACOS, HostLayout.ERGOL)

    @property
    def system(self):
        """The system alone."""
        return self.value[0]

    @property
    def layout(self):
        """The layout alone."""
        return self.value[1]

    def unicode_inputs(self):
        """Lists the ways of typing rare characters that this computer offers."""
        if self.system == System.WINDOWS:
            return list(UnicodeInput)
        has_codes = self.system == System.LINUX or self.layout == HostLayout.US
        return [UnicodeInput.OFF, UnicodeInput.HEX] if has_codes else [UnicodeInput.OFF]

    def shortcut(self, modifiers, character):
        """Returns the shortcut that means here what Ctrl or GUI + character mean on a PC."""
        if self.system != System.MACOS:
            return modifiers, character
        kept = modifiers & ~(CTRL | GUI)  # Ctrl and Command trade places: bits 0 and 4 with bits 3 and 7
        return kept | (modifiers & CTRL) << 3 | (modifiers & GUI) >> 3, character


@dataclass(frozen=True)
class HostCharacter:
    """What a key of the computer's layout gives."""

    character: str
    is_dead: bool = False


@dataclass
class Computer:
    """Follows the reports of the keyboard. The subclasses say what a key does."""

    host: Host
    unicode_input: UnicodeInput = UnicodeInput.OFF

    text: str = ""
    shortcuts: list = field(default_factory=list)  # of (modifiers, character)
    modifiers: int = 0  # held at the moment
    keys: frozenset = frozenset()  # held at the moment
    pending_accent: str | None = None
    caps_lock: bool = False

    def read_report(self, modifiers, keys):
        """Takes a USB report into account."""
        if modifiers != self.modifiers:
            self._change_modifiers(modifiers)
        for keycode in self.keys - set(keys):
            self._release(keycode)
        for keycode in keys:
            if keycode not in self.keys:
                self._press(keycode, modifiers)
        self.modifiers, self.keys = modifiers, frozenset(keys)

    def _change_modifiers(self, modifiers):
        """Modifiers went down or up. `self.modifiers` still has the previous ones."""

    def _press(self, keycode, modifiers):
        """A key went down."""
        raise NotImplementedError

    def _release(self, keycode):
        """A key went up."""

    def apply_caps_lock(self, typed):
        """Returns what a key gives with Caps Lock, which changes the case of the letters."""
        if not self.caps_lock or typed.is_dead or not typed.character.isalpha():
            return typed
        return HostCharacter(typed.character.swapcase())

    def start_case(self):
        """Forgets the text and shortcuts, not what is held."""
        self.text, self.shortcuts = "", []
