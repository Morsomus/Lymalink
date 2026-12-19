/////////////////////////////////////////////////////////
// File: AIAssistantWorker.h
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares transcription and AI Assistant API process worker
/////////////////////////////////////////////////////////

#pragma once

#include <QObject>
#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>
#include <QStringList>
#include <QVariantMap>

class QProcess;

/////////////////////////////////////////////////////////////////////

class AIAssistantWorker : public QObject
{
    Q_OBJECT

public:
    explicit AIAssistantWorker(QObject* parent = nullptr);
    ~AIAssistantWorker() override;

    void StartRecording(QVariantMap config, quint64 requestId);
    void StopRecording();
    void RefreshMicrophones();
    void Cancel();
    void ClearConversation();

signals:
    void signalRecordingStarted(quint64 requestId);
    void signalSkipped(quint64 requestId);
    void signalMicrophonesChanged(QJsonArray devices);
    void signalStatusChanged(quint64 requestId, QString status);
    void signalTranscribed(quint64 requestId, QString text);
    void signalCompleted(quint64 requestId, QString answer, QStringList sources);
    void signalFailed(quint64 requestId, QString error);

private:
    QProcess* m_process;
    QProcess* m_deviceProcess;
    QByteArray m_deviceOutput;
    QTimer m_recordingTimeout;
    QByteArray m_output;
    QByteArray m_processError;
    QJsonObject m_state;
    QStringList m_apiKeys;
    bool m_busy;
    bool m_stopRequested;

    quint64 m_generation;   // Internal generation gates callbacks
    quint64 m_requestId;    // requestId gates queued results at the controller

    void EstablishConnections(QProcess* process, bool microphoneDiscovery, const QByteArray& data = {});
    void ReadEvents(QProcess* process);
    void HandleEvent(const QJsonObject& event);
    void Fail(const QString& error);
    QString Redact(QString text) const;
    static QString FindHelper();
};
