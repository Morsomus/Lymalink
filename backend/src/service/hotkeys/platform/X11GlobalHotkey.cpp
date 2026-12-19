/////////////////////////////////////////////////////////
// File: X11GlobalHotkey.cpp
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements X11 global shortcut registration
/////////////////////////////////////////////////////////

#include "X11GlobalHotkey.h"

#include <QSocketNotifier>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>

// Xlib's error hook is process-wide - Installed only around the synchronous grab
static bool grabFailed = false;
static int HandleGrabError(Display*, XErrorEvent*)
{
    grabFailed = true;
    return 0;
}

/////////////////////////////////////////////////////////////////////

X11GlobalHotkey::X11GlobalHotkey(QObject* parent) :
    GlobalHotkey(parent)
{
    m_display = nullptr;
    m_keycode = 0;
    m_notifier = nullptr;
}

X11GlobalHotkey::~X11GlobalHotkey()
{
    Stop();
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void X11GlobalHotkey::Configure(bool enabled, const QString& sequence)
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

    const QKeyCombination key = QKeySequence(sequence, QKeySequence::PortableText)[0];
    const int code = key.key();

    // A dedicated connection keeps these grabs separate from Qt window input
    Display* display = XOpenDisplay(nullptr);
    if (!display)
    {
        SetError(tr("Cannot connect to X11."));
        return;
    }

    m_display = display;
    QString keyName = code >= Qt::Key_F1 ? QString("F%1").arg(code - Qt::Key_F1 + 1) : QString(QChar(code)).toLower();
    m_keycode = XKeysymToKeycode(display, XStringToKeysym(keyName.toLatin1().constData()));
    if (m_keycode == 0)
    {
        Stop();
        SetError(tr("Shortcut key is unavailable in the current keyboard layout."));
        return;
    }

    // Map Qt modifiers to X11 masks before grabbing the key
    unsigned int modifiers = 0;
    if (key.keyboardModifiers().testFlag(Qt::ControlModifier))
    {
        modifiers |= ControlMask;
    }
    if (key.keyboardModifiers().testFlag(Qt::AltModifier))
    {
        modifiers |= Mod1Mask;
    }
    if (key.keyboardModifiers().testFlag(Qt::ShiftModifier))
    {
        modifiers |= ShiftMask;
    }
    if (key.keyboardModifiers().testFlag(Qt::MetaModifier))
    {
        modifiers |= Mod4Mask;
    }

    // Catch server-side grab conflicts and always restore the previous error handler
    XkbSetDetectableAutoRepeat(display, True, nullptr);
    XSync(display, False);
    grabFailed = false;
    auto previous = XSetErrorHandler(HandleGrabError);

    // Keep the shortcut active with Caps Lock or Num Lock enabled
    for (unsigned int locks : {0u, unsigned(LockMask), unsigned(Mod2Mask), unsigned(LockMask | Mod2Mask)})
    {
        XGrabKey(
            display,
            m_keycode,
            modifiers | locks,
            DefaultRootWindow(display),
            False,
            GrabModeAsync,
            GrabModeAsync
        );
    }
    XSync(display, False);
    XSetErrorHandler(previous);

    if (grabFailed)
    {
        Stop();
        SetError(tr("Global shortcut already used."));
        return;
    }

    // Dispatch native key events through Qt's event loop
    m_notifier = new QSocketNotifier(ConnectionNumber(display), QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &X11GlobalHotkey::ReadEvents);
    SetSuspended(false);
    SetSequenceDescription(QKeySequence(sequence).toString(QKeySequence::NativeText));
    SetStatus(tr("Global shortcut: %1").arg(sequence));
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void X11GlobalHotkey::Stop()
{
    SetSequenceDescription({});

    // Disable dispatch before the native connection becomes invalid
    delete m_notifier;
    m_notifier = nullptr;
    m_down = false;

    if (m_display)
    {
        Display* display = static_cast<Display*>(m_display);
        if (m_keycode != 0)
        {
            XUngrabKey(display, m_keycode, AnyModifier, DefaultRootWindow(display));
        }
        XCloseDisplay(display);
        m_display = nullptr;
    }

    SetSuspended(true);
}

/////////////////////////////////////////////////////////////////////

void X11GlobalHotkey::ReadEvents()
{
    // Signal handlers may close the display, so recheck it on each iteration
    Display* display = static_cast<Display*>(m_display);
    while (display && m_display == display && XPending(display))
    {
        XEvent event;
        XNextEvent(display, &event);

        if ((event.type != KeyPress && event.type != KeyRelease) || event.xkey.keycode != m_keycode)
        {
            continue;
        }

        if (event.type == KeyPress && !m_down)
        {
            m_down = true;
            emit signalPressed();
        }
        else if (event.type == KeyRelease && m_down)
        {
            // Ignore release/press pairs synthesized by key autorepeat
            if (XPending(display))
            {
                XEvent next;
                XPeekEvent(display, &next);
                if (next.type == KeyPress && next.xkey.time == event.xkey.time &&
                    next.xkey.keycode == m_keycode)
                {
                    continue;
                }
            }

            m_down = false;
            emit signalReleased();
        }
    }
}
