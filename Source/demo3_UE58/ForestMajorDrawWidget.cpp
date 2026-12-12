#include "ForestMajorDrawWidget.h"

#include "ForestAlchemy.h"
#include "ForestElementCodex.h"
#include "Engine/World.h"
#include "ForestMajorArt.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
#include "InputCoreTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    TSharedRef<STextBlock> DrawText(const FString& Value, int32 Size, bool bBold = false,
        FLinearColor Color = ForestTheme::Ink)
    {
        return SNew(STextBlock)
            .Text(FText::FromString(ForestLanguage::Display(Value)))
            .Font(ForestTheme::Font(Size, bBold))
            .ColorAndOpacity(Color)
            .AutoWrapText(true);
    }
}

void UForestMajorDrawWidget::Configure(FName CardId, const FString& Name,
    const FString& ShortEffect, int32 Cost, int32 Day, int32 Drawn, int32 Limit,
    bool bFirstDraw)
{
    ShownCardId = CardId;
    ShownName = Name;
    ShownEffect = ShortEffect;
    ShownCost = Cost;
    ShownDay = Day;
    ShownDrawn = Drawn;
    ShownLimit = Limit;
    bShowFirstDrawGuide = bFirstDraw;
    RevealAge = 0.0f;
    Refresh();
}

TSharedRef<SWidget> UForestMajorDrawWidget::RebuildWidget()
{
    SetIsFocusable(true);
    TSharedRef<SWidget> Root = SNew(SOverlay)
        + SOverlay::Slot()
        [SNew(SBorder)
            .BorderImage(ForestTheme::Fill())
            .BorderBackgroundColor(FLinearColor(0.04f, 0.035f, 0.027f, 0.72f))]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(16.0f)
        [SAssignNew(Frame, SBox).WidthOverride(920.0f).HeightOverride(640.0f)
            [SNew(SForestPaperBorder).Padding(FMargin(30.0f, 24.0f, 28.0f, 28.0f))
                [SAssignNew(Body, SVerticalBox)]]];
    Refresh();
    return Root;
}

void UForestMajorDrawWidget::Refresh()
{
    if (!Body.IsValid()) return;
    Body->ClearChildren();
    CardMotion.Reset();

    const int32 SafeLimit = FMath::Max(1, ShownLimit);
    Body->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 12.0f)
        [DrawText(FString::Format(*ForestLanguage::Pick(TEXT("第 {0} 天 · 今天的日运"),TEXT("Day {0} · Today’s fortune")),{ShownDay}), 18, true, ForestTheme::Moss)];

    const float CardHeight = bCompact ? 340.0f : 450.0f;
    const float CardWidth = CardHeight * ForestMajorArt::AspectRatio;
    TSharedRef<SWidget> Card = ForestMajorArt::BrushFor(ShownCardId)
        ? StaticCastSharedRef<SWidget>(SNew(SBorder)
            .BorderImage(ForestTheme::Fill())
            .BorderBackgroundColor(ForestTheme::Edge)
            .Padding(3.0f)
            [SNew(SBox).WidthOverride(CardWidth).HeightOverride(CardHeight)
                [SNew(SImage).Image(ForestMajorArt::BrushFor(ShownCardId))]])
        : StaticCastSharedRef<SWidget>(SNew(SBorder)
            .BorderImage(ForestTheme::Fill())
            .BorderBackgroundColor(ForestTheme::HeaderPaper)
            .Padding(12.0f)
            [SNew(SBox).WidthOverride(CardWidth).HeightOverride(CardHeight)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                [DrawText(ShownCardId.ToString() + TEXT("\n") + ShownName +
                    ForestLanguage::Pick(TEXT("\n\n牌图暂不可用"),TEXT("\n\nCard artwork unavailable")), 16, true)]]);

    TSharedRef<SWidget> Art = SAssignNew(CardMotion, SBox)
        .HAlign(HAlign_Center).VAlign(VAlign_Center)[Card];
    CardMotion->SetRenderOpacity(FMath::Clamp(RevealAge / 0.6f, 0.0f, 1.0f));
    CardMotion->SetRenderTransform(FSlateRenderTransform(
        FVector2D(0.0f, 26.0f * (1.0f - FMath::Clamp(RevealAge / 0.6f, 0.0f, 1.0f)))));

    TSharedRef<SVerticalBox> Details = SNew(SVerticalBox);
    Details->AddSlot().AutoHeight().Padding(0,0,0,12)
        [DrawText(bShowFirstDrawGuide
          ? FString::Format(*ForestLanguage::Pick(TEXT("你获得了今日的「日运」——\n「{0}」。"),TEXT("You have drawn today's fortune:\n{0}.")),{ShownName})
          : ForestLanguage::Pick(TEXT("你抽到了 "),TEXT("You drew "))+ShownCardId.ToString()+TEXT(" · ")+ShownName,27,true)];
    if(bShowFirstDrawGuide)
    {
        Details->AddSlot().AutoHeight().Padding(0,0,0,16)
            [DrawText(ForestLanguage::Pick(TEXT("二十二张大阿卡纳各有其力量。炼药时借用牌中的力量，可以改变材料的合成结果。\n\n先翻开魔法书，看看今天这张牌该怎样使用。"),TEXT("Each of the twenty-two Major Arcana has its own power. Drawing on a card's power when brewing can change how your ingredients combine.\n\nOpen the spellbook and see how to use the card you have drawn today.")),19)];
        Details->AddSlot().AutoHeight().Padding(0,0,0,12)
            [DrawText(ForestLanguage::Pick(TEXT("按 J 打开魔法书，选择「日运牌图鉴」，查看刚抽到的牌。"),TEXT("Press J to open the spellbook's Fortune collection and read about the card you just drew.")),16)];

    }
    else
    {
        Details->AddSlot().AutoHeight().Padding(0,0,0,5)[DrawText(ForestLanguage::Pick(TEXT("这张牌的作用"),TEXT("What this card does")),16,true,ForestTheme::Moss)];
        Details->AddSlot().AutoHeight().Padding(0,0,0,16)[DrawText(ShownEffect.IsEmpty()?ForestLanguage::Pick(TEXT("打开魔法书查看这张牌的具体作用。"),TEXT("Open the spellbook to read the full instructions for this card.")):ShownEffect,19)];
    }
    Details->AddSlot().AutoHeight().Padding(0,0,0,12)
        [DrawText(FString::Format(*ForestLanguage::Pick(TEXT("牌已放进背包「今日大牌」 · 今日已抽 {0} / {1} 张"),TEXT("Stored in Daily Fortunes · Drawn today: {0} / {1}")),{ShownDrawn,SafeLimit}),17,true,ForestTheme::Moss)];
    Details->AddSlot().AutoHeight()[DrawText(ForestLanguage::Pick(TEXT("收起后按 B，可查看已持有的日运。"),TEXT("After closing this panel, press B to view the fortunes in your bag.")),16)];

    TSharedRef<SWidget> Main = bCompact
        ? StaticCastSharedRef<SWidget>(SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 0.0f, 0.0f, 15.0f)[Art]
            + SVerticalBox::Slot().AutoHeight()[Details])
        : StaticCastSharedRef<SWidget>(SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 28.0f, 0.0f)[Art]
            + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[Details]);

    Body->AddSlot().FillHeight(1.0f)
        [SNew(SScrollBox).ScrollBarAlwaysVisible(true)
            + SScrollBox::Slot()[Main]];
    auto Actions=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(12,8));
    if(bShowFirstDrawGuide)Actions->AddSlot()
        [SNew(SButton).Tag(TEXT("FirstFortuneGuide")).ButtonStyle(&ForestTheme::PrimaryButton()).ContentPadding(FMargin(16,10)).OnClicked_Lambda([this](){OpenGuide();return FReply::Handled();})
            [DrawText(ForestLanguage::Pick(TEXT("查看日运图鉴 · J"),TEXT("Open fortune guide · J")),16,true,ForestTheme::OnMoss)]];
    Actions->AddSlot()[SNew(SButton).ButtonStyle(&ForestTheme::PrimaryButton()).ContentPadding(FMargin(22,10)).OnClicked_Lambda([this](){CloseReveal();return FReply::Handled();})
        [DrawText(ForestLanguage::Pick(TEXT("收下日运 · Esc 关闭"),TEXT("Keep this fortune · Esc to close")),16,true,ForestTheme::OnMoss)]];
    Body->AddSlot().AutoHeight().Padding(0,15,0,0)[Actions];

}

void UForestMajorDrawWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
    Super::NativeTick(Geometry, DeltaTime);
    const FVector2D Available = Geometry.GetLocalSize();
    if (Frame.IsValid() && Available.X > 0.0 && Available.Y > 0.0)
    {
        const float Width = FMath::Max(1.0f, FMath::Min(920.0f, static_cast<float>(Available.X) - 32.0f));
        const float Height = FMath::Max(1.0f, FMath::Min(640.0f, static_cast<float>(Available.Y) - 32.0f));
        Frame->SetWidthOverride(Width);
        Frame->SetHeightOverride(Height);
        const bool bShouldCompact = Width < 680.0f;
        if (bCompact != bShouldCompact)
        {
            bCompact = bShouldCompact;
            Refresh();
        }
    }

    RevealAge = FMath::Min(0.6f, RevealAge + FMath::Max(0.0f, DeltaTime));
    if (CardMotion.IsValid())
    {
        const float Phase = FMath::Clamp(RevealAge / 0.6f, 0.0f, 1.0f);
        const float Eased = Phase * Phase * (3.0f - 2.0f * Phase);
        CardMotion->SetRenderOpacity(Eased);
        CardMotion->SetRenderTransform(FSlateRenderTransform(FVector2D(0.0f, 26.0f * (1.0f - Eased))));
    }
}

FReply UForestMajorDrawWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,
    const FKeyEvent& Event)
{
    if (Event.GetKey() == EKeys::J && bShowFirstDrawGuide){OpenGuide();return FReply::Handled();}
    if (Event.GetKey() == EKeys::Escape)
    {
        CloseReveal();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UForestMajorDrawWidget::CloseReveal()
{
    if (Owner.IsValid()) Owner->CloseMajorDrawReveal();
    else RemoveFromParent();
}

void UForestMajorDrawWidget::OpenGuide()
{
 auto* Book=GetWorld()?GetWorld()->GetSubsystem<UForestElementCodex>():nullptr;
 if(!Book||!Owner.IsValid())return;const FName Card=ShownCardId;auto* Alchemy=Owner.Get();
 Alchemy->CloseMajorDrawReveal();Book->SelectMajor(Card);Book->OpenTodayMajors();
}
