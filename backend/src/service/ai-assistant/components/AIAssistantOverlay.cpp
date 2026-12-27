/////////////////////////////////////////////////////////
// File: AIAssistantOverlay.cpp
// Date: 2026-12-18
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements desktop AI Assistant overlay
/////////////////////////////////////////////////////////

#include "AIAssistantOverlay.h"
#include "tools/Logger.h"
#include "Defines.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QEnterEvent>
#include <QFontDatabase>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QRegion>
#include <QScreen>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtMath>

#if defined(Q_OS_LINUX)
    #include <LayerShellQt/Window>
#endif

#define COMPONENT "AIAssistantOverlay"

/////////////////////////////////////////////////////////////////////

AIAssistantOverlay::AIAssistantOverlay()
{
    m_position = "top-right";
    m_answer = "";
    m_sources = {};
    m_durationMs = 15000;
    m_width = 480;
    m_height = 600;
    m_charcoal = true;
    m_autoScrollPosition = 0;
    m_autoScrollEnabled = true;
    m_autoScrollCancelled = true;
    m_countdownPending = false;
#if defined(Q_OS_LINUX)
    m_layerWindow = nullptr;
#endif
    m_onDismissed = {};
    m_onClearConversation = {};

    Init();
}

AIAssistantOverlay::~AIAssistantOverlay()
{
    // Destructor
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::Configure(const QString &position, int durationMs, bool webEnabled, int width, int height, const QString &theme, bool autoScroll)
{
    m_position = position;
    m_durationMs = durationMs;
    m_width = width;
    m_height = height;
    m_autoScrollEnabled = autoScroll;
    ApplyTheme(theme != "blue");

    // Draw the search indicator at the screen's device pixel ratio
    const qreal ratio = devicePixelRatioF();
    QPixmap icon(qRound(18 * ratio), qRound(18 * ratio));
    icon.setDevicePixelRatio(ratio);
    icon.fill(Qt::transparent);
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(QColor(webEnabled ? "#8fc3ff" : "#777777"));
    pen.setWidthF(1.3);
    pen.setCapStyle(Qt::RoundCap);
    painter.setPen(pen);
    painter.drawEllipse(QRectF(1.5, 1.5, 15, 15));
    painter.drawEllipse(QRectF(6, 1.5, 6, 15));
    painter.drawLine(QPointF(1.5, 9), QPointF(16.5, 9));
    if (!webEnabled)
    {
        pen.setWidthF(2);
        painter.setPen(pen);
        painter.drawLine(QPointF(2, 16), QPointF(16, 2));
    }

    painter.end();
    m_webStatus->setPixmap(icon);
    m_webStatus->setToolTip(webEnabled ? tr("Web search enabled") : tr("Web search disabled"));

    Position();
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::ShowStatus(const QString &status, const QString &transcript)
{
    m_title->setText(status + QStringLiteral("..."));
    m_body->setPlainText(transcript.isEmpty() ? QString() : transcript);
    m_answer.clear();
    m_sources.clear();
    Show(true);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::ShowAnswer(const QString &answer, const QStringList &sources)
{
    m_title->setText(tr("Lyma"));
    m_answer = answer;

    // Render Markdown without allowing embedded HTML
    m_body->document()->setMarkdown(answer,
        QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub) | QTextDocument::MarkdownNoHTML);

    // Adjust paragraph spacing, code blocks and quotes for the popup width
    QList<QPair<QTextCursor, QTextCharFormat>> textFormats;
    for (QTextBlock block = m_body->document()->begin(); block.isValid(); block = block.next())
    {
        QTextBlockFormat format = block.blockFormat();
        format.setBottomMargin(8);
        if (format.headingLevel() > 0)
        {
            format.setTopMargin(block == m_body->document()->begin() ? 0 : 10);
            format.setBottomMargin(6);
        }
        else if (format.nonBreakableLines())
        {
            format.setBackground(QColor(m_charcoal ? "#1c1c1c" : "#1c1f25"));
            format.setTopMargin(2);
            format.setBottomMargin(2);
        }
        else if (format.leftMargin() > 0 && !block.textList())
        {
            format.setLeftMargin(12);
            format.setBackground(QColor(m_charcoal ? "#303030" : "#2b313b"));
        }

        QTextCursor cursor(block);
        cursor.setBlockFormat(format);

        // Collect heading and link formats before modifying document fragments
        for (auto fragment = block.begin(); !fragment.atEnd(); ++fragment)
        {
            const QTextFragment text = fragment.fragment();
            if (text.isValid() && (format.headingLevel() > 0 || text.charFormat().isAnchor()))
            {
                cursor.setPosition(text.position());
                cursor.setPosition(text.position() + text.length(), QTextCursor::KeepAnchor);
                QTextCharFormat textFormat = text.charFormat();
                if (format.headingLevel() > 0)
                {
                    const int pixels = format.headingLevel() == 1 ? 17 : format.headingLevel() == 2 ? 16 : 15;
                    textFormat.clearProperty(QTextFormat::FontPointSize);
                    textFormat.clearProperty(QTextFormat::FontSizeAdjustment);
                    textFormat.setProperty(QTextFormat::FontPixelSize, pixels);
                }

                if (textFormat.isAnchor())
                {
                    textFormat.setForeground(QColor(m_charcoal ? "#cccccc" : "#9bcaff"));
                    textFormat.setFontUnderline(false);
                }
                textFormats.append(qMakePair(cursor, textFormat));
            }
        }
    }

    for (auto &entry : textFormats)
    {
        entry.first.setCharFormat(entry.second);
    }

    // Give Markdown tables consistent borders and cell spacing
    for (QTextFrame *frame : m_body->document()->rootFrame()->childFrames())
    {
        if (QTextTable *table = qobject_cast<QTextTable *>(frame))
        {
            QTextTableFormat format = table->format();
            format.setBorder(1);
            format.setBorderBrush(QColor(m_charcoal ? "#454545" : "#414651"));
            format.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
            format.setCellPadding(6);
            table->setFormat(format);
        }
    }

    // Build a deduplicated source list using valid HTTP and HTTPS links only
    m_sources.clear();
    QString sourceHtml;
    for (const QString &source : sources)
    {
        const QUrl url(source);
        if (!url.isValid() || url.host().isEmpty() || (url.scheme() != "http" && url.scheme() != "https") || m_sources.contains(source))
        {
            continue;
        }

        m_sources.append(source);
        sourceHtml += QString("<p><a href=\"%1\" title=\"%1\">%2. %3</a></p>").arg(source.toHtmlEscaped(), QString::number(m_sources.size()), url.host().toHtmlEscaped());
    }

    m_sourcesToggle->setText(tr("Sources (%1)").arg(m_sources.size()));
    m_sourcesBody->setHtml(sourceHtml);
    m_sourcesBody->setFixedHeight(qMin(96, 16 + static_cast<int>(m_sources.size()) * 26));
    Show(false);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::ShowError(const QString &error)
{
    m_title->setText(tr("AI Assistant error"));
    m_answer.clear();
    m_sources.clear();
    m_body->setPlainText(error);
    Show(false);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::SetOnDismissed(std::function<void()> callback)
{
    m_onDismissed = std::move(callback);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::SetOnClearConversation(std::function<void()> callback)
{
    m_onClearConversation = std::move(callback);
}

/////////////////////////////////////////////////////////////////////
//////////////////////////// PROTECTED //////////////////////////////
/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::enterEvent(QEnterEvent *event)
{
    // Hovering disables automatic scrolling for the rest of this answer
    StartCountdown();
    if (m_countdown.state() == QAbstractAnimation::Running)
    {
        m_countdown.pause();
    }

    QWidget::enterEvent(event);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::leaveEvent(QEvent *event)
{
    if (isVisible() && m_countdown.state() == QAbstractAnimation::Paused)
    {
        m_countdown.resume();
    }

    QWidget::leaveEvent(event);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::closeEvent(QCloseEvent *event)
{
    m_countdownPending = false;
    StopAutoScroll();
    m_countdown.stop();
    event->accept();

    if (m_onDismissed)
    {
        m_onDismissed();
    }
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::hideEvent(QHideEvent *event)
{
    m_countdownPending = false;
    StopAutoScroll();
    m_countdown.stop();
    QWidget::hideEvent(event);
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::Init()
{
    // Keep the popup above other windows without taking keyboard focus
    setAttribute(Qt::WA_QuitOnClose, false);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus);
    if (QGuiApplication::platformName() == "xcb")
    {
        // Keep the overlay out of window-manager task lists and attention handling
        setWindowFlag(Qt::X11BypassWindowManagerHint);
    }
    setWindowTitle(tr("Lyma"));

#if defined(Q_OS_LINUX)
    if (QGuiApplication::platformName().startsWith("wayland") && qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(':').contains("KDE", Qt::CaseInsensitive))
    {
        // Layer surfaces provide compositor-controlled positioning and stacking
        winId();
        m_layerWindow = LayerShellQt::Window::get(windowHandle());
        m_layerWindow->setScope(QStringLiteral("lymalink-ai-assistant"));
        m_layerWindow->setLayer(LayerShellQt::Window::LayerOverlay);
        m_layerWindow->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        m_layerWindow->setMargins(QMargins(20, 20, 20, 20));
    }
#endif

    // Register the bundled regular and italic fonts
    QFontDatabase::addApplicationFont(":/qt/qml/Lymalink/res/fonts/Inter/Inter-VariableFont_opsz,wght.ttf");
    QFontDatabase::addApplicationFont(":/qt/qml/Lymalink/res/fonts/Inter/Inter-Italic-VariableFont_opsz,wght.ttf");
    QFont defaultFont("Inter");
    defaultFont.setPixelSize(13);
    setFont(defaultFont);

    // Apply opacity to the container so its children fade together
    QWidget *container = new QWidget(this);
    container->setObjectName("AIAssistantContainer");
    m_opacity = new QGraphicsOpacityEffect(container);
    m_opacity->setOpacity(1.0);
    container->setGraphicsEffect(m_opacity);

    // Build the title row and close action
    m_title = new QLabel(container);
    m_webStatus = new QLabel(container);
    m_webStatus->setFixedSize(18, 18);
    QPushButton *close = new QPushButton(QStringLiteral("✕"), container);
    close->setFixedWidth(30);
    connect(close, &QPushButton::clicked, this, &QWidget::close);

    QHBoxLayout *header = new QHBoxLayout();
    header->addWidget(m_title, 1);
    header->addWidget(close);
    QFrame *headerDivider = new QFrame(container);
    headerDivider->setObjectName("AIAssistantDivider");
    headerDivider->setFixedHeight(1);

    // Share the top strip between busy progress and the visibility countdown
    m_progress = new QProgressBar(container);
    m_progress->setRange(0, 0);
    m_progress->setTextVisible(false);
    m_progress->setFixedHeight(3);

    // Keep answer text selectable and handle links explicitly
    m_body = new QTextBrowser(container);
    m_body->setMinimumHeight(1);
    m_body->document()->setDocumentMargin(0);
    m_body->setOpenLinks(false);
    m_body->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);

    // Keep sources collapsed until requested
    m_sourcesToggle = new QToolButton(container);
    m_sourcesToggle->setObjectName("AIAssistantSourcesToggle");
    m_sourcesToggle->setCheckable(true);
    m_sourcesToggle->setArrowType(Qt::RightArrow);
    m_sourcesToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_sourcesToggle->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    m_sourcesToggle->hide();

    m_sourcesBody = new QTextBrowser(container);
    m_sourcesBody->setObjectName("AIAssistantSources");
    m_sourcesBody->setOpenLinks(false);
    m_sourcesBody->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::LinksAccessibleByMouse);
    m_sourcesBody->hide();

    connect(m_sourcesToggle, &QToolButton::toggled, this, [this](bool expanded) {
        m_sourcesToggle->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
        m_sourcesBody->setVisible(expanded && !m_sources.isEmpty());
        if (isVisible())
        {
            ResizeToContent(false);
        }
    });

    // Open only URLs present in the validated source list
    const auto openSource = [this](const QUrl &url) {
        if (url.scheme() != "http" && url.scheme() != "https")
        {
            return;
        }

        for (const QString &source : m_sources)
        {
            if (url == QUrl(source))
            {
                QDesktopServices::openUrl(url);
                break;
            }
        }
    };
    connect(m_body, &QTextBrowser::anchorClicked, this, openSource);
    connect(m_sourcesBody, &QTextBrowser::anchorClicked, this, openSource);

    // Copy the answer with sources, and forward cancellation and clearing actions
    m_copy = new QPushButton(tr("Copy answer"), container);
    connect(m_copy, &QPushButton::clicked, this, [this]() {
        QString text = m_answer;
        if (!m_sources.isEmpty())
        {
            text += "\n\n## Sources";
            for (const QString &source : m_sources)
            {
                text += "\n- <" + source + ">";
            }
        }

        QApplication::clipboard()->setText(text);
    });

    m_cancel = new QPushButton(tr("Cancel"), container);
    connect(m_cancel, &QPushButton::clicked, this, &QWidget::close);

    m_clear = new QPushButton(tr("Clear conversation"), container);
    connect(m_clear, &QPushButton::clicked, this, [this]() {
        if (m_onClearConversation)
        {
            m_onClearConversation();
        }
    });

    QHBoxLayout *actions = new QHBoxLayout();
    actions->addWidget(m_webStatus);
    actions->addStretch();
    actions->addWidget(m_copy);
    actions->addWidget(m_cancel);
    actions->addWidget(m_clear);
    QFrame *footerDivider = new QFrame(container);
    footerDivider->setObjectName("AIAssistantDivider");
    footerDivider->setFixedHeight(1);

    // Assemble the content beneath the edge-to-edge progress strip
    QVBoxLayout *content = new QVBoxLayout();
    content->setContentsMargins(16, 10, 16, 10);
    content->setSpacing(8);
    content->addLayout(header);
    content->addWidget(headerDivider);
    content->addWidget(m_body, 1);
    content->addWidget(m_sourcesToggle);
    content->addWidget(m_sourcesBody);
    content->addWidget(footerDivider);
    content->addLayout(actions);

    QVBoxLayout *frame = new QVBoxLayout(container);
    frame->setContentsMargins(0, 0, 0, 0);
    frame->setSpacing(0);
    frame->addWidget(m_progress);
    frame->addLayout(content);

    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(container);
    ApplyTheme(true);

    // Decrease the bar smoothly and fade the container during the final 300 ms
    m_countdown.setEasingCurve(QEasingCurve::Linear);
    connect(&m_countdown, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_progress->setValue(value.toInt());
        const int fadeMs = qMin(300, m_countdown.duration());
        m_opacity->setOpacity(qMin(1.0, value.toReal() / fadeMs));
    });

    connect(&m_countdown, &QVariantAnimation::finished, this, [this]() {
        LOG_BE(Urgency::Debug, "Overlay visibility expired: durationMs=%d", m_durationMs);
        this->close();
    });

    // Give readers few seconds before scrolling an overflowing answer
    m_autoScrollDelay.setSingleShot(true);
    m_autoScrollDelay.setInterval(4000);
    m_autoScrollDelay.setTimerType(Qt::PreciseTimer);
    connect(&m_autoScrollDelay, &QTimer::timeout, this, [this]() {
        QScrollBar *scroll = m_body->verticalScrollBar();
        if (m_autoScrollCancelled || !isVisible() || underMouse() || scroll->value() >= scroll->maximum())
        {
            StartCountdown();
            return;
        }

        m_autoScrollPosition = scroll->value();
        m_autoScrollElapsed.start();
        m_autoScrollTimer.start();
    });

    // Use elapsed time to maintain 15 pixels per second between timer updates
    m_autoScrollTimer.setInterval(50);
    m_autoScrollTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_autoScrollTimer, &QTimer::timeout, this, [this]() {
        if (m_autoScrollCancelled || !isVisible() || underMouse())
        {
            StartCountdown();
            return;
        }

        QScrollBar *scroll = m_body->verticalScrollBar();
        m_autoScrollPosition += 15.0 * m_autoScrollElapsed.restart() / 1000.0;
        scroll->setValue(qFloor(qMin(m_autoScrollPosition, qreal(scroll->maximum()))));
        if (scroll->value() >= scroll->maximum())
        {
            StartCountdown();
        }
    });
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::Position()
{
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen)
    {
        return;
    }

#if defined(Q_OS_LINUX)
    if (m_layerWindow)
    {
        LayerShellQt::Window::Anchors anchors = m_position.startsWith("top") ? LayerShellQt::Window::AnchorTop : LayerShellQt::Window::AnchorBottom;
        if (m_position.endsWith("left"))
        {
            anchors |= LayerShellQt::Window::AnchorLeft;
        }
        else if (m_position.endsWith("right"))
        {
            anchors |= LayerShellQt::Window::AnchorRight;
        }

        // Let the compositor position the popup in the output's logical space
        m_layerWindow->setScreen(screen);
        m_layerWindow->setAnchors(anchors);
        return;
    }
#endif

    const QRect geometry = screen->availableGeometry();
    int x = geometry.center().x() - width() / 2;

    if (m_position.endsWith("left"))
    {
        x = geometry.left() + 20;
    }
    else if (m_position.endsWith("right"))
    {
        x = geometry.right() - width() - 19;
    }

    const int y = m_position.startsWith("top") ? geometry.top() + 20 : geometry.bottom() - height() - 19;
    move(x, y);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::ApplyTheme(bool charcoal)
{
    m_charcoal = charcoal;
    findChild<QWidget *>(QStringLiteral("AIAssistantContainer"))->setStyleSheet(QString(
        "QWidget { font-family: 'Inter'; }"
        "QWidget#AIAssistantContainer { background-color: %1; border: 1px solid %2; border-radius: 8px; }"
        "QLabel { color: #f2f3f5; font-size: 14px; font-weight: 600; }"
        "QTextBrowser { color: #e0e3e9; background: transparent; border: none; padding-right: 8px; font-size: 14px; selection-background-color: %5; }"
        "QTextBrowser#AIAssistantSources { background: %3; border: 1px solid %4; border-radius: 6px; padding: 4px 12px 4px 4px; font-size: 12px; }"
        "QPushButton, QToolButton { color: #bfc6d1; background: transparent; border: none; border-radius: 6px; padding: 6px 8px; font-size: 12px; }"
        "QPushButton:hover, QToolButton:hover { color: #ffffff; background-color: %6; }"
        "QToolButton#AIAssistantSourcesToggle { color: %7; padding: 4px 6px; }"
        "QFrame#AIAssistantDivider { background: %4; border: none; }"
        "QScrollBar:vertical { background: transparent; width: 6px; margin: 2px 0; }"
        "QScrollBar:horizontal { background: transparent; height: 6px; margin: 0 2px; }"
        "QScrollBar::handle { background: rgba(150, 150, 150, 90); border-radius: 3px; }"
        "QScrollBar::handle:hover { background: rgba(180, 180, 180, 170); }"
        "QScrollBar::handle:vertical { min-height: 24px; }"
        "QScrollBar::handle:horizontal { min-width: 24px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }"
        "QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }"
        "QProgressBar { border: none; background: %4; height: 3px; }"
        "QProgressBar::chunk { background: #8fc3ff; }")
        .arg(charcoal ? "rgba(28, 28, 28, 225)" : "rgba(34, 37, 43, 250)",
             charcoal ? "#454545" : "#414651",
             charcoal ? "#1c1c1c" : "#1c1f25",
             charcoal ? "#383838" : "#343a44",
             charcoal ? "#505050" : "#385676",
             charcoal ? "#3a3a3a" : "#353c47",
             charcoal ? "#cccccc" : "#9bcaff"));

    m_sourcesBody->document()->setDefaultStyleSheet(QString("a { color: %1; text-decoration: none; } p { margin: 0 0 6px 0; }").arg(charcoal ? "#cccccc" : "#9bcaff"));
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::ResizeToContent(bool busy)
{
    // Preserve scroll position when source expansion changes the popup height
    const int verticalScroll = m_body->verticalScrollBar()->value();
    const int horizontalScroll = m_body->horizontalScrollBar()->value();

    // Clamp the configured size to the screen's available area
    QSize popupSize(m_width, m_height);
    if (QScreen *screen = QGuiApplication::primaryScreen())
    {
        const QSize available = (screen->availableGeometry().size() - QSize(40, 40)).expandedTo(QSize(1, 1));
        popupSize = popupSize.boundedTo(available);
    }

    // Refresh cached sizes after switching between compact and completed views
    for (QLayout *childLayout : findChildren<QLayout *>())
    {
        childLayout->invalidate();
    }
    layout()->activate();
    m_body->parentWidget()->layout()->activate();

    int height = 80;
    if (!m_body->isHidden())
    {
        QTextFrameFormat format = m_body->document()->rootFrame()->frameFormat();
        format.setRightMargin(12);
        m_body->document()->rootFrame()->setFrameFormat(format);

        // Reserve margins, text padding and scrollbar width before measuring wrapped text
        m_body->document()->setTextWidth(qMax(1, popupSize.width() - 32 - 8 - 6));
        height = layout()->sizeHint().height() - m_body->sizeHint().height() + qCeil(m_body->document()->size().height()) + 2 * m_body->frameWidth();
        if (!busy && m_body->document()->size().width() > m_body->document()->textWidth())
        {
            height += m_body->horizontalScrollBar()->sizeHint().height();
        }
    }

    // Keep busy states compact and cap results at the configured height
    popupSize.setHeight(qMin(popupSize.height(), busy ? qBound(80, height, 220) : qMax(80, height)));
    setFixedSize(popupSize);

    // Clip the top strip to the popup's rounded corners at its current width
    QPainterPath progressClip;
    progressClip.addRoundedRect(QRectF(0, 0, width(), 16), 8, 8);
    m_progress->setMask(QRegion(progressClip.toFillPolygon().toPolygon()));
    Position();

    m_body->verticalScrollBar()->setValue(verticalScroll);
    m_body->horizontalScrollBar()->setValue(horizontalScroll);
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::Show(bool busy)
{
    m_countdownPending = false;
    StopAutoScroll();
    m_autoScrollCancelled = busy || m_answer.isEmpty() || !m_autoScrollEnabled;

    // Reset any previous fade before switching between busy and result views
    m_countdown.stop();
    m_opacity->setOpacity(1.0);

    const bool showBody = !busy || !m_body->toPlainText().isEmpty();
    const int duration = qMax(1, m_durationMs);
    m_progress->setRange(0, busy ? 0 : duration);
    m_progress->setValue(busy ? 0 : duration);

    // Collapse sources and reset scrolling for each newly displayed view
    m_sourcesToggle->setChecked(false);
    m_sourcesToggle->setVisible(!busy && !m_sources.isEmpty());
    m_sourcesBody->hide();
    if (busy || m_sources.isEmpty())
    {
        m_sourcesBody->clear();
    }

    m_body->verticalScrollBar()->setValue(0);
    m_body->horizontalScrollBar()->setValue(0);
    m_sourcesBody->verticalScrollBar()->setValue(0);

    m_body->setVisible(showBody);
    for (QFrame *divider : findChildren<QFrame *>(QStringLiteral("AIAssistantDivider")))
    {
        divider->setVisible(showBody);
    }

    m_copy->setVisible(!busy && !m_answer.isEmpty());
    m_cancel->setVisible(busy);
    m_clear->setVisible(!busy && !m_answer.isEmpty());

    ResizeToContent(busy);
    show();

    // Let long answers finish scrolling before starting their visibility countdown
    m_countdownPending = !busy;
    if (underMouse())
    {
        StopAutoScroll();
    }

    if (!m_autoScrollCancelled && m_body->verticalScrollBar()->maximum() > 0)
    {
        m_autoScrollDelay.start();
    }
    else
    {
        StartCountdown();
    }
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::StopAutoScroll()
{
    m_autoScrollCancelled = true;
    m_autoScrollDelay.stop();
    m_autoScrollTimer.stop();
}

/////////////////////////////////////////////////////////////////////

void AIAssistantOverlay::StartCountdown()
{
    StopAutoScroll();
    if (!m_countdownPending || !isVisible())
    {
        return;
    }

    m_countdownPending = false;
    const int duration = qMax(1, m_durationMs);
    m_countdown.setDuration(duration);
    m_countdown.setStartValue(duration);
    m_countdown.setEndValue(0);
    m_countdown.start();

    if (underMouse())
    {
        m_countdown.pause();
    }

    LOG_BE(Urgency::Debug, "Overlay visibility countdown: durationMs=%d paused=%s", m_durationMs, underMouse() ? "true" : "false");
}
