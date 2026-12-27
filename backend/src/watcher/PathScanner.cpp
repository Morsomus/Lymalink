/////////////////////////////////////////////////////////
// File: PathScanner.cpp
// Date: 2026-05-22
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements PathScanner class for scanning
//              specific paths for target files
/////////////////////////////////////////////////////////

#include "PathScanner.h"
#include "Defines.h"
#include "../tools/Logger.h"
#include "../tools/Utils.h"
#include "../tools/parsers/ALI213Parser.h"
#include "../tools/parsers/SovereignParser.h"

#include <algorithm>
#include <filesystem>
#include <ranges>
#include <cctype>
#include <regex>
#include <system_error>
#include <unordered_set>
#if defined(_WIN32)
    #include <cstdlib>
#endif

namespace fs = std::filesystem;

#define COMPONENT "PathScanner"

PathScanner::PathScanner()
{
    m_targets = {};
}

PathScanner::~PathScanner()
{
    // Destructor
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

void PathScanner::SetTargets(const std::vector<AppIdDirPathScanTarget>& targets)
{
    // Replace scan targets with latest database state from daemon
    m_targets = targets;
    LOG_BE(Urgency::Debug, "Targets set: %zu", m_targets.size());
}

/////////////////////////////////////////////////////////////////////

std::vector<AppIdDirPathScanResult> PathScanner::ScanOnceForAppIdDir() const
{
    // Preserve existing automatic scan behavior without cancellation callback
    return ScanOnceForAppIdDir({});
}

/////////////////////////////////////////////////////////////////////

std::vector<AppIdDirPathScanResult> PathScanner::ScanOnceForAppIdDir(const std::function<bool()>& shouldStopScanning) const
{
    std::vector<AppIdDirPathScanResult> results = {};

    // Scan each target prefix for matching AppId directory, stopping early when requested
    for (const auto& target : m_targets)
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            break;
        }

#if defined(_WIN32)
        if (target.appId.empty())
#else
        if (target.appId.empty() || target.prefixLocation.empty())
#endif
        {
            continue;
        }

        std::string joinedGogIds = "";
        if (!target.installationDir.empty())
        {
            // GOG Emu req files handling - Start
            const std::vector<std::string> gogIds = FindGogIds(target.installationDir);
            joinedGogIds = JoinIds(gogIds);
            if (!joinedGogIds.empty() && joinedGogIds != target.dataOpt)
            {
                results.push_back(AppIdDirPathScanResult{target.targetId, "", "", joinedGogIds, false});
                LOG_BE(Urgency::Debug, "Found GOG ids: targetId=%d ids=%s", target.targetId, joinedGogIds.c_str());
            }

            const std::string nemirtingasDir = FindNemirtingasDir(target, shouldStopScanning);
            if (!nemirtingasDir.empty())
            {
                results.push_back(AppIdDirPathScanResult{target.targetId, nemirtingasDir, "GOG-N", joinedGogIds, true});
                LOG_BE(Urgency::Debug, "Found Nemirtingas dir: targetId=%d path=%s", target.targetId, nemirtingasDir.c_str());
                continue;
            }

            const std::string tenokeDir = FindTenokeDir(target, shouldStopScanning);
            if (!tenokeDir.empty())
            {
                results.push_back(AppIdDirPathScanResult{target.targetId, tenokeDir, "Tenoke", joinedGogIds, true});
                LOG_BE(Urgency::Debug, "Found Tenoke dir: targetId=%d path=%s", target.targetId, tenokeDir.c_str());
                continue;
            }

            std::string sovereignFileName;
            const std::string sovereignDir = FindSovereignDir(target, sovereignFileName, shouldStopScanning);
            if (!sovereignDir.empty())
            {
                results.push_back(AppIdDirPathScanResult{target.targetId, sovereignDir, "SOVEREIGN", joinedGogIds, true, sovereignFileName});
                LOG_BE(Urgency::Debug, "Found SOVEREIGN dir: targetId=%d path=%s", target.targetId, sovereignDir.c_str());
                continue;
            }

            const std::string ali213Dir = FindALI213Dir(target, shouldStopScanning);
            if (!ali213Dir.empty())
            {
                results.push_back(AppIdDirPathScanResult{target.targetId, ali213Dir, "ALI213", joinedGogIds, true});
                LOG_BE(Urgency::Debug, "Found ALI213 dir: targetId=%d path=%s", target.targetId, ali213Dir.c_str());
                continue;
            }

            // TODO: Currently disabled because need to make sure if this structure is even possible, and also contains risk of false positives
            // const std::string gogPrefixDir = FindGogPrefixAppIdDir(target, gogIds, shouldStopScanning);
            // if (!gogPrefixDir.empty())
            // {
            //     results.push_back(AppIdDirPathScanResult{target.targetId, gogPrefixDir, "GOG-N", joinedGogIds, true});
            //     LOG_BE(Urgency::Debug, "Found GOG prefix dir: targetId=%d path=%s", target.targetId, gogPrefixDir.c_str());
            //     continue;
            // }
            // GOG Emu req files handling - End
        }

#if defined(_WIN32)
        // RLD uses fixed ProgramData\Steam storage, separate from AppData/Public Documents emulator folders
        const std::string reloadedDir = FindWindowsReloadedDir(target, shouldStopScanning);
        if (!reloadedDir.empty())
        {
            results.push_back(AppIdDirPathScanResult{target.targetId, reloadedDir, "RLD", joinedGogIds, true});
            LOG_BE(Urgency::Debug, "Found Reloaded dir: targetId=%d path=%s", target.targetId, reloadedDir.c_str());
            continue;
        }

        std::string emulatorType;
        const std::string appIdDir = FindWindowsAppIdDir(target, emulatorType, shouldStopScanning);
        if (!appIdDir.empty())
        {
            results.push_back(AppIdDirPathScanResult{target.targetId, appIdDir, emulatorType, joinedGogIds, true});
            LOG_BE(Urgency::Debug, "Found APPID dir: targetId=%d path=%s emu=%s", target.targetId, appIdDir.c_str(), emulatorType.c_str());
        }
#else
        // Validate prefix before recursive traversal
        std::error_code ec;
        if (!fs::exists(target.prefixLocation, ec) || !fs::is_directory(target.prefixLocation, ec))
        {
            LOG_BE(Urgency::Warning, "Prefix missing or not directory: targetId=%d prefix=%s", target.targetId, target.prefixLocation.c_str());
            continue;
        }

        fs::recursive_directory_iterator it(target.prefixLocation, fs::directory_options::skip_permission_denied, ec);
        fs::recursive_directory_iterator end;

        // Walk prefix tree until exact AppId folder name is found
        for (; it != end && !ec; it.increment(ec))
        {
            if (shouldStopScanning && shouldStopScanning())
            {
                break;
            }

            if (!it->is_directory(ec))
            {
                continue;
            }

            if (ShouldSkipLinuxPrefixScanDirectory(*it, ec))
            {
                it.disable_recursion_pending();
                continue;
            }

            if (it->path().filename().string() != target.appId)
            {
                continue;
            }

            const fs::path parent = it->path().parent_path();
            const fs::path grandParent = parent.parent_path();
            // RLD Wine path shape: .../ProgramData/Steam/<username>/<AppId>/stats/achievements.ini
            const bool reloadedShape = grandParent.filename().string() == "Steam" && grandParent.parent_path().filename().string() == "ProgramData";
            if (reloadedShape)
            {
                const fs::path statsDir = it->path() / "stats";
                const fs::path achievementFile = statsDir / "achievements.ini";
                std::error_code fileEc;
                if (fs::is_regular_file(achievementFile, fileEc))
                {
                    const std::string foundPath = statsDir.string();
                    results.push_back(AppIdDirPathScanResult{target.targetId, foundPath, "RLD", joinedGogIds, true});
                    LOG_BE(Urgency::Debug, "Found Reloaded dir: targetId=%d path=%s", target.targetId, foundPath.c_str());
                    break;
                }
                continue;
            }

            const std::string foundPath = it->path().string();

            const std::string emuType = DetectEmulatorType(foundPath);
            if (emuType == "UNKNOWN" || HasSpecialAppIdPathShape(emuType))
            {
                continue;
            }

            results.push_back(AppIdDirPathScanResult{target.targetId, foundPath, emuType, joinedGogIds, true});
            
            LOG_BE(Urgency::Debug, "Found APPID dir: targetId=%d path=%s emu=%s", target.targetId, foundPath.c_str(), emuType.c_str());
            break;
        }

        if (ec)
        {
            LOG_BE(Urgency::Critical, "Scan error: targetId=%d error=%s", target.targetId, ec.message().c_str());
        }
#endif
    }

    return results;
}

/////////////////////////////////////////////////////////////////////
///////////////////////////// PRIVATE ///////////////////////////////
/////////////////////////////////////////////////////////////////////

std::string PathScanner::DetectEmulatorType(const std::string& appidDirLocation) const
{
    // Emulator folder is parent directory of discovered AppId folder
    const fs::path path(appidDirLocation);
    return DetectEmulatorTypeFromFolderName(path.parent_path().filename().string());
}

/////////////////////////////////////////////////////////////////////

std::string PathScanner::DetectEmulatorTypeFromFolderName(const std::string& folderName) const
{
    // Compare lower-case folder names against known emulator aliases
    std::string lower = folderName;
    std::ranges::transform(lower, lower.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    if (lower == "codex")                               return "CODEX";
    if (lower == "rune")                                return "RUNE";
    if (lower == "empress")                             return "EMPRESS";
    if (lower == "skidrow" || lower == "skid-row")      return "SKIDROW";
    if (lower == "onlinefix" || lower == "online-fix")  return "OnlineFix";
    if (lower == "goldberg" || lower.find("goldberg") != std::string::npos ||
        lower == "gse saves" || lower == "gsesaves" ||
        lower == "goldberg steamemu saves")             return "GOLDBERG";
    if (lower == "smartsteamemu" || lower == "sse")     return "SmartSteamEmu";
    if (lower == "creamapi" || lower == "cream api")    return "CreamAPI";
    if (lower == "rld!" || lower == "rld" || 
        lower.find("reloaded") != std::string::npos)    return "RLD";
    if (lower == ".1911" || lower == "1911")            return "1911";
    if (lower == "cpy")                                 return "CPY";
    if (lower == "steampunks" ||
        lower == "steam punks")                         return "STEAMPUNKS";

    return "UNKNOWN";
}

/////////////////////////////////////////////////////////////////////

bool PathScanner::HasSpecialAppIdPathShape(const std::string& emulatorType) const
{
    // These Emulators are not following typical /<Emulator>/<AppID> structure
    bool hasSpecialAppIdPathShape = false;
    if (emulatorType == "RLD")
    {
        hasSpecialAppIdPathShape = true;
    }

    return hasSpecialAppIdPathShape;
}

/////////////////////////////////////////////////////////////////////

#if !defined(_WIN32)
bool PathScanner::ShouldSkipLinuxPrefixScanDirectory(const fs::directory_entry& entry, std::error_code& ec) const
{
    if (entry.is_symlink(ec))
    {
        return true;
    }
    ec.clear();

    const std::string name = entry.path().filename().string();
    return name == "dosdevices" || name == "pfx";
}
#endif

/////////////////////////////////////////////////////////////////////

#if defined(_WIN32)
std::string PathScanner::FindWindowsReloadedDir(const AppIdDirPathScanTarget& target, const std::function<bool()>& shouldStopScanning) const
{
    // Inspect direct user folders under C:\ProgramData\Steam
    const fs::path steamRoot = "C:\\ProgramData\\Steam";

    std::error_code ec;
    if (!fs::exists(steamRoot, ec) || !fs::is_directory(steamRoot, ec))
    {
        return "";
    }

    fs::directory_iterator it(steamRoot, fs::directory_options::skip_permission_denied, ec);
    const fs::directory_iterator end;
    for (; it != end && !ec; it.increment(ec))
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            break;
        }

        if (!it->is_directory(ec))
        {
            continue;
        }

        const fs::path statsDir = it->path() / target.appId / "stats";
        const fs::path achievementFile = statsDir / "achievements.ini";
        std::error_code fileEc;
        if (fs::is_regular_file(achievementFile, fileEc))
        {
            return statsDir.string();
        }
    }

    if (ec)
    {
        LOG_BE(Urgency::Warning, "Scan error: targetId=%d root=%s error=%s", target.targetId, steamRoot.string().c_str(), ec.message().c_str());
    }

    return "";
}
#endif

/////////////////////////////////////////////////////////////////////

#if defined(_WIN32)
std::string PathScanner::FindWindowsAppIdDir(const AppIdDirPathScanTarget& target, std::string& emulatorType, const std::function<bool()>& shouldStopScanning) const
{
    // Check <emulator folder>\\<AppId>
    auto findAppIdBelowEmulatorDir = [&](const fs::path& directory) -> std::string
    {
        const std::string foundEmulatorType = DetectEmulatorTypeFromFolderName(directory.filename().string());
        if (foundEmulatorType == "UNKNOWN" || HasSpecialAppIdPathShape(foundEmulatorType))
        {
            return "";
        }

        const fs::path candidate = directory / target.appId;
        std::error_code candidateEc;
        if (!fs::is_directory(candidate, candidateEc))
        {
            return "";
        }

        emulatorType = foundEmulatorType;
        return candidate.string();
    };

    // AppData roots; direct folders
    std::vector<fs::path> appDataRoots;
    if (const char* appData = std::getenv("APPDATA"); appData && *appData)
    {
        appDataRoots.emplace_back(appData);
    }
    if (const char* localAppData = std::getenv("LOCALAPPDATA"); localAppData && *localAppData)
    {
        appDataRoots.emplace_back(localAppData);
    }

    // Non-recursive AppData scan
    for (const fs::path& root : appDataRoots)
    {
        std::error_code ec;
        if (!fs::exists(root, ec) || !fs::is_directory(root, ec))
        {
            continue;
        }

        fs::directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
        const fs::directory_iterator end;
        for (; it != end && !ec; it.increment(ec))
        {
            if (shouldStopScanning && shouldStopScanning())
            {
                break;
            }

            if (!it->is_directory(ec))
            {
                continue;
            }

            const std::string appIdDir = findAppIdBelowEmulatorDir(it->path());
            if (!appIdDir.empty())
            {
                return appIdDir;
            }
        }

        if (ec)
        {
            LOG_BE(Urgency::Warning, "Scan error: targetId=%d root=%s error=%s", target.targetId, root.string().c_str(), ec.message().c_str());
        }
    }

    // Recursive Public Documents scan; known emulator folders only
    const fs::path publicDocuments = "C:\\Users\\Public\\Documents";
    std::error_code ec;
    if (!fs::exists(publicDocuments, ec) || !fs::is_directory(publicDocuments, ec))
    {
        return "";
    }

    fs::recursive_directory_iterator it(publicDocuments, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator end;
    for (; it != end && !ec; it.increment(ec))
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            break;
        }

        if (!it->is_directory(ec))
        {
            continue;
        }

        const std::string appIdDir = findAppIdBelowEmulatorDir(it->path());
        if (!appIdDir.empty())
        {
            return appIdDir;
        }
    }

    if (ec)
    {
        LOG_BE(Urgency::Warning, "Scan error: targetId=%d root=%s error=%s", target.targetId, publicDocuments.string().c_str(), ec.message().c_str());
    }

    return "";
}
#endif

/////////////////////////////////////////////////////////////////////

std::string PathScanner::FindNemirtingasDir(const AppIdDirPathScanTarget& target, const std::function<bool()>& shouldStopScanning) const
{
#if defined(_WIN32)
    std::vector<fs::path> scanRoots;
    std::vector<fs::path> candidates;
    if (!target.executableLocation.empty())
    {
        candidates.push_back(fs::path(target.executableLocation).parent_path() / "ngalaxye_settings");
    }

    std::error_code candidateEc;
    for (const fs::path& candidate : candidates)
    {
        if (candidate.empty())
        {
            continue;
        }

        if (fs::exists(candidate, candidateEc) && fs::is_directory(candidate, candidateEc))
        {
            return candidate.string();
        }
        candidateEc.clear();
    }

    if (!target.installationDir.empty())
    {
        scanRoots.emplace_back(target.installationDir);
    }
    if (const char* appData = std::getenv("APPDATA"); appData && *appData)
    {
        scanRoots.emplace_back(appData);
    }
    if (const char* localAppData = std::getenv("LOCALAPPDATA"); localAppData && *localAppData)
    {
        scanRoots.emplace_back(localAppData);
    }
    scanRoots.emplace_back("C:\\Users\\Public");

    for (const fs::path& root : scanRoots)
    {
        std::error_code ec;
        if (!fs::exists(root, ec) || !fs::is_directory(root, ec))
        {
            continue;
        }

        fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
        const fs::recursive_directory_iterator end;
        for (; it != end && !ec; it.increment(ec))
        {
            if (shouldStopScanning && shouldStopScanning())
            {
                break;
            }

            if (it->is_directory(ec) && it->path().filename().string() == "ngalaxye_settings")
            {
                return it->path().string();
            }
        }
    }

    return "";
#else
    std::vector<fs::path> candidates = {};
    if (!target.executableLocation.empty())
    {
        candidates.push_back(fs::path(target.executableLocation).parent_path() / "ngalaxye_settings");
    }

    std::error_code ec;
    for (const fs::path& candidate : candidates)
    {
        if (candidate.empty())
        {
            continue;
        }

        if (fs::exists(candidate, ec) && fs::is_directory(candidate, ec))
        {
            return candidate.string();
        }
    }

    if (target.installationDir.empty() || !fs::exists(target.installationDir, ec) || !fs::is_directory(target.installationDir, ec))
    {
        return "";
    }

    fs::recursive_directory_iterator it(target.installationDir, fs::directory_options::skip_permission_denied, ec);
    fs::recursive_directory_iterator end;
    for (; it != end && !ec; it.increment(ec))
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            break;
        }

        if (!it->is_directory(ec))
        {
            continue;
        }

        if (it->path().filename().string() == "ngalaxye_settings")
        {
            return it->path().string();
        }
    }

    return "";
#endif
}

/////////////////////////////////////////////////////////////////////

std::string PathScanner::FindGogPrefixAppIdDir(const AppIdDirPathScanTarget& target, const std::vector<std::string>& gogIds, const std::function<bool()>& shouldStopScanning) const
{
#if defined(_WIN32)
    if (gogIds.empty())
    {
        return "";
    }

    std::vector<fs::path> scanRoots;
    if (const char* appData = std::getenv("APPDATA"); appData && *appData)
    {
        scanRoots.emplace_back(appData);
    }
    if (const char* localAppData = std::getenv("LOCALAPPDATA"); localAppData && *localAppData)
    {
        scanRoots.emplace_back(localAppData);
    }
    scanRoots.emplace_back("C:\\Users\\Public");

    const std::unordered_set<std::string> idSet(gogIds.begin(), gogIds.end());
    for (const fs::path& root : scanRoots)
    {
        std::error_code ec;
        if (!fs::exists(root, ec) || !fs::is_directory(root, ec))
        {
            continue;
        }

        fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
        const fs::recursive_directory_iterator end;
        for (; it != end && !ec; it.increment(ec))
        {
            if (shouldStopScanning && shouldStopScanning())
            {
                break;
            }

            if (it->is_directory(ec) && idSet.contains(it->path().filename().string()))
            {
                return it->path().string();
            }
        }
    }

    return "";
#else
    if (target.prefixLocation.empty() || gogIds.empty())
    {
        return "";
    }

    std::error_code ec;
    if (!fs::exists(target.prefixLocation, ec) || !fs::is_directory(target.prefixLocation, ec))
    {
        return "";
    }

    const std::unordered_set<std::string> idSet(gogIds.begin(), gogIds.end());
    fs::recursive_directory_iterator it(target.prefixLocation, fs::directory_options::skip_permission_denied, ec);
    fs::recursive_directory_iterator end;
    for (; it != end && !ec; it.increment(ec))
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            break;
        }

        if (!it->is_directory(ec))
        {
            continue;
        }

        if (ShouldSkipLinuxPrefixScanDirectory(*it, ec))
        {
            it.disable_recursion_pending();
            continue;
        }

        if (!idSet.contains(it->path().filename().string()))
        {
            continue;
        }

        return it->path().string();
    }

    return "";
#endif
}

/////////////////////////////////////////////////////////////////////

std::string PathScanner::FindTenokeDir(const AppIdDirPathScanTarget& target, const std::function<bool()>& shouldStopScanning) const
{
    if (target.installationDir.empty())
    {
        return "";
    }

    std::error_code ec;
    if (!fs::exists(target.installationDir, ec) || !fs::is_directory(target.installationDir, ec))
    {
        return "";
    }

    fs::recursive_directory_iterator it(target.installationDir, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator end;
    for (; it != end && !ec; it.increment(ec))
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            break;
        }

        if (!it->is_directory(ec))
        {
            continue;
        }

        if (it->path().filename().string() != "SteamData")
        {
            continue;
        }

        const fs::path achievementFile = it->path() / "user_stats.ini";
        std::error_code fileEc;
        if (fs::is_regular_file(achievementFile, fileEc))
        {
            return it->path().string();
        }
    }

    if (ec)
    {
        LOG_BE(Urgency::Warning, "Scan error: targetId=%d installDir=%s error=%s", target.targetId, target.installationDir.c_str(), ec.message().c_str());
    }

    return "";
}

/////////////////////////////////////////////////////////////////////

std::string PathScanner::FindSovereignDir(const AppIdDirPathScanTarget& target, std::string& achievementFileName, const std::function<bool()>& shouldStopScanning) const
{
    if (target.installationDir.empty())
    {
        return "";
    }

    std::error_code ec;
    if (!fs::exists(target.installationDir, ec) || !fs::is_directory(target.installationDir, ec))
    {
        return "";
    }

    // Search install tree - config and state file may be in different folders
    std::string achievementsDir;
    bool sovereignConfigFound = false;
    SovereignParser parser;
    fs::recursive_directory_iterator it(target.installationDir, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator end;
    for (; it != end && !ec; it.increment(ec))
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            return "";
        }

        const std::string fileName = it->path().filename().string();
        if (fileName != "SOVEREIGN.ini" && fileName != "achievements.ini")
        {
            continue;
        }

        std::error_code fileEc;
        if (!it->is_regular_file(fileEc))
        {
            continue;
        }

        if (fileName == "SOVEREIGN.ini")
        {
            // SOVEREIGN.ini with [Achievements] takes priority over achievements.ini
            if (SovereignParser::HasAchievementsSection(it->path().string()))
            {
                achievementFileName = "SOVEREIGN.ini";
                return it->path().parent_path().string();
            }
            sovereignConfigFound = true;
        }
        if (fileName == "achievements.ini" && achievementsDir.empty() && !parser.Parse(it->path().string()).empty())
        {
            achievementsDir = it->path().parent_path().string();
        }
    }

    if (ec)
    {
        LOG_BE(Urgency::Warning, "Scan error: targetId=%d installDir=%s error=%s", target.targetId, target.installationDir.c_str(), ec.message().c_str());
    }

    // Automatic scan requires SOVEREIGN.ini without [Achievements] to identify achievements.ini
    if (sovereignConfigFound && !achievementsDir.empty())
    {
        achievementFileName = "achievements.ini";
        return achievementsDir;
    }

    return "";
}

/////////////////////////////////////////////////////////////////////

std::string PathScanner::FindALI213Dir(const AppIdDirPathScanTarget& target, const std::function<bool()>& shouldStopScanning) const
{
    std::error_code ec;
    if (!fs::is_directory(target.installationDir, ec) || target.appId.find_first_not_of("0123456789") != std::string::npos)
    {
        return "";
    }

    std::vector<fs::path> profiles;
    std::vector<fs::path> localStatsPaths;
    std::vector<std::string> documentsPlayers;
    const fs::path executableDir = fs::path(target.executableLocation).parent_path();
    std::size_t executableProfileCount = 0;

    // Config and Profile can be in different parts of the install tree
    fs::recursive_directory_iterator it(target.installationDir, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator end;
    for (; it != end && !ec; it.increment(ec))
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            return "";
        }

        std::error_code entryEc;
        const std::string fileName = Utils::ToLower(it->path().filename().string());
        if (fileName == "profile" && it->is_directory(entryEc))
        {
            // Check profiles next to the executable first
            if (!executableDir.empty() && fs::equivalent(it->path().parent_path(), executableDir, entryEc))
            {
                profiles.insert(profiles.begin() + executableProfileCount, it->path());
                ++executableProfileCount;
            }
            else
            {
                profiles.push_back(it->path());
            }
            it.disable_recursion_pending();
            continue;
        }

        if ((fileName != "ali213.ini" && fileName != "valve.ini" && fileName != "steamconfig.ini") || !it->is_regular_file(entryEc))
        {
            continue;
        }

        const std::string configPath = it->path().string();
        if (Utils::ReadIniValue(configPath, "Settings", "AppID") != target.appId)
        {
            continue;
        }

        // SaveType 1 uses Documents. Missing SaveType uses Profile/Stats
        const std::string saveType = Utils::ReadIniValue(configPath, "Settings", "SaveType");
        if (!saveType.empty() && saveType != "0" && saveType != "1")
        {
            continue;
        }

        const std::string playerName = saveType.empty() ? "" : Utils::ReadIniValue(configPath, "Settings", "PlayerName");
        if (!saveType.empty() && (playerName.empty() || playerName == "." || playerName == ".." || playerName.find_first_of("/\\:") != std::string::npos))
        {
            continue;
        }

        if (saveType == "1")
        {
            documentsPlayers.push_back(playerName);
            continue;
        }

        const fs::path statsPath = fs::path(playerName) / "Stats";
        if (std::ranges::find(localStatsPaths, statsPath) == localStatsPaths.end())
        {
            localStatsPaths.insert(saveType.empty() ? localStatsPaths.begin() : localStatsPaths.end(), statsPath);
        }
    }

    if (ec)
    {
        LOG_BE(Urgency::Warning, "Scan error: targetId=%d installDir=%s error=%s", target.targetId, target.installationDir.c_str(), ec.message().c_str());
        return "";
    }

    // Check local profiles before scanning Documents
    const std::string achievementFileName = ALI213Parser().GetFileName();
    for (const fs::path& profile : profiles)
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            return "";
        }
        for (const fs::path& statsPath : localStatsPaths)
        {
            const fs::path directory = profile / statsPath;
            std::error_code fileEc;
            if (fs::is_regular_file(directory / achievementFileName, fileEc))
            {
                const fs::path resolved = fs::canonical(directory, fileEc);
                if (!fileEc)
                {
                    return resolved.string();
                }
            }
        }
    }

    if (documentsPlayers.empty() || (shouldStopScanning && shouldStopScanning()))
    {
        return "";
    }

    auto CheckDocumentsDir = [&](const fs::path& documents) -> std::string
    {
        for (const std::string& player : documentsPlayers)
        {
            for (const char* saveFolder : {"VALVE", "ALI213"})
            {
                const fs::path directory = documents / saveFolder / target.appId / player / "Stats";
                std::error_code fileEc;
                if (fs::is_regular_file(directory / achievementFileName, fileEc))
                {
                    const fs::path resolved = fs::canonical(directory, fileEc);
                    if (!fileEc)
                    {
                        return resolved.string();
                    }
                }
            }
        }
        return "";
    };

#if defined(_WIN32)
    // Check the default Documents location under the user profile
    if (const char* userProfile = std::getenv("USERPROFILE"); userProfile && *userProfile)
    {
        const fs::path documents = fs::path(userProfile) / "Documents";
        const std::string foundDir = CheckDocumentsDir(documents);
        return foundDir;
    }
#else
    fs::recursive_directory_iterator prefixIt(target.prefixLocation, fs::directory_options::skip_permission_denied, ec);
    for (; prefixIt != end && !ec; prefixIt.increment(ec))
    {
        if (shouldStopScanning && shouldStopScanning())
        {
            return "";
        }

        std::error_code entryEc;
        if (!prefixIt->is_directory(entryEc))
        {
            continue;
        }

        // Check Wine Documents aliases before skipping symlinks
        const fs::path& directory = prefixIt->path();
        if (prefixIt.depth() >= 2 && directory.parent_path().parent_path().filename() == "users")
        {
            prefixIt.disable_recursion_pending();
            if (directory.filename() != "Documents" && directory.filename() != "My Documents")
            {
                continue;
            }
            if (const std::string foundDir = CheckDocumentsDir(directory); !foundDir.empty())
            {
                return foundDir;
            }
        }
        else if (ShouldSkipLinuxPrefixScanDirectory(*prefixIt, entryEc))
        {
            prefixIt.disable_recursion_pending();
        }
    }
#endif
    return "";
}

/////////////////////////////////////////////////////////////////////

std::vector<std::string> PathScanner::FindGogIds(const std::string& installationDir) const
{
    std::vector<std::string> ids = {};
    if (installationDir.empty())
    {
        return ids;
    }

    std::error_code ec;
    if (!fs::exists(installationDir, ec) || !fs::is_directory(installationDir, ec))
    {
        return ids;
    }

    std::unordered_set<std::string> seen;
    const std::regex gogFilePattern(R"(^goggame-([0-9]+)\.(hashdb|info)$)", std::regex::icase);

    for (const fs::directory_entry& entry : fs::directory_iterator(installationDir, fs::directory_options::skip_permission_denied, ec))
    {
        if (ec)
        {
            break;
        }

        if (!entry.is_regular_file(ec))
        {
            continue;
        }

        const std::string fileName = entry.path().filename().string();
        std::smatch match;
        if (!std::regex_match(fileName, match, gogFilePattern))
        {
            continue;
        }

        const std::string id = match[1].str();
        if (seen.insert(id).second)
        {
            ids.push_back(id);
        }
    }

    std::ranges::sort(ids);
    return ids;
}

/////////////////////////////////////////////////////////////////////

std::string PathScanner::JoinIds(const std::vector<std::string>& ids) const
{
    std::string joined = "";
    for (const std::string& id : ids)
    {
        if (!joined.empty())
        {
            joined += ",";
        }
        joined += id;
    }
    return joined;
}
