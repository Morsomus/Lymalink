/////////////////////////////////////////////////////////
// File: AIAssistant.h
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares backend AI Assistant controller
/////////////////////////////////////////////////////////

#pragma once

#include "../hotkeys/GlobalHotkey.h"

#include <QObject>
#include <QJsonArray>
#include <QTimer>
#include <QVariantMap>
#include <memory>

class AIAssistantWorker;
class AIAssistantOverlay;
class QSettings;

class AIAssistant : public QObject
{
    Q_OBJECT

public:
    explicit AIAssistant(QObject *parent = nullptr);
    ~AIAssistant();

    void Init(const QString &configPath);
    void Shutdown();
    void ReloadConfig();
    void Cancel();
    void RequestInputState();
    void SetShortcutCapture(bool capture);

signals:
    void signalInputStateChanged(QString json);

private:
    QString m_configPath;
    QVariantMap m_config;
    QJsonArray m_microphones;
    std::unique_ptr<GlobalHotkey> m_hotkey;
    std::unique_ptr<AIAssistantOverlay> m_overlay;
    AIAssistantWorker *m_worker;
    QTimer m_releaseTimer;
    QTimer m_captureTimer;
    QTimer m_apiKeyTimer;
    bool m_capturingShortcut;
    bool m_inputStateRequested;
    quint64 m_requestId;
    bool m_recording;
    bool m_working;
    QString m_transcript;

    void EnsureWorker();
    void EnsureOverlay();
    void EstablishConnections();
    void PublishInputState();
    QVariantMap ReadApiKey(QSettings &settings, bool transcription);
    void StartRecording();
    void StopRecording();
    void FinishRecording();
    void Fail(QString error);
};
