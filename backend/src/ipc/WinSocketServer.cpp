/////////////////////////////////////////////////////////
// File: WinSocketServer.cpp
// Date: 2026-06-20
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements Windows local-socket IPC server
/////////////////////////////////////////////////////////

#include "WinSocketServer.h"
#include "Defines.h"
#include "tools/Logger.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>

#define COMPONENT "WinSocketServer"

/////////////////////////////////////////////////////////////////////

WinSocketServer::WinSocketServer(QObject *parent) : QObject(parent)
{
    connect(&m_server, &QLocalServer::newConnection, this, &WinSocketServer::HandleConnection);
}

WinSocketServer::~WinSocketServer()
{
    Stop();
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

bool WinSocketServer::Start()
{
    const QString serverName = QString::fromLatin1(WIN_SOCKET_SERVER_NAME);
    if (!m_server.listen(serverName))
    {
        // A previous crash can leave a stale endpoint - Never remove it before listening: doing so could disconnect a live daemon
        QLocalServer::removeServer(serverName);
        if (!m_server.listen(serverName))
        {
            LOG_BE(Urgency::Critical, "Windows IPC listen failed: %s", m_server.errorString().toUtf8().constData());
            return false;
        }
    }
    LOG_BE(Urgency::Info, "Windows IPC ready: %s", WIN_SOCKET_SERVER_NAME);
    return true;
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::Stop()
{
    for (QLocalSocket *client : m_clients)
    {
        client->disconnectFromServer();
        client->deleteLater();
    }
    m_clients.clear();
    m_server.close();
    QLocalServer::removeServer(QString::fromLatin1(WIN_SOCKET_SERVER_NAME));
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::EmitAchievementUnlocked(int targetId, const std::string& key)
{
    Broadcast({{"type", "event"}, {"event", "AchievementUnlocked"}, {"targetId", targetId}, {"key", QString::fromStdString(key)}});
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::EmitGameStateChanged(const std::vector<int>& targetIds, const std::string& state)
{
    QJsonArray ids;
    for (int id : targetIds)
    {
        ids.append(id);
    }
    Broadcast({{"type", "event"}, {"event", "GameStateChanged"}, {"targetIds", ids}, {"state", QString::fromStdString(state)}});
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::EmitTargetDataChanged(int targetId)
{
    Broadcast({{"type", "event"}, {"event", "TargetDataChanged"}, {"targetId", targetId}});
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::EmitManualAchievementDataScanFinished(int targetId, bool found, const std::string& reason)
{
    // Broadcast manual scan completion to every connected frontend instance
    Broadcast({{"type", "event"}, {"event", "ManualAchievementDataScanFinished"}, {"targetId", targetId}, {"found", found}, {"reason", QString::fromStdString(reason)}});
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::EmitAIAssistantInputStateChanged(const std::string& json)
{
    Broadcast({{"type", "event"}, {"event", "AIAssistantInputStateChanged"}, {"json", QString::fromStdString(json)}});
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void WinSocketServer::HandleConnection()
{
    while (QLocalSocket *socket = m_server.nextPendingConnection())
    {
        m_clients.insert(socket);
        connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
            HandleReadyRead(socket);
        });
        connect(socket, &QLocalSocket::disconnected, this, [this, socket]() {
            m_clients.remove(socket);
            socket->deleteLater();
        });
    }
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::HandleReadyRead(QLocalSocket* socket)
{
    while (socket->canReadLine())
    {
        const QJsonDocument document = QJsonDocument::fromJson(socket->readLine().trimmed());
        if (!document.isObject())
        {
            LOG_BE(Urgency::Warning, "Invalid JSON request.");
            Send(socket, {{"type", "response"}, {"ok", false}, {"error", "Invalid JSON request."}});
            continue;
        }
        HandleRequest(socket, document.object());
    }
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::HandleRequest(QLocalSocket* socket, const QJsonObject& request)
{
    const QJsonValue id = request.value("id");
    const QString method = request.value("method").toString();
    QJsonObject response{{"type", "response"}, {"id", id}, {"ok", true}};

    if (method == "Ping")
    {
        response.insert("result", onIsFaulted && onIsFaulted() ? "fault" : "pong");
    }
    else if (method == "ReloadTarget" && onReloadTarget)
    {
        onReloadTarget(request.value("targetId").toInt());
    }
    else if (method == "RequestActiveTargets" && onRequestActiveTargets)
    {
        onRequestActiveTargets();
    }
    else if (method == "ReloadAllTargets" && onReloadAllTargets)
    {
        onReloadAllTargets();
    }
    else if (method == "ReloadConfig" && onReloadConfig)
    {
        onReloadConfig();
    }
    else if (method == "StartManualAchievementDataScan" && onStartManualAchievementDataScan)
    {
        onStartManualAchievementDataScan(request.value("targetId").toInt());
    }
    else if (method == "CancelManualAchievementDataScan" && onCancelManualAchievementDataScan)
    {
        onCancelManualAchievementDataScan(request.value("targetId").toInt());
    }
    else if (method == "TestToast" && onTestToast)
    {
        onTestToast();
    }
    else if (method == "TestSound" && onTestSound)
    {
        onTestSound();
    }
    else if (method == "Shutdown" && onShutdown)
    {
        onShutdown();
    }
    else if (method == "RequestAIAssistantInputState" && onRequestAIAssistantInputState)
    {
        onRequestAIAssistantInputState();
    }
    else if (method == "SetAIAssistantShortcutCapture" && onSetAIAssistantShortcutCapture)
    {
        onSetAIAssistantShortcutCapture(request.value("capture").toBool());
    }
    else
    {
        const QString error = QStringLiteral("Unknown or unavailable method: %1.").arg(method);
        LOG_BE(Urgency::Warning, "Request id=%lld failed: %s", static_cast<long long>(id.toInteger()), error.toUtf8().constData());
        response.insert("ok", false);
        response.insert("error", error);
    }

    Send(socket, response);
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::Send(QLocalSocket* socket, const QJsonObject& message)
{
    socket->write(QJsonDocument(message).toJson(QJsonDocument::Compact));
    socket->write("\n");
    socket->flush();
}

/////////////////////////////////////////////////////////////////////

void WinSocketServer::Broadcast(const QJsonObject& message)
{
    for (QLocalSocket *client : m_clients)
    {
        Send(client, message);
    }
}
