/////////////////////////////////////////////////////////
// File: PathScannerTests.cpp
// Date: 2026-08-02
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Tests AppId directory path scanner
/////////////////////////////////////////////////////////

#if __has_include(<catch2/catch_test_macros.hpp>)
#include <catch2/catch_test_macros.hpp>
#else
#include <catch2/catch.hpp>
#endif

#include "watcher/PathScanner.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_detectsALI213InTheInstallationTree", "[pathscanner][ali213]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_ali213";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path exeDir = installDir / "Binaries" / "Win64";
    const fs::path configDir = installDir / "Config" / "Steam";
    const fs::path prefix = root / "prefix";
    fs::create_directories(configDir);
    fs::create_directories(prefix);

    fs::path statsDir = exeDir / "Profile" / "Player" / "Stats";
    fs::path alternateStatsDir;
    fs::path exePath = exeDir / "Game.exe";
    bool expectMatch = true;

    SECTION("SteamConfig.ini can be separate from the save")
    {
        std::ofstream(configDir / "SteamConfig.ini") << "[Settings]\nAppID = 123\nPlayerName = Player\nSaveType = 0\n";
        exePath = installDir / "Launcher.exe";
    }
    SECTION("ALI213.ini can use a profile without a player folder")
    {
        std::ofstream(configDir / "ALI213.ini") << "[Settings]\nAppID=123\n";
        statsDir = exeDir / "Profile" / "Stats";
    }
    SECTION("a profile beside the executable wins over another matching profile")
    {
        std::ofstream(configDir / "valve.ini") << "[Settings]\nAppID=123\nPlayerName=Player\nSaveType=0\n";
        const fs::path otherStats = installDir / "Other" / "Profile" / "Player" / "Stats";
        fs::create_directories(otherStats);
        std::ofstream(otherStats / "Achievements.Bin");
    }
    SECTION("two profiles away from the executable return a single match")
    {
        std::ofstream(configDir / "ALI213.ini") << "[Settings]\nAppID=123\nPlayerName=Player\nSaveType=0\n";
        alternateStatsDir = installDir / "Other" / "Profile" / "Player" / "Stats";
        fs::create_directories(alternateStatsDir);
        std::ofstream(alternateStatsDir / "Achievements.Bin");
        exePath = installDir / "Launcher.exe";
    }
    SECTION("an unrelated AppID does not match")
    {
        std::ofstream(configDir / "ALI213.ini") << "[Settings]\nAppID=456\nPlayerName=Player\nSaveType=0\n";
        expectMatch = false;
    }

    fs::create_directories(statsDir);
    std::ofstream(statsDir / "Achievements.Bin");

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), exePath.string(), installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    if (expectMatch)
    {
        REQUIRE(results.size() == 1);
        CHECK(results[0].appidDirFound);
        CHECK(results[0].emulatorType == "ALI213");
        const fs::path foundDir = results[0].appidDirLocation;
        CHECK((foundDir == statsDir || foundDir == alternateStatsDir));
    }
    else
    {
        CHECK(results.empty());
    }

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

#if !defined(_WIN32)
TEST_CASE("pathScanner_detectsALI213InWineDocuments", "[pathscanner][ali213]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_ali213_documents";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path prefixRoot = root / "prefixes";
    const fs::path driveRoot = prefixRoot / "Game" / "windows-volume";
    const fs::path userDir = driveRoot / "users" / "steamuser";
    const fs::path documents = root / "Documents";
    fs::create_directories(installDir);
    fs::create_directories(userDir);
    fs::create_directories(documents);
    fs::create_directory_symlink(documents, userDir / "Documents");
    fs::create_directory_symlink(documents, userDir / "My Documents");

    std::ofstream(installDir / "valve.ini") << "[Settings]\nAppID=123\nPlayerName=Player\nSaveType=1\n";
    PathScanner scanner;

    for (const char* saveFolder : {"VALVE", "ALI213"})
    {
        const fs::path statsDir = documents / saveFolder / "123" / "Player" / "Stats";
        fs::create_directories(statsDir);
        std::ofstream(statsDir / "Achievements.Bin");

        for (const fs::path& prefix : {driveRoot, prefixRoot})
        {
            scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", installDir.string(), ""}});
            const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();
            REQUIRE(results.size() == 1);
            CHECK(results[0].appidDirFound);
            CHECK(results[0].emulatorType == "ALI213");
            CHECK(fs::path(results[0].appidDirLocation) == statsDir);
        }

        fs::remove_all(statsDir);
    }

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////
#endif

TEST_CASE("pathScanner_detectsNemirtingasBelowInstallationDir", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_nemirtingas";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path exeDir = installDir / "Binaries" / "Win64";
    fs::create_directories(exeDir / "ngalaxye_settings");
    const fs::path exePath = installDir / "Launcher.exe";
    {
        std::ofstream file(exePath);
        file << "";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", root.string(), exePath.string(), installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].targetId == 123);
    CHECK(results[0].appidDirFound);
    CHECK(results[0].emulatorType == "GOG-N");
    CHECK(fs::path(results[0].appidDirLocation).filename() == "ngalaxye_settings");

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_skipsGogScanWhenInstallationDirEmpty", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_gog_disabled";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path prefix = root / "prefix";
    fs::create_directories(installDir / "ngalaxye_settings");
    fs::create_directories(prefix / "Goldberg" / "123");
    const fs::path exePath = installDir / "Game.exe";
    {
        std::ofstream file(exePath);
        file << "";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), exePath.string(), "", ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].targetId == 123);
    CHECK(results[0].appidDirFound);
    CHECK(results[0].emulatorType == "GOLDBERG");
    CHECK(fs::path(results[0].appidDirLocation).filename() == "123");

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_detectsTenokeSteamDataBelowInstallationDir", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_tenoke_root";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path steamDataDir = installDir / "SteamData";
    const fs::path prefix = root / "prefix";
    fs::create_directories(steamDataDir);
    fs::create_directories(prefix);
    {
        std::ofstream file(steamDataDir / "user_stats.ini");
        file << "[ACHIEVEMENTS]\n";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].targetId == 123);
    CHECK(results[0].appidDirFound);
    CHECK(results[0].emulatorType == "Tenoke");
    CHECK(fs::path(results[0].appidDirLocation) == steamDataDir);

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_detectsNestedTenokeSteamDataBelowInstallationDir", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_tenoke_nested";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path steamDataDir = installDir / "Sub" / "SteamData";
    const fs::path prefix = root / "prefix";
    fs::create_directories(steamDataDir);
    fs::create_directories(prefix);
    {
        std::ofstream file(steamDataDir / "user_stats.ini");
        file << "[ACHIEVEMENTS]\n";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].targetId == 123);
    CHECK(results[0].appidDirFound);
    CHECK(results[0].emulatorType == "Tenoke");
    CHECK(fs::path(results[0].appidDirLocation) == steamDataDir);

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_ignoresTenokeSteamDataWithoutUserStats", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_tenoke_missing_file";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path prefix = root / "prefix";
    fs::create_directories(installDir / "SteamData");
    fs::create_directories(prefix);

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    CHECK(results.empty());

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_skipsTenokeWhenInstallationDirEmpty", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_tenoke_disabled";
    fs::remove_all(root);
    const fs::path prefix = root / "prefix";
    fs::create_directories(prefix / "Game" / "SteamData");
    {
        std::ofstream file(prefix / "Game" / "SteamData" / "user_stats.ini");
        file << "[ACHIEVEMENTS]\n";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", "", ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    CHECK(results.empty());

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_prefersNemirtingasOverTenokeInInstallationDir", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_gogn_before_tenoke";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path prefix = root / "prefix";
    fs::create_directories(installDir / "ngalaxye_settings");
    fs::create_directories(installDir / "SteamData");
    fs::create_directories(prefix);
    {
        std::ofstream file(installDir / "SteamData" / "user_stats.ini");
        file << "[ACHIEVEMENTS]\n";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].appidDirFound);
    CHECK(results[0].emulatorType == "GOG-N");
    CHECK(fs::path(results[0].appidDirLocation).filename() == "ngalaxye_settings");

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_detectsSovereignAtInstallationRoot", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_sovereign_root";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path prefix = root / "prefix";
    fs::create_directories(installDir);
    fs::create_directories(prefix);
    {
        std::ofstream file(installDir / "SOVEREIGN.ini");
        file << "[Achievements]\nTRAITOR_LORD=1785652344\n";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].targetId == 123);
    CHECK(results[0].appidDirFound);
    CHECK(results[0].emulatorType == "SOVEREIGN");
    CHECK(results[0].achievementFileName == "SOVEREIGN.ini");
    CHECK(fs::path(results[0].appidDirLocation) == installDir);

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_detectsSovereignBelowInstallationDir", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_sovereign_nested";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path configDir = installDir / "Binaries" / "Win64";
    const fs::path prefix = root / "prefix";
    fs::create_directories(configDir);
    fs::create_directories(prefix);
    {
        std::ofstream file(configDir / "SOVEREIGN.ini");
        file << "[Achievements]\nTRAITOR_LORD=0\n";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].emulatorType == "SOVEREIGN");
    CHECK(results[0].achievementFileName == "SOVEREIGN.ini");
    CHECK(fs::path(results[0].appidDirLocation) == configDir);

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_ignoresUnidentifiedOrDisabledSovereign", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_sovereign_missing";
    fs::remove_all(root);
    const fs::path missingDir = root / "missing";
    const fs::path configOnlyDir = root / "config-only";
    const fs::path prefix = root / "prefix";
    fs::create_directories(missingDir);
    fs::create_directories(configOnlyDir);
    fs::create_directories(prefix);
    {
        std::ofstream file(missingDir / "achievements.ini");
        file << "[TRAITOR_LORD]\nUnlocked=0\n";
    }
    {
        std::ofstream file(configOnlyDir / "SOVEREIGN.ini");
        file << "[Game]\nAppID=784150\n";
    }
    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", missingDir.string(), ""}});
    CHECK(scanner.ScanOnceForAppIdDir().empty());
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", configOnlyDir.string(), ""}});
    CHECK(scanner.ScanOnceForAppIdDir().empty());
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", "", ""}});
    CHECK(scanner.ScanOnceForAppIdDir().empty());

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_findsSovereignAchievementFilesAcrossInstallationTree", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_sovereign_sections";
    fs::remove_all(root);
    const fs::path nestedInstallDir = root / "nested";
    const fs::path configDir = nestedInstallDir / "config";
    const fs::path achievementsDir = nestedInstallDir / "achievements";
    const fs::path rootInstallDir = root / "at-root";
    const fs::path sovereignInstallDir = root / "in-config";
    const fs::path prefix = root / "prefix";
    fs::create_directories(configDir);
    fs::create_directories(achievementsDir);
    fs::create_directories(rootInstallDir);
    fs::create_directories(sovereignInstallDir);
    fs::create_directories(prefix);
    {
        std::ofstream file(configDir / "SOVEREIGN.ini");
        file << "[Game]\nAppID=784150\n";
    }
    {
        std::ofstream file(achievementsDir / "achievements.ini");
        file << "[TRAITOR_LORD]\nUnlocked=0\n";
    }
    {
        std::ofstream file(rootInstallDir / "SOVEREIGN.ini");
        file << "[Game]\nAppID=784150\n";
    }
    {
        std::ofstream file(rootInstallDir / "achievements.ini");
        file << "[TRAITOR_LORD]\nUnlocked=1785652344\n";
    }
    {
        std::ofstream file(sovereignInstallDir / "SOVEREIGN.ini");
        file << "[Achievements]\nTRAITOR_LORD=1785652344\n";
    }
    {
        std::ofstream file(sovereignInstallDir / "achievements.ini");
        file << "[TRAITOR_LORD]\nUnlocked=0\n";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", nestedInstallDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> nestedResults = scanner.ScanOnceForAppIdDir();
    REQUIRE(nestedResults.size() == 1);
    CHECK(nestedResults[0].emulatorType == "SOVEREIGN");
    CHECK(nestedResults[0].achievementFileName == "achievements.ini");
    CHECK(fs::path(nestedResults[0].appidDirLocation) == achievementsDir);

    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", rootInstallDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> rootResults = scanner.ScanOnceForAppIdDir();
    REQUIRE(rootResults.size() == 1);
    CHECK(rootResults[0].emulatorType == "SOVEREIGN");
    CHECK(rootResults[0].achievementFileName == "achievements.ini");
    CHECK(fs::path(rootResults[0].appidDirLocation) == rootInstallDir);

    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", sovereignInstallDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> sovereignResults = scanner.ScanOnceForAppIdDir();
    REQUIRE(sovereignResults.size() == 1);
    CHECK(sovereignResults[0].emulatorType == "SOVEREIGN");
    CHECK(sovereignResults[0].achievementFileName == "SOVEREIGN.ini");
    CHECK(fs::path(sovereignResults[0].appidDirLocation) == sovereignInstallDir);

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_prefersExistingInstallDirEmulatorsOverSovereign", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_sovereign_priority";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path prefix = root / "prefix";
    fs::create_directories(installDir / "SteamData");
    fs::create_directories(installDir / "ngalaxye_settings");
    fs::create_directories(prefix);
    {
        std::ofstream file(installDir / "SOVEREIGN.ini");
        file << "[Achievements]\n";
    }
    {
        std::ofstream file(installDir / "SteamData" / "user_stats.ini");
        file << "[ACHIEVEMENTS]\n";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> nemirtingasResults = scanner.ScanOnceForAppIdDir();
    REQUIRE(nemirtingasResults.size() == 1);
    CHECK(nemirtingasResults[0].emulatorType == "GOG-N");

    fs::remove_all(installDir / "ngalaxye_settings");
    const std::vector<AppIdDirPathScanResult> tenokeResults = scanner.ScanOnceForAppIdDir();
    REQUIRE(tenokeResults.size() == 1);
    CHECK(tenokeResults[0].emulatorType == "Tenoke");

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

#if !defined(_WIN32)
TEST_CASE("pathScanner_detectsReloadedWineProgramDataSteamStatsDir", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_rld";
    fs::remove_all(root);
    const fs::path scanRoot = root / "selected_root";
    const fs::path driveC = scanRoot / "things" / "Heroic" / "Prefixes" / "Game123" / "drive_c";
    const fs::path statsDir = driveC / "ProgramData" / "Steam" / "UserA" / "217980" / "stats";
    fs::create_directories(statsDir);
    fs::create_directories(driveC / "ProgramData" / "Steam" / "UserA" / "999999" / "stats");
    fs::create_directories(driveC / "ProgramData" / "Steam" / "UserB" / "217980" / "stats");
    {
        std::ofstream file(statsDir / "achievements.ini");
        file << "";
    }
    {
        std::ofstream file(driveC / "ProgramData" / "Steam" / "UserA" / "999999" / "stats" / "achievements.ini");
        file << "";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{217, "217980", scanRoot.string(), "", "", ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].targetId == 217);
    CHECK(results[0].appidDirFound);
    CHECK(results[0].emulatorType == "RLD");
    CHECK(fs::path(results[0].appidDirLocation) == statsDir);

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_ignoresReloadedShapeWithoutAchievementFile", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_rld_missing_file";
    fs::remove_all(root);
    const fs::path scanRoot = root / "selected_root";
    const fs::path driveC = scanRoot / "things" / "Heroic" / "Prefixes" / "Game123" / "drive_c";
    fs::create_directories(driveC / "ProgramData" / "Steam" / "UserA" / "217980" / "stats");
    fs::create_directories(driveC / "ProgramData" / "Steam" / "UserA" / "999999" / "stats");
    {
        std::ofstream file(driveC / "ProgramData" / "Steam" / "UserA" / "999999" / "stats" / "achievements.ini");
        file << "";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{217, "217980", scanRoot.string(), "", "", ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    CHECK(results.empty());

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_ignoresAppIdDirBelowUnknownParent", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_unknown_parent";
    fs::remove_all(root);
    const fs::path prefix = root / "prefix";
    fs::create_directories(prefix / "SomeOtherFolder" / "123");

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", "", ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    CHECK(results.empty());

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_ignoresReloadedNamedGenericAppIdDir", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_reloaded_generic";
    fs::remove_all(root);
    const fs::path prefix = root / "prefix";
    fs::create_directories(prefix / "RELOADED" / "217980" / "stats");
    {
        std::ofstream file(prefix / "RELOADED" / "217980" / "stats" / "achievements.ini");
        file << "";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{217, "217980", prefix.string(), "", "", ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    CHECK(results.empty());

    fs::remove_all(root);
}

/////////////////////////////////////////////////////////////////////

TEST_CASE("pathScanner_skipsLinuxPrefixLoopAndDosdevicesDirs", "[pathscanner]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_linux_prefix_guards";
    fs::remove_all(root);
    const fs::path prefix = root / "prefix";
    fs::create_directories(prefix / "dosdevices" / "Goldberg" / "123");
    fs::create_directories(prefix / "drive_c" / "users" / "steamuser" / "Goldberg" / "123");
    fs::create_directory_symlink(".", prefix / "pfx");

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{123, "123", prefix.string(), "", "", ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 1);
    CHECK(results[0].targetId == 123);
    CHECK(results[0].appidDirFound);
    CHECK(results[0].emulatorType == "GOLDBERG");
    CHECK(fs::path(results[0].appidDirLocation).string().find("dosdevices") == std::string::npos);
    CHECK(fs::path(results[0].appidDirLocation).string().find("pfx") == std::string::npos);

    fs::remove_all(root);
}
#endif

/////////////////////////////////////////////////////////////////////

// Disabled while FindGogPrefixAppIdDir() is intentionally not used.
// Current scanner only records GOG IDs; prefix-dir matching was parked due false-positive risk.
TEST_CASE("pathScanner_collectsGogIdsAndMatchesPrefixAchievementDir", "[pathscanner][.]")
{
    const fs::path root = "/tmp/lymalink_pathscanner_gog_ids";
    fs::remove_all(root);
    const fs::path installDir = root / "Game";
    const fs::path prefix = root / "prefix";
    fs::create_directories(installDir);
    fs::create_directories(installDir / "Nested");
    fs::create_directories(prefix / "users" / "steamuser" / "AppData" / "1986509485");
    {
        std::ofstream file(installDir / "goggame-1986509485.hashdb");
        file << "";
    }
    {
        std::ofstream file(installDir / "goggame-200.info");
        file << "";
    }
    {
        std::ofstream file(installDir / "Nested" / "goggame-999.info");
        file << "";
    }

    PathScanner scanner;
    scanner.SetTargets({AppIdDirPathScanTarget{456, "456", prefix.string(), (installDir / "Game.exe").string(), installDir.string(), ""}});
    const std::vector<AppIdDirPathScanResult> results = scanner.ScanOnceForAppIdDir();

    REQUIRE(results.size() == 2);
    CHECK(results[0].targetId == 456);
    CHECK_FALSE(results[0].appidDirFound);
    CHECK(results[0].dataOpt == "1986509485,200");
    CHECK(results[1].targetId == 456);
    CHECK(results[1].appidDirFound);
    CHECK(results[1].emulatorType == "GOG-N");
    CHECK(results[1].dataOpt == "1986509485,200");
    CHECK(fs::path(results[1].appidDirLocation).filename() == "1986509485");

    fs::remove_all(root);
}
