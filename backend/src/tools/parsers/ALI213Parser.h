/////////////////////////////////////////////////////////
// File: ALI213Parser.h
// Date: 2026-12-27
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Declares parser for ALI213 achievement files
/////////////////////////////////////////////////////////

#pragma once

#include "AchievementParser.h"

class ALI213Parser : public AchievementParser
{
public:
    ALI213Parser();
    ~ALI213Parser() override;

    std::string GetFileName() const override;
    std::vector<AchievementData> Parse(const std::string& filePath) override;
};
