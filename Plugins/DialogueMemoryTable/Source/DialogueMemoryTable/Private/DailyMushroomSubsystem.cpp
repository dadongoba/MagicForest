#include "DailyMushroomSubsystem.h"
#include "DialogueSessionStorage.h"
#include "AlchemyCampaignPolicy.h"
#include "DailyResourceValuePolicy.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "Kismet/GameplayStatics.h"

void UDailyMushroomSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UDialogueSessionStorage>();
    ConfigureSaveSlot(SaveSlotName, SaveUserIndex);
    if(!LoadRegionalValueRules())UE_LOG(LogTemp,Error,TEXT("Daily regional resource value rules are missing or invalid; regional harvesting is unavailable."));
}

bool UDailyMushroomSubsystem::LoadRegionalValueRules()
{
    RegionalValueRules.Reset();
    FString Text;TSharedPtr<FJsonObject> Root;double Version=0;
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectConfigDir()/TEXT("ForestDailyResourceValues.json"))) ||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root ||
       !Root->TryGetNumberField(TEXT("SchemaVersion"),Version) || Version!=1 ||
       !Root->TryGetArrayField(TEXT("Rules"),Rows) || Rows->Num()!=3)return false;
    TArray<FDailyRegionalValueRule> Validated;
    for(const auto& Value:*Rows)
    {
        if(!Value || Value->Type!=EJson::Object)return false;
        const auto Row=Value->AsObject();FString Id,Source,Element,Tags;double Min=0,Max=0,Salt=0;
        if(!Row->TryGetStringField(TEXT("RuleId"),Id) || Id.IsEmpty() ||
           !Row->TryGetStringField(TEXT("SourceId"),Source) || Source.IsEmpty() ||
           !Row->TryGetStringField(TEXT("Element"),Element) ||
           !Row->TryGetNumberField(TEXT("MinimumPip"),Min) || !Row->TryGetNumberField(TEXT("MaximumPip"),Max) ||
           !Row->TryGetNumberField(TEXT("SeedSalt"),Salt) ||
           !FMath::IsFinite(Min) || !FMath::IsFinite(Max) || !FMath::IsFinite(Salt) ||
           Min!=FMath::FloorToDouble(Min) || Max!=FMath::FloorToDouble(Max) || Salt!=FMath::FloorToDouble(Salt) ||
           Min<1 || Max>DailyResourceValuePolicy::MaxPip || Min>Max || Salt<0 || Salt>MAX_int32)return false;
        if(Element!=TEXT("fire") && Element!=TEXT("wind") && Element!=TEXT("water"))return false;
        FDailyRegionalValueRule Rule;Rule.RuleId=FName(*Id);Rule.SourceId=FName(*Source);
        Rule.Element=Element==TEXT("fire")?EAlchemyElement::Fire:Element==TEXT("wind")?EAlchemyElement::Wind:EAlchemyElement::Water;
        const FString Expected=Rule.Element==EAlchemyElement::Fire?TEXT("Region_Fire_Mushroom"):Rule.Element==EAlchemyElement::Wind?TEXT("Region_Wind_Mushroom"):TEXT("Region_Water_Shell");
        if(Source!=Expected || Validated.ContainsByPredicate([&](const auto& R){return R.RuleId==Rule.RuleId || R.SourceId==Rule.SourceId || R.Element==Rule.Element;}))return false;
        Rule.MinimumPip=static_cast<int32>(Min);Rule.MaximumPip=static_cast<int32>(Max);Rule.SeedSalt=static_cast<int32>(Salt);
        Row->TryGetStringField(TEXT("Tags"),Rule.Tags);Validated.Add(Rule);
    }
    RegionalValueRules=MoveTemp(Validated);return true;
}

bool UDailyMushroomSubsystem::GetDailyRegionalResource(const FString& ResourceId,EAlchemyElement Element,FDailyMushroomCardRow& Out) const
{
    Out=FDailyMushroomCardRow();
    const auto* Rule=RegionalValueRules.FindByPredicate([Element](const auto& R){return R.Element==Element;});
    if(!Rule || ResourceId.IsEmpty())return false;
    const int32 Pip=DailyResourceValuePolicy::Roll(CurrentDay,ResourceId,static_cast<int32>(Element),Rule->SeedSalt,Rule->MinimumPip,Rule->MaximumPip);
    if(Pip<1)return false;
    Out.MushroomId=FName(*ResourceId);Out.DisplayName=Rule->SourceId.ToString();Out.Day=CurrentDay;
    // Zone availability remains authoritative; no unapproved rarity/penalty is enabled here.
    Out.bAvailable=true;Out.Element=Element;Out.PipValue=Pip;Out.Tags=Rule->Tags;
    Out.CardId=FName(*FString::Printf(TEXT("regional_day_%d_%s"),CurrentDay,*ResourceId));
    if(Element==EAlchemyElement::Fire)Out.Value.Fire=Pip;
    else if(Element==EAlchemyElement::Wind)Out.Value.Wind=Pip;
    else Out.Value.Water=Pip;
    return true;
}

bool UDailyMushroomSubsystem::ConfigureSaveSlot(const FString& InSlotName, const int32 InUserIndex)
{
    if (InSlotName.IsEmpty())
    {
        return false;
    }

    SaveSlotName = InSlotName;
    SaveUserIndex = FMath::Max(0, InUserIndex);
    Save = nullptr;

    if (UDialogueSessionStorage::Exists(this,SaveSlotName, SaveUserIndex))
    {
        Save = Cast<UDailyMushroomSaveGame>(UDialogueSessionStorage::Load(this,SaveSlotName, SaveUserIndex));
    }

    if (!Save)
    {
        Save = Cast<UDailyMushroomSaveGame>(UGameplayStatics::CreateSaveGameObject(UDailyMushroomSaveGame::StaticClass()));
    }

    CurrentDay = Save ? FMath::Max(1, Save->CurrentDay) : 1;
    if (Save)
    {
        const auto S = AlchemyCampaign::Normalize({CurrentDay, Save->LastConfirmedSynthesisDay, Save->bCampaignCompleted});
        CurrentDay = S.Day;
        Save->LastConfirmedSynthesisDay = S.Confirmed;
        Save->bCampaignCompleted = S.Completed;
        return Persist();
    }
    return Save != nullptr;
}

bool UDailyMushroomSubsystem::Persist()
{
    if (!Save)
    {
        return false;
    }
    Save->CurrentDay = CurrentDay;
    return UDialogueSessionStorage::Save(this,Save, SaveSlotName, SaveUserIndex);
}

int32 UDailyMushroomSubsystem::AdvanceDay()
{
    if (!IsCampaignCompleted() && CurrentDay < AlchemyCampaign::LastDay)
        SetCurrentDay(CurrentDay + 1);
    return CurrentDay;
}

bool UDailyMushroomSubsystem::ConfirmDryPotSynthesis()
{
    return ConfirmSynthesisForDay(CurrentDay);
}

bool UDailyMushroomSubsystem::ConfirmSynthesisForDay(const int32 ReceiptDay, const bool bEndJourney)
{
    if (!Save) return false;
    if (ReceiptDay > Save->LastConfirmedSynthesisDay && (!DayCompletionGate.IsBound() || !DayCompletionGate.Execute(ReceiptDay))) return false;
    const AlchemyCampaign::State Before{CurrentDay, Save->LastConfirmedSynthesisDay, Save->bCampaignCompleted};
    auto After = Before;
    if (!AlchemyCampaign::Confirm(After, ReceiptDay)) return false;
    // A replay acknowledges the original receipt. It cannot change the ending or rewind time.
    if (ReceiptDay <= Before.Confirmed) return true;
    if (bEndJourney) { After.Day = ReceiptDay; After.Completed = true; }
    CurrentDay = After.Day;
    Save->LastConfirmedSynthesisDay = After.Confirmed;
    Save->bCampaignCompleted = After.Completed;
    if (Persist()) return true;
    CurrentDay = Before.Day;
    Save->CurrentDay = Before.Day;
    Save->LastConfirmedSynthesisDay = Before.Confirmed;
    Save->bCampaignCompleted = Before.Completed;
    return false;
}

bool UDailyMushroomSubsystem::SetCurrentDay(const int32 NewDay)
{
    if (!Save || IsCampaignCompleted() || NewDay < 1 || NewDay > AlchemyCampaign::LastDay || NewDay <= Save->LastConfirmedSynthesisDay)
        return false;
    if (NewDay != CurrentDay && (NewDay != CurrentDay + 1 || !DayCompletionGate.IsBound() || !DayCompletionGate.Execute(CurrentDay))) return false;
    const int32 Before = CurrentDay;
    CurrentDay = NewDay;
    if (Persist()) return true;
    CurrentDay = Before;
    Save->CurrentDay = Before;
    return false;
}

const TArray<FName>& UDailyMushroomSubsystem::MushroomCatalog()
{
    static const TArray<FName> Catalog = {
        TEXT("SM_Env_Mushroom_01"), TEXT("SM_Env_Mushroom_02"), TEXT("SM_Env_Mushroom_03"),
        TEXT("SM_Env_Mushroom_04"), TEXT("SM_Env_Mushroom_05"), TEXT("SM_Env_Mushroom_Cap_01"),
        TEXT("SM_Env_Mushroom_Cap_02"), TEXT("SM_Env_Mushroom_Cap_03"), TEXT("SM_Env_Mushroom_Cap_04"),
        TEXT("SM_Env_Mushroom_Small_01"), TEXT("SM_Env_Mushroom_Small_02"), TEXT("SM_Env_Mushroom_Small_03"),
        TEXT("SM_Env_Mushroom_Small_04"), TEXT("SM_Env_Mushroom_Small_05"), TEXT("SM_Env_Mushroom_Small_06"),
        TEXT("SM_Env_Mushroom_Small_07"), TEXT("SM_Env_Mushroom_Small_08"), TEXT("SM_Env_Mushroom_Small_09"),
        TEXT("SM_Env_Mushroom_Small_10")
    };
    return Catalog;
}

int32 UDailyMushroomSubsystem::DailySeed(const int32 Day, const int32 Index)
{
    return FMath::Abs(Day * 92821 + Index * 68917 + 17);
}

EAlchemyElement UDailyMushroomSubsystem::MushroomElementForIndex(const int32 Index)
{
    // Element is a property of the mushroom type. Day changes availability and pip value only.
    static const TArray<EAlchemyElement> Elements = {
        EAlchemyElement::Fire, EAlchemyElement::Wind, EAlchemyElement::Water,
        EAlchemyElement::Fire, EAlchemyElement::Wind, EAlchemyElement::Water,
        EAlchemyElement::Fire, EAlchemyElement::Wind, EAlchemyElement::Water,
        EAlchemyElement::Fire, EAlchemyElement::Wind, EAlchemyElement::Water,
        EAlchemyElement::Fire, EAlchemyElement::Wind, EAlchemyElement::Water,
        EAlchemyElement::Fire, EAlchemyElement::Wind, EAlchemyElement::Water,
        EAlchemyElement::Fire
    };
    return Elements.IsValidIndex(Index) ? Elements[Index] : EAlchemyElement::Fire;
}

FDailyMushroomCardRow UDailyMushroomSubsystem::MakeDefinition(const int32 Day, const int32 Index)
{
    const TArray<FName>& Catalog = MushroomCatalog();
    FDailyMushroomCardRow Definition;
    if (!Catalog.IsValidIndex(Index))
    {
        return Definition;
    }

    FRandomStream Random(DailySeed(Day, Index));
    Definition.MushroomId = Catalog[Index];
    Definition.DisplayName = Catalog[Index].ToString();
    Definition.Day = Day;
    Definition.bAvailable = Random.RandRange(0, 16) < 10;
    Definition.CardId = FName(*FString::Printf(TEXT("mushroom_day_%d_%02d"), Day, Index));
    Definition.Element = MushroomElementForIndex(Index);
    Definition.PipValue = Random.RandRange(1, DailyResourceValuePolicy::MaxPip);
    Definition.Weight = Random.RandRange(1, 3);
    Definition.Tags = TEXT("daily_mushroom,small_card");
    switch (Definition.Element)
    {
    case EAlchemyElement::Fire: Definition.Value.Fire = Definition.PipValue; break;
    case EAlchemyElement::Wind: Definition.Value.Wind = Definition.PipValue; break;
    case EAlchemyElement::Water: Definition.Value.Water = Definition.PipValue; break;
    }
    return Definition;
}

TArray<FDailyMushroomCardRow> UDailyMushroomSubsystem::GetDailyMushrooms() const
{
    TArray<FDailyMushroomCardRow> Result;
    for (int32 Index = 0; Index < MushroomCatalog().Num(); ++Index)
    {
        Result.Add(MakeDefinition(CurrentDay, Index));
    }
    return Result;
}

bool UDailyMushroomSubsystem::GetDailyMushroom(const FName MushroomId, FDailyMushroomCardRow& OutDefinition) const
{
    const int32 Index = MushroomCatalog().Find(MushroomId);
    if (Index == INDEX_NONE)
    {
        OutDefinition = FDailyMushroomCardRow();
        return false;
    }
    OutDefinition = MakeDefinition(CurrentDay, Index);
    return true;
}

bool UDailyMushroomSubsystem::IsMushroomAvailable(const FName MushroomId) const
{
    FDailyMushroomCardRow Definition;
    return GetDailyMushroom(MushroomId, Definition) && Definition.bAvailable;
}

bool UDailyMushroomSubsystem::GetMushroomValue(const FName MushroomId, FAlchemyVector& OutValue) const
{
    FDailyMushroomCardRow Definition;
    if (!GetDailyMushroom(MushroomId, Definition))
    {
        OutValue = FAlchemyVector();
        return false;
    }
    OutValue = Definition.Value;
    return true;
}

TArray<FDailyElementModifierRow> UDailyMushroomSubsystem::GetDailyElementModifierRuleTemplates() const
{
    TArray<FDailyElementModifierRow> Templates;

    FDailyElementModifierRow Block;
    Block.RuleId = TEXT("placeholder_low_score_block");
    Block.ConditionId = TEXT("score_threshold_pending");
    Block.ConditionPlaceholder = TEXT("前一天评分低于阈值（待数值系统定义）");
    Block.EffectPlaceholder = TEXT("次日该角色主导元素暂时无法获取");
    Block.Tags = TEXT("placeholder,low_score,block_element");
    Templates.Add(Block);

    FDailyElementModifierRow Reduce;
    Reduce.RuleId = TEXT("placeholder_low_score_reduce");
    Reduce.ConditionId = TEXT("score_band_pending");
    Reduce.ConditionPlaceholder = TEXT("前一天评分处于惩罚区间（待数值系统定义）");
    Reduce.EffectPlaceholder = TEXT("次日该角色主导元素的可采数量减少");
    Reduce.Tags = TEXT("placeholder,low_score,reduce_availability");
    Templates.Add(Reduce);

    FDailyElementModifierRow Bonus;
    Bonus.RuleId = TEXT("placeholder_high_score_bonus");
    Bonus.ConditionId = TEXT("score_bonus_pending");
    Bonus.ConditionPlaceholder = TEXT("前一天评分达到奖励区间（待数值系统定义）");
    Bonus.EffectPlaceholder = TEXT("次日该角色主导元素增加或增强（待数值系统定义）");
    Bonus.Tags = TEXT("placeholder,high_score,bonus_element");
    Templates.Add(Bonus);

    return Templates;
}

TArray<FDailyElementModifierRow> UDailyMushroomSubsystem::GetElementModifiersForDay(const int32 TargetDay) const
{
    TArray<FDailyElementModifierRow> Result;
    if (!Save || TargetDay < 1)
    {
        return Result;
    }

    for (const FDailyElementModifierRow& Modifier : Save->ElementModifiers)
    {
        if (Modifier.TargetDay == TargetDay)
        {
            Result.Add(Modifier);
        }
    }
    return Result;
}

bool UDailyMushroomSubsystem::AddElementModifier(const FDailyElementModifierRow& Modifier)
{
    if (!Save || Modifier.TargetDay < 1 || Modifier.RuleId.IsNone())
    {
        return false;
    }

    FDailyElementModifierRow Copy = Modifier;
    Copy.AvailabilityScale = FMath::Clamp(Copy.AvailabilityScale, 0.0f, 1.0f);
    Copy.PipValueScale = FMath::Max(0.0f, Copy.PipValueScale);
    Save->ElementModifiers.RemoveAll([&Copy](const FDailyElementModifierRow& Existing)
    {
        return Existing.RuleId == Copy.RuleId && Existing.TargetDay == Copy.TargetDay;
    });
    Save->ElementModifiers.Add(Copy);
    return Persist();
}

bool UDailyMushroomSubsystem::ClearElementModifiersForDay(const int32 TargetDay)
{
    if (!Save || TargetDay < 1)
    {
        return false;
    }
    Save->ElementModifiers.RemoveAll([TargetDay](const FDailyElementModifierRow& Modifier)
    {
        return Modifier.TargetDay == TargetDay;
    });
    return Persist();
}

FString UDailyMushroomSubsystem::GetDayStatusText() const
{
    if (IsCampaignCompleted()) return TEXT("三日旅程已结束");
    int32 AvailableCount = 0;
    for (const FDailyMushroomCardRow& Definition : GetDailyMushrooms())
    {
        AvailableCount += Definition.bAvailable ? 1 : 0;
    }
    return FString::Printf(TEXT("第 %d 天 · 今日可采 %d 种蘑菇"), CurrentDay, AvailableCount);
}
