/////////////////////////////////////////////////////////
// File: Settings.h
// Date: 2026-05-14
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares Settings
/////////////////////////////////////////////////////////

#pragma once

#include "Defines.h"

#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QQmlApplicationEngine>

class Settings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString theme READ GetTheme NOTIFY signalConfigChanged)
    Q_PROPERTY(bool showLymalinkLogo READ GetShowLymalinkLogo NOTIFY signalConfigChanged)
    Q_PROPERTY(QString language READ GetLanguage NOTIFY signalConfigChanged)
    Q_PROPERTY(bool closeToTray READ GetCloseToTray NOTIFY signalConfigChanged)
    Q_PROPERTY(bool closeToTrayToast READ GetCloseToTrayToast NOTIFY signalConfigChanged)
    Q_PROPERTY(bool showCollapseButton READ GetShowCollapseButton NOTIFY signalConfigChanged)
    Q_PROPERTY(bool showTooltips READ GetShowTooltips NOTIFY signalConfigChanged)
    Q_PROPERTY(bool enableCollapseBorderButton READ GetEnableCollapseBorderButton NOTIFY signalConfigChanged)
    Q_PROPERTY(int globalColorStyle READ GetGlobalColorStyle NOTIFY signalConfigChanged)
    Q_PROPERTY(int progressFrameColorStyle READ GetProgressFrameColorStyle NOTIFY signalConfigChanged)
    Q_PROPERTY(int progressBarColorStyle READ GetProgressBarColorStyle NOTIFY signalConfigChanged)
    Q_PROPERTY(int targetTypeBadgeColorStyle READ GetTargetTypeBadgeColorStyle NOTIFY signalConfigChanged)
    Q_PROPERTY(bool showInstallationStatusBadge READ GetShowInstallationStatusBadge NOTIFY signalConfigChanged)
    Q_PROPERTY(bool showTotalAchievementsBadge READ GetShowTotalAchievementsBadge NOTIFY signalConfigChanged)
    Q_PROPERTY(bool enableProgressFrameCompletionAnimation READ GetEnableProgressFrameCompletionAnimation NOTIFY signalConfigChanged)
    Q_PROPERTY(bool enableDynamicAchievementRows READ GetEnableDynamicAchievementRows NOTIFY signalConfigChanged)
    Q_PROPERTY(bool sidebarCollapsed READ GetSidebarCollapsed NOTIFY signalConfigChanged)
    Q_PROPERTY(uint16_t windowSizeX READ GetWindowSizeX NOTIFY signalConfigChanged)
    Q_PROPERTY(uint16_t windowSizeY READ GetWindowSizeY NOTIFY signalConfigChanged)
    Q_PROPERTY(uint16_t windowSizeXDefault READ GetWindowSizeXDefault NOTIFY signalConfigChanged)
    Q_PROPERTY(uint16_t windowSizeYDefault READ GetWindowSizeYDefault NOTIFY signalConfigChanged)
    Q_PROPERTY(QString steamId READ GetSteamId NOTIFY signalConfigChanged)
    Q_PROPERTY(QString steamWebApiKey READ GetSteamWebApiKey NOTIFY signalConfigChanged)
    Q_PROPERTY(bool steamImportAutoSyncEnabled READ GetSteamImportAutoSyncEnabled NOTIFY signalConfigChanged)
    Q_PROPERTY(qint64 steamImportAutoSyncExpiresAt READ GetSteamImportAutoSyncExpiresAt NOTIFY signalConfigChanged)
    Q_PROPERTY(int steamImportAutoSyncIntervalMinutes READ GetSteamImportAutoSyncIntervalMinutes NOTIFY signalConfigChanged)
    Q_PROPERTY(qint64 steamImportAutoSyncLastSyncedAt READ GetSteamImportAutoSyncLastSyncedAt NOTIFY signalConfigChanged)
    Q_PROPERTY(QString notificationSound READ GetNotificationSound NOTIFY signalConfigChanged)
    Q_PROPERTY(QStringList notificationSounds READ GetNotificationSounds NOTIFY signalConfigChanged)
    Q_PROPERTY(QString overlayNotificationPosition READ GetOverlayNotificationPosition NOTIFY signalConfigChanged)
    Q_PROPERTY(QString overlayNotificationExitAnimation READ GetOverlayNotificationExitAnimation NOTIFY signalConfigChanged)
    Q_PROPERTY(bool startupNotification READ GetStartupNotification NOTIFY signalConfigChanged)
    Q_PROPERTY(bool customNotificationSound READ GetCustomNotificationSound NOTIFY signalConfigChanged)
    Q_PROPERTY(QString customNotificationSoundPath READ GetCustomNotificationSoundPath NOTIFY signalConfigChanged)
    Q_PROPERTY(QString dashboardToolbarSort READ GetDashboardToolbarSort NOTIFY signalConfigChanged)
    Q_PROPERTY(QStringList dashboardToolbarFilters READ GetDashboardToolbarFilters NOTIFY signalConfigChanged)
    Q_PROPERTY(bool dashboardToolbarSortDescending READ GetDashboardToolbarSortDescending NOTIFY signalConfigChanged)
    Q_PROPERTY(QString dashboardToolbarLayout READ GetDashboardToolbarLayout NOTIFY signalConfigChanged)
    Q_PROPERTY(bool dashboardScrollableCardView READ GetDashboardScrollableCardView NOTIFY signalConfigChanged)
    Q_PROPERTY(int dashboardCardRowsPerPage READ GetDashboardCardRowsPerPage NOTIFY signalConfigChanged)
    Q_PROPERTY(bool dashboardScrollableListDetailsView READ GetDashboardScrollableListDetailsView NOTIFY signalConfigChanged)
    Q_PROPERTY(int dashboardListDetailsRowsPerPage READ GetDashboardListDetailsRowsPerPage NOTIFY signalConfigChanged)
    Q_PROPERTY(QString statisticsToolbarSort READ GetStatisticsToolbarSort NOTIFY signalConfigChanged)
    Q_PROPERTY(bool statisticsToolbarSortDescending READ GetStatisticsToolbarSortDescending NOTIFY signalConfigChanged)
    Q_PROPERTY(int statisticsActiveTab READ GetStatisticsActiveTab NOTIFY signalConfigChanged)
    Q_PROPERTY(bool statisticsIncludeHidden READ GetStatisticsIncludeHidden NOTIFY signalConfigChanged)
    Q_PROPERTY(QString targetDetailsCoverSize READ GetTargetDetailsCoverSize NOTIFY signalConfigChanged)
    Q_PROPERTY(QString targetDetailsInfoPanelStyle READ GetTargetDetailsInfoPanelStyle NOTIFY signalConfigChanged)
    Q_PROPERTY(QStringList targetDetailsEmulatorMetaFields READ GetTargetDetailsEmulatorMetaFields NOTIFY signalConfigChanged)
    Q_PROPERTY(QStringList targetDetailsSteamMetaFields READ GetTargetDetailsSteamMetaFields NOTIFY signalConfigChanged)
    Q_PROPERTY(bool automaticUpdateChecksEnabled READ GetAutomaticUpdateChecksEnabled NOTIFY signalConfigChanged)
    Q_PROPERTY(QString currentVersion READ GetCurrentVersion NOTIFY signalConfigChanged)
    Q_PROPERTY(QString latestShownReleaseTag READ GetLatestShownReleaseTag NOTIFY signalConfigChanged)
    Q_PROPERTY(qint64 latestReleaseCheckAt READ GetLatestReleaseCheckAt NOTIFY signalConfigChanged)
    Q_PROPERTY(qint64 latestReleaseCheckBlockedUntil READ GetLatestReleaseCheckBlockedUntil NOTIFY signalConfigChanged)
    Q_PROPERTY(QString welcomeHelpText READ GetWelcomeHelpText NOTIFY signalConfigChanged)
    Q_PROPERTY(QString targetDetailsHelpText READ GetTargetDetailsHelpText NOTIFY signalConfigChanged)
    Q_PROPERTY(QString databaseCustomPath READ GetDatabaseCustomPath NOTIFY signalConfigChanged)
    Q_PROPERTY(QString activeDatabasePath READ GetActiveDatabasePath NOTIFY signalConfigChanged)
    Q_PROPERTY(bool aiAssistantEnabled READ GetAIAssistantEnabled NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantProtocol READ GetAIAssistantProtocol NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantBaseUrl READ GetAIAssistantBaseUrl NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantApiKey READ GetAIAssistantApiKey NOTIFY signalConfigChanged)
    Q_PROPERTY(qint64 aiAssistantApiKeyExpiresAt READ GetAIAssistantApiKeyExpiresAt NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantModel READ GetAIAssistantModel NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantMaxTokens READ GetAIAssistantMaxTokens NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantTranscriptionProtocol READ GetAIAssistantTranscriptionProtocol NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantTranscriptionUrl READ GetAIAssistantTranscriptionUrl NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantTranscriptionModel READ GetAIAssistantTranscriptionModel NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantTranscriptionApiKey READ GetAIAssistantTranscriptionApiKey NOTIFY signalConfigChanged)
    Q_PROPERTY(qint64 aiAssistantTranscriptionApiKeyExpiresAt READ GetAIAssistantTranscriptionApiKeyExpiresAt NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantLanguage READ GetAIAssistantLanguage NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantSpokenLanguage READ GetAIAssistantSpokenLanguage NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantMicrophone READ GetAIAssistantMicrophone NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantHotkey READ GetAIAssistantHotkey NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantOverlayPosition READ GetAIAssistantOverlayPosition NOTIFY signalConfigChanged)
    Q_PROPERTY(int aiAssistantOverlayDurationMs READ GetAIAssistantOverlayDurationMs NOTIFY signalConfigChanged)
    Q_PROPERTY(int aiAssistantOverlayWidth READ GetAIAssistantOverlayWidth NOTIFY signalConfigChanged)
    Q_PROPERTY(int aiAssistantOverlayHeight READ GetAIAssistantOverlayHeight NOTIFY signalConfigChanged)
    Q_PROPERTY(QString aiAssistantOverlayTheme READ GetAIAssistantOverlayTheme NOTIFY signalConfigChanged)
    Q_PROPERTY(bool aiAssistantOverlayAutoScroll READ GetAIAssistantOverlayAutoScroll NOTIFY signalConfigChanged)
    Q_PROPERTY(bool aiAssistantShowErrors READ GetAIAssistantShowErrors NOTIFY signalConfigChanged)
    Q_PROPERTY(bool aiAssistantWebEnabled READ GetAIAssistantWebEnabled NOTIFY signalConfigChanged)

public:
    enum Key
    {
        Theme,
        ShowLymalinkLogo,
        Language,
        CloseToTray,
        CloseToTrayToast,
        ShowCollapseButton,
        ShowTooltips,
        EnableCollapseBorderButton,
        GlobalColorStyle,
        ProgressFrameColorStyle,
        ProgressBarColorStyle,
        ShowInstallationStatusBadge,
        ShowTotalAchievementsBadge,
        TargetTypeBadgeColorStyle,
        EnableProgressFrameCompletionAnimation,
        EnableDynamicAchievementRows,
        SidebarCollapsed,
        WindowSizeX,
        WindowSizeY,
        SteamId,
        SteamWebApiKey,
        SteamImportAutoSyncEnabled,
        SteamImportAutoSyncIntervalMinutes,
        NotificationSound,
        OverlayNotificationPosition,
        OverlayNotificationExitAnimation,
        StartupNotification,
        CustomNotificationSound,
        CustomNotificationSoundPath,
        DashboardToolbarSort,
        DashboardToolbarFilters,
        DashboardToolbarSortDescending,
        DashboardToolbarLayout,
        StatisticsToolbarSort,
        StatisticsToolbarSortDescending,
        StatisticsActiveTab,
        StatisticsIncludeHidden,
        TargetDetailsCoverSize,
        TargetDetailsInfoPanelStyle,
        TargetDetailsEmulatorMetaFields,
        TargetDetailsSteamMetaFields,
        AutomaticUpdateChecksEnabled,
        LatestShownReleaseTag,
        LatestReleaseCheckAt,
        LatestReleaseCheckBlockedUntil,
        WelcomeHelpText,
        TargetDetailsHelpText,
        DatabaseCustomPath,
        AIAssistantEnabled,
        AIAssistantProtocol,
        AIAssistantBaseUrl,
        AIAssistantApiKey,
        AIAssistantModel,
        AIAssistantLanguage,
        AIAssistantHotkey,
        AIAssistantOverlayPosition,
        AIAssistantOverlayDurationMs,
        AIAssistantWebEnabled,
        AIAssistantMicrophone,
        AIAssistantSpokenLanguage,
        AIAssistantOverlayWidth,
        AIAssistantOverlayHeight,
        AIAssistantOverlayTheme,
        AIAssistantShowErrors,
        AIAssistantTranscriptionProtocol,
        AIAssistantTranscriptionUrl,
        AIAssistantTranscriptionModel,
        AIAssistantTranscriptionApiKey,
        AIAssistantMaxTokens,
        AIAssistantOverlayAutoScroll,
        DashboardScrollableCardView,
        DashboardCardRowsPerPage,
        DashboardScrollableListDetailsView,
        DashboardListDetailsRowsPerPage
    };
    Q_ENUM(Key)

    explicit Settings(QObject *parent = nullptr);
    ~Settings();

    void TrackWindowSizeSetting(QQmlApplicationEngine *engine);

    Q_INVOKABLE void SetTempEncryptionKey(const QString &encryptionKey);
    Q_INVOKABLE QString GetSteamWebApiKeyPlain() const;
    Q_INVOKABLE QString GetSteamImportAutoSyncWebApiKeyPlain();
    Q_INVOKABLE bool SetSteamImportAutoSyncLastSyncedAt(qint64 syncedAt);
    Q_INVOKABLE bool ResetDefaults();
    Q_INVOKABLE bool SaveConfig();
    Q_INVOKABLE bool LoadConfig();
    Q_INVOKABLE bool SaveValue(Key key, const QVariant &value, bool emitSignal = true);
    Q_INVOKABLE QString GetConfigFilePath() const;
    Q_INVOKABLE QVariantMap VerifyCustomDatabasePath(const QString &dbPath) const;
    Q_INVOKABLE bool SaveCustomDatabasePath(const QString &dbPath);
    Q_INVOKABLE QString ShortcutFromKey(int key, int modifiers) const;

    QString GetActiveDatabasePath() const;
    QStringList GetNotificationSounds() const;

    inline QString GetTheme() const { return m_theme; }
    inline bool GetShowLymalinkLogo() const { return m_showLymalinkLogo; }
    inline QString GetLanguage() const { return m_language; }
    inline bool GetCloseToTray() const { return m_closeToTray; }
    inline bool GetCloseToTrayToast() const { return m_closeToTrayToast; }
    inline bool GetShowCollapseButton() const { return m_showCollapseButton; }
    inline bool GetShowTooltips() const { return m_showTooltips; }
    inline bool GetEnableCollapseBorderButton() const { return m_enableCollapseBorderButton; }
    inline bool GetSidebarCollapsed() const { return m_sidebarCollapsed; }
    inline int GetGlobalColorStyle() const { return m_globalColorStyle; }
    inline int GetProgressFrameColorStyle() const { return m_progressFrameColorStyle; }
    inline int GetProgressBarColorStyle() const { return m_progressBarColorStyle; }
    inline int GetTargetTypeBadgeColorStyle() const { return m_targetTypeBadgeColorStyle; }
    inline bool GetShowInstallationStatusBadge() const { return m_showInstallationStatusBadge; }
    inline bool GetShowTotalAchievementsBadge() const { return m_showTotalAchievementsBadge; }
    inline bool GetEnableProgressFrameCompletionAnimation() const { return m_enableProgressFrameCompletionAnimation; }
    inline bool GetEnableDynamicAchievementRows() const { return m_enableDynamicAchievementRows; }
    inline uint16_t GetWindowSizeX() const { return m_windowSizeX; }
    inline uint16_t GetWindowSizeY() const { return m_windowSizeY; }
    inline uint16_t GetWindowSizeXDefault() const { return m_windowSizeXDefault; }
    inline uint16_t GetWindowSizeYDefault() const { return m_windowSizeYDefault; }
    inline QString GetSteamId() const { return m_steamId; }
    inline QString GetSteamWebApiKey() const { return m_steamWebApiKey; }
    inline bool GetSteamImportAutoSyncEnabled() const { return m_steamImportAutoSyncEnabled; }
    inline qint64 GetSteamImportAutoSyncExpiresAt() const { return m_steamImportAutoSyncExpiresAt; }
    inline int GetSteamImportAutoSyncIntervalMinutes() const { return m_steamImportAutoSyncIntervalMinutes; }
    inline qint64 GetSteamImportAutoSyncLastSyncedAt() const { return m_steamImportAutoSyncLastSyncedAt; }
    inline QString GetNotificationSound() const { return m_notificationSound; }
    inline QString GetOverlayNotificationPosition() const { return m_overlayNotificationPosition; }
    inline QString GetOverlayNotificationExitAnimation() const { return m_overlayNotificationExitAnimation; }
    inline bool GetStartupNotification() const { return m_startupNotification; }
    inline bool GetCustomNotificationSound() const { return m_customNotificationSound; }
    inline QString GetCustomNotificationSoundPath() const { return m_customNotificationSoundPath; }
    inline QString GetDashboardToolbarSort() const { return m_dashboardToolbarSort; }
    inline QStringList GetDashboardToolbarFilters() const { return m_dashboardToolbarFilters; }
    inline bool GetDashboardToolbarSortDescending() const { return m_dashboardToolbarSortDescending; }
    inline QString GetDashboardToolbarLayout() const { return m_dashboardToolbarLayout; }
    inline bool GetDashboardScrollableCardView() const { return m_dashboardScrollableCardView; }
    inline int GetDashboardCardRowsPerPage() const { return m_dashboardCardRowsPerPage; }
    inline bool GetDashboardScrollableListDetailsView() const { return m_dashboardScrollableListDetailsView; }
    inline int GetDashboardListDetailsRowsPerPage() const { return m_dashboardListDetailsRowsPerPage; }
    inline QString GetStatisticsToolbarSort() const { return m_statisticsToolbarSort; }
    inline bool GetStatisticsToolbarSortDescending() const { return m_statisticsToolbarSortDescending; }
    inline int GetStatisticsActiveTab() const { return m_statisticsActiveTab; }
    inline bool GetStatisticsIncludeHidden() const { return m_statisticsIncludeHidden; }
    inline QString GetTargetDetailsCoverSize() const { return m_targetDetailsCoverSize; }
    inline QString GetTargetDetailsInfoPanelStyle() const { return m_targetDetailsInfoPanelStyle; }
    inline QStringList GetTargetDetailsEmulatorMetaFields() const { return m_targetDetailsEmulatorMetaFields; }
    inline QStringList GetTargetDetailsSteamMetaFields() const { return m_targetDetailsSteamMetaFields; }
    inline bool GetAutomaticUpdateChecksEnabled() const { return m_automaticUpdateChecksEnabled; }
    inline QString GetCurrentVersion() const { return m_currentVersion; }
    inline QString GetLatestShownReleaseTag() const { return m_latestShownReleaseTag; }
    inline qint64 GetLatestReleaseCheckAt() const { return m_latestReleaseCheckAt; }
    inline qint64 GetLatestReleaseCheckBlockedUntil() const { return m_latestReleaseCheckBlockedUntil; }
    inline QString GetWelcomeHelpText() const { return m_welcomeHelpText; }
    inline QString GetTargetDetailsHelpText() const { return m_targetDetailsHelpText; }
    inline QString GetDatabaseCustomPath() const { return m_databaseCustomPath; }
    inline bool GetAIAssistantEnabled() const { return m_aiAssistantEnabled; }
    inline QString GetAIAssistantProtocol() const { return m_aiAssistantProtocol; }
    inline QString GetAIAssistantBaseUrl() const { return m_aiAssistantBaseUrl; }
    inline QString GetAIAssistantApiKey() const { return m_aiAssistantApiKey; }
    inline qint64 GetAIAssistantApiKeyExpiresAt() const { return m_aiAssistantApiKeyExpiresAt; }
    inline QString GetAIAssistantModel() const { return m_aiAssistantModel; }
    inline QString GetAIAssistantMaxTokens() const { return m_aiAssistantMaxTokens; }
    inline QString GetAIAssistantTranscriptionProtocol() const { return m_aiAssistantTranscriptionProtocol; }
    inline QString GetAIAssistantTranscriptionUrl() const { return m_aiAssistantTranscriptionUrl; }
    inline QString GetAIAssistantTranscriptionModel() const { return m_aiAssistantTranscriptionModel; }
    inline QString GetAIAssistantTranscriptionApiKey() const { return m_aiAssistantTranscriptionApiKey; }
    inline qint64 GetAIAssistantTranscriptionApiKeyExpiresAt() const { return m_aiAssistantTranscriptionApiKeyExpiresAt; }
    inline QString GetAIAssistantLanguage() const { return m_aiAssistantLanguage; }
    inline QString GetAIAssistantSpokenLanguage() const { return m_aiAssistantSpokenLanguage; }
    inline QString GetAIAssistantMicrophone() const { return m_aiAssistantMicrophone; }
    inline QString GetAIAssistantHotkey() const { return m_aiAssistantHotkey; }
    inline QString GetAIAssistantOverlayPosition() const { return m_aiAssistantOverlayPosition; }
    inline int GetAIAssistantOverlayDurationMs() const { return m_aiAssistantOverlayDurationMs; }
    inline int GetAIAssistantOverlayWidth() const { return m_aiAssistantOverlayWidth; }
    inline int GetAIAssistantOverlayHeight() const { return m_aiAssistantOverlayHeight; }
    inline QString GetAIAssistantOverlayTheme() const { return m_aiAssistantOverlayTheme; }
    inline bool GetAIAssistantOverlayAutoScroll() const { return m_aiAssistantOverlayAutoScroll; }
    inline bool GetAIAssistantShowErrors() const { return m_aiAssistantShowErrors; }
    inline bool GetAIAssistantWebEnabled() const { return m_aiAssistantWebEnabled; }

signals:
    void signalConfigChanged();
    void signalDefaultsReset();

private:
    QSettings m_settings;
    QString m_tempEncryptionKey;

    QString m_theme;
    bool m_showLymalinkLogo;
    QString m_language;
    bool m_closeToTray;
    bool m_closeToTrayToast;
    bool m_showCollapseButton;
    bool m_showTooltips;
    bool m_enableCollapseBorderButton;
    int m_globalColorStyle;
    int m_progressFrameColorStyle;
    int m_progressBarColorStyle;
    int m_targetTypeBadgeColorStyle;
    bool m_showInstallationStatusBadge;
    bool m_showTotalAchievementsBadge;
    bool m_enableProgressFrameCompletionAnimation;
    bool m_enableDynamicAchievementRows;
    bool m_sidebarCollapsed;
    uint16_t m_windowSizeX;
    uint16_t m_windowSizeY;
    uint16_t m_windowSizeXDefault;
    uint16_t m_windowSizeYDefault;
    QString m_steamId;
    QString m_steamWebApiKey;
    bool m_steamImportAutoSyncEnabled;
    qint64 m_steamImportAutoSyncExpiresAt;
    int m_steamImportAutoSyncIntervalMinutes;
    qint64 m_steamImportAutoSyncLastSyncedAt;
    QString m_notificationSound;
    QString m_overlayNotificationPosition;
    QString m_overlayNotificationExitAnimation;
    bool m_startupNotification;
    bool m_customNotificationSound;
    QString m_customNotificationSoundPath;
    QString m_dashboardToolbarSort;
    QStringList m_dashboardToolbarFilters;
    bool m_dashboardToolbarSortDescending;
    QString m_dashboardToolbarLayout;
    bool m_dashboardScrollableCardView;
    int m_dashboardCardRowsPerPage;
    bool m_dashboardScrollableListDetailsView;
    int m_dashboardListDetailsRowsPerPage;
    QString m_statisticsToolbarSort;
    bool m_statisticsToolbarSortDescending;
    int m_statisticsActiveTab;
    bool m_statisticsIncludeHidden;
    QString m_targetDetailsCoverSize;
    QString m_targetDetailsInfoPanelStyle;
    QStringList m_targetDetailsEmulatorMetaFields;
    QStringList m_targetDetailsSteamMetaFields;
    bool m_automaticUpdateChecksEnabled;
    QString m_currentVersion;
    QString m_latestShownReleaseTag;
    qint64 m_latestReleaseCheckAt;
    qint64 m_latestReleaseCheckBlockedUntil;
    QString m_welcomeHelpText;
    QString m_targetDetailsHelpText;
    QString m_databaseCustomPath;
    
    bool m_aiAssistantEnabled;
    QString m_aiAssistantProtocol;
    QString m_aiAssistantBaseUrl;
    QString m_aiAssistantApiKey;
    qint64 m_aiAssistantApiKeyExpiresAt;
    QString m_aiAssistantModel;
    QString m_aiAssistantMaxTokens;
    QString m_aiAssistantTranscriptionProtocol;
    QString m_aiAssistantTranscriptionUrl;
    QString m_aiAssistantTranscriptionModel;
    QString m_aiAssistantTranscriptionApiKey;
    qint64 m_aiAssistantTranscriptionApiKeyExpiresAt;
    QString m_aiAssistantLanguage;
    QString m_aiAssistantSpokenLanguage;
    QString m_aiAssistantHotkey;
    QString m_aiAssistantMicrophone;
    QString m_aiAssistantOverlayPosition;
    int m_aiAssistantOverlayDurationMs;
    int m_aiAssistantOverlayWidth;
    int m_aiAssistantOverlayHeight;
    QString m_aiAssistantOverlayTheme;
    bool m_aiAssistantOverlayAutoScroll;
    bool m_aiAssistantShowErrors;
    bool m_aiAssistantWebEnabled;

    void SetDefaults();
    QString ResolveDefaultNotificationSound() const;
    bool SaveSteamImportAutoSyncEnabled(const QVariant &value, bool emitSignal);
    bool SaveSteamWebApiKey(const QString &webApiKey);
    bool SaveSteamImportAutoSyncWebApiKey(const QString &webApiKey);
    QString SteamImportAutoSyncEncryptionKey() const;
    bool SaveAIAssistantApiKey(const QVariant &value, bool transcription = false);
    void SavePlainValues();
    bool SaveEncryptedWebApiKey(const QString &webApiKey);
    void LoadEncryptedValueState();
    QString NormalizeTheme(const QString &theme);
    QString NormalizeInfoPanelStyle(const QString &style) const;
};
