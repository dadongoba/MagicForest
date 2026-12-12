#pragma once
namespace ForestArchivePolicy
{
 inline bool CanArchive(bool CampaignEnded,bool PendingResult,bool ChineseComplete,bool EnglishComplete)
 {return CampaignEnded&&!PendingResult&&(ChineseComplete||EnglishComplete);}
}
