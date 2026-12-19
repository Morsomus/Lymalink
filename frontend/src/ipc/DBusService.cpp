/////////////////////////////////////////////////////////
// File: DBusService.cpp
// Date: 2026-05-23
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Qt D-Bus client for lymalinkd service.
/////////////////////////////////////////////////////////

#include "DBusService.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <QVariant>
#include <QThread>

#define STARTUP_TIMEOUT_MS 10000
#define STARTUP_PING_DELAY_MS 6000

/////////////////////////////////////////////////////////////////////

DBusService::DBusService(QObject *parent) : BackendControl(parent)
{
    m_pingTimer = nullptr;
    m_activeTargetsRequestTimer = nullptr;
    m_startTimeoutTimer = nullptr;
    m_pingInFlight = false;
    m_pingIntervalMs = 5000;
    m_pingTimeoutMs = 1000;
    m_systemdTimeoutMs = 5000;
    m_serviceAvailable = false;
    m_serviceActive = false;
    m_serviceStarting = false;
    m_serviceEnabled = false;
    m_lastError = "";
    m_activeTargetIds = {};
    m_aiAssistantInputAvailable = false;
    m_aiAssistantMicrophones = {};
    m_aiAssistantShortcutDescription = "";
    m_aiAssistantShortcutStatus = "";
    m_aiAssistantShortcutCapture = false;

    // Poll backend availability so UI recovers when daemon starts later
    m_pingTimer = new QTimer(this);
    m_pingTimer->setInterval(m_pingIntervalMs);
    connect(m_pingTimer, &QTimer::timeout, this, &DBusService::PingBackend);

    // Delay active target refresh until daemon has finished state transitions
    m_activeTargetsRequestTimer = new QTimer(this);
    m_activeTargetsRequestTimer->setInterval(m_systemdTimeoutMs + 1000);
    m_activeTargetsRequestTimer->setSingleShot(true);
    connect(m_activeTargetsRequestTimer, &QTimer::timeout, this, &DBusService::RequestActiveTargets);

    // Do not leave UI in "Starting" state forever if lymalinkd never answers
    m_startTimeoutTimer = new QTimer(this);
    m_startTimeoutTimer->setSingleShot(true);
    connect(m_startTimeoutTimer, &QTimer::timeout, this, [this] {
        if (!m_serviceStarting)
        {
            return;
        }

        SetServiceStarting(false);
        SetServiceActive(false);
        SetServiceAvailable(false);
        SetLastError(QStringLiteral("Background service did not respond after startup."));
    });

    // Subscribe and bootstrap daemon state immediately for first UI paint
    ConnectDaemonSignals();
    if (!m_serviceActive)
    {
        StartService();
    }
}

DBusService::~DBusService()
{
    // Destructor
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

bool DBusService::StopServiceIfNotEnabled()
{
    bool serviceStopped = false;

    // Keep enabled service running across frontend shutdown
    if (!FetchServiceEnabledStatus())
    {
        qWarning() << "DBusService::StopServiceIfNotEnabled: failed to fetch service enabled status";
        return serviceStopped;
    }

    if (m_serviceEnabled)
    {
        serviceStopped = true;
        return serviceStopped;
    }

    // Stop transient daemon only when autostart is disabled
    m_startTimeoutTimer->stop();
    SetServiceStarting(false);
    serviceStopped = CallSystemdUnitMethod(QStringLiteral("StopUnit"));
    return serviceStopped;
}

/////////////////////////////////////////////////////////////////////

void DBusService::PingBackend()
{
    if (m_pingInFlight)
    {
        return;
    }
    m_pingTimer->setInterval(m_pingIntervalMs);

    // Ping session bus to detect daemon availability without blocking UI
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected())
    {
        qWarning() << "DBusService::PingBackend: D-Bus session bus unavailable";
        SetLastError(QStringLiteral("Could not connect to the desktop session bus. Background tracking is unavailable."));
        SetServiceAvailable(false);
        return;
    }

    m_pingInFlight = true;

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("Ping")
    );
    QDBusPendingCall call = sessionBus.asyncCall(message, m_pingTimeoutMs);
    QDBusPendingCallWatcher *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, &DBusService::OnPingFinished);
}

/////////////////////////////////////////////////////////////////////

bool DBusService::StartService()
{
    bool serviceStarted = false;

    // Show starting state while systemd processes StartUnit
    SetServiceActive(false);
    SetServiceStarting(true);
    m_startTimeoutTimer->start(STARTUP_TIMEOUT_MS);
    m_pingTimer->start(STARTUP_PING_DELAY_MS);
    serviceStarted = CallSystemdUnitMethod(QStringLiteral("StartUnit"));
    if (!serviceStarted)
    {
        qWarning() << "DBusService::StartService: failed to call StartUnit";
        m_startTimeoutTimer->stop();
        SetServiceStarting(false);
        ResetPingTimer();
    }
    return serviceStarted;
}

/////////////////////////////////////////////////////////////////////

bool DBusService::StopService(bool endWaitDelay)
{
    bool serviceStopped = false;

    // Clear active state immediately so UI does not wait for next ping
    m_startTimeoutTimer->stop();
    ResetPingTimer();
    SetServiceActive(false);
    SetServiceStarting(false);
    serviceStopped = CallSystemdUnitMethod(QStringLiteral("StopUnit"));
    if (!serviceStopped)
    {
        qWarning() << "DBusService::StopService: failed to call StopUnit";
    }
    else if (endWaitDelay)
    {
        QThread::msleep(1000);
    }
    return serviceStopped;
}

/////////////////////////////////////////////////////////////////////

bool DBusService::RestartService()
{
    bool serviceRestarted = false;

    // Restart is a stop/start transition from UI perspective
    ResetPingTimer();
    SetServiceActive(false);
    SetServiceStarting(true);
    m_startTimeoutTimer->start(STARTUP_TIMEOUT_MS);
    serviceRestarted = CallSystemdUnitMethod(QStringLiteral("RestartUnit"));
    if (!serviceRestarted)
    {
        qWarning() << "DBusService::RestartService: failed to call RestartUnit";
        m_startTimeoutTimer->stop();
        SetServiceStarting(false);
    }
    return serviceRestarted;
}

/////////////////////////////////////////////////////////////////////

bool DBusService::SetServiceEnabled(bool enabled)
{
    bool serviceEnabled = false;

    // Route to systemd enable/disable calls because signatures differ
    serviceEnabled = enabled ? EnableService() : DisableService();
    return serviceEnabled;
}

/////////////////////////////////////////////////////////////////////

bool DBusService::RefreshServiceStatus()
{
    bool statusRefreshed = false;

    // Read both runtime and autostart state for settings page consistency
    const bool activeRead = FetchServiceActiveStatus();
    const bool enabledRead = FetchServiceEnabledStatus();
    statusRefreshed = activeRead && enabledRead;
    return statusRefreshed;
}

/////////////////////////////////////////////////////////////////////

void DBusService::ReloadAllTargets()
{
    // Fire-and-forget reload; daemon publishes changed state through signals
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected() || !m_serviceAvailable)
    {
        qWarning() << "DBusService::ReloadAllTargets: request skipped, session bus connected:" << sessionBus.isConnected() << "service available:" << m_serviceAvailable;
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("ReloadAllTargets")
    );
    sessionBus.asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////

void DBusService::StartManualAchievementDataScan(int appId)
{
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected() || !m_serviceAvailable)
    {
        qWarning() << "DBusService::StartManualAchievementDataScan: request skipped, session bus connected:" << sessionBus.isConnected() << "service available:" << m_serviceAvailable;
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("StartManualAchievementDataScan")
    );
    message << appId;
    sessionBus.asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////

void DBusService::CancelManualAchievementDataScan(int appId)
{
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected() || !m_serviceAvailable)
    {
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("CancelManualAchievementDataScan")
    );
    message << appId;
    sessionBus.asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////

void DBusService::ReloadConfig()
{
    // Fire-and-forget config reload; ping loop handles daemon errors
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected() || !m_serviceAvailable)
    {
        qWarning() << "DBusService::ReloadConfig: request skipped, session bus connected:" << sessionBus.isConnected() << "service available:" << m_serviceAvailable;
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("ReloadConfig")
    );
    sessionBus.asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////

void DBusService::TestToast()
{
    // Fire-and-forget notification test from settings UI
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected() || !m_serviceAvailable)
    {
        qWarning() << "DBusService::TestToast: request skipped, session bus connected:" << sessionBus.isConnected() << "service available:" << m_serviceAvailable;
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("TestToast")
    );
    sessionBus.asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////

void DBusService::TestSound()
{
    // Fire-and-forget sound-only test from settings UI
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected() || !m_serviceAvailable)
    {
        qWarning() << "DBusService::TestSound: request skipped, session bus connected:" << sessionBus.isConnected() << "service available:" << m_serviceAvailable;
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("TestSound")
    );
    sessionBus.asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////

void DBusService::RequestAIAssistantInputState()
{
    if (!m_serviceAvailable)
    {
        return;
    }
    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("RequestAIAssistantInputState")
    );
    QDBusConnection::sessionBus().asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////

void DBusService::SetAIAssistantShortcutCapture(bool capture)
{
    if (!m_serviceAvailable)
    {
        return;
    }
    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("SetAIAssistantShortcutCapture")
    );
    message << capture;
    QDBusConnection::sessionBus().asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////
//////////////////////////// PRIVATE SLOTS //////////////////////////
/////////////////////////////////////////////////////////////////////

void DBusService::OnAIAssistantInputStateChanged(const QString &json)
{
    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8());
    m_aiAssistantInputAvailable = document.isObject();
    const QJsonObject state = document.object();
    m_aiAssistantMicrophones = state.value("microphones").toArray().toVariantList();
    m_aiAssistantShortcutDescription = state.value("shortcutDescription").toString();
    m_aiAssistantShortcutStatus = state.value("shortcutStatus").toString();
    m_aiAssistantShortcutCapture = state.value("capturingShortcut").toBool();
    emit signalAIAssistantInputStateChanged();
}

/////////////////////////////////////////////////////////////////////

void DBusService::OnPingFinished(QDBusPendingCallWatcher *watcher)
{
    // Watcher owns async ping reply until this slot consumes it
    QDBusPendingReply<QString> reply = *watcher;
    watcher->deleteLater();
    m_pingInFlight = false;

    if (reply.isError())
    {
        const QDBusError error = reply.error();
        if (!m_serviceStarting || error.type() != QDBusError::ServiceUnknown)
        {
            qWarning() << "DBusService::OnPingFinished: ping failed:" << error.message();
            SetLastError(QStringLiteral("Background service does not respond"));
        }
        SetServiceAvailable(false);
        return;
    }

    const QString pingResult = reply.value();
    const bool available = (pingResult == QStringLiteral("pong"));
    SetServiceAvailable(available);
    if (available)
    {
        SetLastError(QString());
        m_startTimeoutTimer->stop();
    }
    else
    {
        SetServiceStarting(false);
        SetServiceActive(false);
        qWarning() << "Background service returned an unexpected response:" << pingResult;
    }

    // Refresh systemd state once daemon responds again
    if (GetServiceAvailable() == true && GetServiceActive() == false)
    {
        RefreshServiceStatus();
    }
}

/////////////////////////////////////////////////////////////////////

void DBusService::OnGameStateChanged(const QList<int> &targetIds, const QString &state)
{
    bool changed = false;

    // Maintain cached active target list from daemon signal deltas
    for (const int targetId : targetIds)
    {
        if (targetId <= 0)
        {
            continue;
        }

        const QVariant targetValue = targetId;
        const int existingIndex = m_activeTargetIds.indexOf(targetValue);

        if (state == QStringLiteral("Active"))
        {
            if (existingIndex == -1)
            {
                m_activeTargetIds.append(targetValue);
                changed = true;
            }
        }
        else if (state == QStringLiteral("Inactive"))
        {
            if (existingIndex != -1)
            {
                m_activeTargetIds.removeAt(existingIndex);
                changed = true;
            }
        }
    }

    if (changed)
    {
        emit signalActiveTargetIdsChanged();
    }
}

/////////////////////////////////////////////////////////////////////

void DBusService::OnAchievementUnlocked(int appId, const QString &achievementKey)
{
    if (appId <= 0 || achievementKey.isEmpty())
    {
        qWarning() << "DBusService::OnAchievementUnlocked: invalid payload:" << appId << achievementKey;
        return;
    }

    emit signalAchievementUnlocked(appId, achievementKey);
}

/////////////////////////////////////////////////////////////////////

void DBusService::OnTargetDataChanged(int appId)
{
    if (appId <= 0)
    {
        qWarning() << "DBusService::OnTargetDataChanged: invalid payload:" << appId;
        return;
    }

    // Emit after delay, so possible unlocked achievements are also updated
    QTimer::singleShot(3000, this, [this, appId]() {
        emit signalTargetDataChanged(appId);
    });
}

/////////////////////////////////////////////////////////////////////

void DBusService::OnManualAchievementDataScanFinished(int appId, bool found, const QString &reason)
{
    if (appId <= 0)
    {
        qWarning() << "DBusService::OnManualAchievementDataScanFinished: invalid payload:" << appId << found << reason;
        return;
    }

    emit signalManualAchievementDataScanFinished(appId, found, reason);
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void DBusService::ResetPingTimer()
{
    // Restart interval after user-triggered service operation
    if (m_pingTimer)
    {
        m_pingTimer->start();
    }
}

/////////////////////////////////////////////////////////////////////

void DBusService::ConnectDaemonSignals()
{
    // Subscribe to daemon target-state notifications over session bus
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected())
    {
        qWarning() << "DBusService::ConnectDaemonSignals: D-Bus session bus unavailable";
        return;
    }

    const bool connected = sessionBus.connect(
        QString::fromLatin1(DBUS_BUS_NAME),
        QString::fromLatin1(DBUS_OBJECT_PATH),
        QString::fromLatin1(DBUS_INTERFACE),
        QStringLiteral("GameStateChanged"),
        this,
        SLOT(OnGameStateChanged(QList<int>,QString))
    );

    if (!connected)
    {
        qWarning() << "DBusService::ConnectDaemonSignals: failed to subscribe to GameStateChanged";
        SetLastError(QStringLiteral("Could not listen for background service game-state updates."));
    }

    const bool achievementConnected = sessionBus.connect(
        QString::fromLatin1(DBUS_BUS_NAME),
        QString::fromLatin1(DBUS_OBJECT_PATH),
        QString::fromLatin1(DBUS_INTERFACE),
        QStringLiteral("AchievementUnlocked"),
        this,
        SLOT(OnAchievementUnlocked(int,QString))
    );

    if (!achievementConnected)
    {
        qWarning() << "DBusService::ConnectDaemonSignals: failed to subscribe to AchievementUnlocked";
        SetLastError(QStringLiteral("Could not listen for background service achievement updates."));
    }

    const bool targetDataConnected = sessionBus.connect(
        QString::fromLatin1(DBUS_BUS_NAME),
        QString::fromLatin1(DBUS_OBJECT_PATH),
        QString::fromLatin1(DBUS_INTERFACE),
        QStringLiteral("TargetDataChanged"),
        this,
        SLOT(OnTargetDataChanged(int))
    );

    if (!targetDataConnected)
    {
        qWarning() << "DBusService::ConnectDaemonSignals: failed to subscribe to TargetDataChanged";
        SetLastError(QStringLiteral("Could not listen for background service target updates."));
    }

    const bool manualScanConnected = sessionBus.connect(
        QString::fromLatin1(DBUS_BUS_NAME),
        QString::fromLatin1(DBUS_OBJECT_PATH),
        QString::fromLatin1(DBUS_INTERFACE),
        QStringLiteral("ManualAchievementDataScanFinished"),
        this,
        SLOT(OnManualAchievementDataScanFinished(int,bool,QString))
    );

    if (!manualScanConnected)
    {
        qWarning() << "DBusService::ConnectDaemonSignals: failed to subscribe to ManualAchievementDataScanFinished";
        SetLastError(QStringLiteral("Could not listen for background service scan results."));
    }

    const bool aiAssistantInputConnected = sessionBus.connect(
        QString::fromLatin1(DBUS_BUS_NAME),
        QString::fromLatin1(DBUS_OBJECT_PATH),
        QString::fromLatin1(DBUS_INTERFACE),
        QStringLiteral("AIAssistantInputStateChanged"),
        this,
        SLOT(OnAIAssistantInputStateChanged(QString))
    );

    if (!aiAssistantInputConnected)
    {
        qWarning() << "DBusService::ConnectDaemonSignals: failed to subscribe to AIAssistantInputStateChanged";
        SetLastError(QStringLiteral("Could not listen for background service AI Assistant API input updates."));
    }
}

/////////////////////////////////////////////////////////////////////

void DBusService::ScheduleActiveTargetsRequest()
{
    // Debounce target refresh while service startup settles
    if (!m_activeTargetsRequestTimer || !m_serviceAvailable)
    {
        qWarning() << "DBusService::ScheduleActiveTargetsRequest: request skipped, timer available:" << (m_activeTargetsRequestTimer != nullptr) << "service available:" << m_serviceAvailable;
        return;
    }

    m_activeTargetsRequestTimer->start();
}

/////////////////////////////////////////////////////////////////////

void DBusService::RequestActiveTargets()
{
    // Ask daemon to emit current active targets after reconnect/startup
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected() || !m_serviceAvailable)
    {
        qWarning() << "DBusService::RequestActiveTargets: request skipped, session bus connected:" << sessionBus.isConnected() << "service available:" << m_serviceAvailable;
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_BUS_NAME,
        DBUS_OBJECT_PATH,
        DBUS_INTERFACE,
        QStringLiteral("RequestActiveTargets")
    );
    sessionBus.asyncCall(message, m_pingTimeoutMs);
}

/////////////////////////////////////////////////////////////////////

bool DBusService::EnableService()
{
    bool serviceEnabled = false;

    // systemd EnableUnitFiles persists daemon autostart
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected())
    {
        qWarning() << "DBusService::EnableService: D-Bus session bus unavailable";
        SetLastError(QStringLiteral("Could not connect to the desktop session bus. Background startup could not be enabled."));
        return serviceEnabled;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_SYSTEMD_BUS_NAME,
        DBUS_SYSTEMD_OBJECT_PATH,
        DBUS_SYSTEMD_MANAGER_INTERFACE,
        QStringLiteral("EnableUnitFiles")
    );
    message << QStringList{QString::fromLatin1(DBUS_SYSTEMD_UNIT_NAME)} << false << true;

    QDBusMessage reply = sessionBus.call(message, QDBus::BlockWithGui, m_systemdTimeoutMs);
    if (reply.type() == QDBusMessage::ErrorMessage)
    {
        qWarning() << "DBusService::EnableService: EnableUnitFiles failed:" << reply.errorMessage();
        SetLastError(QStringLiteral("Could not enable background startup: %1").arg(reply.errorMessage()));
        RefreshServiceStatus();
        return serviceEnabled;
    }

    SetLastError(QString());
    RefreshServiceStatus();
    serviceEnabled = true;
    return serviceEnabled;
}

/////////////////////////////////////////////////////////////////////

bool DBusService::DisableService()
{
    bool serviceDisabled = false;

    // systemd DisableUnitFiles removes daemon autostart
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected())
    {
        qWarning() << "DBusService::DisableService: D-Bus session bus unavailable";
        SetLastError(QStringLiteral("Could not connect to the desktop session bus. Background startup could not be disabled."));
        return serviceDisabled;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_SYSTEMD_BUS_NAME,
        DBUS_SYSTEMD_OBJECT_PATH,
        DBUS_SYSTEMD_MANAGER_INTERFACE,
        QStringLiteral("DisableUnitFiles")
    );
    message << QStringList{QString::fromLatin1(DBUS_SYSTEMD_UNIT_NAME)} << false;

    QDBusMessage reply = sessionBus.call(message, QDBus::BlockWithGui, m_systemdTimeoutMs);
    if (reply.type() == QDBusMessage::ErrorMessage)
    {
        qWarning() << "DBusService::DisableService: DisableUnitFiles failed:" << reply.errorMessage();
        SetLastError(QStringLiteral("Could not disable background startup: %1").arg(reply.errorMessage()));
        RefreshServiceStatus();
        return serviceDisabled;
    }

    SetLastError(QString());
    RefreshServiceStatus();
    serviceDisabled = true;
    return serviceDisabled;
}

/////////////////////////////////////////////////////////////////////

bool DBusService::CallSystemdUnitMethod(const QString &method)
{
    bool methodCalled = false;

    // Shared helper for StartUnit/StopUnit/RestartUnit
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected())
    {
        qWarning() << "DBusService::CallSystemdUnitMethod: D-Bus session bus unavailable for method:" << method;
        SetLastError(QStringLiteral("Could not connect to systemd. Background service control is unavailable."));
        return methodCalled;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_SYSTEMD_BUS_NAME,
        DBUS_SYSTEMD_OBJECT_PATH,
        DBUS_SYSTEMD_MANAGER_INTERFACE,
        method
    );
    message << QString::fromLatin1(DBUS_SYSTEMD_UNIT_NAME) << QStringLiteral("replace");

    QDBusMessage reply = sessionBus.call(message, QDBus::BlockWithGui, m_systemdTimeoutMs);
    if (reply.type() == QDBusMessage::ErrorMessage)
    {
        qWarning() << "DBusService::CallSystemdUnitMethod: method failed:" << method << reply.errorMessage();
        SetLastError(QStringLiteral("Could not control the background service: %1").arg(reply.errorMessage()));
        return methodCalled;
    }

    SetLastError(QString());
    methodCalled = true;
    return methodCalled;
}

/////////////////////////////////////////////////////////////////////

bool DBusService::FetchServiceActiveStatus()
{
    bool statusFetched = false;

    // Query systemd unit object before reading ActiveState property
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected())
    {
        qWarning() << "DBusService::FetchServiceActiveStatus: D-Bus session bus unavailable";
        SetLastError(QStringLiteral("Could not connect to the desktop session bus. Background service status is unavailable."));
        SetServiceActive(false);
        m_startTimeoutTimer->stop();
        SetServiceStarting(false);
        return statusFetched;
    }

    QDBusMessage getUnitMessage = QDBusMessage::createMethodCall(
        DBUS_SYSTEMD_BUS_NAME,
        DBUS_SYSTEMD_OBJECT_PATH,
        DBUS_SYSTEMD_MANAGER_INTERFACE,
        QStringLiteral("GetUnit")
    );
    getUnitMessage << QString::fromLatin1(DBUS_SYSTEMD_UNIT_NAME);

    QDBusReply<QDBusObjectPath> getUnitReply = sessionBus.call(getUnitMessage, QDBus::BlockWithGui, m_systemdTimeoutMs);
    if (!getUnitReply.isValid())
    {
        qWarning() << "DBusService::FetchServiceActiveStatus: GetUnit failed";
        SetServiceActive(false);
        m_startTimeoutTimer->stop();
        SetServiceStarting(false);
        return statusFetched;
    }

    QDBusMessage activeStateMessage = QDBusMessage::createMethodCall(
        DBUS_SYSTEMD_BUS_NAME,
        getUnitReply.value().path(),
        DBUS_PROPERTIES_INTERFACE,
        QStringLiteral("Get")
    );
    activeStateMessage << QString::fromLatin1(DBUS_SYSTEMD_UNIT_INTERFACE) << QStringLiteral("ActiveState");

    QDBusReply<QVariant> activeStateReply = sessionBus.call(activeStateMessage, QDBus::BlockWithGui, m_systemdTimeoutMs);
    if (!activeStateReply.isValid())
    {
        qWarning() << "DBusService::FetchServiceActiveStatus: failed to read ActiveState";
        SetServiceActive(false);
        m_startTimeoutTimer->stop();
        SetServiceStarting(false);
        return statusFetched;
    }

    const QString activeState = activeStateReply.value().toString();
    SetServiceStarting(activeState == QStringLiteral("activating"));
    if (activeState != QStringLiteral("activating"))
    {
        m_startTimeoutTimer->stop();
    }
    SetServiceActive(activeState == QStringLiteral("active"));
    statusFetched = true;
    return statusFetched;
}

/////////////////////////////////////////////////////////////////////

bool DBusService::FetchServiceEnabledStatus()
{
    bool statusFetched = false;

    // Query systemd unit file state for autostart toggle
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected())
    {
        qWarning() << "DBusService::FetchServiceEnabledStatus: D-Bus session bus unavailable";
        SetLastError(QStringLiteral("Could not connect to the desktop session bus. Background startup status is unavailable."));
        SetServiceEnabledState(false);
        return statusFetched;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        DBUS_SYSTEMD_BUS_NAME,
        DBUS_SYSTEMD_OBJECT_PATH,
        DBUS_SYSTEMD_MANAGER_INTERFACE,
        QStringLiteral("GetUnitFileState")
    );
    message << QString::fromLatin1(DBUS_SYSTEMD_UNIT_NAME);

    QDBusReply<QString> reply = sessionBus.call(message, QDBus::BlockWithGui, m_systemdTimeoutMs);
    if (!reply.isValid())
    {
        qWarning() << "DBusService::FetchServiceEnabledStatus: GetUnitFileState failed";
        SetServiceEnabledState(false);
        return statusFetched;
    }

    SetServiceEnabledState(reply.value() == QStringLiteral("enabled"));
    statusFetched = true;
    return statusFetched;
}

/////////////////////////////////////////////////////////////////////

void DBusService::SetServiceAvailable(bool available)
{
    if (m_serviceAvailable == available)
    {
        return;
    }

    qDebug() << "DBusService::SetServiceAvailable: lymalinkd dbus status:" << (available ? "available" : "not available");

    // Clear stale active targets when daemon disappears
    m_serviceAvailable = available;
    if (available)
    {
        RequestAIAssistantInputState();
    }
    else
    {
        OnAIAssistantInputStateChanged({});
    }

    if (!available && !m_activeTargetIds.empty())
    {
        m_activeTargetIds.clear();
        emit signalActiveTargetIdsChanged();
    }
    if (available)
    {
        ScheduleActiveTargetsRequest();
    }
    emit signalServiceAvailabilityChanged();
}

/////////////////////////////////////////////////////////////////////

void DBusService::SetServiceActive(bool active)
{
    if (m_serviceActive == active)
    {
        return;
    }

    // Notify all service status bindings together
    m_serviceActive = active;
    emit signalServiceStatusChanged();
}

/////////////////////////////////////////////////////////////////////

void DBusService::SetServiceEnabledState(bool enabled)
{
    if (m_serviceEnabled == enabled)
    {
        return;
    }

    // Notify settings toggle after systemd state changes
    m_serviceEnabled = enabled;
    emit signalServiceStatusChanged();
}

/////////////////////////////////////////////////////////////////////

void DBusService::SetServiceStarting(bool starting)
{
    if (m_serviceStarting == starting)
    {
        return;
    }

    // Expose transitional state while systemd job is running
    m_serviceStarting = starting;
    emit signalServiceStatusChanged();
}


/////////////////////////////////////////////////////////////////////

void DBusService::SetLastError(const QString &error)
{
    if (m_lastError == error)
    {
        return;
    }

    // Avoid duplicate error notifications for same message
    qDebug() << "DBusService::SetLastError:" << error;
    m_lastError = error;
    emit signalLastErrorChanged();
}
