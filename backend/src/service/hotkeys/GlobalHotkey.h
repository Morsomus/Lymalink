/////////////////////////////////////////////////////////
// File: GlobalHotkey.h
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares shared global shortcut interface
/////////////////////////////////////////////////////////

#pragma once

#include <QObject>
#include <QKeySequence>
#include <memory>

/////////////////////////////////////////////////////////////////////

class GlobalHotkey : public QObject
{
    Q_OBJECT

public:
    explicit GlobalHotkey(QObject* parent = nullptr);
    ~GlobalHotkey();

    static std::unique_ptr<GlobalHotkey> Create();
    virtual void Configure(bool enabled, const QString& sequence);
    QString GetStatus() const;
    QString GetSequenceDescription() const;
    bool IsSuspended() const;
    static bool IsValidSequence(const QString& sequence);

signals:
    void signalPressed();
    void signalReleased();
    void signalStatusChanged();
    void signalFailed(QString error);

protected:
    bool m_down;
    
    void SetSequenceDescription(const QString& description);
    void SetSuspended(bool suspended);
    void SetStatus(const QString& status);
    void SetError(const QString& error);
    
private:
    QString m_status;
    QString m_sequenceDescription;
    bool m_suspended;
};
