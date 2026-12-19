/////////////////////////////////////////////////////////
// File: DBusService.h
// Date: 2026-05-23
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Qt D-Bus client for lymalinkd service.
/////////////////////////////////////////////////////////

#pragma once

#include "BackendControl.h"
#include "../Defines.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QVariantList>

class QDBusPendingCallWatcher;
class QTimer;

class DBusService : public BackendControl
{
    Q_OBJECT
    Q_PROPERTY(bool serviceAvailable READ GetServiceAvailable NOTIFY signalServiceAvailabilityChanged)
    Q_PROPERTY(bool serviceActive READ GetServiceActive NOTIFY signalServiceStatusChanged)
    Q_PROPERTY(bool serviceStarting READ GetServiceStarting NOTIFY signalServiceStatusChanged)
    Q_PROPERTY(bool serviceEnabled READ GetServiceEnabled NOTIFY signalServiceStatusChanged)
    Q_PROPERTY(QString lastError READ GetLastError NOTIFY signalLastErrorChanged)
    Q_PROPERTY(QVariantList activeTargetIds READ GetActiveTargetIds NOTIFY signalActiveTargetIdsChanged)
    Q_PROPERTY(bool aiAssistantInputAvailable READ GetAIAssistantInputAvailable NOTIFY signalAIAssistantInputStateChanged)
    Q_PROPERTY(QVariantList aiAssistantMicrophones READ GetAIAssistantMicrophones NOTIFY signalAIAssistantInputStateChanged)
    Q_PROPERTY(QString aiAssistantShortcutDescription READ GetAIAssistantShortcutDescription NOTIFY signalAIAssistantInputStateChanged)
    Q_PROPERTY(QString aiAssistantShortcutStatus READ GetAIAssistantShortcutStatus NOTIFY signalAIAssistantInputStateChanged)
    Q_PROPERTY(bool aiAssistantShortcutCapture READ GetAIAssistantShortcutCapture NOTIFY signalAIAssistantInputStateChanged)

public:
    explicit DBusService(QObject *parent = nullptr);
    ~DBusService() override;

    bool StopServiceIfNotEnabled() override;

    Q_INVOKABLE void PingBackend() override;
    Q_INVOKABLE bool StartService() override;
    Q_INVOKABLE bool StopService(bool endWaitDelay = false) override;
    Q_INVOKABLE bool RestartService() override;
    Q_INVOKABLE bool SetServiceEnabled(bool enabled) override;
    Q_INVOKABLE bool RefreshServiceStatus() override;
    Q_INVOKABLE void ReloadAllTargets() override;
    Q_INVOKABLE void StartManualAchievementDataScan(int appId) override;
    Q_INVOKABLE void CancelManualAchievementDataScan(int appId) override;
    Q_INVOKABLE void ReloadConfig() override;
    Q_INVOKABLE void TestToast() override;
    Q_INVOKABLE void TestSound() override;
    Q_INVOKABLE void RequestAIAssistantInputState() override;
    Q_INVOKABLE void SetAIAssistantShortcutCapture(bool capture) override;

    inline bool GetServiceAvailable() const { return m_serviceAvailable; }
    inline bool GetServiceActive() const { return m_serviceActive; }
    inline bool GetServiceStarting() const { return m_serviceStarting; }
    inline bool GetServiceEnabled() const { return m_serviceEnabled; }
    inline QString GetLastError() const { return m_lastError; }
    inline QVariantList GetActiveTargetIds() const { return m_activeTargetIds; }
    inline bool GetAIAssistantInputAvailable() const { return m_aiAssistantInputAvailable; }
    inline QVariantList GetAIAssistantMicrophones() const { return m_aiAssistantMicrophones; }
    inline QString GetAIAssistantShortcutDescription() const { return m_aiAssistantShortcutDescription; }
    inline QString GetAIAssistantShortcutStatus() const { return m_aiAssistantShortcutStatus; }
    inline bool GetAIAssistantShortcutCapture() const { return m_aiAssistantShortcutCapture; }

signals:
    void signalServiceAvailabilityChanged();
    void signalServiceStatusChanged();
    void signalLastErrorChanged();
    void signalActiveTargetIdsChanged();
    void signalAchievementUnlocked(int appId, const QString &achievementKey);
    void signalTargetDataChanged(int appId);
    void signalManualAchievementDataScanFinished(int appId, bool found, const QString &reason);
    void signalAIAssistantInputStateChanged();

private slots:
    void OnPingFinished(QDBusPendingCallWatcher *watcher);
    void OnGameStateChanged(const QList<int> &targetIds, const QString &state);
    void OnAchievementUnlocked(int appId, const QString &achievementKey);
    void OnTargetDataChanged(int appId);
    void OnManualAchievementDataScanFinished(int appId, bool found, const QString &reason);
    void OnAIAssistantInputStateChanged(const QString &json);

private:
    QTimer *m_pingTimer;
    QTimer *m_activeTargetsRequestTimer;
    QTimer *m_startTimeoutTimer;
    bool m_pingInFlight;
    uint16_t m_pingIntervalMs;
    uint16_t m_pingTimeoutMs;
    int m_systemdTimeoutMs;
    bool m_serviceAvailable;
    bool m_serviceActive;
    bool m_serviceStarting;
    bool m_serviceEnabled;
    QString m_lastError;
    QVariantList m_activeTargetIds;
    bool m_aiAssistantInputAvailable;
    QVariantList m_aiAssistantMicrophones;
    QString m_aiAssistantShortcutDescription;
    QString m_aiAssistantShortcutStatus;
    bool m_aiAssistantShortcutCapture;

    void ResetPingTimer();
    void ConnectDaemonSignals();
    void ScheduleActiveTargetsRequest();
    void RequestActiveTargets();
    bool EnableService();
    bool DisableService();
    bool CallSystemdUnitMethod(const QString &method);
    bool FetchServiceActiveStatus();
    bool FetchServiceEnabledStatus();
    void SetServiceAvailable(bool available);
    void SetServiceActive(bool active);
    void SetServiceEnabledState(bool enabled);
    void SetServiceStarting(bool starting);
    void SetLastError(const QString &error);
};
