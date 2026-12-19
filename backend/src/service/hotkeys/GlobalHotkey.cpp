/////////////////////////////////////////////////////////
// File: GlobalHotkey.cpp
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements shared global shortcut interface
/////////////////////////////////////////////////////////

#include "GlobalHotkey.h"
#ifdef Q_OS_WIN
    #include "platform/WinGlobalHotkey.h"
#else
    #include "platform/PortalGlobalHotkey.h"
    #include "platform/X11GlobalHotkey.h"
#endif

#include <QGuiApplication>

/////////////////////////////////////////////////////////////////////

GlobalHotkey::GlobalHotkey(QObject* parent) :
    QObject(parent)
{
    m_down = false;
    m_status = tr("Global shortcut disabled");
    m_sequenceDescription = "";
    m_suspended = true;
}

GlobalHotkey::~GlobalHotkey()
{
    // Destructor
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

std::unique_ptr<GlobalHotkey> GlobalHotkey::Create()
{
#ifdef Q_OS_WIN
    return std::make_unique<WinGlobalHotkey>();
#else
    // Wayland sessions use the portal when Qt runs through XWayland
    if (QGuiApplication::platformName().startsWith("wayland") || !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY"))
    {
        return std::make_unique<PortalGlobalHotkey>();
    }

    if (QGuiApplication::platformName() == "xcb")
    {
        return std::make_unique<X11GlobalHotkey>();
    }

    // Keep an interface that reports unavailability on unsupported platforms
    return std::make_unique<GlobalHotkey>();
#endif
}

/////////////////////////////////////////////////////////////////////

void GlobalHotkey::Configure(bool enabled, const QString&)
{
    if (enabled)
    {
        SetError(tr("Global shortcut unavailable in this session."));
    }
    else
    {
        SetStatus(tr("Global shortcut disabled"));
    }
}

/////////////////////////////////////////////////////////////////////

QString GlobalHotkey::GetStatus() const
{
    return m_status;
}

/////////////////////////////////////////////////////////////////////

QString GlobalHotkey::GetSequenceDescription() const
{
    return m_sequenceDescription;
}

/////////////////////////////////////////////////////////////////////

bool GlobalHotkey::IsSuspended() const
{
    return m_suspended;
}

/////////////////////////////////////////////////////////////////////

bool GlobalHotkey::IsValidSequence(const QString& sequence)
{
    // Accept one supported key combination, not a multi-key sequence
    const QKeySequence parsed(sequence, QKeySequence::PortableText);
    if (parsed.isEmpty() || parsed.count() != 1)
    {
        return false;
    }

    const int key = parsed[0].key();
    const bool validKey = (key >= Qt::Key_F1 && key <= Qt::Key_F12)
        || (key >= Qt::Key_A && key <= Qt::Key_Z)
        || (key >= Qt::Key_0 && key <= Qt::Key_9);

    return validKey;
}

/////////////////////////////////////////////////////////////////////
//////////////////////////// PROTECTED //////////////////////////////
/////////////////////////////////////////////////////////////////////

void GlobalHotkey::SetSuspended(bool suspended)
{
    if (m_suspended == suspended)
    {
        return;
    }

    m_suspended = suspended;
    emit signalStatusChanged();
}

/////////////////////////////////////////////////////////////////////

void GlobalHotkey::SetSequenceDescription(const QString& description)
{
    if (m_sequenceDescription == description)
    {
        return;
    }

    m_sequenceDescription = description;
    emit signalStatusChanged();
}

/////////////////////////////////////////////////////////////////////

void GlobalHotkey::SetStatus(const QString& status)
{
    if (m_status == status)
    {
        return;
    }

    m_status = status;
    emit signalStatusChanged();
}

/////////////////////////////////////////////////////////////////////

void GlobalHotkey::SetError(const QString& error)
{
    SetStatus(error);
    emit signalFailed(error);
}
