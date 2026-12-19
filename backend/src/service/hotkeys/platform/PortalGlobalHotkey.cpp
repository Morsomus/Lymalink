/////////////////////////////////////////////////////////
// File: PortalGlobalHotkey.cpp
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements Wayland desktop portal global shortcuts
/////////////////////////////////////////////////////////

#include "PortalGlobalHotkey.h"
#include "Defines.h"

#include <QCryptographicHash>
#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QUuid>

/////////////////////////////////////////////////////////////////////

PortalGlobalHotkey::PortalGlobalHotkey(QObject* parent) :
    GlobalHotkey(parent),
    m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral(DBUS_PORTAL_CONNECTION_NAME)))
{
    m_sequence = "";
    m_shortcutId = "";
    m_session = "";
    m_request = "";
    m_stage = PortalStage::Idle;
    m_generation = 0;
    m_serviceGeneration = 0;
    m_pendingCloses = 0;
    m_enabled = false;
    m_startPending = false;
    m_closeFailed = false;
    m_registered = false;
    m_registering = false;

    Init();
}

PortalGlobalHotkey::~PortalGlobalHotkey()
{
    m_startPending = false;
    Stop();
    QDBusConnection::disconnectFromBus(QStringLiteral(DBUS_PORTAL_CONNECTION_NAME));
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::Configure(bool enabled, const QString& sequence)
{
    // Save the requested binding while any previous session closes
    m_enabled = enabled;
    m_sequence = QKeySequence(sequence, QKeySequence::PortableText).toString(QKeySequence::PortableText);
    m_startPending = false;
    if (m_pendingCloses == 0)
    {
        m_closeFailed = false;
    }

    Stop();

    if (!enabled)
    {
        SetStatus(tr("Global shortcut disabled"));
    }
    else if (!IsValidSequence(m_sequence))
    {
        SetError(tr("Use F1–F12, A–Z or 0–9 with optional Ctrl/Alt/Shift/Meta."));
    }
    else
    {
        const QByteArray hash = QCryptographicHash::hash(m_sequence.toUtf8(), QCryptographicHash::Sha256).toHex();
        m_shortcutId = QStringLiteral("talk_") + QString::fromLatin1(hash.left(32));
        m_startPending = true;
        SetStatus(tr("Registering global shortcut"));
    }

    FinishStop();
}

/////////////////////////////////////////////////////////////////////
////////////////////////// PRIVATE SLOTS ////////////////////////////
/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::OnPortalResponse(uint response, const QVariantMap& results, const QDBusMessage& message)
{
    if (message.path() != m_request)
    {
        return;
    }

    m_bus.disconnect(
        QStringLiteral(DBUS_PORTAL_BUS_NAME), m_request, "org.freedesktop.portal.Request", "Response", this,
        SLOT(OnPortalResponse(uint, QVariantMap, QDBusMessage))
    );

    m_request.clear();

    if (response != 0)
    {
        FailPortal(tr("Desktop shortcut permission declined. Click the shortcut field to try again."));
        return;
    }

    if (m_stage == PortalStage::CreatingSession)
    {
        m_session = results.value("session_handle").toString();
        if (m_session.isEmpty())
        {
            m_session = qvariant_cast<QDBusObjectPath>(results.value("session_handle")).path();
        }
        if (m_session.isEmpty())
        {
            FailPortal(tr("Invalid shortcut portal session."));
            return;
        }

        // Historical bindings are not active until bound into this session
        BindPortal();
    }
    else if (m_stage == PortalStage::BindingShortcuts)
    {
        m_stage = PortalStage::Ready;
        UpdateShortcut(qdbus_cast<PortalShortcuts>(results.value("shortcuts")));
    }
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::OnPortalActivated(const QDBusObjectPath& session, const QString& id, qulonglong, const QVariantMap&)
{
    if (m_stage == PortalStage::Ready && session.path() == m_session && id == m_shortcutId && !m_down)
    {
        m_down = true;
        emit signalPressed();
    }
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::OnPortalDeactivated(const QDBusObjectPath& session, const QString& id, qulonglong, const QVariantMap&)
{
    if (session.path() == m_session && id == m_shortcutId && m_down)
    {
        m_down = false;
        emit signalReleased();
    }
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::OnPortalShortcutsChanged(const QDBusObjectPath& session, const PortalShortcuts& shortcuts)
{
    if (m_stage == PortalStage::Ready && session.path() == m_session)
    {
        UpdateShortcut(shortcuts);
    }
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::Init()
{
    // Register the compound D-Bus types used by shortcut responses
    qDBusRegisterMetaType<PortalShortcut>();
    qDBusRegisterMetaType<PortalShortcuts>();
    qRegisterMetaType<PortalShortcuts>("PortalShortcuts");

    // Subscribe to binding changes and key edges on the dedicated connection
    m_bus.connect(
        QStringLiteral(DBUS_PORTAL_BUS_NAME), QStringLiteral(DBUS_PORTAL_OBJECT_PATH),
        QStringLiteral(DBUS_PORTAL_GLOBAL_SHORTCUTS_INTERFACE), "ShortcutsChanged",
        QStringLiteral("oa(sa{sv})"), this,
        SLOT(OnPortalShortcutsChanged(QDBusObjectPath,PortalShortcuts))
    );
    m_bus.connect(
        QStringLiteral(DBUS_PORTAL_BUS_NAME), QStringLiteral(DBUS_PORTAL_OBJECT_PATH),
        QStringLiteral(DBUS_PORTAL_GLOBAL_SHORTCUTS_INTERFACE), "Activated", this,
        SLOT(OnPortalActivated(QDBusObjectPath, QString, qulonglong, QVariantMap))
    );
    m_bus.connect(
        QStringLiteral(DBUS_PORTAL_BUS_NAME), QStringLiteral(DBUS_PORTAL_OBJECT_PATH),
        QStringLiteral(DBUS_PORTAL_GLOBAL_SHORTCUTS_INTERFACE), "Deactivated", this,
        SLOT(OnPortalDeactivated(QDBusObjectPath, QString, qulonglong, QVariantMap))
    );

    // Rebuild registration after the desktop portal restarts
    auto watcher = new QDBusServiceWatcher(QStringLiteral(DBUS_PORTAL_BUS_NAME), m_bus, QDBusServiceWatcher::WatchForOwnerChange | QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
        [this](const QString&, const QString& oldOwner, const QString& newOwner) {
            // Initial activation is already being awaited by CreateSession
            if (oldOwner.isEmpty())
            {
                return;
            }

            ++m_serviceGeneration;
            m_registered = false;
            m_registering = false;
            m_startPending = false;
            m_closeFailed = false;
            Stop(false);

            if (newOwner.isEmpty())
            {
                SetStatus(tr("Desktop shortcut service unavailable"));
                FinishStop();
            }
            else
            {
                Configure(m_enabled, m_sequence);
            }
        });

    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this]() {
        if (m_enabled && m_stage == PortalStage::Idle)
        {
            Configure(true, m_sequence);
        }
    });
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::Stop(bool close)
{
    // Invalidate pending request callbacks before closing portal objects
    ++m_generation;
    m_down = false;
    m_stage = PortalStage::Idle;
    SetSuspended(false);
    SetSequenceDescription({});

    if (!m_request.isEmpty())
    {
        m_bus.disconnect(
            QStringLiteral(DBUS_PORTAL_BUS_NAME), m_request, "org.freedesktop.portal.Request", "Response", this,
            SLOT(OnPortalResponse(uint, QVariantMap, QDBusMessage))
        );

        if (close)
        {
            CloseObject(m_request, "org.freedesktop.portal.Request");
        }
    }

    if (close && !m_session.isEmpty())
    {
        CloseObject(m_session, "org.freedesktop.portal.Session");
    }

    m_session.clear();
    m_request.clear();
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::CloseObject(const QString& path, const QString& interface)
{
    ++m_pendingCloses;
    const quint64 serviceGeneration = m_serviceGeneration;
    const QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral(DBUS_PORTAL_BUS_NAME), path, interface, "Close");
    auto watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message), this);

    // Ignore errors from a service instance that has already been replaced
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, serviceGeneration, interface]() {
        const QDBusPendingReply<> reply = *watcher;
        watcher->deleteLater();
        --m_pendingCloses;

        if (serviceGeneration == m_serviceGeneration && reply.isError()
            && interface == "org.freedesktop.portal.Session"
            && reply.error().type() != QDBusError::UnknownObject)
        {
            m_closeFailed = true;
            SetError(tr("Could not suspend global shortcut: %1").arg(reply.error().message()));
        }

        FinishStop();
    });
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::FinishStop()
{
    // Do not register another session until all close replies have arrived
    if (m_pendingCloses != 0 || m_closeFailed)
    {
        return;
    }

    if (m_startPending)
    {
        m_startPending = false;
        CreateSession();
    }
    else if (m_stage == PortalStage::Idle)
    {
        // Capture is safe only after the desktop has acknowledged session closure
        SetSuspended(true);
    }
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::CreateSession()
{
    // Identify this connection before requesting a global shortcut session
    if (!m_registered)
    {
        m_stage = PortalStage::Registering;
        if (m_registering)
        {
            return;
        }

        m_registering = true;
        QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral(DBUS_PORTAL_BUS_NAME), QStringLiteral(DBUS_PORTAL_OBJECT_PATH), "org.freedesktop.host.portal.Registry", "Register");
        // Use the existing Lymalink desktop identity for this connection
        message << QStringLiteral("lymalink") << QVariantMap{};
        const quint64 serviceGeneration = m_serviceGeneration;
        auto watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, serviceGeneration]() {
            const QDBusPendingReply<> reply = *watcher;
            watcher->deleteLater();

            if (serviceGeneration != m_serviceGeneration)
            {
                return;
            }

            m_registering = false;
            if (reply.isError() && reply.error().type() != QDBusError::UnknownMethod && reply.error().type() != QDBusError::UnknownInterface)
            {
                if (m_stage == PortalStage::Registering)
                {
                    FailPortal(tr("Could not identify Lymalink to the shortcut portal: %1").arg(reply.error().message()));
                }
                return;
            }

            m_registered = true;
            if (m_stage == PortalStage::Registering)
            {
                CreateSession();
            }
        });
        return;
    }

    m_stage = PortalStage::CreatingSession;
    RequestPortal("CreateSession", {});
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::RequestPortal(const QString& method, const QVariantList& arguments)
{
    // Subscribe to the predicted response path before sending the request
    const QString token = QStringLiteral("lymalink_") + QUuid::createUuid().toString(QUuid::Id128);
    QString senderName = m_bus.baseService().mid(1);
    senderName.replace('.', '_');
    m_request = QStringLiteral("/org/freedesktop/portal/desktop/request/") + senderName + '/' + token;
    const bool subscribed = m_bus.connect(
        QStringLiteral(DBUS_PORTAL_BUS_NAME),
        m_request,
        "org.freedesktop.portal.Request", "Response",
        this,
        SLOT(OnPortalResponse(uint, QVariantMap, QDBusMessage))
    );
    if (!subscribed)
    {
        FailPortal(tr("Cannot subscribe to desktop shortcut portal responses."));
        return;
    }

    // The same token lets the portal return responses on the subscribed path
    QVariantMap options{{"handle_token", token}};
    if (method == "CreateSession")
    {
        options.insert("session_handle_token", token);
    }

    QVariantList requestArguments = arguments;
    requestArguments.append(options);
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral(DBUS_PORTAL_BUS_NAME),
        QStringLiteral(DBUS_PORTAL_OBJECT_PATH),
        QStringLiteral(DBUS_PORTAL_GLOBAL_SHORTCUTS_INTERFACE),
        method
    );
    message.setArguments(requestArguments);

    // Late transport errors must not fail a newer request
    const quint64 generation = m_generation;
    const QString request = m_request;
    auto watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, generation, request]() {
        const QDBusPendingReply<QDBusObjectPath> reply = *watcher;
        watcher->deleteLater();
        if (generation == m_generation && request == m_request && reply.isError())
        {
            FailPortal(tr("Desktop shortcut unavailable: %1").arg(reply.error().message()));
        }
    });
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::BindPortal()
{
    // Convert Qt modifiers to the portal's preferred trigger notation
    const QKeyCombination key = QKeySequence(m_sequence, QKeySequence::PortableText)[0];
    QStringList trigger;
    if (key.keyboardModifiers().testFlag(Qt::ControlModifier))
    {
        trigger.append("CTRL");
    }
    if (key.keyboardModifiers().testFlag(Qt::AltModifier))
    {
        trigger.append("ALT");
    }
    if (key.keyboardModifiers().testFlag(Qt::ShiftModifier))
    {
        trigger.append("SHIFT");
    }
    if (key.keyboardModifiers().testFlag(Qt::MetaModifier))
    {
        trigger.append("LOGO");
    }
    trigger.append(key.key() >= Qt::Key_F1 ? QString("F%1").arg(key.key() - Qt::Key_F1 + 1) : QString(QChar(int(key.key()))).toLower());

    const QVariantMap options{
        {"description", tr("Lymalink AI Assistant recording")},
        {"preferred_trigger", trigger.join('+')}
    };
    const PortalShortcuts shortcuts{{m_shortcutId, options}};

    m_stage = PortalStage::BindingShortcuts;
    SetStatus(tr("Waiting for desktop shortcut approval"));
    RequestPortal("BindShortcuts", {QVariant::fromValue(QDBusObjectPath(m_session)), QVariant::fromValue(shortcuts), QString{}});
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::FailPortal(const QString& error)
{
    m_startPending = false;
    Stop();
    SetError(error);
    FinishStop();
}

/////////////////////////////////////////////////////////////////////

void PortalGlobalHotkey::UpdateShortcut(const PortalShortcuts& shortcuts)
{
    // Report the desktop's actual binding, which may differ from the request
    for (const auto& shortcut : shortcuts)
    {
        if (shortcut.first == m_shortcutId)
        {
            const QString description = shortcut.second.value("trigger_description", m_sequence).toString();
            if (!description.isEmpty())
            {
                SetStatus(tr("Global shortcut: %1").arg(description));
                SetSequenceDescription(description);
                return;
            }
        }
    }

    FailPortal(tr("No global shortcut assigned. Click the shortcut field to try again."));
}
