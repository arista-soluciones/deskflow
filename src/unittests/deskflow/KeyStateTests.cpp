/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2012 - 2016 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2011 Nick Bolton
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "KeyStateTests.h"
#include "base/EventQueue.h"
#include "deskflow/KeyMap.h"

#include "MockEventQueue.h"
#include "MockKeyMap.h"
#include "MockKeyState.h"

#include <algorithm>

namespace {

//! KeyState that records the keystrokes it is asked to synthesize.
class RecordingKeyState : public KeyState
{
public:
  RecordingKeyState(IEventQueue *events, deskflow::KeyMap &keyMap, std::vector<std::string> layouts, bool langSync)
      : KeyState(events, keyMap, std::move(layouts), langSync)
  {
  }

  int32_t pollActiveGroup() const override
  {
    return m_activeGroup;
  }
  KeyModifierMask pollActiveModifiers() const override
  {
    return m_polledModifiers;
  }
  bool fakeCtrlAltDel() override
  {
    return false;
  }
  void getKeyMap(deskflow::KeyMap &) override
  {
  }
  bool fakeMediaKey(KeyID) override
  {
    return false;
  }
  void pollPressedKeys(KeyButtonSet &) const override
  {
  }
  void fakeKey(const Keystroke &keystroke) override
  {
    m_faked.push_back(keystroke);
  }

  //! Translates like a windows client, with the real table
  bool mapPhysicalKey(
      KeyButton serverButton, deskflow::KeyCodeSet serverKeyCodes, KeyButton &localButton, uint32_t &clientData
  ) const override
  {
    localButton = deskflow::translateKeyCode(serverButton, serverKeyCodes, deskflow::KeyCodeSet::Win32);
    clientData = kPhysicalClientData;
    return localButton != 0;
  }

  static constexpr uint32_t kPhysicalClientData = 0x1234;

  int countStrokes(Keystroke::KeyType type) const
  {
    return static_cast<int>(std::count_if(m_faked.begin(), m_faked.end(), [type](const Keystroke &k) {
      return k.m_type == type;
    }));
  }

  int32_t m_activeGroup = 0;
  KeyModifierMask m_polledModifiers = 0;
  std::vector<Keystroke> m_faked;
};

//! Two groups on one button: a latin key in group 0 ("en"), a thai key in group 1 ("th").
void buildTwoGroupKeyMap(deskflow::KeyMap &keyMap, KeyID enKey, KeyID thKey, KeyButton button)
{
  deskflow::KeyMap::KeyItem item;
  item.m_button = button;

  item.m_id = enKey;
  item.m_group = 0;
  keyMap.addKeyEntry(item);

  item.m_id = thKey;
  item.m_group = 1;
  keyMap.addKeyEntry(item);

  keyMap.finish();
}

constexpr KeyID kLatinA = 'a';
constexpr KeyID kThaiFoFan = 0x0e1f; // ฟ, the same physical key as 'a' on a thai layout
constexpr KeyButton kSharedButton = 1;

// a linux server sends xkb keycodes (evdev + 8); a windows client presses scan codes
constexpr KeyButton kXkbA = 30 + 8;     // KEY_A
constexpr KeyButton kWin32A = 0x1E;     // scan code of A
constexpr KeyButton kXkbMute = 113 + 8; // KEY_MUTE: not in the table, stays a character

} // namespace

void KeyStateTests::initTestCase()
{
  m_arch.init();
}

void KeyStateTests::keyDown()
{
  deskflow::KeyMap keyMap;
  EventQueue eventQueue;
  MockKeyState keyState(eventQueue, keyMap);

  keyState.onKey(1, true, KeyModifierAlt);

  QVERIFY(keyState.getKeyState(1));
}

void KeyStateTests::keyUp()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);
  QVERIFY(!keyState.getKeyState(1));
}

void KeyStateTests::invalidKey()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  keyState.onKey(0, true, KeyModifierAlt);

  QVERIFY(!keyState.getKeyState(0));
}

void KeyStateTests::onKey_aKeyDown_keyStateOne()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  keyState.onKey(1, true, KeyModifierAlt);

  QVERIFY(keyState.getKeyState(1));
}

void KeyStateTests::onKey_aKeyUp_keyStateZero()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  keyState.onKey(1, false, KeyModifierAlt);

  QVERIFY(!keyState.getKeyState(1));
}

void KeyStateTests::onKey_invalidKey_keyStateZero()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  keyState.onKey(0, true, KeyModifierAlt);

  QVERIFY(!keyState.getKeyState(0));
}

void KeyStateTests::updateKeyState_pollDoesNothing_keyNotSet()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  keyState.updateKeyState();

  QVERIFY(!keyState.isKeyDown(1));
}

void KeyStateTests::updateKeyState_activeModifiers_maskNotSet()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  keyState.updateKeyState();

  QCOMPARE(0, keyState.getActiveModifiers());
}

void KeyStateTests::fakeKeyRepeat_invalidKey_returnsFalse()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  QVERIFY(!keyState.fakeKeyRepeat(0, 0, 0, 0, "en"));
}

void KeyStateTests::fakeKeyUp_buttonNotDown_returnsFalse()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  QVERIFY(!keyState.fakeKeyUp(0));
}

void KeyStateTests::isKeyDown_noKeysDown_returnsFalse()
{
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, m_keymap);

  QVERIFY(!keyState.isKeyDown(1));
}

void KeyStateTests::isKeyDown_keyDown_retrunsTrue()
{
  MockKeyMap keyMap;
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, keyMap);

  deskflow::KeyMap::KeyItem key;
  key.m_button = 1;
  keyState.fakeKeyDown(1, 0, 1, "en");

  QVERIFY(keyState.isKeyDown(1));
}

void KeyStateTests::updateKeyState_pollInsertsSingleKey_keyIsDown()
{
  MockKeyMap keyMap;
  MockEventQueue eventQueue;
  MockKeyState keyState(eventQueue, keyMap);

  deskflow::KeyMap::KeyItem key;
  key.m_button = 1;
  keyState.fakeKeyDown(1, 0, 1, "en");

  keyState.updateKeyState();
  QVERIFY(keyState.isKeyDown(1));
}

void KeyStateTests::fakeKeyDown_langSyncEnabled_switchesToServerGroup()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en", "th"}, true);
  keyState.fakeKeyDown(kThaiFoFan, 0, kSharedButton, "th");

  QCOMPARE(keyState.countStrokes(deskflow::KeyMap::Keystroke::KeyType::Group), 1);
  const auto group = std::find_if(keyState.m_faked.begin(), keyState.m_faked.end(), [](const auto &k) {
    return k.m_type == deskflow::KeyMap::Keystroke::KeyType::Group;
  });
  QCOMPARE(group->m_data.m_group.m_group, 1);
}

void KeyStateTests::fakeKeyDown_langSyncDisabled_keepsLocalGroup()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en", "th"}, false);
  keyState.fakeKeyDown(kThaiFoFan, 0, kSharedButton, "th");

  // the local layout must be left alone, but the key itself is still pressed by position
  QCOMPARE(keyState.countStrokes(deskflow::KeyMap::Keystroke::KeyType::Group), 0);
  QVERIFY(keyState.countStrokes(deskflow::KeyMap::Keystroke::KeyType::Button) > 0);
  QCOMPARE(keyState.m_faked.front().m_data.m_button.m_button, kSharedButton);
}

void KeyStateTests::fakeKeyDown_physicalKeys_pressesSamePhysicalKey()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setPhysicalKeys(true);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);
  keyState.fakeKeyDown(kLatinA, 0, kXkbA, "en");

  QCOMPARE(keyState.m_faked.size(), size_t{1});
  const auto &stroke = keyState.m_faked.front().m_data.m_button;
  QCOMPARE(stroke.m_button, kWin32A);
  QVERIFY(stroke.m_press);
  QVERIFY(!stroke.m_repeat);
  QCOMPARE(stroke.m_client, RecordingKeyState::kPhysicalClientData);
  QVERIFY(keyState.isKeyDown(kWin32A));
}

void KeyStateTests::fakeKeyDown_physicalKeys_pressesLockKeys()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setPhysicalKeys(true);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);

  // caps lock: evdev 58, xkb 66, scan code 0x3a; num lock: evdev 69, xkb 77
  const KeyButton xkbCapsLock = 66;
  const KeyButton xkbNumLock = 77;
  keyState.fakeKeyDown(kKeyCapsLock, KeyModifierCapsLock, xkbCapsLock, "en");
  QVERIFY(keyState.fakeKeyUp(xkbCapsLock));
  keyState.fakeKeyDown(kKeyNumLock, KeyModifierNumLock, xkbNumLock, "en");
  QVERIFY(keyState.fakeKeyUp(xkbNumLock));

  QCOMPARE(keyState.m_faked.size(), size_t{4});
  QCOMPARE(keyState.m_faked[0].m_data.m_button.m_button, KeyButton{0x3A});
  QVERIFY(keyState.m_faked[0].m_data.m_button.m_press);
  QCOMPARE(keyState.m_faked[1].m_data.m_button.m_button, KeyButton{0x3A});
  QVERIFY(!keyState.m_faked[1].m_data.m_button.m_press);
  QCOMPARE(keyState.m_faked[2].m_data.m_button.m_button, KeyButton{0x145});
  QVERIFY(keyState.m_faked[2].m_data.m_button.m_press);
  QCOMPARE(keyState.m_faked[3].m_data.m_button.m_button, KeyButton{0x145});
  QVERIFY(!keyState.m_faked[3].m_data.m_button.m_press);
}

void KeyStateTests::fakeKeyRepeat_physicalKeys_doesNotRepeatLockKeys()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setPhysicalKeys(true);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);
  const KeyButton xkbCapsLock = 66;
  keyState.fakeKeyDown(kKeyCapsLock, 0, xkbCapsLock, "en");
  keyState.m_faked.clear();

  QVERIFY(keyState.fakeKeyRepeat(kKeyCapsLock, KeyModifierCapsLock, 3, xkbCapsLock, "en"));
  keyState.fakeKeyDown(kKeyCapsLock, KeyModifierCapsLock, xkbCapsLock, "en");

  QVERIFY(keyState.m_faked.empty());
  QVERIFY(keyState.isKeyDown(0x3A));
}

void KeyStateTests::fakeKeyDown_physicalKeysDisabled_ignoresLockKeys()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);
  keyState.fakeKeyDown(kKeyCapsLock, 0, 66, "en");

  QVERIFY(keyState.m_faked.empty());
}

namespace {

// a client with physical keys on, behind a linux server
void enablePhysicalKeys(RecordingKeyState &keyState)
{
  keyState.setPhysicalKeys(true);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);
}

void verifyStroke(const deskflow::KeyMap::Keystroke &stroke, KeyButton button, bool press)
{
  QCOMPARE(stroke.m_data.m_button.m_button, button);
  QCOMPARE(stroke.m_data.m_button.m_press, press);
}

constexpr KeyButton kWin32CapsLock = 0x3A;
constexpr KeyButton kWin32NumLock = 0x145;
constexpr KeyButton kXkbCapsLock = 58 + 8;

} // namespace

void KeyStateTests::syncLockState_physicalKeys_pressesDifferingLocks()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  enablePhysicalKeys(keyState);
  keyState.m_polledModifiers = KeyModifierNumLock;

  // the server has caps lock on and num lock off; here it is the other way
  keyState.syncLockState(KeyModifierCapsLock | KeyModifierShift);

  QCOMPARE(keyState.m_faked.size(), size_t{4});
  verifyStroke(keyState.m_faked[0], kWin32CapsLock, true);
  verifyStroke(keyState.m_faked[1], kWin32CapsLock, false);
  verifyStroke(keyState.m_faked[2], kWin32NumLock, true);
  verifyStroke(keyState.m_faked[3], kWin32NumLock, false);
}

void KeyStateTests::syncLockState_sameState_pressesNothing()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  enablePhysicalKeys(keyState);
  keyState.m_polledModifiers = KeyModifierCapsLock;

  keyState.syncLockState(KeyModifierCapsLock);

  QVERIFY(keyState.m_faked.empty());
}

void KeyStateTests::syncLockState_trustsWhatItPressed()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  enablePhysicalKeys(keyState);

  // the system still reports caps lock off just after the fake press
  keyState.syncLockState(KeyModifierCapsLock);
  keyState.syncLockState(KeyModifierCapsLock);

  QCOMPARE(keyState.m_faked.size(), size_t{2});
}

void KeyStateTests::syncLockState_ignoresScrollLock()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  enablePhysicalKeys(keyState);
  keyState.m_polledModifiers = KeyModifierScrollLock;

  keyState.syncLockState(0);

  QVERIFY(keyState.m_faked.empty());
}

void KeyStateTests::syncLockState_physicalKeysDisabled_pressesNothing()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);

  keyState.syncLockState(KeyModifierCapsLock);

  QVERIFY(keyState.m_faked.empty());
}

void KeyStateTests::fakeKeyDown_physicalKeys_syncsLocksFirst()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);
  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  enablePhysicalKeys(keyState);

  keyState.fakeKeyDown(kLatinA, KeyModifierCapsLock, kXkbA, "en");

  QCOMPARE(keyState.m_faked.size(), size_t{3});
  verifyStroke(keyState.m_faked[0], kWin32CapsLock, true);
  verifyStroke(keyState.m_faked[1], kWin32CapsLock, false);
  verifyStroke(keyState.m_faked[2], kWin32A, true);
}

void KeyStateTests::fakeKeyDown_afterForwardedLockKey_doesNotToggleAgain()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);
  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  enablePhysicalKeys(keyState);

  // caps lock pressed on the server goes through; the system lags behind
  keyState.fakeKeyDown(kKeyCapsLock, KeyModifierCapsLock, kXkbCapsLock, "en");
  QVERIFY(keyState.fakeKeyUp(kXkbCapsLock));
  keyState.fakeKeyDown(kLatinA, KeyModifierCapsLock, kXkbA, "en");

  QCOMPARE(keyState.m_faked.size(), size_t{3});
  verifyStroke(keyState.m_faked[0], kWin32CapsLock, true);
  verifyStroke(keyState.m_faked[1], kWin32CapsLock, false);
  verifyStroke(keyState.m_faked[2], kWin32A, true);
}

void KeyStateTests::fakeKeyRepeat_physicalKeys_repeatsSameKey()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setPhysicalKeys(true);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);
  keyState.fakeKeyDown(kLatinA, 0, kXkbA, "en");
  keyState.m_faked.clear();

  QVERIFY(keyState.fakeKeyRepeat(kLatinA, 0, 3, kXkbA, "en"));

  QCOMPARE(keyState.m_faked.size(), size_t{3});
  for (const auto &k : keyState.m_faked) {
    QCOMPARE(k.m_data.m_button.m_button, kWin32A);
    QVERIFY(k.m_data.m_button.m_press);
    QVERIFY(k.m_data.m_button.m_repeat);
  }
}

void KeyStateTests::fakeKeyUp_physicalKeys_releasesSameKey()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setPhysicalKeys(true);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);
  keyState.fakeKeyDown(kLatinA, 0, kXkbA, "en");
  keyState.m_faked.clear();

  QVERIFY(keyState.fakeKeyUp(kXkbA));

  QCOMPARE(keyState.m_faked.size(), size_t{1});
  QCOMPARE(keyState.m_faked.front().m_data.m_button.m_button, kWin32A);
  QVERIFY(!keyState.m_faked.front().m_data.m_button.m_press);
  QVERIFY(!keyState.isKeyDown(kWin32A));

  // the key is up: a late repeat is ignored
  QVERIFY(!keyState.fakeKeyRepeat(kLatinA, 0, 1, kXkbA, "en"));
}

void KeyStateTests::fakeKeyDown_physicalKeysDisabled_typesCharacter()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);
  keyState.fakeKeyDown(kLatinA, 0, kXkbA, "en");

  QVERIFY(!keyState.m_faked.empty());
  QCOMPARE(keyState.m_faked.front().m_data.m_button.m_button, kSharedButton);
}

void KeyStateTests::fakeKeyDown_physicalKeysUnknownServer_typesCharacter()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  // an older server does not say which key codes it sends
  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setPhysicalKeys(true);
  keyState.fakeKeyDown(kLatinA, 0, kXkbA, "en");

  QVERIFY(!keyState.m_faked.empty());
  QCOMPARE(keyState.m_faked.front().m_data.m_button.m_button, kSharedButton);
}

void KeyStateTests::fakeKeyDown_physicalKeysUntranslatedKey_typesCharacter()
{
  MockEventQueue eventQueue;
  deskflow::KeyMap keyMap;
  buildTwoGroupKeyMap(keyMap, kLatinA, kThaiFoFan, kSharedButton);

  RecordingKeyState keyState(&eventQueue, keyMap, {"en"}, false);
  keyState.setPhysicalKeys(true);
  keyState.setServerKeyCodes(deskflow::KeyCodeSet::Xkb);
  keyState.fakeKeyDown(kLatinA, 0, kXkbMute, "en");

  QVERIFY(!keyState.m_faked.empty());
  QCOMPARE(keyState.m_faked.front().m_data.m_button.m_button, kSharedButton);
}

QTEST_MAIN(KeyStateTests)
