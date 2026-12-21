/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/KeyTypes.h"

#include <cstdint>

namespace deskflow {

//! Which physical key codes a KeyButton carries
/*!
The KeyButton of a key event is the server's own platform key code. A client
that wants to press the same physical key (rather than type the same character)
must know which kind of code it is. The server announces it with
kOptionServerKeyCodes.
*/
enum class KeyCodeSet : uint32_t
{
  Unknown = 0,
  Xkb = 1,   //!< XKB / X11 keycode: Linux evdev code + 8 (X11 and Wayland servers)
  Win32 = 2, //!< PC set 1 scan code, 0x100 set for the E0 prefix (Windows servers)
  MacOS = 3  //!< macOS virtual key code + 1 (macOS servers)
};

//! The key codes this computer's key events carry
KeyCodeSet localKeyCodeSet();

//! Read the value of kOptionServerKeyCodes; unknown values give KeyCodeSet::Unknown
KeyCodeSet keyCodeSetFromValue(uint32_t value);

//! A short name for logs
const char *keyCodeSetName(KeyCodeSet set);

//! Translate a physical key code between two code sets
/*!
Returns 0 when the key has no translation, so that the caller can fall back to
typing the character instead. Only the keys of a standard keyboard are
translated (main block, function keys, navigation, keypad, modifiers, the ISO
and Japanese extra keys); media keys keep travelling as characters.
*/
KeyButton translateKeyCode(KeyButton code, KeyCodeSet from, KeyCodeSet to);

} // namespace deskflow
