/////////////////////////////////////////////////////////
// File: WinGlobalHotkey.cpp
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements Windows global shortcut registration
/////////////////////////////////////////////////////////

#include "WinGlobalHotkey.h"

#include <QCoreApplication>
#include <windows.h>

/////////////////////////////////////////////////////////////////////

WinGlobalHotkey::WinGlobalHotkey(QObject* parent) :
    GlobalHotkey(parent)
{
    m_virtualKey = 0;
    m_registered = false;

    // RegisterHotKey supplies the press - Polling supplies the matching physical release
    qApp->installNativeEventFilter(this);
    m_poll.setInterval(15);
    connect(&m_poll, &QTimer::timeout, this, &WinGlobalHotkey::PollRelease);
}

WinGlobalHotkey::~WinGlobalHotkey()
{
    Stop();

    if (QCoreApplication::instance())
    {
        QCoreApplication::instance()->removeNativeEventFilter(this);
    }
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void WinGlobalHotkey::Configure(bool enabled, const QString& sequence)
{
    Stop();

    if (!enabled)
    {
        SetStatus(tr("Global shortcut disabled"));
        return;
    }

    if (!IsValidSequence(sequence))
    {
        SetError(tr("Use F1–F12, A–Z or 0–9 with optional Ctrl/Alt/Shift/Meta."));
        return;
    }

    // Translate the saved Qt combination to Windows key and modifier flags
    const QKeyCombination key = QKeySequence(sequence, QKeySequence::PortableText)[0];
    const int code = key.key();
    m_virtualKey = code >= Qt::Key_F1 ? VK_F1 + code - Qt::Key_F1 : code;

    unsigned int modifiers = MOD_NOREPEAT;
    if (key.keyboardModifiers().testFlag(Qt::ControlModifier))
    {
        modifiers |= MOD_CONTROL;
    }
    if (key.keyboardModifiers().testFlag(Qt::AltModifier))
    {
        modifiers |= MOD_ALT;
    }
    if (key.keyboardModifiers().testFlag(Qt::ShiftModifier))
    {
        modifiers |= MOD_SHIFT;
    }
    if (key.keyboardModifiers().testFlag(Qt::MetaModifier))
    {
        modifiers |= MOD_WIN;
    }

    // Register the shortcut before reporting it as available
    m_registered = RegisterHotKey(nullptr, 0x4c59, modifiers, m_virtualKey);
    if (m_registered)
    {
        SetSuspended(false);
        SetSequenceDescription(QKeySequence(sequence).toString(QKeySequence::NativeText));
        SetStatus(tr("Global shortcut: %1").arg(sequence));
    }
    else
    {
        SetError(tr("Global shortcut unavailable or already used."));
    }
}

/////////////////////////////////////////////////////////////////////

bool WinGlobalHotkey::nativeEventFilter(const QByteArray&, void* message, qintptr*)
{
    // Poll physical release only after receiving this shortcut's press event
    const MSG* event = static_cast<MSG*>(message);
    if (m_registered && event->message == WM_HOTKEY && event->wParam == 0x4c59 && !m_down)
    {
        m_down = true;
        m_poll.start();
        emit signalPressed();
    }

    return false;
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void WinGlobalHotkey::Stop()
{
    SetSequenceDescription({});
    m_poll.stop();
    m_down = false;

    if (m_registered)
    {
        UnregisterHotKey(nullptr, 0x4c59);
        m_registered = false;
    }

    SetSuspended(true);
}

/////////////////////////////////////////////////////////////////////

void WinGlobalHotkey::PollRelease()
{
    // The high bit reflects whether the key is currently held down
    if (m_down && !(GetAsyncKeyState(m_virtualKey) & 0x8000))
    {
        m_down = false;
        m_poll.stop();
        emit signalReleased();
    }
}
