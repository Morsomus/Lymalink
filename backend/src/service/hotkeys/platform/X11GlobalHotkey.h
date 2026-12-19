/////////////////////////////////////////////////////////
// File: X11GlobalHotkey.h
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares X11 global shortcut registration
/////////////////////////////////////////////////////////

#pragma once

#include "../GlobalHotkey.h"

class QSocketNotifier;

/////////////////////////////////////////////////////////////////////

class X11GlobalHotkey : public GlobalHotkey
{
    Q_OBJECT

public:
    explicit X11GlobalHotkey(QObject* parent = nullptr);
    ~X11GlobalHotkey() override;

    void Configure(bool enabled, const QString& sequence) override;

private:
    void Stop();
    void ReadEvents();

    void* m_display;
    unsigned int m_keycode;
    QSocketNotifier* m_notifier;
};
