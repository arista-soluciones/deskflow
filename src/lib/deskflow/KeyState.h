/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2012 - 2016 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2004 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/IKeyState.h"
#include "deskflow/KeyMap.h"
#include "deskflow/PhysicalKeys.h"

#include <chrono>

//! Core key state
/*!
This class provides key state services.  Subclasses must implement a few
platform specific methods.
*/
class KeyState : public IKeyState
{
public:
  KeyState(IEventQueue *events, std::vector<std::string> layouts, bool isLangSyncEnabled);
  KeyState(IEventQueue *events, deskflow::KeyMap &keyMap, std::vector<std::string> layouts, bool isLangSyncEnabled);
  ~KeyState() override;

  //! @name manipulators
  //@{

  //! Handle key event
  /*!
  Sets the state of \p button to down or up and updates the current
  modifier state to \p newState.  This method should be called by
  primary computers only in response to local events.  For auto-repeat
  set \p down to \c true.  Overrides must forward to the superclass.
  */
  virtual void onKey(KeyButton button, bool down, KeyModifierMask newState);

  //! Post a key event
  /*!
  Posts a key event.  This may adjust the event or post additional
  events in some circumstances.  If this is overridden it must forward
  to the superclass.
  */
  virtual void sendKeyEvent(
      void *target, bool press, bool isAutoRepeat, KeyID key, KeyModifierMask mask, int32_t count, KeyButton button
  );

  //@}
  //! @name accessors
  //@{

  //@}

  void updateKeyMap(deskflow::KeyMap *existing);
  // IKeyState overrides
  void updateKeyMap() override
  {
    this->updateKeyMap(nullptr);
  }
  void updateKeyState() override;
  void setHalfDuplexMask(KeyModifierMask) override;
  void fakeKeyDown(KeyID id, KeyModifierMask mask, KeyButton button, const std::string &lang) override;
  bool fakeKeyRepeat(KeyID id, KeyModifierMask mask, int32_t count, KeyButton button, const std::string &lang) override;
  bool fakeKeyUp(KeyButton button) override;
  void fakeAllKeysUp() override;
  bool fakeMediaKey(KeyID id) override;

  bool isKeyDown(KeyButton) const override;
  KeyModifierMask getActiveModifiers() const override;
  // Left abstract
  bool fakeCtrlAltDel() override = 0;
  KeyModifierMask pollActiveModifiers() const override = 0;
  int32_t pollActiveGroup() const override = 0;
  void pollPressedKeys(KeyButtonSet &pressedKeys) const override = 0;

  int32_t getKeyState(KeyButton keyButton) const
  {
    return m_keys[keyButton];
  }

  //! Press the server's physical keys instead of typing its characters
  /*!
  When enabled, a key from the server is pressed on the same physical key
  here, so this computer's own keyboard layout decides the character (and its
  own shortcuts, such as the one that switches the layout, work). Keys that
  cannot be translated are typed as characters, as before.
  */
  void setPhysicalKeys(bool enabled);

  //! Set which key codes the server sends (from kOptionServerKeyCodes)
  void setServerKeyCodes(deskflow::KeyCodeSet keyCodes);

  //! Match Caps Lock and Num Lock to the server's, when physical keys are on
  /*!
  The server's keyboard has the lights, so its lock state wins: this presses
  a lock key here whenever its state differs from \p mask. Called when the
  pointer enters this computer and before every key pressed here.
  */
  void syncLockState(KeyModifierMask mask) override;

  //! Log the server's lock state and this computer's, with the version
  void logLockState(KeyModifierMask mask) const override;

protected:
  using Keystroke = deskflow::KeyMap::Keystroke;

  //! @name protected manipulators
  //@{

  //! Get the keyboard map
  /*!
  Fills \p keyMap with the current keyboard map.
  */
  virtual void getKeyMap(deskflow::KeyMap &keyMap) = 0;

  //! Fake a key event
  /*!
  Synthesize an event for \p keystroke.
  */
  virtual void fakeKey(const Keystroke &keystroke) = 0;

  //! Get the active modifiers
  /*!
  Returns the modifiers that are currently active according to our
  shadowed state.  The state may be modified.
  */
  virtual KeyModifierMask &getActiveModifiersRValue();

  //! Map a server key to a local physical key
  /*!
  Sets \p localButton to the local key on the same physical position as the
  server's \p serverButton, whose codes are \p serverKeyCodes, and
  \p clientData to the data fakeKey() needs to press it. Returns \c false
  when the key has no translation. The default supports no platform.
  */
  virtual bool mapPhysicalKey(
      KeyButton serverButton, deskflow::KeyCodeSet serverKeyCodes, KeyButton &localButton, uint32_t &clientData
  ) const;

  //! Get the lock state (Caps Lock, Num Lock) of the window with the focus
  /*!
  Used to keep the locks in step with the server's. The default asks
  pollActiveModifiers().
  */
  virtual KeyModifierMask pollLockState() const;

  //@}
  //! @name protected accessors
  //@{

  //! Compute a group number
  /*!
  Returns the number of the group \p offset groups after group \p group.
  */
  int32_t getEffectiveGroup(int32_t group, int32_t offset) const;

  //! Check if key is ignored
  /*!
  Returns \c true if and only if the key should always be ignored.
  The default returns \c true only for the toggle keys.
  */
  virtual bool isIgnoredKey(KeyID key, KeyModifierMask mask) const;

  //! Get button for a KeyID
  /*!
  Return the button mapped to key \p id in group \p group if any,
  otherwise returns 0.
  */
  KeyButton getButton(KeyID id, int32_t group) const;

  //@}

private:
  using Keystrokes = deskflow::KeyMap::Keystrokes;
  using ModifierToKeys = deskflow::KeyMap::ModifierToKeys;

public:
  struct AddActiveModifierContext
  {
  public:
    AddActiveModifierContext(int32_t group, KeyModifierMask mask, ModifierToKeys &activeModifiers);

  public:
    int32_t m_activeGroup;
    KeyModifierMask m_mask;
    ModifierToKeys &m_activeModifiers;

  private:
    // not implemented
    AddActiveModifierContext(const AddActiveModifierContext &);
    AddActiveModifierContext &operator=(const AddActiveModifierContext &);
  };

private:
  class ButtonToKeyLess
  {
  public:
    bool operator()(
        const deskflow::KeyMap::ButtonToKeyMap::value_type &a, const deskflow::KeyMap::ButtonToKeyMap::value_type b
    ) const
    {
      return (a.first < b.first);
    }
  };

  // not implemented
  KeyState(const KeyState &);
  KeyState &operator=(const KeyState &);

  // called by all ctors.
  void init();

  // adds alias key sequences.  these are sequences that are equivalent
  // to other sequences.
  void addAliasEntries();

  // adds non-keypad key sequences for keypad KeyIDs
  void addKeypadEntries();

  // adds key sequences for combination KeyIDs (those built using
  // dead keys)
  void addCombinationEntries();

  // synthesize key events.  synthesize auto-repeat events count times.
  void fakeKeys(const Keystrokes &, uint32_t count);

  // press the physical key for a server key, when physical keys are on.
  // returns false if the key must be typed as a character instead.
  bool fakePhysicalKeyDown(KeyButton serverID);

  // update key state to match changes to modifiers
  void updateModifierKeyState(KeyButton button, const ModifierToKeys &oldModifiers, const ModifierToKeys &newModifiers);

  // active modifiers collection callback
  static void addActiveModifierCB(KeyID id, int32_t group, deskflow::KeyMap::KeyItem &keyItem, void *vcontext);

private:
  // must be declared before m_keyMap. used when this class owns the key map.
  deskflow::KeyMap *m_keyMapPtr;

  // the keyboard map
  deskflow::KeyMap &m_keyMap;

  // current modifier state
  KeyModifierMask m_mask;

  // the active modifiers and the buttons activating them
  ModifierToKeys m_activeModifiers;

  // current keyboard state (> 0 if pressed, 0 otherwise).  this is
  // initialized to the keyboard state according to the system then
  // it tracks synthesized events.
  int32_t m_keys[s_numButtons];

  // synthetic keyboard state (> 0 if pressed, 0 otherwise).  this
  // tracks the synthesized keyboard state.  if m_keys[n] > 0 but
  // m_syntheticKeys[n] == 0 then the key was pressed locally and
  // not synthesized yet.
  int32_t m_syntheticKeys[s_numButtons];

  // client data for each pressed key
  uint32_t m_keyClientData[s_numButtons];

  // server keyboard state.  an entry is 0 if not the key isn't pressed
  // otherwise it's the local KeyButton synthesized for the server key.
  KeyButton m_serverKeys[s_numButtons];

  // true for the server keys that were pressed as physical keys
  bool m_physicalServerKeys[s_numButtons];

  IEventQueue *m_events;

  bool m_isLangSyncEnabled;

  bool m_isPhysicalKeysEnabled = false;
  deskflow::KeyCodeSet m_serverKeyCodes = deskflow::KeyCodeSet::Unknown;
  bool m_isUserWarnedAboutKeyCodes = false;

  // lock keys kept in step with the server's: Caps Lock and Num Lock.
  // Scroll Lock is left out, xkb servers do not report it as a modifier.
  static constexpr size_t s_numSyncedLocks = 2;

  // the lock state this computer should have after the lock keys we pressed.
  // the system may report the old state for a moment after a fake key
  // press, so it is trusted until m_lockExpectedUntil.
  bool m_lockExpected[s_numSyncedLocks] = {};
  std::chrono::steady_clock::time_point m_lockExpectedUntil[s_numSyncedLocks] = {};

  // the state of lock \p index here, from the system or from what we pressed
  bool lockState(size_t index, KeyModifierMask polled) const;

  // remember that lock \p index will be \p on after a key we pressed
  void expectLockState(size_t index, bool on);
};
