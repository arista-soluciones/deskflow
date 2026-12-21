/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/PhysicalKeys.h"

#include <utility>

namespace deskflow {

namespace {

// XKB keycodes are evdev codes plus this offset.
constexpr KeyButton kXkbOffset = 8;

// Windows scan codes with the E0 prefix carry this bit in a KeyButton.
constexpr KeyButton kWin32Extended = 0x100;

// evdev codes 1 (Esc) to 83 (keypad .) are the PC set 1 scan codes themselves,
// except NumLock (69): Windows reports it with the E0 bit, and the plain 0x45
// is Pause (see MSWindowsKeyState::getKeyMap). The other keys are listed here.
constexpr std::pair<KeyButton, KeyButton> kEvdevToWin32[] = {
    {69, kWin32Extended | 0x45},  // KEY_NUMLOCK
    {86, 0x56},                   // KEY_102ND: the ISO key next to left shift
    {87, 0x57},                   // KEY_F11
    {88, 0x58},                   // KEY_F12
    {89, 0x73},                   // KEY_RO
    {92, 0x79},                   // KEY_HENKAN
    {93, 0x70},                   // KEY_KATAKANAHIRAGANA
    {94, 0x7B},                   // KEY_MUHENKAN
    {96, kWin32Extended | 0x1C},  // KEY_KPENTER
    {97, kWin32Extended | 0x1D},  // KEY_RIGHTCTRL
    {98, kWin32Extended | 0x35},  // KEY_KPSLASH
    {99, kWin32Extended | 0x37},  // KEY_SYSRQ (Print Screen)
    {100, kWin32Extended | 0x38}, // KEY_RIGHTALT (AltGr)
    {102, kWin32Extended | 0x47}, // KEY_HOME
    {103, kWin32Extended | 0x48}, // KEY_UP
    {104, kWin32Extended | 0x49}, // KEY_PAGEUP
    {105, kWin32Extended | 0x4B}, // KEY_LEFT
    {106, kWin32Extended | 0x4D}, // KEY_RIGHT
    {107, kWin32Extended | 0x4F}, // KEY_END
    {108, kWin32Extended | 0x50}, // KEY_DOWN
    {109, kWin32Extended | 0x51}, // KEY_PAGEDOWN
    {110, kWin32Extended | 0x52}, // KEY_INSERT
    {111, kWin32Extended | 0x53}, // KEY_DELETE
    {117, 0x59},                  // KEY_KPEQUAL
    {119, 0x45},                  // KEY_PAUSE
    {121, 0x7E},                  // KEY_KPCOMMA
    {124, 0x7D},                  // KEY_YEN
    {125, kWin32Extended | 0x5B}, // KEY_LEFTMETA
    {126, kWin32Extended | 0x5C}, // KEY_RIGHTMETA
    {127, kWin32Extended | 0x5D}, // KEY_COMPOSE (menu)
    {183, 0x64},                  // KEY_F13
    {184, 0x65},                  // KEY_F14
    {185, 0x66},                  // KEY_F15
    {186, 0x67},                  // KEY_F16
    {187, 0x68},                  // KEY_F17
    {188, 0x69},                  // KEY_F18
    {189, 0x6A},                  // KEY_F19
    {190, 0x6B},                  // KEY_F20
    {191, 0x6C},                  // KEY_F21
    {192, 0x6D},                  // KEY_F22
    {193, 0x6E},                  // KEY_F23
    {194, 0x76},                  // KEY_F24
};

constexpr KeyButton kEvdevNumLock = 69;
constexpr KeyButton kEvdevLastDirect = 83;

KeyButton evdevToWin32(KeyButton evdev)
{
  if (evdev == 0) {
    return 0;
  }
  if (evdev <= kEvdevLastDirect && evdev != kEvdevNumLock) {
    return evdev;
  }
  for (const auto &[from, to] : kEvdevToWin32) {
    if (from == evdev) {
      return to;
    }
  }
  return 0;
}

KeyButton win32ToEvdev(KeyButton scanCode)
{
  if (scanCode == 0) {
    return 0;
  }
  for (const auto &[from, to] : kEvdevToWin32) {
    if (to == scanCode) {
      return from;
    }
  }
  if (scanCode <= kEvdevLastDirect && scanCode != 0x45) {
    return scanCode;
  }
  return 0;
}

KeyButton toEvdev(KeyButton code, KeyCodeSet from)
{
  switch (from) {
  case KeyCodeSet::Xkb:
    return code > kXkbOffset ? static_cast<KeyButton>(code - kXkbOffset) : 0;
  case KeyCodeSet::Win32:
    return win32ToEvdev(code);
  default:
    return 0;
  }
}

KeyButton fromEvdev(KeyButton evdev, KeyCodeSet to)
{
  if (evdev == 0) {
    return 0;
  }
  switch (to) {
  case KeyCodeSet::Xkb:
    return static_cast<KeyButton>(evdev + kXkbOffset);
  case KeyCodeSet::Win32:
    return evdevToWin32(evdev);
  default:
    return 0;
  }
}

} // namespace

KeyCodeSet localKeyCodeSet()
{
#if defined(_WIN32)
  return KeyCodeSet::Win32;
#elif defined(__APPLE__)
  return KeyCodeSet::MacOS;
#else
  return KeyCodeSet::Xkb;
#endif
}

KeyCodeSet keyCodeSetFromValue(uint32_t value)
{
  switch (value) {
  case static_cast<uint32_t>(KeyCodeSet::Xkb):
    return KeyCodeSet::Xkb;
  case static_cast<uint32_t>(KeyCodeSet::Win32):
    return KeyCodeSet::Win32;
  case static_cast<uint32_t>(KeyCodeSet::MacOS):
    return KeyCodeSet::MacOS;
  default:
    return KeyCodeSet::Unknown;
  }
}

const char *keyCodeSetName(KeyCodeSet set)
{
  switch (set) {
  case KeyCodeSet::Xkb:
    return "xkb";
  case KeyCodeSet::Win32:
    return "win32";
  case KeyCodeSet::MacOS:
    return "macos";
  default:
    return "unknown";
  }
}

KeyButton translateKeyCode(KeyButton code, KeyCodeSet from, KeyCodeSet to)
{
  if (code == 0 || from == KeyCodeSet::Unknown || to == KeyCodeSet::Unknown) {
    return 0;
  }
  if (from == to) {
    return code;
  }
  // evdev is the common ground: every translation goes through it
  return fromEvdev(toEvdev(code, from), to);
}

} // namespace deskflow
