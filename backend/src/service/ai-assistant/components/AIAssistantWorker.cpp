/////////////////////////////////////////////////////////
// File: AIAssistantWorker.cpp
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements transcription and AI Assistant API process worker
/////////////////////////////////////////////////////////

#include "AIAssistantWorker.h"
#include "tools/Logger.h"
#include "Defines.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QTimer>
#ifdef Q_OS_WIN
    #include <windows.h>
#endif

#define COMPONENT "AIAssistantWorker"

/////////////////////////////////////////////////////////////////////

AIAssistantWorker::AIAssistantWorker(QObject* parent) :
    QObject(parent)
{
    m_process = nullptr;
    m_deviceProcess = nullptr;
    m_deviceOutput = "";
    m_output = "";
    m_processError = "";
    m_state = {};
    m_apiKeys = {};
    m_busy = false;
    m_stopRequested = false;
    m_generation = 0;
    m_requestId = 0;

    m_recordingTimeout.setSingleShot(true);
    connect(&m_recordingTimeout, &QTimer::timeout, this, [this]() {
        Fail(tr("AI Assistant microphone did not respond."));
    });
}

AIAssistantWorker::~AIAssistantWorker()
{
    Cancel();

    // Reap child processes that still await deferred deletion
    for (auto* process : findChildren<QProcess*>())
    {
        if (process->state() != QProcess::NotRunning)
        {
            process->kill();
            process->waitForFinished(1000);
        }
    }
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::StartRecording(QVariantMap config, quint64 requestId)
{
    // Preserve conversation state before canceling the previous process
    QJsonObject request{
        {"config", QJsonObject::fromVariantMap(config)}, {"state", m_state}
    };

    Cancel();

    // Resolve both AI and Transcription creds for redaction of subsequent process errors
    m_requestId = requestId;
    for (const QString &prefix : {QStringLiteral("apiKey"), QStringLiteral("transcriptionApiKey")})
    {
        const QString environment = config[prefix + "Env"].toString();
        const QString key = environment.isEmpty() ? config[prefix].toString() : qEnvironmentVariable(environment.toUtf8().constData());
        if (!key.isEmpty())
        {
            m_apiKeys.append(key);
        }
    }
    if (m_apiKeys.size() == 2 && m_apiKeys[0].size() < m_apiKeys[1].size())
    {
        m_apiKeys.swapItemsAt(0, 1);
    }
    m_busy = true;

    const QString helper = FindHelper();
    if (helper.isEmpty())
    {
        Fail(tr("AI Assistant module is missing. Build or install ai-assistant-api to use voice assistance."));
        return;
    }

    request["requestId"] = static_cast<qint64>(requestId);
    const QByteArray data = QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n';

    // Keep the worker asynchronous and suppress the Windows console window
    auto* process = new QProcess(this);
#ifdef Q_OS_WIN
    process->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* arguments) {
        arguments->flags |= CREATE_NO_WINDOW;
    });
#endif
    m_process = process;
    m_recordingTimeout.start(20000);
    EstablishConnections(process, false, data);

    process->setProgram(helper);
    process->start();
}

/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::StopRecording()
{
    // Remember release even if the process has not reached Running yet
    m_stopRequested = true;
    if (!m_busy || !m_process || m_process->state() != QProcess::Running)
    {
        return;
    }

    const QByteArray command = QJsonDocument(QJsonObject{
        {"type", "stop"}, {"requestId", static_cast<qint64>(m_requestId)}
    }).toJson(QJsonDocument::Compact) + '\n';

    if (m_process->write(command) != command.size())
    {
        Fail(tr("Could not stop AI Assistant recording."));
        return;
    }

    m_recordingTimeout.start(20000);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::RefreshMicrophones()
{
    // Avoid competing discovery and recording processes
    if (m_deviceProcess || m_busy)
    {
        return;
    }

    const QString helper = FindHelper();
    if (helper.isEmpty())
    {
        emit signalMicrophonesChanged({});
        return;
    }

    auto* process = new QProcess(this);
#ifdef Q_OS_WIN
    process->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* arguments) {
        arguments->flags |= CREATE_NO_WINDOW;
    });
#endif
    m_deviceProcess = process;
    m_deviceOutput.clear();
    EstablishConnections(process, true);

    process->start(helper, {QStringLiteral("--list-microphones")});
    process->closeWriteChannel();
}

/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::Cancel()
{
    // Invalidate queued callbacks before terminating either helper process
    ++m_generation;
    m_busy = false;
    m_stopRequested = false;
    m_recordingTimeout.stop();

    const auto stopProcess = [this](QProcess*& active) {
        if (!active)
        {
            return;
        }

        auto* process = active;
        active = nullptr;
        disconnect(process, nullptr, this, nullptr);
        if (process->state() == QProcess::NotRunning)
        {
            process->deleteLater();
        }
        else
        {
            connect(process, &QProcess::finished, process, &QObject::deleteLater);
            process->kill();
        }
    };

    stopProcess(m_process);
    stopProcess(m_deviceProcess);

    // Keep conversation state, but discard transient output and credentials
    m_deviceOutput.clear();
    m_output.clear();
    m_processError.clear();
    m_apiKeys.clear();
}

/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::ClearConversation()
{
    Cancel();
    m_state = {};
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::EstablishConnections(QProcess* process, bool microphoneDiscovery, const QByteArray& data)
{
    if (microphoneDiscovery)
    {
        // Bound discovery output and discard diagnostics from the JSON channel
        connect(process, &QProcess::readyReadStandardOutput, this, [this, process]() {
            m_deviceOutput += process->readAllStandardOutput();
            if (m_deviceOutput.size() > 1024 * 1024)
            {
                process->kill();
            }
        });

        connect(process, &QProcess::readyReadStandardError, process, [process]() {
            process->readAllStandardError();
        });

        connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart)
            {
                LOG_BE(Urgency::Warning, "Could not start AI Assistant microphone discovery: %s", process->errorString().toUtf8().constData());
                m_deviceProcess = nullptr;
                emit signalMicrophonesChanged({});
                process->deleteLater();
            }
        });

        // Publish devices only after a successful, valid discovery response.
        connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus exitStatus) {
            m_deviceOutput += process->readAllStandardOutput();
            const QJsonDocument document = QJsonDocument::fromJson(m_deviceOutput);
            const QJsonObject result = document.object();
            const bool valid = exitStatus == QProcess::NormalExit && code == 0
                && result["microphones"].isArray();

            if (!valid)
            {
                LOG_BE(Urgency::Warning, "AI Assistant microphone discovery failed: %s", result["error"].toString().toUtf8().constData());
            }

            m_deviceProcess = nullptr;
            emit signalMicrophonesChanged(valid ? result["microphones"].toArray() : QJsonArray{});
            process->deleteLater();
        });

        // A stalled device query must not block later discovery attempts forever
        QTimer::singleShot(10000, process, [process]() {
            if (process->state() != QProcess::NotRunning)
            {
                process->kill();
            }
        });

        return;
    }

    const quint64 generation = m_generation;

    // Ignore callbacks from canceled processes and send input once started
    connect(process, &QProcess::started, this, [this, process, generation, data]() {
        if (generation != m_generation || !m_busy)
        {
            return;
        }

        LOG_BE(Urgency::Debug, "AI Assistant started: requestId=%llu helper=%s", static_cast<unsigned long long>(m_requestId), process->program().toUtf8().constData());
        if (process->write(data) != data.size())
        {
            Fail(tr("Could not send request to AI Assistant: %1").arg(process->errorString()));
            return;
        }

        // Key release may have arrived while the process was starting
        if (m_stopRequested)
        {
            StopRecording();
        }
    });

    // Read protocol events separately from bounded diagnostic output
    connect(process, &QProcess::readyReadStandardOutput, this, [this, process, generation]() {
        if (generation == m_generation && m_busy)
        {
            ReadEvents(process);
        }
    });

    connect(process, &QProcess::readyReadStandardError, this, [this, process, generation]() {
        const QByteArray data = process->readAllStandardError();
        if (generation == m_generation && m_busy)
        {
            m_processError = (m_processError + data).right(64 * 1024);
        }
    });

    // Distinguish startup failures from exits without a terminal event
    connect(process, &QProcess::errorOccurred, this, [this, process, generation](QProcess::ProcessError error) {
        if (generation == m_generation && m_busy && error == QProcess::FailedToStart)
        {
            Fail(tr("Could not start AI Assistant (%1): %2").arg(process->program(), process->errorString()));
        }
    });

    connect(process, &QProcess::finished, this, [this, process, generation](int code, QProcess::ExitStatus) {
        if (generation == m_generation && m_busy)
        {
            ReadEvents(process);

            if (generation == m_generation && m_busy)
            {
                m_processError += process->readAllStandardError();
                Fail(tr("AI Assistant exited without an answer (exit code %1): %2")
                    .arg(code).arg(Redact(QString::fromUtf8(m_processError))));
            }
        }

        if (m_process == process)
        {
            m_process = nullptr;
        }
        process->deleteLater();
    });
}

/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::ReadEvents(QProcess* process)
{
    // Buffer partial lines while enforcing the protocol output limit
    m_output += process->readAllStandardOutput();
    if (m_output.size() > 16 * 1024 * 1024)
    {
        Fail(tr("AI Assistant output exceeds the protocol size limit."));
        return;
    }

    // Each complete line contains one JSON event for the active request
    qsizetype newline;
    while (m_busy && (newline = m_output.indexOf('\n')) >= 0)
    {
        const QByteArray line = m_output.left(newline);
        m_output.remove(0, newline + 1);

        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(line, &error);
        if (error.error != QJsonParseError::NoError || !document.isObject())
        {
            Fail(tr("Invalid AI Assistant event: %1").arg(error.errorString()));
            return;
        }

        HandleEvent(document.object());
    }
}

/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::HandleEvent(const QJsonObject& event)
{
    // Reject events that do not belong to the controller's current request
    if (event["requestId"].toInteger(-1) != static_cast<qint64>(m_requestId))
    {
        Fail(tr("AI Assistant returned an unexpected request ID."));
        return;
    }

    const QString type = event["type"].toString();
    if (type == "recording")
    {
        m_recordingTimeout.start(m_stopRequested ? 20000 : 65000);
        emit signalRecordingStarted(m_requestId);
    }
    else if (type == "skipped")
    {
        LOG_BE(Urgency::Debug, "AI Assistant recording skipped: requestId=%llu", static_cast<unsigned long long>(m_requestId));
        m_busy = false;
        m_recordingTimeout.stop();
        emit signalSkipped(m_requestId);
    }
    else if (type == "status")
    {
        const QString status = event["status"].toString();
        if (status == "Transcribing")
        {
            m_recordingTimeout.stop();
        }

        // Translate known progress labels while retaining unknown statuses
        const QMap<QString, QString> labels{
            {"Transcribing", tr("Transcribing")}, {"Thinking", tr("Thinking")}, {"Searching", tr("Searching")},
            {"Reading", tr("Reading")}, {"Forming answer", tr("Forming answer")}
        };
        emit signalStatusChanged(m_requestId, labels.value(status, status));
    }
    else if (type == "transcript")
    {
        emit signalTranscribed(m_requestId, event["text"].toString());
    }
    else if (type == "error")
    {
        Fail(tr("AI Assistant: %1").arg(event["error"].toString()));
    }
    else if (type == "completed")
    {
        // Validate the terminal response before retaining conversation state
        const QString answer = event["answer"].toString();
        if (answer.trimmed().isEmpty() || !event["state"].isObject() || !event["sources"].isArray())
        {
            Fail(tr("AI Assistant returned an invalid completion."));
            return;
        }

        m_state = event["state"].toObject();
        QStringList sources;
        for (const QJsonValue& source : event["sources"].toArray())
        {
            sources.append(source.toString());
        }

        m_busy = false;
        m_recordingTimeout.stop();
        LOG_BE(Urgency::Debug, "AI processing completed: requestId=%llu characters=%lld", static_cast<unsigned long long>(m_requestId), static_cast<long long>(answer.size()));
        emit signalCompleted(m_requestId, answer, sources);
    }
    else
    {
        Fail(tr("Unknown AI Assistant event: %1").arg(type));
    }
}

/////////////////////////////////////////////////////////////////////

void AIAssistantWorker::Fail(const QString& error)
{
    // Preserve the request ID and redacted message before clearing process state
    const quint64 requestId = m_requestId;
    const QString message = Redact(error);
    LOG_BE(Urgency::Warning, "AI Assistant operation failed: requestId=%llu error=%s", static_cast<unsigned long long>(requestId), message.toUtf8().constData());

    Cancel();
    emit signalFailed(requestId, message);
}

/////////////////////////////////////////////////////////////////////

QString AIAssistantWorker::Redact(QString text) const
{
    for (const QString &key : m_apiKeys)
    {
        text.replace(key, "[redacted]");
    }
    return text;
}

/////////////////////////////////////////////////////////////////////

QString AIAssistantWorker::FindHelper()
{
    // Resolve development and installed bundles relative to the daemon
    const QDir directory(QCoreApplication::applicationDirPath());
#ifdef Q_OS_WIN
    const QString name = "lymalink-ai-assistant.exe";
    const QString developmentRoot = "../../../../../ai-assistant-api/build/windows/";
#else
    const QString name = "lymalink-ai-assistant";
    const QString developmentRoot = "../../../../ai-assistant-api/build/";
#endif

#ifdef BACKEND_DEBUG
    const QString mode = "debug";
#else
    const QString mode = "release";
#endif

    const QString developmentBundle = developmentRoot + mode + "/bin/ai-assistant/";
    for (const QString& path : {directory.filePath(developmentBundle + name), directory.filePath("ai-assistant/" + name), directory.filePath("../lib/lymalink/ai-assistant/" + name)})
    {
        const QFileInfo file(path);
        if (file.isFile() && file.isExecutable())
        {
            return file.absoluteFilePath();
        }
    }

    return {};
}
