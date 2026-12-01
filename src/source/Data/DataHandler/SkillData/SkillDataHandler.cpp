#include "stdafx.h"
#include "SkillDataHandler.h"

#include "SkillDataLoader.h"
#include "SkillDataSaver.h"
#include "SkillDataExportS6E3.h"
#include "Data/GameData/SkillData/SkillStructs.h"
#include "Core/Globals/_struct.h"
#include "Core/Globals/_define.h"
#include "Engine/Object/ZzzInfomation.h"
#include "GameLogic/Skills/MuVoltaSkillOverrides.h"

#ifdef _EDITOR
#include "SkillDataExportAsCSV.h"
#endif

// External references
extern SKILL_ATTRIBUTE* SkillAttribute;

CSkillDataHandler::CSkillDataHandler()
{
}

CSkillDataHandler& CSkillDataHandler::GetInstance()
{
    static CSkillDataHandler instance;
    return instance;
}

SKILL_ATTRIBUTE* CSkillDataHandler::GetSkillAttributes()
{
    return SkillAttribute;
}

SKILL_ATTRIBUTE* CSkillDataHandler::GetSkillAttribute(int index)
{
    if (index >= 0 && index < MAX_SKILLS)
        return &SkillAttribute[index];
    return nullptr;
}

int CSkillDataHandler::GetSkillCount() const
{
    return MAX_SKILLS;
}

bool CSkillDataHandler::Load(wchar_t* fileName)
{
    if (!SkillDataLoader::Load(fileName))
    {
        return false;
    }
#ifndef _EDITOR
    // Not in the editor: it would save the overrides into Skill.bmd.
    GameLogic::Skills::ApplyMuVoltaSkillOverrides(SkillAttribute, MAX_SKILLS);
#endif
    return true;
}

#ifdef _EDITOR
bool CSkillDataHandler::Save(wchar_t* fileName, std::string* outChangeLog)
{
    return SkillDataSaver::Save(fileName, outChangeLog);
}

bool CSkillDataHandler::ExportAsS6E3(wchar_t* fileName)
{
    return SkillDataExportS6E3::SaveLegacy(fileName);
}

bool CSkillDataHandler::ExportToCsv(wchar_t* fileName)
{
    return SkillDataExportAsCSV::ExportToCsv(fileName);
}
#endif
