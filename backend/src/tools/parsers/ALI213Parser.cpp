/////////////////////////////////////////////////////////
// File: ALI213Parser.cpp
// Date: 2026-12-27
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Implements parser for ALI213 achievement files
//
// Format:
// [ACHIEVEMENT_KEY]
// HaveAchieved=1
// HaveAchievedTime=1798325725
/////////////////////////////////////////////////////////

#include "ALI213Parser.h"
#include "../Utils.h"

#include <fstream>

/////////////////////////////////////////////////////////////////////

ALI213Parser::ALI213Parser()
{
    // Constructor
}

ALI213Parser::~ALI213Parser()
{
    // Destructor
}

/////////////////////////////////////////////////////////////////////
////////////////////////////// PUBLIC ///////////////////////////////
/////////////////////////////////////////////////////////////////////

std::string ALI213Parser::GetFileName() const
{
    return "Achievements.Bin";
}

/////////////////////////////////////////////////////////////////////

std::vector<AchievementData> ALI213Parser::Parse(const std::string& filePath)
{
    std::vector<AchievementData> results;

    std::ifstream file(filePath);
    if (!file.is_open())
    {
        return results;
    }

    AchievementData current{};
    bool hasAchievementState = false;
    int64_t fallbackUnlockTime = 0;
    auto FlushCurrent = [&]()
    {
        if (!current.key.empty() && hasAchievementState)
        {
            // Prefer HaveAchievedTime when it has a timestamp
            if (current.unlockTime == 0)
            {
                current.unlockTime = fallbackUnlockTime;
            }
            results.push_back(current);
        }
    };

    std::string line;
    while (std::getline(file, line))
    {
        // Strip the UTF-8 BOM before checking for a section header
        if (line.starts_with("\xEF\xBB\xBF"))
        {
            line.erase(0, 3);
        }
        line = Utils::TrimWhitespace(line);
        if (line.empty() || line[0] == ';' || line[0] == '#')
        {
            continue;
        }

        if (line.front() == '[' && line.back() == ']')
        {
            FlushCurrent();
            current = {};
            current.key = Utils::TrimWhitespace(line.substr(1, line.size() - 2));
            hasAchievementState = false;
            fallbackUnlockTime = 0;
            continue;
        }

        const size_t equals = line.find('=');
        if (current.key.empty() || equals == std::string::npos)
        {
            continue;
        }

        const std::string key = Utils::TrimWhitespace(line.substr(0, equals));
        const std::string value = Utils::TrimWhitespace(line.substr(equals + 1));
        if (key == "HaveAchieved")
        {
            hasAchievementState = value == "0" || value == "1";
            current.achieved = value == "1";
        }
        else if (key == "HaveAchievedTime" || key == "HaveHaveAchievedTime")
        {
            int64_t& unlockTime = key == "HaveAchievedTime" ? current.unlockTime : fallbackUnlockTime;
            unlockTime = value.find_first_not_of("0123456789") == std::string::npos ? Utils::ToInt64(value) : 0;
        }
    }

    FlushCurrent();
    return results;
}
