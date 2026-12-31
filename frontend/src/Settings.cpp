/////////////////////////////////////////////////////////
// File: Settings.cpp
// Date: 2026-05-14
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares Settings
/////////////////////////////////////////////////////////

#include "Settings.h"
#include "database/DatabaseUtils.h"
#include "tools/Encryption.h"
#include "tools/Utils.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTimer>
#include <QKeySequence>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QWindow>

/////////////////////////////////////////////////////////////////////

Settings::Settings(QObject *parent) : QObject(parent),
    m_settings(QSettings::IniFormat, QSettings::UserScope, ORGANIZATION, APPLICATION)
{
    m_windowSizeXDefault = 1600;
    m_windowSizeYDefault = 1000;
    SetDefaults();

    if (!QFileInfo::exists(m_settings.fileName()))
    {
        SaveConfig();
    }
    else
    {
        LoadConfig();
    }
}

Settings::~Settings()
{
    // Destructor
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void Settings::TrackWindowSizeSetting(QQmlApplicationEngine *engine)
{
    // Window size tracking
    const QList<QObject*> rootObjects = engine->rootObjects();
    if (!rootObjects.isEmpty()) {
        QWindow *window = qobject_cast<QWindow *>(rootObjects.first());

        if (window != nullptr) {
            QTimer *resizeTimer = new QTimer(window);
            resizeTimer->setSingleShot(true);
            resizeTimer->setInterval(1000);

            QObject::connect(window, &QWindow::widthChanged, resizeTimer, qOverload<>(&QTimer::start));
            QObject::connect(window, &QWindow::heightChanged, resizeTimer, qOverload<>(&QTimer::start));
            QObject::connect(resizeTimer, &QTimer::timeout, window, [this, window]() {
                qDebug() << "Window Size:" << window->width() << window->height();
                SaveValue(WindowSizeX, window->width(), false);
                SaveValue(WindowSizeY, window->height());
            });
        }
    }
}

/////////////////////////////////////////////////////////////////////

void Settings::SetTempEncryptionKey(const QString &encryptionKey)
{
    m_tempEncryptionKey = encryptionKey;
}

/////////////////////////////////////////////////////////////////////

QString Settings::GetSteamWebApiKeyPlain() const
{
    if (m_tempEncryptionKey.isEmpty())
    {
        return "";
    }

    const QString encryptedWebApiKey = m_settings.value(QString("%1/WebApiKey").arg(GROUP_STEAM_WEB_API)).toString();
    if (encryptedWebApiKey.isEmpty())
    {
        return "";
    }

    Encryption encryption;
    return encryption.Decrypt(encryptedWebApiKey, m_tempEncryptionKey);
}

/////////////////////////////////////////////////////////////////////

QString Settings::GetSteamImportAutoSyncWebApiKeyPlain()
{
    if (!m_steamImportAutoSyncEnabled)
    {
        return "";
    }

    if (m_steamImportAutoSyncExpiresAt <= QDateTime::currentSecsSinceEpoch())
    {
        m_settings.beginGroup(GROUP_STEAM_WEB_API);
        m_settings.setValue("ImportAutoSyncWebApiKey", "");
        m_settings.endGroup();
        m_settings.sync();
        emit signalConfigChanged();
        return "";
    }

    const QString encryptedWebApiKey = m_settings.value(QString("%1/ImportAutoSyncWebApiKey").arg(GROUP_STEAM_WEB_API)).toString();
    if (encryptedWebApiKey.isEmpty())
    {
        return "";
    }

    const QString encryptionKey = SteamImportAutoSyncEncryptionKey();
    if (encryptionKey.isEmpty())
    {
        qWarning() << "Settings::GetSteamImportAutoSyncWebApiKeyPlain() - automatic sync encryption key unavailable";
        return "";
    }

    Encryption encryption;
    return encryption.Decrypt(encryptedWebApiKey, encryptionKey);
}

/////////////////////////////////////////////////////////////////////

bool Settings::SetSteamImportAutoSyncLastSyncedAt(qint64 syncedAt)
{
    if (syncedAt <= 0)
    {
        qWarning() << "Settings::SetSteamImportAutoSyncLastSyncedAt - invalid timestamp";
        return false;
    }

    m_steamImportAutoSyncLastSyncedAt = syncedAt;

    emit signalConfigChanged();
    return true;
}

/////////////////////////////////////////////////////////////////////

bool Settings::ResetDefaults()
{
    qInfo() << "Settings::ResetDefaults - Resetting configuration to defaults...";

    // Preserve some saved settings to prevent potentially unwanted changes
    const QString welcomeHelpText = m_welcomeHelpText;
    const QString targetDetailsHelpText = m_targetDetailsHelpText;
    const QString latestShownReleaseTag = m_latestShownReleaseTag;
    const qint64 latestReleaseCheckAt = m_latestReleaseCheckAt;
    const qint64 latestReleaseCheckBlockedUntil = m_latestReleaseCheckBlockedUntil;
    const QString databaseCustomPath = m_databaseCustomPath;

    SetDefaults();

    m_welcomeHelpText = welcomeHelpText;
    m_targetDetailsHelpText = targetDetailsHelpText;
    m_latestShownReleaseTag = latestShownReleaseTag;
    m_latestReleaseCheckAt = latestReleaseCheckAt;
    m_latestReleaseCheckBlockedUntil = latestReleaseCheckBlockedUntil;
    m_databaseCustomPath = databaseCustomPath;
    m_settings.clear();

    const bool saved = SaveConfig();
    if (saved)
    {
        emit signalDefaultsReset();
    }

    return saved;
}

/////////////////////////////////////////////////////////////////////

bool Settings::SaveConfig()
{
    qInfo() << "Settings::SaveConfig - Saving configuration...";

    SavePlainValues();

    m_settings.sync();

    const bool saved = (m_settings.status() == QSettings::NoError);
    if (saved)
    {
        emit signalConfigChanged();
    }

    return saved;
}

/////////////////////////////////////////////////////////////////////

bool Settings::LoadConfig()
{
    qDebug() << "Settings::LoadConfig - Loading configuration from: " << m_settings.fileName();

    m_settings.beginGroup(GROUP_APPLICATION);
    const QString savedVersion = m_settings.value("CurrentVersion").toString();
    m_currentVersion = QStringLiteral(LYMALINK_VERSION);
    m_automaticUpdateChecksEnabled = m_settings.value("AutomaticUpdateChecksEnabled", m_automaticUpdateChecksEnabled).toBool();
    m_latestShownReleaseTag = m_settings.value("LatestShownReleaseTag", m_latestShownReleaseTag).toString();
    m_latestReleaseCheckAt = m_settings.value("LatestReleaseCheckAt", m_latestReleaseCheckAt).toLongLong();
    m_latestReleaseCheckBlockedUntil = m_settings.value("LatestReleaseCheckBlockedUntil", m_latestReleaseCheckBlockedUntil).toLongLong();
    m_settings.setValue("CurrentVersion", m_currentVersion);
    m_settings.endGroup();
    if (savedVersion != m_currentVersion)
    {
        qInfo() << "Settings::LoadConfig - Application version changed:" << savedVersion << "->" << m_currentVersion;
    }

    m_settings.beginGroup(GROUP_APPEARANCE);
    m_theme = NormalizeTheme(m_settings.value("Theme", m_theme).toString());
    m_showLymalinkLogo = m_settings.value("ShowLymalinkLogo", m_showLymalinkLogo).toBool();
    m_language = m_settings.value("Language", m_language).toString();
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_INTERFACE);
    m_closeToTray = m_settings.value("CloseToTray", m_closeToTray).toBool();
    m_closeToTrayToast = m_settings.value("CloseToTrayToast", m_closeToTrayToast).toBool();
    m_showCollapseButton = m_settings.value("ShowCollapseButton", m_showCollapseButton).toBool();
    m_showTooltips = m_settings.value("ShowTooltips", m_showTooltips).toBool();
    m_enableCollapseBorderButton = m_settings.value("EnableCollapseBorderButton", m_enableCollapseBorderButton).toBool();
    m_sidebarCollapsed = m_settings.value("SidebarCollapsed", m_sidebarCollapsed).toBool();
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_DISPLAY);
    m_globalColorStyle = m_settings.value("GlobalColorStyle", m_globalColorStyle).toInt();
    m_progressFrameColorStyle = m_settings.value("ProgressFrameColorStyle", m_progressFrameColorStyle).toInt();
    m_progressBarColorStyle = m_settings.value("ProgressBarColorStyle", m_progressBarColorStyle).toInt();
    m_targetTypeBadgeColorStyle = m_settings.value("TargetTypeBadgeColorStyle", m_targetTypeBadgeColorStyle).toInt();
    m_showInstallationStatusBadge = m_settings.value("ShowInstallationStatusBadge", m_showInstallationStatusBadge).toBool();
    m_showTotalAchievementsBadge = m_settings.value("ShowTotalAchievementsBadge", m_showTotalAchievementsBadge).toBool();
    m_enableProgressFrameCompletionAnimation = m_settings.value("EnableProgressFrameCompletionAnimation", m_enableProgressFrameCompletionAnimation).toBool();
    m_enableDynamicAchievementRows = m_settings.value("EnableDynamicAchievementRows", m_enableDynamicAchievementRows).toBool();
    m_windowSizeX = m_settings.value("WindowSizeX", m_windowSizeX).toUInt();
    m_windowSizeY = m_settings.value("WindowSizeY", m_windowSizeY).toUInt();
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_STEAM_WEB_API);
    m_steamId = m_settings.value("SteamId", m_steamId).toString();
    m_steamImportAutoSyncEnabled = m_settings.value("ImportAutoSyncEnabled", m_steamImportAutoSyncEnabled).toBool();
    m_steamImportAutoSyncExpiresAt = m_settings.value("ImportAutoSyncExpiresAt", m_steamImportAutoSyncExpiresAt).toLongLong();
    m_steamImportAutoSyncIntervalMinutes = m_settings.value("ImportAutoSyncIntervalMinutes", m_steamImportAutoSyncIntervalMinutes).toInt();
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_BACKGROUND_SERVICE);
    m_notificationSound = m_settings.value("NotificationSound", m_notificationSound).toString();
    m_overlayNotificationPosition = m_settings.value("OverlayNotificationPosition", m_overlayNotificationPosition).toString();
    m_overlayNotificationExitAnimation = m_settings.value("OverlayNotificationExitAnimation", m_overlayNotificationExitAnimation).toString();
    m_startupNotification = m_settings.value("StartupNotification", m_startupNotification).toBool();
    m_customNotificationSound = m_settings.value("CustomNotificationSound", m_customNotificationSound).toBool();
    m_customNotificationSoundPath = m_settings.value("CustomNotificationSoundPath", m_customNotificationSoundPath).toString();
    m_settings.endGroup();
    // Fallback if saved sound no longer available
    if (!GetNotificationSounds().contains(m_notificationSound))
    {
        m_notificationSound = ResolveDefaultNotificationSound();
    }

    m_settings.beginGroup(GROUP_DASHBOARD);
    m_dashboardToolbarSort = m_settings.value("ToolbarSort", m_dashboardToolbarSort).toString();
    m_dashboardToolbarFilters = m_settings.value("ToolbarFilters", m_dashboardToolbarFilters).toStringList();
    m_dashboardToolbarSortDescending = m_settings.value("ToolbarSortDescending", m_dashboardToolbarSortDescending).toBool();
    m_dashboardToolbarLayout = m_settings.value("ToolbarLayout", m_dashboardToolbarLayout).toString();
    m_dashboardScrollableCardView = m_settings.value("ScrollableCardView", m_dashboardScrollableCardView).toBool();
    m_dashboardCardRowsPerPage = m_settings.value("CardRowsPerPage", m_dashboardCardRowsPerPage).toInt();
    m_dashboardScrollableListDetailsView = m_settings.value("ScrollableListDetailsView", m_dashboardScrollableListDetailsView).toBool();
    m_dashboardListDetailsRowsPerPage = m_settings.value("ListDetailsRowsPerPage", m_dashboardListDetailsRowsPerPage).toInt();
    m_targetDetailsCoverSize = m_settings.value("TargetDetailsCoverSize", m_targetDetailsCoverSize).toString().toLower();
    m_targetDetailsInfoPanelStyle = NormalizeInfoPanelStyle(m_settings.value("TargetDetailsInfoPanelStyle", m_targetDetailsInfoPanelStyle).toString());
    m_targetDetailsEmulatorMetaFields = m_settings.value("TargetDetailsEmulatorMetaFields", m_targetDetailsEmulatorMetaFields).toStringList();
    m_targetDetailsSteamMetaFields = m_settings.value("TargetDetailsSteamMetaFields", m_targetDetailsSteamMetaFields).toStringList();
    m_welcomeHelpText = m_settings.value("WelcomeHelpText", m_welcomeHelpText).toString();
    m_targetDetailsHelpText = m_settings.value("TargetDetailsHelpText", m_targetDetailsHelpText).toString();
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_STATISTICS);
    m_statisticsToolbarSort = m_settings.value("ToolbarSort", m_statisticsToolbarSort).toString();
    m_statisticsToolbarSortDescending = m_settings.value("ToolbarSortDescending", m_statisticsToolbarSortDescending).toBool();
    m_statisticsActiveTab = m_settings.value("ActiveTab", m_statisticsActiveTab).toInt();
    m_statisticsIncludeHidden = m_settings.value("IncludeHidden", m_statisticsIncludeHidden).toBool();
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_DATABASE);
    m_databaseCustomPath = m_settings.value("CustomDBPath", m_databaseCustomPath).toString().trimmed();
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_AI_ASSISTANT);
    m_aiAssistantEnabled = m_settings.value("Enabled", m_aiAssistantEnabled).toBool();
    m_aiAssistantProtocol = m_settings.value("Protocol", m_aiAssistantProtocol).toString();
    m_aiAssistantBaseUrl = m_settings.value("BaseUrl", m_aiAssistantBaseUrl).toString();
    m_aiAssistantModel = m_settings.value("Model", m_aiAssistantModel).toString();
    m_aiAssistantMaxTokens = m_settings.value("MaxTokens", m_aiAssistantMaxTokens).toString();
    m_aiAssistantTranscriptionProtocol = m_settings.value("TranscriptionProtocol", m_aiAssistantTranscriptionProtocol).toString();
    m_aiAssistantTranscriptionUrl = m_settings.value("TranscriptionUrl", m_aiAssistantTranscriptionUrl).toString();
    m_aiAssistantTranscriptionModel = m_settings.value("TranscriptionModel", m_aiAssistantTranscriptionModel).toString();
    m_aiAssistantLanguage = m_settings.value("Language", m_aiAssistantLanguage).toString();
    m_aiAssistantSpokenLanguage = m_settings.value("SpokenLanguage", m_aiAssistantSpokenLanguage).toString();
    m_aiAssistantMicrophone = m_settings.value("Microphone", m_aiAssistantMicrophone).toString();
    m_aiAssistantHotkey = m_settings.value("Hotkey", m_aiAssistantHotkey).toString();
    m_aiAssistantOverlayPosition = m_settings.value("OverlayPosition", m_aiAssistantOverlayPosition).toString();
    m_aiAssistantOverlayDurationMs = m_settings.value("OverlayDurationMs", m_aiAssistantOverlayDurationMs).toInt();
    m_aiAssistantOverlayWidth = m_settings.value("OverlayWidth", m_aiAssistantOverlayWidth).toInt();
    m_aiAssistantOverlayHeight = m_settings.value("OverlayHeight", m_aiAssistantOverlayHeight).toInt();
    m_aiAssistantOverlayTheme = m_settings.value("OverlayTheme", m_aiAssistantOverlayTheme).toString();
    m_aiAssistantOverlayAutoScroll = m_settings.value("OverlayAutoScroll", m_aiAssistantOverlayAutoScroll).toBool();
    m_aiAssistantShowErrors = m_settings.value("ShowErrors", m_aiAssistantShowErrors).toBool();
    m_aiAssistantWebEnabled = m_settings.value("WebEnabled", m_aiAssistantWebEnabled).toBool();
    m_settings.endGroup();

    LoadEncryptedValueState();
    m_settings.sync();

    emit signalConfigChanged();

    return (m_settings.status() == QSettings::NoError);
}

/////////////////////////////////////////////////////////////////////

bool Settings::SaveValue(Key key, const QVariant &value, bool emitSignal)
{

    qDebug() << "Settings::SaveValue - saving key:" << key;

    QString group;
    QString settingsKey;
    QVariant settingsValue;

    switch (key)
    {
        case Theme:
        {
            m_theme = NormalizeTheme(value.toString());
            group = GROUP_APPEARANCE;
            settingsKey = "Theme";
            settingsValue = m_theme;
            break;
        }
        case ShowLymalinkLogo:
        {
            m_showLymalinkLogo = value.toBool();
            group = GROUP_APPEARANCE;
            settingsKey = "ShowLymalinkLogo";
            settingsValue = m_showLymalinkLogo;
            break;
        }   
        case Language:
        {
            m_language = value.toString();
            group = GROUP_APPEARANCE;
            settingsKey = "Language";
            settingsValue = m_language;
            break;
        }
        case CloseToTray:
        {
            m_closeToTray = value.toBool();
            group = GROUP_INTERFACE;
            settingsKey = "CloseToTray";
            settingsValue = m_closeToTray;
            break;
        }  
        case CloseToTrayToast:
        {
            m_closeToTrayToast = value.toBool();
            group = GROUP_INTERFACE;
            settingsKey = "CloseToTrayToast";
            settingsValue = m_closeToTrayToast;
            break;
        }
        case ShowCollapseButton:
        {
            m_showCollapseButton = value.toBool();
            group = GROUP_INTERFACE;
            settingsKey = "ShowCollapseButton";
            settingsValue = m_showCollapseButton;
            break;
        }
        case ShowTooltips:
        {
            m_showTooltips = value.toBool();
            group = GROUP_INTERFACE;
            settingsKey = "ShowTooltips";
            settingsValue = m_showTooltips;
            break;
        }
        case EnableCollapseBorderButton:
        {
            m_enableCollapseBorderButton = value.toBool();
            group = GROUP_INTERFACE;
            settingsKey = "EnableCollapseBorderButton";
            settingsValue = m_enableCollapseBorderButton;
            break;
        }
        case SidebarCollapsed:
        {
            m_sidebarCollapsed = value.toBool();
            group = GROUP_INTERFACE;
            settingsKey = "SidebarCollapsed";
            settingsValue = m_sidebarCollapsed;
            break;
        }
        case GlobalColorStyle:
        {
            m_globalColorStyle = value.toInt();
            group = GROUP_DISPLAY;
            settingsKey = "GlobalColorStyle";
            settingsValue = m_globalColorStyle;
            break;
        }
        case ProgressFrameColorStyle:
        {
            m_progressFrameColorStyle = value.toInt();
            group = GROUP_DISPLAY;
            settingsKey = "ProgressFrameColorStyle";
            settingsValue = m_progressFrameColorStyle;
            break;
        }
        case ProgressBarColorStyle:
        {
            m_progressBarColorStyle = value.toInt();
            group = GROUP_DISPLAY;
            settingsKey = "ProgressBarColorStyle";
            settingsValue = m_progressBarColorStyle;
            break;
        }
        case TargetTypeBadgeColorStyle:
        {
            m_targetTypeBadgeColorStyle = value.toInt();
            group = GROUP_DISPLAY;
            settingsKey = "TargetTypeBadgeColorStyle";
            settingsValue = m_targetTypeBadgeColorStyle;
            break;
        }
        case ShowInstallationStatusBadge:
        {
            m_showInstallationStatusBadge = value.toBool();
            group = GROUP_DISPLAY;
            settingsKey = "ShowInstallationStatusBadge";
            settingsValue = m_showInstallationStatusBadge;
            break;
        }
        case ShowTotalAchievementsBadge:
        {
            m_showTotalAchievementsBadge = value.toBool();
            group = GROUP_DISPLAY;
            settingsKey = "ShowTotalAchievementsBadge";
            settingsValue = m_showTotalAchievementsBadge;
            break;
        }
        case EnableProgressFrameCompletionAnimation:
        {
            m_enableProgressFrameCompletionAnimation = value.toBool();
            group = GROUP_DISPLAY;
            settingsKey = "EnableProgressFrameCompletionAnimation";
            settingsValue = m_enableProgressFrameCompletionAnimation;
            break;
        }
        case EnableDynamicAchievementRows:
        {
            m_enableDynamicAchievementRows = value.toBool();
            group = GROUP_DISPLAY;
            settingsKey = "EnableDynamicAchievementRows";
            settingsValue = m_enableDynamicAchievementRows;
            break;
        }
        case WindowSizeX:
        {
            m_windowSizeX = value.toUInt();
            group = GROUP_DISPLAY;
            settingsKey = "WindowSizeX";
            settingsValue = m_windowSizeX;
            break;
        }
        case WindowSizeY:
        {
            m_windowSizeY = value.toUInt();
            group = GROUP_DISPLAY;
            settingsKey = "WindowSizeY";
            settingsValue = m_windowSizeY;
            break;
        }
        case SteamId:
        {
            m_steamId = value.toString();
            if (m_steamId.isEmpty())
            {
                if (!SaveSteamImportAutoSyncEnabled(false, false))
                {
                    return false;
                }
            }
            group = GROUP_STEAM_WEB_API;
            settingsKey = "SteamId";
            settingsValue = m_steamId;
            break;
        }
        case SteamWebApiKey:
        {
            const QString val = value.toString();
            const bool resetWebApiKey = val == "reset";
            if (resetWebApiKey)
            {
                m_steamWebApiKey = "";
                if (!SaveSteamImportAutoSyncEnabled(false, false))
                {
                    return false;
                }
                group = GROUP_STEAM_WEB_API;
                settingsKey = "WebApiKey";
                settingsValue = m_steamWebApiKey;
                break;
            }
            else
            {
                return SaveSteamWebApiKey(val);
            }
        }
        case SteamImportAutoSyncEnabled:
        {
            return SaveSteamImportAutoSyncEnabled(value, emitSignal);
        }
        case SteamImportAutoSyncIntervalMinutes:
        {
            m_steamImportAutoSyncIntervalMinutes = value.toInt();
            group = GROUP_STEAM_WEB_API;
            settingsKey = "ImportAutoSyncIntervalMinutes";
            settingsValue = m_steamImportAutoSyncIntervalMinutes;
            break;
        }
        case NotificationSound:
        {
            m_notificationSound = value.toString();
            group = GROUP_BACKGROUND_SERVICE;
            settingsKey = "NotificationSound";
            settingsValue = m_notificationSound;
            break;
        }
        case OverlayNotificationPosition:
        {
            m_overlayNotificationPosition = value.toString();
            group = GROUP_BACKGROUND_SERVICE;
            settingsKey = "OverlayNotificationPosition";
            settingsValue = m_overlayNotificationPosition;
            break;
        }
        case OverlayNotificationExitAnimation:
        {
            m_overlayNotificationExitAnimation = value.toString();
            group = GROUP_BACKGROUND_SERVICE;
            settingsKey = "OverlayNotificationExitAnimation";
            settingsValue = m_overlayNotificationExitAnimation;
            break;
        }
        case StartupNotification:
        {
            m_startupNotification = value.toBool();
            group = GROUP_BACKGROUND_SERVICE;
            settingsKey = "StartupNotification";
            settingsValue = m_startupNotification;
            break;
        }
        case CustomNotificationSound:
        {
            m_customNotificationSound = value.toBool();
            group = GROUP_BACKGROUND_SERVICE;
            settingsKey = "CustomNotificationSound";
            settingsValue = m_customNotificationSound;
            break;
        }
        case CustomNotificationSoundPath:
        {
            m_customNotificationSoundPath = value.toString();
            group = GROUP_BACKGROUND_SERVICE;
            settingsKey = "CustomNotificationSoundPath";
            settingsValue = m_customNotificationSoundPath;
            break;
        }
        case DashboardToolbarSort:
        {
            m_dashboardToolbarSort = value.toString();
            group = GROUP_DASHBOARD;
            settingsKey = "ToolbarSort";
            settingsValue = m_dashboardToolbarSort;
            break;
        }
        case DashboardToolbarFilters:
        {
            m_dashboardToolbarFilters = value.toStringList();
            group = GROUP_DASHBOARD;
            settingsKey = "ToolbarFilters";
            settingsValue = m_dashboardToolbarFilters;
            break;
        }
        case DashboardToolbarSortDescending:
        {
            m_dashboardToolbarSortDescending = value.toBool();
            group = GROUP_DASHBOARD;
            settingsKey = "ToolbarSortDescending";
            settingsValue = m_dashboardToolbarSortDescending;
            break;
        }
        case DashboardToolbarLayout:
        {
            m_dashboardToolbarLayout = value.toString();
            group = GROUP_DASHBOARD;
            settingsKey = "ToolbarLayout";
            settingsValue = m_dashboardToolbarLayout;
            break;
        }
        case DashboardScrollableCardView:
        {
            m_dashboardScrollableCardView = value.toBool();
            group = GROUP_DASHBOARD;
            settingsKey = "ScrollableCardView";
            settingsValue = m_dashboardScrollableCardView;
            break;
        }
        case DashboardCardRowsPerPage:
        {
            m_dashboardCardRowsPerPage = qBound(2, value.toInt(), 15);
            group = GROUP_DASHBOARD;
            settingsKey = "CardRowsPerPage";
            settingsValue = m_dashboardCardRowsPerPage;
            break;
        }
        case DashboardScrollableListDetailsView:
        {
            m_dashboardScrollableListDetailsView = value.toBool();
            group = GROUP_DASHBOARD;
            settingsKey = "ScrollableListDetailsView";
            settingsValue = m_dashboardScrollableListDetailsView;
            break;
        }
        case DashboardListDetailsRowsPerPage:
        {
            m_dashboardListDetailsRowsPerPage = qBound(2, value.toInt(), 50);
            group = GROUP_DASHBOARD;
            settingsKey = "ListDetailsRowsPerPage";
            settingsValue = m_dashboardListDetailsRowsPerPage;
            break;
        }
        case StatisticsToolbarSort:
        {
            m_statisticsToolbarSort = value.toString();
            group = GROUP_STATISTICS;
            settingsKey = "ToolbarSort";
            settingsValue = m_statisticsToolbarSort;
            break;
        }
        case StatisticsToolbarSortDescending:
        {
            m_statisticsToolbarSortDescending = value.toBool();
            group = GROUP_STATISTICS;
            settingsKey = "ToolbarSortDescending";
            settingsValue = m_statisticsToolbarSortDescending;
            break;
        }
        case StatisticsActiveTab:
        {
            m_statisticsActiveTab = value.toInt();
            group = GROUP_STATISTICS;
            settingsKey = "ActiveTab";
            settingsValue = m_statisticsActiveTab;
            break;
        }
        case StatisticsIncludeHidden:
        {
            m_statisticsIncludeHidden = value.toBool();
            group = GROUP_STATISTICS;
            settingsKey = "IncludeHidden";
            settingsValue = m_statisticsIncludeHidden;
            break;
        }
        case TargetDetailsCoverSize:
        {
            const QString coverSize = value.toString().toLower();
            m_targetDetailsCoverSize = coverSize;
            group = GROUP_DASHBOARD;
            settingsKey = "TargetDetailsCoverSize";
            settingsValue = m_targetDetailsCoverSize;
            break;
        }
        case TargetDetailsInfoPanelStyle:
        {
            m_targetDetailsInfoPanelStyle = NormalizeInfoPanelStyle(value.toString());
            group = GROUP_DASHBOARD;
            settingsKey = "TargetDetailsInfoPanelStyle";
            settingsValue = m_targetDetailsInfoPanelStyle;
            break;
        }
        case TargetDetailsEmulatorMetaFields:
        {
            m_targetDetailsEmulatorMetaFields = value.toStringList();
            m_targetDetailsEmulatorMetaFields.removeAll("none");
            if (m_targetDetailsEmulatorMetaFields.isEmpty())
            {
                m_targetDetailsEmulatorMetaFields = QStringList{"none"};
            }
            group = GROUP_DASHBOARD;
            settingsKey = "TargetDetailsEmulatorMetaFields";
            settingsValue = m_targetDetailsEmulatorMetaFields;
            break;
        }
        case TargetDetailsSteamMetaFields:
        {
            m_targetDetailsSteamMetaFields = value.toStringList();
            m_targetDetailsSteamMetaFields.removeAll("none");
            if (m_targetDetailsSteamMetaFields.isEmpty())
            {
                m_targetDetailsSteamMetaFields = QStringList{"none"};
            }
            group = GROUP_DASHBOARD;
            settingsKey = "TargetDetailsSteamMetaFields";
            settingsValue = m_targetDetailsSteamMetaFields;
            break;
        }
        case AutomaticUpdateChecksEnabled:
        {
            m_automaticUpdateChecksEnabled = value.toBool();
            group = GROUP_APPLICATION;
            settingsKey = "AutomaticUpdateChecksEnabled";
            settingsValue = m_automaticUpdateChecksEnabled;
            break;
        }
        case LatestShownReleaseTag:
        {
            m_latestShownReleaseTag = value.toString().trimmed();
            group = GROUP_APPLICATION;
            settingsKey = "LatestShownReleaseTag";
            settingsValue = m_latestShownReleaseTag;
            break;
        }
        case LatestReleaseCheckAt:
        {
            m_latestReleaseCheckAt = value.toLongLong();
            group = GROUP_APPLICATION;
            settingsKey = "LatestReleaseCheckAt";
            settingsValue = m_latestReleaseCheckAt;
            break;
        }
        case LatestReleaseCheckBlockedUntil:
        {
            m_latestReleaseCheckBlockedUntil = value.toLongLong();
            group = GROUP_APPLICATION;
            settingsKey = "LatestReleaseCheckBlockedUntil";
            settingsValue = m_latestReleaseCheckBlockedUntil;
            break;
        }
        case WelcomeHelpText:
        {
            m_welcomeHelpText = value.toString();
            group = GROUP_DASHBOARD;
            settingsKey = "WelcomeHelpText";
            settingsValue = m_welcomeHelpText;
            break;
        }
        case TargetDetailsHelpText:
        {
            m_targetDetailsHelpText = value.toString();
            group = GROUP_DASHBOARD;
            settingsKey = "TargetDetailsHelpText";
            settingsValue = m_targetDetailsHelpText;
            break;
        }
        case DatabaseCustomPath:
        {
            m_databaseCustomPath = value.toString().trimmed();
            group = GROUP_DATABASE;
            settingsKey = "CustomDBPath";
            settingsValue = m_databaseCustomPath;
            break;
        }
        case AIAssistantEnabled:
        {
            m_aiAssistantEnabled = value.toBool();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "Enabled";
            settingsValue = m_aiAssistantEnabled;
            break;
        }
        case AIAssistantProtocol:
        {
            m_aiAssistantProtocol = value.toString().trimmed();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "Protocol";
            settingsValue = m_aiAssistantProtocol;
            break;
        }
        case AIAssistantBaseUrl:
        {
            m_aiAssistantBaseUrl = value.toString().trimmed();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "BaseUrl";
            settingsValue = m_aiAssistantBaseUrl;
            break;
        }
        case AIAssistantApiKey:
        {
            return SaveAIAssistantApiKey(value);
        }
        case AIAssistantTranscriptionApiKey:
        {
            return SaveAIAssistantApiKey(value, true);
        }
        case AIAssistantTranscriptionProtocol:
        {
            m_aiAssistantTranscriptionProtocol = value.toString();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "TranscriptionProtocol";
            settingsValue = m_aiAssistantTranscriptionProtocol;
            break;
        }
        case AIAssistantTranscriptionUrl:
        {
            m_aiAssistantTranscriptionUrl = value.toString().trimmed();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "TranscriptionUrl";
            settingsValue = m_aiAssistantTranscriptionUrl;
            break;
        }
        case AIAssistantTranscriptionModel:
        {
            m_aiAssistantTranscriptionModel = value.toString().trimmed();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "TranscriptionModel";
            settingsValue = m_aiAssistantTranscriptionModel;
            break;
        }
        case AIAssistantModel:
        {
            m_aiAssistantModel = value.toString().trimmed();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "Model";
            settingsValue = m_aiAssistantModel;
            break;
        }
        case AIAssistantMaxTokens:
        {
            const QString tokens = value.toString().trimmed();
            if (!tokens.isEmpty() && !QRegularExpression("^[1-9][0-9]*$").match(tokens).hasMatch())
            {
                return false;
            }
            m_aiAssistantMaxTokens = tokens;
            group = GROUP_AI_ASSISTANT;
            settingsKey = "MaxTokens";
            settingsValue = m_aiAssistantMaxTokens.isEmpty() ? QVariant() : QVariant(m_aiAssistantMaxTokens);
            break;
        }
        case AIAssistantLanguage:
        {
            m_aiAssistantLanguage = value.toString().trimmed();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "Language";
            settingsValue = m_aiAssistantLanguage;
            break;
        }
        case AIAssistantSpokenLanguage:
        {
            m_aiAssistantSpokenLanguage = value.toString();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "SpokenLanguage";
            settingsValue = m_aiAssistantSpokenLanguage;
            break;
        }
        case AIAssistantMicrophone:
        {
            m_aiAssistantMicrophone = value.toString();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "Microphone";
            settingsValue = m_aiAssistantMicrophone;
            break;
        }
        case AIAssistantHotkey:
        {
            m_aiAssistantHotkey = value.toString().trimmed();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "Hotkey";
            settingsValue = m_aiAssistantHotkey;
            break;
        }
        case AIAssistantOverlayPosition:
        {
            m_aiAssistantOverlayPosition = value.toString().trimmed();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "OverlayPosition";
            settingsValue = m_aiAssistantOverlayPosition;
            break;
        }
        case AIAssistantOverlayDurationMs:
        {
            m_aiAssistantOverlayDurationMs = qBound(1000, value.toInt(), 600000);
            group = GROUP_AI_ASSISTANT;
            settingsKey = "OverlayDurationMs";
            settingsValue = m_aiAssistantOverlayDurationMs;
            break;
        }
        case AIAssistantOverlayWidth:
        {
            m_aiAssistantOverlayWidth = qBound(380, value.toInt(), 1000);
            group = GROUP_AI_ASSISTANT;
            settingsKey = "OverlayWidth";
            settingsValue = m_aiAssistantOverlayWidth;
            break;
        }
        case AIAssistantOverlayHeight:
        {
            m_aiAssistantOverlayHeight = qBound(340, value.toInt(), 900);
            group = GROUP_AI_ASSISTANT;
            settingsKey = "OverlayHeight";
            settingsValue = m_aiAssistantOverlayHeight;
            break;
        }
        case AIAssistantOverlayTheme:
        {
            m_aiAssistantOverlayTheme = value.toString();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "OverlayTheme";
            settingsValue = m_aiAssistantOverlayTheme;
            break;
        }
        case AIAssistantOverlayAutoScroll:
        {
            m_aiAssistantOverlayAutoScroll = value.toBool();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "OverlayAutoScroll";
            settingsValue = m_aiAssistantOverlayAutoScroll;
            break;
        }
        case AIAssistantShowErrors:
        {
            m_aiAssistantShowErrors = value.toBool();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "ShowErrors";
            settingsValue = m_aiAssistantShowErrors;
            break;
        }
        case AIAssistantWebEnabled:
        {
            m_aiAssistantWebEnabled = value.toBool();
            group = GROUP_AI_ASSISTANT;
            settingsKey = "WebEnabled";
            settingsValue = m_aiAssistantWebEnabled;
            break;
        }
        default:
        {
            qWarning() << "Settings::SaveValue - unknown setting key:" << key;
            return false;
        } 
    }

    m_settings.beginGroup(group);
    m_settings.setValue(settingsKey, settingsValue);
    m_settings.endGroup();

    m_settings.sync();

    const bool saved = (m_settings.status() == QSettings::NoError);
    if (emitSignal && saved)
    {
        emit signalConfigChanged();
    }

    return saved;
}

/////////////////////////////////////////////////////////////////////

QString Settings::GetConfigFilePath() const
{
    return m_settings.fileName();
}

/////////////////////////////////////////////////////////////////////

QVariantMap Settings::VerifyCustomDatabasePath(const QString &dbPath) const
{
    const DatabaseUtils databaseUtils;
    const QVariantMap result = databaseUtils.VerifyDatabaseLocation(dbPath, QStringLiteral(DATABASE_FILE_NAME));
    return result;
}

/////////////////////////////////////////////////////////////////////

bool Settings::SaveCustomDatabasePath(const QString &dbPath)
{
    const QString trimmedPath = dbPath.trimmed();
    const bool success = SaveValue(DatabaseCustomPath, trimmedPath);
    return success;
}

/////////////////////////////////////////////////////////////////////

QString Settings::ShortcutFromKey(int key, int modifiers) const
{
    const bool supported = (key >= Qt::Key_F1 && key <= Qt::Key_F12) || (key >= Qt::Key_A && key <= Qt::Key_Z) || (key >= Qt::Key_0 && key <= Qt::Key_9);
    if (!supported)
    {
        return "";
    }

    const auto mask = Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier;
    const QKeyCombination combination(Qt::KeyboardModifiers(modifiers) & mask, Qt::Key(key));
    const QKeySequence sequence(combination);
    const QString shortcut = sequence.toString(QKeySequence::PortableText);
    
    return shortcut;
}

/////////////////////////////////////////////////////////////////////

QString Settings::GetActiveDatabasePath() const
{
    const QString trimmedPath = m_databaseCustomPath.trimmed();
    if (!trimmedPath.isEmpty())
    {
        const QFileInfo externalInfo(trimmedPath);
        const QDir customDir(externalInfo.absoluteFilePath());
        const QString customPath = customDir.filePath(DATABASE_FILE_NAME);
        return customPath;
    }

    const QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (appDataPath.isEmpty())
    {
        const QString emptyPath;
        return emptyPath;
    }

    const QDir appDataDir(appDataPath);
    const QString defaultPath = appDataDir.filePath(DATABASE_FILE_NAME);
    return defaultPath;
}

/////////////////////////////////////////////////////////////////////

QStringList Settings::GetNotificationSounds() const
{
#if defined(_WIN32)
    // Windows deployment keeps bundled sounds next to Lymalink.exe.
    QDir soundDir(QCoreApplication::applicationDirPath() + "/sounds");
#else
    const QString dataRoot = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    QDir soundDir(dataRoot + "/Lymalink/sounds");
#endif
    return soundDir.entryList(QStringList{"*.ogg"}, QDir::Files | QDir::Readable, QDir::Name);
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void Settings::SetDefaults()
{
    m_tempEncryptionKey.clear();
    m_theme = "system";
    m_showLymalinkLogo = true;
    m_language = "English";
    m_closeToTray = true;
    m_closeToTrayToast = true;
    m_showCollapseButton = true;
    m_showTooltips = true;
    m_enableCollapseBorderButton = true;
    m_sidebarCollapsed = false;
    m_globalColorStyle = 1;
    m_progressFrameColorStyle = 1;
    m_progressBarColorStyle = 5;
    m_targetTypeBadgeColorStyle = 5;
    m_showInstallationStatusBadge = true;
    m_showTotalAchievementsBadge = true;
    m_enableProgressFrameCompletionAnimation = true;
    m_enableDynamicAchievementRows = true;
    m_windowSizeX = m_windowSizeXDefault;
    m_windowSizeY = m_windowSizeYDefault;
    m_steamId = "";
    m_steamWebApiKey = "";
    m_steamImportAutoSyncEnabled = false;
    m_steamImportAutoSyncExpiresAt = 0;
    m_steamImportAutoSyncIntervalMinutes = 15;
    m_steamImportAutoSyncLastSyncedAt = 0;
    m_notificationSound = ResolveDefaultNotificationSound();
    m_overlayNotificationPosition = "bottom-right";
    m_overlayNotificationExitAnimation = "slide-out";
    m_startupNotification = true;
    m_customNotificationSound = false;
    m_customNotificationSoundPath = "";
    m_dashboardToolbarSort = "title";
    m_dashboardToolbarFilters = QStringList{"none"};
    m_dashboardToolbarSortDescending = false;
    m_dashboardToolbarLayout = "defaultCardGrid";
    m_dashboardScrollableCardView = false;
    m_dashboardCardRowsPerPage = 4;
    m_dashboardScrollableListDetailsView = false;
    m_dashboardListDetailsRowsPerPage = 15;
    m_statisticsToolbarSort = "title";
    m_statisticsToolbarSortDescending = false;
    m_statisticsActiveTab = 0;
    m_statisticsIncludeHidden = true;
    m_targetDetailsCoverSize = "medium";
    m_targetDetailsInfoPanelStyle = "panel";
    m_targetDetailsEmulatorMetaFields = QStringList{"status", "type", "playtime", "lastPlayed", "recentUnlock", "achievementData", "customPath"};
    m_targetDetailsSteamMetaFields = QStringList{"type", "playtime", "lastPlayed", "recentUnlock"};
    m_currentVersion = QStringLiteral(LYMALINK_VERSION);
    m_automaticUpdateChecksEnabled = true;
    m_latestShownReleaseTag = "";
    m_latestReleaseCheckAt = 0;
    m_latestReleaseCheckBlockedUntil = 0;
    m_welcomeHelpText = "";
    m_targetDetailsHelpText = "";
    m_databaseCustomPath = "";

    m_aiAssistantEnabled = false;
    m_aiAssistantProtocol = "openai";
    m_aiAssistantBaseUrl = "http://localhost:11434/v1";
    m_aiAssistantApiKey = "";
    m_aiAssistantApiKeyExpiresAt = 0;
    m_aiAssistantModel = "qwen3.8:27b";
    m_aiAssistantMaxTokens = "";
    m_aiAssistantTranscriptionProtocol = "openai";
    m_aiAssistantTranscriptionUrl = "http://127.0.0.1:8080/v1/audio/transcriptions";
    m_aiAssistantTranscriptionModel = "whisper-1";
    m_aiAssistantTranscriptionApiKey = "";
    m_aiAssistantTranscriptionApiKeyExpiresAt = 0;
    m_aiAssistantLanguage = "auto";
    m_aiAssistantSpokenLanguage = "auto";
    m_aiAssistantHotkey = "F8";
    m_aiAssistantMicrophone = "";
    m_aiAssistantOverlayPosition = "top-right";
    m_aiAssistantOverlayDurationMs = 15000;
    m_aiAssistantOverlayWidth = 480;
    m_aiAssistantOverlayHeight = 600;
    m_aiAssistantOverlayTheme = "charcoal";
    m_aiAssistantOverlayAutoScroll = true;
    m_aiAssistantShowErrors = true;
    m_aiAssistantWebEnabled = false;
}

/////////////////////////////////////////////////////////////////////

QString Settings::ResolveDefaultNotificationSound() const
{
    const QStringList notificationSounds = GetNotificationSounds();
    const QString defaultNotificationSound = QStringLiteral(DEFAULT_NOTIFICATION_SOUND);
    return notificationSounds.contains(defaultNotificationSound)
        ? defaultNotificationSound
        : (notificationSounds.isEmpty()
            ? QString()
            : notificationSounds.first());
}

/////////////////////////////////////////////////////////////////////

bool Settings::SaveSteamImportAutoSyncEnabled(const QVariant &value, bool emitSignal)
{
    const QVariantMap activationData = value.toMap();
    const bool enabled = !activationData.isEmpty();

    if (!enabled && value.toBool())
    {
        qWarning() << "Settings::SaveSteamImportAutoSyncEnabled - invalid activation data";
        return false;
    }

    if (enabled)
    {
        const QString webApiKey = activationData.value("webApiKey").toString().trimmed();
        const int durationDays = activationData.value("durationDays").toInt();
        const int intervalMinutes = activationData.value("intervalMinutes").toInt();
        if (webApiKey.isEmpty() || durationDays <= 0)
        {
            qWarning() << "Settings::SaveSteamImportAutoSyncEnabled - invalid activation data";
            return false;
        }

        if (!SaveSteamImportAutoSyncWebApiKey(webApiKey))
        {
            return false;
        }

        m_steamImportAutoSyncEnabled = true;
        m_steamImportAutoSyncExpiresAt = QDateTime::currentSecsSinceEpoch() + static_cast<qint64>(durationDays) * 24 * 60 * 60;
        m_steamImportAutoSyncIntervalMinutes = intervalMinutes > 0 ? intervalMinutes : 15;
        m_steamImportAutoSyncLastSyncedAt = 0;
    }
    else
    {
        m_steamImportAutoSyncEnabled = false;
        m_steamImportAutoSyncExpiresAt = 0;
    }

    m_settings.beginGroup(GROUP_STEAM_WEB_API);
    m_settings.setValue("ImportAutoSyncEnabled", m_steamImportAutoSyncEnabled);
    m_settings.setValue("ImportAutoSyncExpiresAt", m_steamImportAutoSyncExpiresAt);
    if (enabled)
    {
        m_settings.setValue("ImportAutoSyncIntervalMinutes", m_steamImportAutoSyncIntervalMinutes);
    }
    else
    {
        m_settings.setValue("ImportAutoSyncWebApiKey", "");
    }
    m_settings.endGroup();
    m_settings.sync();

    const bool saved = m_settings.status() == QSettings::NoError;
    if (saved && emitSignal)
    {
        emit signalConfigChanged();
    }

    return saved;
}

/////////////////////////////////////////////////////////////////////

bool Settings::SaveSteamWebApiKey(const QString &webApiKey)
{
    const bool encrypted = SaveEncryptedWebApiKey(webApiKey);
    m_tempEncryptionKey.clear();

    if (!encrypted)
    {
        return false;
    }

    m_settings.sync();

    const bool saved = (m_settings.status() == QSettings::NoError);
    if (saved)
    {
        m_steamWebApiKey = "api_key_set";
        emit signalConfigChanged();
    }

    return saved;
}

/////////////////////////////////////////////////////////////////////

bool Settings::SaveSteamImportAutoSyncWebApiKey(const QString &webApiKey)
{
    const QString encryptionKey = SteamImportAutoSyncEncryptionKey();
    if (encryptionKey.isEmpty())
    {
        qWarning() << "Settings::SaveSteamImportAutoSyncWebApiKey() - automatic sync encryption key unavailable";
        return false;
    }

    Encryption encryption;
    const QString encryptedWebApiKey = encryption.Encrypt(webApiKey, encryptionKey);
    if (encryptedWebApiKey.isEmpty())
    {
        qWarning() << "Settings::SaveSteamImportAutoSyncWebApiKey() - Creating encryptedWebApiKey failed";
        return false;
    }

    m_settings.beginGroup(GROUP_STEAM_WEB_API);
    m_settings.setValue("ImportAutoSyncWebApiKey", encryptedWebApiKey);
    m_settings.endGroup();

    return true;
}

/////////////////////////////////////////////////////////////////////

QString Settings::SteamImportAutoSyncEncryptionKey() const
{
    const QString hostId = Utils::MachineId();
    if (hostId.isEmpty())
    {
        qWarning() << "Settings::SteamImportAutoSyncEncryptionKey() - host id unavailable";
        return "";
    }

    return QStringLiteral("LymalinkSteamImportAutoSync:%1").arg(hostId);
}

/////////////////////////////////////////////////////////////////////

bool Settings::SaveAIAssistantApiKey(const QVariant &value, bool transcription)
{
    const QString setting = transcription ? "TranscriptionApiKey" : "ApiKey";
    const QString context = transcription ? "LymalinkTranscriptionApiKey" : "LymalinkAIAssistantApiKey";
    QString encryptedKey;
    qint64 expiresAt = 0;

    if (value.toString() != "reset")
    {
        const QVariantMap data = value.toMap();
        const QString apiKey = data.value("apiKey").toString().trimmed();
        const int durationDays = data.value("durationDays").toInt();
        const QString hostId = Utils::MachineId();
        if (apiKey.isEmpty() || !QList<int>{1, 3, 7, 14, 30, 60}.contains(durationDays) || hostId.isEmpty())
        {
            qWarning() << "Settings::SaveAIAssistantApiKey - invalid key, duration or unavailable host id";
            return false;
        }

        // Authenticate the expiry together with the key
        expiresAt = QDateTime::currentSecsSinceEpoch() + static_cast<qint64>(durationDays) * 24 * 60 * 60;
        const QJsonObject secret{{"apiKey", apiKey}, {"expiresAt", expiresAt}};
        Encryption encryption;
        encryptedKey = encryption.Encrypt(QString::fromUtf8(QJsonDocument(secret).toJson(QJsonDocument::Compact)), QStringLiteral("%1:%2:%3").arg(context).arg(hostId).arg(expiresAt));
        if (encryptedKey.isEmpty())
        {
            qWarning() << "Settings::SaveAIAssistantApiKey - encryption failed";
            return false;
        }
    }

    m_settings.beginGroup(GROUP_AI_ASSISTANT);
    m_settings.setValue(setting, encryptedKey);
    m_settings.setValue(setting + "ExpiresAt", expiresAt);
    m_settings.endGroup();
    m_settings.sync();
    if (m_settings.status() != QSettings::NoError)
    {
        return false;
    }

    return LoadConfig();
}

/////////////////////////////////////////////////////////////////////

void Settings::SavePlainValues()
{
    m_settings.beginGroup(GROUP_APPLICATION);
    m_settings.setValue("CurrentVersion", m_currentVersion);
    m_settings.setValue("AutomaticUpdateChecksEnabled", m_automaticUpdateChecksEnabled);
    m_settings.setValue("LatestShownReleaseTag", m_latestShownReleaseTag);
    m_settings.setValue("LatestReleaseCheckAt", m_latestReleaseCheckAt);
    m_settings.setValue("LatestReleaseCheckBlockedUntil", m_latestReleaseCheckBlockedUntil);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_APPEARANCE);
    m_settings.setValue("Theme", m_theme);
    m_settings.setValue("ShowLymalinkLogo", m_showLymalinkLogo);
    m_settings.setValue("Language", m_language);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_INTERFACE);
    m_settings.setValue("CloseToTray", m_closeToTray);
    m_settings.setValue("CloseToTrayToast", m_closeToTrayToast);
    m_settings.setValue("ShowCollapseButton", m_showCollapseButton);
    m_settings.setValue("ShowTooltips", m_showTooltips);
    m_settings.setValue("EnableCollapseBorderButton", m_enableCollapseBorderButton);
    m_settings.setValue("SidebarCollapsed", m_sidebarCollapsed);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_DISPLAY);
    m_settings.setValue("GlobalColorStyle", m_globalColorStyle);
    m_settings.setValue("ProgressFrameColorStyle", m_progressFrameColorStyle);
    m_settings.setValue("ProgressBarColorStyle", m_progressBarColorStyle);
    m_settings.setValue("TargetTypeBadgeColorStyle", m_targetTypeBadgeColorStyle);
    m_settings.setValue("ShowInstallationStatusBadge", m_showInstallationStatusBadge);
    m_settings.setValue("ShowTotalAchievementsBadge", m_showTotalAchievementsBadge);
    m_settings.setValue("EnableProgressFrameCompletionAnimation", m_enableProgressFrameCompletionAnimation);
    m_settings.setValue("EnableDynamicAchievementRows", m_enableDynamicAchievementRows);
    m_settings.setValue("WindowSizeX", m_windowSizeX);
    m_settings.setValue("WindowSizeY", m_windowSizeY);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_STEAM_WEB_API);
    m_settings.setValue("SteamId", m_steamId);
    m_settings.setValue("ImportAutoSyncEnabled", m_steamImportAutoSyncEnabled);
    m_settings.setValue("ImportAutoSyncExpiresAt", m_steamImportAutoSyncExpiresAt);
    m_settings.setValue("ImportAutoSyncIntervalMinutes", m_steamImportAutoSyncIntervalMinutes);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_BACKGROUND_SERVICE);
    m_settings.setValue("NotificationSound", m_notificationSound);
    m_settings.setValue("OverlayNotificationPosition", m_overlayNotificationPosition);
    m_settings.setValue("OverlayNotificationExitAnimation", m_overlayNotificationExitAnimation);
    m_settings.setValue("StartupNotification", m_startupNotification);
    m_settings.setValue("CustomNotificationSound", m_customNotificationSound);
    m_settings.setValue("CustomNotificationSoundPath", m_customNotificationSoundPath);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_DASHBOARD);
    m_settings.setValue("ToolbarSort", m_dashboardToolbarSort);
    m_settings.setValue("ToolbarFilters", m_dashboardToolbarFilters);
    m_settings.setValue("ToolbarSortDescending", m_dashboardToolbarSortDescending);
    m_settings.setValue("ToolbarLayout", m_dashboardToolbarLayout);
    m_settings.setValue("ScrollableCardView", m_dashboardScrollableCardView);
    m_settings.setValue("CardRowsPerPage", m_dashboardCardRowsPerPage);
    m_settings.setValue("ScrollableListDetailsView", m_dashboardScrollableListDetailsView);
    m_settings.setValue("ListDetailsRowsPerPage", m_dashboardListDetailsRowsPerPage);
    m_settings.setValue("TargetDetailsCoverSize", m_targetDetailsCoverSize);
    m_settings.setValue("TargetDetailsInfoPanelStyle", m_targetDetailsInfoPanelStyle);
    m_settings.setValue("TargetDetailsEmulatorMetaFields", m_targetDetailsEmulatorMetaFields);
    m_settings.setValue("TargetDetailsSteamMetaFields", m_targetDetailsSteamMetaFields);
    m_settings.setValue("WelcomeHelpText", m_welcomeHelpText);
    m_settings.setValue("TargetDetailsHelpText", m_targetDetailsHelpText);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_STATISTICS);
    m_settings.setValue("ToolbarSort", m_statisticsToolbarSort);
    m_settings.setValue("ToolbarSortDescending", m_statisticsToolbarSortDescending);
    m_settings.setValue("ActiveTab", m_statisticsActiveTab);
    m_settings.setValue("IncludeHidden", m_statisticsIncludeHidden);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_DATABASE);
    m_settings.setValue("CustomDBPath", m_databaseCustomPath);
    m_settings.endGroup();

    m_settings.beginGroup(GROUP_AI_ASSISTANT);
    m_settings.setValue("Enabled", m_aiAssistantEnabled);
    m_settings.setValue("Protocol", m_aiAssistantProtocol);
    m_settings.setValue("BaseUrl", m_aiAssistantBaseUrl);
    m_settings.setValue("Model", m_aiAssistantModel);
    m_settings.setValue("MaxTokens", m_aiAssistantMaxTokens.isEmpty() ? QVariant() : QVariant(m_aiAssistantMaxTokens));
    m_settings.setValue("TranscriptionProtocol", m_aiAssistantTranscriptionProtocol);
    m_settings.setValue("TranscriptionUrl", m_aiAssistantTranscriptionUrl);
    m_settings.setValue("TranscriptionModel", m_aiAssistantTranscriptionModel);
    m_settings.setValue("Language", m_aiAssistantLanguage);
    m_settings.setValue("SpokenLanguage", m_aiAssistantSpokenLanguage);
    m_settings.setValue("Hotkey", m_aiAssistantHotkey);
    m_settings.setValue("Microphone", m_aiAssistantMicrophone);
    m_settings.setValue("OverlayPosition", m_aiAssistantOverlayPosition);
    m_settings.setValue("OverlayDurationMs", m_aiAssistantOverlayDurationMs);
    m_settings.setValue("OverlayWidth", m_aiAssistantOverlayWidth);
    m_settings.setValue("OverlayHeight", m_aiAssistantOverlayHeight);
    m_settings.setValue("OverlayTheme", m_aiAssistantOverlayTheme);
    m_settings.setValue("OverlayAutoScroll", m_aiAssistantOverlayAutoScroll);
    m_settings.setValue("ShowErrors", m_aiAssistantShowErrors);
    m_settings.setValue("WebEnabled", m_aiAssistantWebEnabled);
    m_settings.endGroup();
}

/////////////////////////////////////////////////////////////////////

bool Settings::SaveEncryptedWebApiKey(const QString &webApiKey)
{
    if (webApiKey.isEmpty())
    {
        qDebug() << "Settings::SaveEncryptedWebApiKey() - Nothing to save";
        return true;
    }

    Encryption encryption;
    if (m_tempEncryptionKey.isEmpty())
    {
        qWarning() << "Settings::SaveEncryptedWebApiKey() - Missing temporary encryption key";
        return false;
    }

    const QString encryptedWebApiKey = encryption.Encrypt(webApiKey, m_tempEncryptionKey);
    if (encryptedWebApiKey.isEmpty())
    {
        qWarning() << "Settings::SaveEncryptedWebApiKey() - Creating encryptedWebApiKey failed";
        return false;
    }

    m_settings.beginGroup(GROUP_STEAM_WEB_API);
    m_settings.setValue("WebApiKey", encryptedWebApiKey);
    m_settings.endGroup();

    return true;
}

/////////////////////////////////////////////////////////////////////

void Settings::LoadEncryptedValueState()
{
    m_settings.beginGroup(GROUP_STEAM_WEB_API);
    const QString encryptedWebApiKey = m_settings.value("WebApiKey").toString();
    m_settings.endGroup();

    m_steamWebApiKey = encryptedWebApiKey.isEmpty() ? "" : "api_key_set";

    // Expose only saved-key state and expiry to the settings page
    m_settings.beginGroup(GROUP_AI_ASSISTANT);
    m_aiAssistantApiKeyExpiresAt = m_settings.value("ApiKeyExpiresAt", 0).toLongLong();
    m_aiAssistantApiKey = m_settings.value("ApiKey").toString().isEmpty() ? "" : "api_key_set";
    m_aiAssistantTranscriptionApiKeyExpiresAt = m_settings.value("TranscriptionApiKeyExpiresAt", 0).toLongLong();
    m_aiAssistantTranscriptionApiKey = m_settings.value("TranscriptionApiKey").toString().isEmpty() ? "" : "api_key_set";
    m_settings.endGroup();
}

/////////////////////////////////////////////////////////////////////

QString Settings::NormalizeTheme(const QString &theme)
{
    if (theme == QStringLiteral("system"))
    {
        return QStringLiteral("system");
    }

    if (theme == QStringLiteral("light"))
    {
        return QStringLiteral("light");
    }

    if (theme == QStringLiteral("dark"))
    {
        return QStringLiteral("dark");
    }

    return QStringLiteral("system");
}

/////////////////////////////////////////////////////////////////////

QString Settings::NormalizeInfoPanelStyle(const QString &style) const
{
    if (style == QStringLiteral("text") || style == QStringLiteral("expandable"))
    {
        return style;
    }

    return QStringLiteral("panel");
}
