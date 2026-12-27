/////////////////////////////////////////////////////////
// File: PathScanner.h
// Date: 2026-05-22
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares PathScanner class for scanning
//              specific paths for target files
/////////////////////////////////////////////////////////

#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <system_error>
#include <vector>

struct AppIdDirPathScanTarget
{
    int targetId = 0;
    std::string appId;
    std::string prefixLocation;
    std::string executableLocation;
    std::string installationDir;
    std::string dataOpt;
    bool customAchievementLocation = false;
    std::string customAchievementDataLocation{};
    std::string emulatorType{};
};

struct AppIdDirPathScanResult
{
    int targetId = 0;
    std::string appidDirLocation;
    std::string emulatorType;
    std::string dataOpt;
    bool appidDirFound = false;
    std::string achievementFileName{};    // Optional filename selected by the scanner for parser usage - empty uses the parser defaults
};

class PathScanner
{
public:
    PathScanner();
    ~PathScanner();

    void SetTargets(const std::vector<AppIdDirPathScanTarget>& targets);
    std::vector<AppIdDirPathScanResult> ScanOnceForAppIdDir() const;
    std::vector<AppIdDirPathScanResult> ScanOnceForAppIdDir(const std::function<bool()>& shouldStopScanning) const;

private:
    std::vector<AppIdDirPathScanTarget> m_targets;

    std::string DetectEmulatorType(const std::string& appidDirLocation) const;
    std::string DetectEmulatorTypeFromFolderName(const std::string& folderName) const;
    bool HasSpecialAppIdPathShape(const std::string& emulatorType) const;
#if !defined(_WIN32)
    bool ShouldSkipLinuxPrefixScanDirectory(const std::filesystem::directory_entry& entry, std::error_code& ec) const;
#endif
#if defined(_WIN32)
    std::string FindWindowsAppIdDir(const AppIdDirPathScanTarget& target, std::string& emulatorType, const std::function<bool()>& shouldStopScanning) const;
    std::string FindWindowsReloadedDir(const AppIdDirPathScanTarget& target, const std::function<bool()>& shouldStopScanning) const;
#endif
    std::string FindNemirtingasDir(const AppIdDirPathScanTarget& target, const std::function<bool()>& shouldStopScanning) const;
    std::string FindTenokeDir(const AppIdDirPathScanTarget& target, const std::function<bool()>& shouldStopScanning) const;
    std::string FindSovereignDir(const AppIdDirPathScanTarget& target, std::string& achievementFileName, const std::function<bool()>& shouldStopScanning) const;
    std::string FindALI213Dir(const AppIdDirPathScanTarget& target, const std::function<bool()>& shouldStopScanning) const;
    std::string FindGogPrefixAppIdDir(const AppIdDirPathScanTarget& target, const std::vector<std::string>& gogIds, const std::function<bool()>& shouldStopScanning) const;
    std::vector<std::string> FindGogIds(const std::string& installationDir) const;
    std::string JoinIds(const std::vector<std::string>& ids) const;
};
