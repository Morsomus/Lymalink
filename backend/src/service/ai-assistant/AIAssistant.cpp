/////////////////////////////////////////////////////////
// File: AIAssistant.cpp
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements backend AI Assistant controller
/////////////////////////////////////////////////////////

#include "AIAssistant.h"
#include "tools/Logger.h"
#include "tools/Encryption.h"
#include "tools/Utils.h"
#include "components/AIAssistantWorker.h"
#include "components/AIAssistantOverlay.h"
#include "Defines.h"

#include <QSettings>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDateTime>
#include <limits>

#define COMPONENT "AIAssistant"

/////////////////////////////////////////////////////////////////////

AIAssistant::AIAssistant(QObject *parent) :
    QObject(parent)
{
    m_configPath = "";
    m_config = {};
    m_microphones = {};
    m_hotkey = nullptr;
    m_overlay = nullptr;
    m_worker = nullptr;
    m_capturingShortcut = false;
    m_inputStateRequested = false;
    m_requestId = 0;
    m_recording = false;
    m_working = false;
    m_transcript = "";

    // Absorb brief key-release gaps before submitting the recording
    m_releaseTimer.setSingleShot(true);
    m_releaseTimer.setInterval(500);
    m_releaseTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_releaseTimer, &QTimer::timeout, this, &AIAssistant::FinishRecording);

    // Restore the shortcut if settings capture is abandoned
    m_captureTimer.setSingleShot(true);
    m_captureTimer.setInterval(15000);
    connect(&m_captureTimer, &QTimer::timeout, this, [this]() { SetShortcutCapture(false); });

    // Discard saved credentials and stop active handling at expiry
    m_apiKeyTimer.setSingleShot(true);
    m_apiKeyTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_apiKeyTimer, &QTimer::timeout, this, &AIAssistant::ReloadConfig);
}

AIAssistant::~AIAssistant()
{
    Shutdown();
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void AIAssistant::Init(const QString &configPath)
{
    m_configPath = configPath;
    m_hotkey = GlobalHotkey::Create();

    // Route shortcut events and publish registration changes to settings
    connect(m_hotkey.get(), &GlobalHotkey::signalPressed, this, &AIAssistant::StartRecording);
    connect(m_hotkey.get(), &GlobalHotkey::signalReleased, this, &AIAssistant::StopRecording);
    connect(m_hotkey.get(), &GlobalHotkey::signalFailed, this, &AIAssistant::Fail);
    connect(m_hotkey.get(), &GlobalHotkey::signalStatusChanged, this, [this]() {
        LOG_BE(Urgency::Debug, "Shortcut status: %s", m_hotkey->GetStatus().toUtf8().constData());
        PublishInputState();
    });

    ReloadConfig();
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::Shutdown()
{
    m_captureTimer.stop();
    m_apiKeyTimer.stop();

    // Disconnect status callbacks before releasing shortcut resources
    if (m_hotkey)
    {
        disconnect(m_hotkey.get(), nullptr, this, nullptr);
    }

    Cancel();
    m_overlay.reset();
    delete m_worker;
    m_worker = nullptr;
    m_hotkey.reset();
    m_config.clear();
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::ReloadConfig()
{
    if (!m_hotkey)
    {
        return;
    }

    // Read one configuration snapshot before changing active operations
    QSettings settings(m_configPath, QSettings::IniFormat);
    settings.sync();
    settings.beginGroup(GROUP_AI_ASSISTANT);

    // Both credentials share one timer for the next saved-key expiry
    m_apiKeyTimer.stop();
    QVariantMap next{
        {"enabled", settings.value("Enabled", false)},
        {"protocol", settings.value("Protocol", "openai")},
        {"baseUrl", settings.value("BaseUrl", "http://localhost:11434/v1")},
        {"model", settings.value("Model", "qwen3.8:27b")},
        {"reasoningEffort", settings.value("ReasoningEffort")},
        {"finalReasoningEffort", settings.value("FinalReasoningEffort")},
        {"replayReasoning", settings.value("ReplayReasoning", false).toBool()},
        {"maxTokens", settings.value("MaxTokens")},
        {"rateLimitRetries", settings.value("RateLimitRetries", 0)},
        {"language", settings.value("Language", "auto")},
        {"spokenLanguage", settings.value("SpokenLanguage", "auto")},
        {"microphone", settings.value("Microphone", "")},
        {"hotkey", settings.value("Hotkey", "F8")},
        {"overlayPosition", settings.value("OverlayPosition", "top-right")},
        {"overlayDurationMs", settings.value("OverlayDurationMs", 15000)},
        {"overlayWidth", qBound(380, settings.value("OverlayWidth", 480).toInt(), 1000)},
        {"overlayHeight", qBound(340, settings.value("OverlayHeight", 600).toInt(), 900)},
        {"overlayTheme", settings.value("OverlayTheme", "charcoal").toString() == "blue" ? "blue" : "charcoal"},
        {"overlayAutoScroll", settings.value("OverlayAutoScroll", true).toBool()},
        {"showErrors", settings.value("ShowErrors", true).toBool()},
        {"webEnabled", settings.value("WebEnabled", false).toBool()},
        {"transcriptionUrl", settings.value("TranscriptionUrl", settings.value("TranscriptionProtocol", "openai").toString() == "whispercpp" ? "http://127.0.0.1:8080/inference" : "http://127.0.0.1:8080/v1/audio/transcriptions")},
        {"transcriptionProtocol", settings.value("TranscriptionProtocol", "openai")},
        {"transcriptionModel", settings.value("TranscriptionModel", settings.value("TranscriptionProtocol", "openai").toString() == "openai" ? "whisper-1" : "")}
    };
    next.insert(ReadApiKey(settings, false));
    next.insert(ReadApiKey(settings, true));
    settings.endGroup();

    if (next == m_config)
    {
        return;
    }

    const bool shortcutChanged = m_config.isEmpty() || next["enabled"] != m_config["enabled"] || next["hotkey"] != m_config["hotkey"];

    Cancel();

    m_config = next;
    LOG_BE(Urgency::Info, "Configuration reloaded: enabled=%s shortcutChanged=%s", m_config["enabled"].toBool() ? "true" : "false", shortcutChanged ? "true" : "false");

    // Disabling also clears microphone results and shortcut capture
    if (!m_config["enabled"].toBool())
    {
        m_microphones = {};
        m_captureTimer.stop();
        m_capturingShortcut = false;
        if (shortcutChanged)
        {
            m_hotkey->Configure(false, {});
        }

        PublishInputState();
        return;
    }

    if (shortcutChanged && !m_capturingShortcut)
    {
        m_hotkey->Configure(true, m_config["hotkey"].toString());
    }

    PublishInputState();
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::Cancel()
{
    // Invalidate queued results before stopping the worker and hiding the window
    ++m_requestId;
    m_releaseTimer.stop();
    m_recording = false;
    m_working = false;
    m_transcript.clear();

    if (m_worker)
    {
        m_worker->Cancel();
    }

    if (m_overlay)
    {
        m_overlay->hide();
    }
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::RequestInputState()
{
    if (!m_hotkey)
    {
        return;
    }

    // Publish cached state immediately. Discover devices only when enabled
    m_inputStateRequested = true;
    PublishInputState();
    if (!m_config["enabled"].toBool())
    {
        return;
    }

    EnsureWorker();
    m_worker->RefreshMicrophones();
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::SetShortcutCapture(bool capture)
{
    if (!m_hotkey)
    {
        return;
    }

    if (capture && !m_config["enabled"].toBool())
    {
        return;
    }

    if (!capture && !m_capturingShortcut)
    {
        return;
    }

    // Suspend global handling while the settings field receives the new key
    if (capture)
    {
        Cancel();
        m_capturingShortcut = true;
        m_captureTimer.start();
        m_hotkey->Configure(false, {});
    }
    else
    {
        m_captureTimer.stop();

        // Reload the saved key while capture still prevents registration
        ReloadConfig();
        m_capturingShortcut = false;
        m_hotkey->Configure(m_config["enabled"].toBool(), m_config["hotkey"].toString());
    }

    PublishInputState();
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

QVariantMap AIAssistant::ReadApiKey(QSettings &settings, bool transcription)
{
    const QString setting = transcription ? "TranscriptionApiKey" : "ApiKey";
    const QString prefix = transcription ? "transcriptionApiKey" : "apiKey";
    const QString context = transcription ? "LymalinkTranscriptionApiKey" : "LymalinkAIAssistantApiKey";
    const qint64 expiresAt = settings.value(setting + "ExpiresAt", 0).toLongLong();
    QString encryptedKey = settings.value(setting).toString();
    QString apiKey;
    QString error;

    // Remove expired credentials while retaining their expiry state
    if (expiresAt != 0 && expiresAt <= QDateTime::currentSecsSinceEpoch())
    {
        if (!encryptedKey.isEmpty())
        {
            settings.remove(setting);
            settings.sync();
            encryptedKey.clear();
        }
        error = transcription ? tr("Transcript API key expired. Enter the API key again in Settings.") : tr("AI API key expired. Enter the API key again in Settings.");
    }
    else if (!encryptedKey.isEmpty() || expiresAt != 0)
    {
        const QString hostId = QString::fromStdString(Utils::ResolveMachineId());
        if (!hostId.isEmpty() && !encryptedKey.isEmpty() && expiresAt > 0)
        {
            Encryption encryption;
            const QString secret = encryption.Decrypt(encryptedKey, QStringLiteral("%1:%2:%3").arg(context).arg(hostId).arg(expiresAt));
            const QJsonObject data = QJsonDocument::fromJson(secret.toUtf8()).object();
            if (data["expiresAt"].toInteger() == expiresAt)
            {
                apiKey = data["apiKey"].toString();
            }
        }
        if (apiKey.isEmpty())
        {
            error = transcription ? tr("Transcript API key could not be unlocked. Enter the API key again in Settings.") : tr("AI API key could not be unlocked. Enter the API key again in Settings.");
        }
    }

    // Re-arm the shared timer for the earliest pending expiry
    if (!apiKey.isEmpty())
    {
        const qint64 remainingMs = qMax<qint64>(1, expiresAt * 1000 - QDateTime::currentMSecsSinceEpoch());
        if (!m_apiKeyTimer.isActive() || remainingMs < m_apiKeyTimer.remainingTime())
        {
            m_apiKeyTimer.start(static_cast<int>(qMin<qint64>(remainingMs, std::numeric_limits<int>::max())));
        }
    }

    const QString environment = settings.value(setting + "Env").toString();
    return {
        {prefix, environment.isEmpty() ? apiKey : QString()},
        {prefix + "ExpiresAt", environment.isEmpty() ? expiresAt : 0},
        {prefix + "Error", environment.isEmpty() ? error : QString()},
        {prefix + "Env", environment}
    };
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::EnsureWorker()
{
    if (m_worker)
    {
        return;
    }

    m_worker = new AIAssistantWorker(this);
    EstablishConnections();
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::EnsureOverlay()
{
    if (!m_overlay)
    {
        m_overlay = std::make_unique<AIAssistantOverlay>();
        m_overlay->SetOnClearConversation([this]() {
            Cancel();
            if (m_worker)
            {
                m_worker->ClearConversation();
            }
        });

        m_overlay->SetOnDismissed([this]() {
            if (m_recording || m_working)
            {
                Cancel();
            }
        });
    }

    // Apply current settings even when reusing an existing window
    m_overlay->Configure(m_config["overlayPosition"].toString(),
                         qBound(1000, m_config["overlayDurationMs"].toInt(), 600000),
                         m_config["webEnabled"].toBool(),
                         m_config["overlayWidth"].toInt(),
                         m_config["overlayHeight"].toInt(),
                         m_config["overlayTheme"].toString(),
                         m_config["overlayAutoScroll"].toBool());
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::EstablishConnections()
{
    // Device discovery is independent of the current voice request
    connect(m_worker, &AIAssistantWorker::signalMicrophonesChanged, this, [this](const QJsonArray& devices) {
        m_microphones = devices;
        PublishInputState();
    });

    // Request IDs prevent canceled work from updating the window
    connect(m_worker, &AIAssistantWorker::signalRecordingStarted, this, [this](quint64 id) {
        if (id == m_requestId && m_recording)
        {
            m_overlay->ShowStatus(tr("Listening - release %1 to submit").arg(m_hotkey->GetSequenceDescription()));
        }
    });

    connect(m_worker, &AIAssistantWorker::signalSkipped, this, [this](quint64 id) {
        if (id == m_requestId)
        {
            Cancel();
        }
    });

    connect(m_worker, &AIAssistantWorker::signalStatusChanged, this, [this](quint64 id, const QString &status) {
        if (id == m_requestId && m_working)
        {
            m_recording = false;
            m_releaseTimer.stop();
            m_overlay->ShowStatus(status, m_transcript);
        }
    });

    connect(m_worker, &AIAssistantWorker::signalTranscribed, this, [this](quint64 id, const QString &text) {
        if (id == m_requestId && m_working)
        {
            m_transcript = text;
            m_overlay->ShowStatus(tr("Thinking"), text);
        }
    });

    connect(m_worker, &AIAssistantWorker::signalCompleted, this,
        [this](quint64 id, const QString &answer, const QStringList &sources) {
            if (id == m_requestId && m_working)
            {
                m_working = false;
                m_overlay->ShowAnswer(answer, sources);
            }
        });

    connect(m_worker, &AIAssistantWorker::signalFailed, this, [this](quint64 id, const QString &error) {
        if (id == m_requestId && m_working)
        {
            Fail(error);
        }
    });
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::PublishInputState()
{
    if (!m_inputStateRequested)
    {
        return;
    }

    // Capture is acknowledged only after the global shortcut is suspended
    const QJsonObject state{
        {"microphones", m_microphones},
        {"shortcutDescription", m_hotkey->GetSequenceDescription()},
        {"shortcutStatus", m_hotkey->GetStatus()},
        {"capturingShortcut", m_capturingShortcut && m_hotkey->IsSuspended()}
    };
    emit signalInputStateChanged(QString::fromUtf8(QJsonDocument(state).toJson(QJsonDocument::Compact)));
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::StartRecording()
{
    // Check credentials against disk and the current time before each operation
    ReloadConfig();
    if (!m_config["enabled"].toBool() || m_capturingShortcut)
    {
        return;
    }

    if (m_recording)
    {
        if (m_releaseTimer.isActive())
        {
            m_releaseTimer.stop();
        }
        return;
    }

    if (m_working)
    {
        return;
    }

    for (const QString &prefix : {QStringLiteral("apiKey"), QStringLiteral("transcriptionApiKey")})
    {
        if (!m_config[prefix + "Env"].toString().isEmpty())
        {
            continue;
        }
        QString error = m_config[prefix + "Error"].toString();
        const qint64 expiresAt = m_config[prefix + "ExpiresAt"].toLongLong();
        if (expiresAt != 0 && expiresAt <= QDateTime::currentSecsSinceEpoch())
        {
            error = prefix == "apiKey" ? tr("AI API key expired. Enter the API key again in Settings.") : tr("Transcript API key expired. Enter the API key again in Settings.");
        }
        if (!error.isEmpty())
        {
            Fail(error);
            return;
        }
    }

    // Validate service settings before starting the microphone process
    if (m_config["transcriptionProtocol"].toString() == "openai" && m_config["transcriptionModel"].toString().trimmed().isEmpty())
    {
        Fail(tr("Enter a transcript model in Settings."));
        return;
    }
    if (m_config["model"].toString().trimmed().isEmpty() || m_config["language"].toString().trimmed().isEmpty())
    {
        Fail(tr("Enter a model and answer language in Settings."));
        return;
    }

    const QString protocol = m_config["protocol"].toString();
    if (protocol != "ollama" && protocol != "openai")
    {
        Fail(tr("Invalid AI Assistant service."));
        return;
    }

    // Start the window and worker under the same request ID
    ++m_requestId;
    m_transcript.clear();
    m_recording = true;
    m_working = true;

    EnsureOverlay();
    m_overlay->ShowStatus(tr("Starting microphone"));

    EnsureWorker();
    m_worker->StartRecording(m_config, m_requestId);
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::StopRecording()
{
    // Allow a short release gap before ending push-to-talk recording
    if (m_recording && !m_releaseTimer.isActive())
    {
        m_releaseTimer.start();
    }
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::FinishRecording()
{
    if (!m_recording)
    {
        return;
    }

    m_recording = false;
    m_releaseTimer.stop();
    m_overlay->ShowStatus(tr("Finishing recording"));
    m_worker->StopRecording();
}

/////////////////////////////////////////////////////////////////////

void AIAssistant::Fail(QString error)
{
    // Remove the configured secret before logging or displaying errors
    const QString key = m_config["apiKey"].toString();
    if (!key.isEmpty())
    {
        error.replace(key, "[redacted]");
    }

    LOG_BE(Urgency::Warning, "AI Assistant operation failed: requestId=%llu error=%s", static_cast<unsigned long long>(m_requestId), error.toUtf8().constData());

    Cancel();
    if (!m_config["showErrors"].toBool())
    {
        return;
    }

    EnsureOverlay();
    m_overlay->ShowError(error);
}

