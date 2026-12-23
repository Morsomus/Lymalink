/////////////////////////////////////////////////////////
// File: AIAssistantOverlay.h
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares desktop AI Assistant overlay
/////////////////////////////////////////////////////////

#pragma once

#include <QElapsedTimer>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>
#include <functional>

class QGraphicsOpacityEffect;
class QLabel;
class QProgressBar;
class QPushButton;
class QTextBrowser;
class QToolButton;

#if defined(Q_OS_LINUX)
namespace LayerShellQt
{
class Window;
}
#endif

class AIAssistantOverlay : public QWidget
{
public:
    AIAssistantOverlay();
    ~AIAssistantOverlay();

    void Configure(const QString &position, int durationMs, bool webEnabled, int width, int height, const QString &theme, bool autoScroll);
    void ShowStatus(const QString &status, const QString &transcript = {});
    void ShowAnswer(const QString &answer, const QStringList &sources);
    void ShowError(const QString &error);
    void SetOnDismissed(std::function<void()> callback);
    void SetOnClearConversation(std::function<void()> callback);

protected:
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QLabel *m_title;
    QLabel *m_webStatus;
    QProgressBar *m_progress;
    QTextBrowser *m_body;
    QToolButton *m_sourcesToggle;
    QTextBrowser *m_sourcesBody;
    QPushButton *m_copy;
    QPushButton *m_cancel;
    QPushButton *m_clear;
    QGraphicsOpacityEffect *m_opacity;
#if defined(Q_OS_LINUX)
    LayerShellQt::Window *m_layerWindow;
#endif
    QVariantAnimation m_countdown;
    QTimer m_autoScrollDelay;
    QTimer m_autoScrollTimer;
    QElapsedTimer m_autoScrollElapsed;
    qreal m_autoScrollPosition;
    bool m_autoScrollEnabled;
    bool m_autoScrollCancelled;
    bool m_countdownPending;
    QString m_position;
    QString m_answer;
    QStringList m_sources;
    int m_durationMs;
    int m_width;
    int m_height;
    bool m_charcoal;
    std::function<void()> m_onDismissed;
    std::function<void()> m_onClearConversation;

    void Init();
    void Position();
    void ApplyTheme(bool charcoal);
    void ResizeToContent(bool busy);
    void Show(bool busy);
    void StopAutoScroll();
    void StartCountdown();
};
