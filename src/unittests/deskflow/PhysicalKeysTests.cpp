/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "PhysicalKeysTests.h"

#include "deskflow/PhysicalKeys.h"

using deskflow::KeyCodeSet;
using deskflow::translateKeyCode;

namespace {

// XKB keycodes are evdev codes + 8
constexpr KeyButton xkb(KeyButton evdev)
{
  return static_cast<KeyButton>(evdev + 8);
}

} // namespace

void PhysicalKeysTests::xkbToWin32_data()
{
  QTest::addColumn<int>("evdev");
  QTest::addColumn<int>("scanCode");

  // main block: evdev and set 1 share their numbers
  QTest::newRow("Esc") << 1 << 0x01;
  QTest::newRow("1") << 2 << 0x02;
  QTest::newRow("Q") << 16 << 0x10;
  QTest::newRow("A") << 30 << 0x1E;
  QTest::newRow("grave") << 41 << 0x29;
  QTest::newRow("left shift") << 42 << 0x2A;
  QTest::newRow("backslash") << 43 << 0x2B;
  QTest::newRow("right shift") << 54 << 0x36;
  QTest::newRow("left alt") << 56 << 0x38;
  QTest::newRow("space") << 57 << 0x39;
  QTest::newRow("F1") << 59 << 0x3B;
  QTest::newRow("F10") << 68 << 0x44;
  QTest::newRow("scroll lock") << 70 << 0x46;
  QTest::newRow("keypad 7") << 71 << 0x47;
  QTest::newRow("keypad .") << 83 << 0x53;

  // windows: NumLock carries the E0 bit, the plain 0x45 is Pause
  QTest::newRow("num lock") << 69 << 0x145;
  QTest::newRow("pause") << 119 << 0x45;

  QTest::newRow("ISO key <>") << 86 << 0x56;
  QTest::newRow("F11") << 87 << 0x57;
  QTest::newRow("F12") << 88 << 0x58;
  QTest::newRow("ro") << 89 << 0x73;
  QTest::newRow("henkan") << 92 << 0x79;
  QTest::newRow("katakana/hiragana") << 93 << 0x70;
  QTest::newRow("muhenkan") << 94 << 0x7B;
  QTest::newRow("keypad enter") << 96 << 0x11C;
  QTest::newRow("right ctrl") << 97 << 0x11D;
  QTest::newRow("keypad /") << 98 << 0x135;
  QTest::newRow("print screen") << 99 << 0x137;
  QTest::newRow("right alt / AltGr") << 100 << 0x138;
  QTest::newRow("home") << 102 << 0x147;
  QTest::newRow("up") << 103 << 0x148;
  QTest::newRow("page up") << 104 << 0x149;
  QTest::newRow("left") << 105 << 0x14B;
  QTest::newRow("right") << 106 << 0x14D;
  QTest::newRow("end") << 107 << 0x14F;
  QTest::newRow("down") << 108 << 0x150;
  QTest::newRow("page down") << 109 << 0x151;
  QTest::newRow("insert") << 110 << 0x152;
  QTest::newRow("delete") << 111 << 0x153;
  QTest::newRow("keypad =") << 117 << 0x59;
  QTest::newRow("keypad ,") << 121 << 0x7E;
  QTest::newRow("yen") << 124 << 0x7D;
  QTest::newRow("left windows") << 125 << 0x15B;
  QTest::newRow("right windows") << 126 << 0x15C;
  QTest::newRow("menu") << 127 << 0x15D;
  QTest::newRow("F13") << 183 << 0x64;
  QTest::newRow("F23") << 193 << 0x6E;
  QTest::newRow("F24") << 194 << 0x76;
}

void PhysicalKeysTests::xkbToWin32()
{
  QFETCH(int, evdev);
  QFETCH(int, scanCode);

  QCOMPARE(translateKeyCode(xkb(evdev), KeyCodeSet::Xkb, KeyCodeSet::Win32), static_cast<KeyButton>(scanCode));
}

void PhysicalKeysTests::win32ToXkb_roundTrip()
{
  // every key that reaches windows comes back to the same linux key
  for (KeyButton evdev = 1; evdev < 256; ++evdev) {
    const auto scanCode = translateKeyCode(xkb(evdev), KeyCodeSet::Xkb, KeyCodeSet::Win32);
    if (scanCode == 0) {
      continue;
    }
    QCOMPARE(translateKeyCode(scanCode, KeyCodeSet::Win32, KeyCodeSet::Xkb), xkb(evdev));
  }
}

void PhysicalKeysTests::sameCodeSet_isIdentity()
{
  QCOMPARE(translateKeyCode(0x1E, KeyCodeSet::Win32, KeyCodeSet::Win32), KeyButton{0x1E});
  QCOMPARE(translateKeyCode(xkb(30), KeyCodeSet::Xkb, KeyCodeSet::Xkb), xkb(30));
}

void PhysicalKeysTests::untranslatable_returnsZero()
{
  // media keys travel as characters
  QCOMPARE(translateKeyCode(xkb(113), KeyCodeSet::Xkb, KeyCodeSet::Win32), KeyButton{0}); // KEY_MUTE
  // no code, or a code set without a table
  QCOMPARE(translateKeyCode(0, KeyCodeSet::Xkb, KeyCodeSet::Win32), KeyButton{0});
  QCOMPARE(translateKeyCode(xkb(30), KeyCodeSet::Unknown, KeyCodeSet::Win32), KeyButton{0});
  QCOMPARE(translateKeyCode(xkb(30), KeyCodeSet::Xkb, KeyCodeSet::Unknown), KeyButton{0});
  QCOMPARE(translateKeyCode(1, KeyCodeSet::MacOS, KeyCodeSet::Win32), KeyButton{0});
  // xkb keycodes below 9 are not keys
  QCOMPARE(translateKeyCode(8, KeyCodeSet::Xkb, KeyCodeSet::Win32), KeyButton{0});
}

void PhysicalKeysTests::keyCodeSetFromValue()
{
  QCOMPARE(deskflow::keyCodeSetFromValue(1), KeyCodeSet::Xkb);
  QCOMPARE(deskflow::keyCodeSetFromValue(2), KeyCodeSet::Win32);
  QCOMPARE(deskflow::keyCodeSetFromValue(3), KeyCodeSet::MacOS);
  QCOMPARE(deskflow::keyCodeSetFromValue(0), KeyCodeSet::Unknown);
  QCOMPARE(deskflow::keyCodeSetFromValue(42), KeyCodeSet::Unknown);
}

void PhysicalKeysTests::localKeyCodeSet_isKnown()
{
  QVERIFY(deskflow::localKeyCodeSet() != KeyCodeSet::Unknown);
}

QTEST_MAIN(PhysicalKeysTests)
