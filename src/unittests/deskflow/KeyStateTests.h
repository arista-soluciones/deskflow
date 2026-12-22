/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include <QObject>
#include <QTest>

#include "arch/Arch.h"
#include "base/Log.h"
#include "deskflow/KeyMap.h"

class KeyStateTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void initTestCase();
  void keyDown();
  void keyUp();
  void invalidKey();
  void onKey_aKeyDown_keyStateOne();
  void onKey_aKeyUp_keyStateZero();
  void onKey_invalidKey_keyStateZero();
  void updateKeyState_pollDoesNothing_keyNotSet();
  void updateKeyState_activeModifiers_maskNotSet();
  void fakeKeyRepeat_invalidKey_returnsFalse();
  void fakeKeyUp_buttonNotDown_returnsFalse();
  void isKeyDown_noKeysDown_returnsFalse();
  void isKeyDown_keyDown_retrunsTrue();
  void updateKeyState_pollInsertsSingleKey_keyIsDown();
  void fakeKeyDown_langSyncEnabled_switchesToServerGroup();
  void fakeKeyDown_langSyncDisabled_keepsLocalGroup();
  void fakeKeyDown_physicalKeys_pressesSamePhysicalKey();
  void fakeKeyRepeat_physicalKeys_repeatsSameKey();
  void fakeKeyUp_physicalKeys_releasesSameKey();
  void fakeKeyDown_physicalKeys_pressesLockKeys();
  void fakeKeyRepeat_physicalKeys_doesNotRepeatLockKeys();
  void fakeKeyDown_physicalKeysDisabled_ignoresLockKeys();
  void syncLockState_physicalKeys_pressesDifferingLocks();
  void syncLockState_sameState_pressesNothing();
  void syncLockState_trustsWhatItPressed();
  void syncLockState_ignoresScrollLock();
  void syncLockState_physicalKeysDisabled_pressesNothing();
  void fakeKeyDown_physicalKeys_syncsLocksFirst();
  void fakeKeyDown_afterForwardedLockKey_doesNotToggleAgain();
  void fakeKeyDown_physicalKeysDisabled_typesCharacter();
  void fakeKeyDown_physicalKeysUnknownServer_typesCharacter();
  void fakeKeyDown_physicalKeysUntranslatedKey_typesCharacter();

private:
  Arch m_arch;
  Log m_log;
  deskflow::KeyMap m_keymap;
};
