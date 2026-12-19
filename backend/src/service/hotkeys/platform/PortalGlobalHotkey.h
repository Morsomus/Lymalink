/////////////////////////////////////////////////////////
// File: PortalGlobalHotkey.h
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares Wayland desktop portal global shortcuts
/////////////////////////////////////////////////////////

#pragma once

#include "../GlobalHotkey.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QVariantMap>
#include <QList>
#include <QPair>

/////////////////////////////////////////////////////////////////////

using PortalShortcut = QPair<QString, QVariantMap>;
using PortalShortcuts = QList<PortalShortcut>;

class PortalGlobalHotkey : public GlobalHotkey
{
    Q_OBJECT

public:
    explicit PortalGlobalHotkey(QObject* parent = nullptr);
    ~PortalGlobalHotkey() override;

    void Configure(bool enabled, const QString& sequence) override;

private slots:
    void OnPortalShortcutsChanged(const QDBusObjectPath& session, const PortalShortcuts& shortcuts);
    void OnPortalResponse(uint response, const QVariantMap& results, const QDBusMessage& message);
    void OnPortalActivated(const QDBusObjectPath& session, const QString& id, qulonglong timestamp, const QVariantMap& options);
    void OnPortalDeactivated(const QDBusObjectPath& session, const QString& id, qulonglong timestamp, const QVariantMap& options);

private:
    enum class PortalStage
    {
        Idle,
        Registering,
        CreatingSession,
        BindingShortcuts,
        Ready
    };

    void Init();
    void Stop(bool close = true);
    void CloseObject(const QString& path, const QString& interface);
    void FinishStop();
    void CreateSession();
    void RequestPortal(const QString& method, const QVariantList& arguments);
    void BindPortal();
    void FailPortal(const QString& error);
    void UpdateShortcut(const PortalShortcuts& shortcuts);

    QDBusConnection m_bus;
    QString m_sequence;
    QString m_shortcutId;
    QString m_session;
    QString m_request;
    PortalStage m_stage;
    quint64 m_generation;
    quint64 m_serviceGeneration;
    int m_pendingCloses;
    bool m_enabled;
    bool m_startPending;
    bool m_closeFailed;
    bool m_registered;
    bool m_registering;
};
