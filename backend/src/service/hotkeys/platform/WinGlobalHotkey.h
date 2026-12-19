/////////////////////////////////////////////////////////
// File: WinGlobalHotkey.h
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares Windows global shortcut registration
/////////////////////////////////////////////////////////

#pragma once

#include "../GlobalHotkey.h"

#include <QAbstractNativeEventFilter>
#include <QTimer>

/////////////////////////////////////////////////////////////////////

class WinGlobalHotkey : public GlobalHotkey, public QAbstractNativeEventFilter
{
    Q_OBJECT

public:
    explicit WinGlobalHotkey(QObject* parent = nullptr);
    ~WinGlobalHotkey() override;

    void Configure(bool enabled, const QString& sequence) override;
    bool nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) override;

private:
    void Stop();
    void PollRelease();

    QTimer m_poll;
    unsigned int m_virtualKey;
    bool m_registered;
};
