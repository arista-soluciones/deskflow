/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "base/Log.h"

#include <QTest>

class PhysicalKeysTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void xkbToWin32_data();
  void xkbToWin32();
  void win32ToXkb_roundTrip();
  void sameCodeSet_isIdentity();
  void untranslatable_returnsZero();
  void keyCodeSetFromValue();
  void localKeyCodeSet_isKnown();

private:
  Log m_log;
};
