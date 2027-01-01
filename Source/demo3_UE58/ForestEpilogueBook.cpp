#include "ForestEpilogueBook.h"
#include "ForestDawnPages.h"
#include "ForestDisplayText.h"
#include "ForestLanguage.h"
#include "ForestWorkbenchStyle.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace ForestEpilogueBook
{
 using ForestWorkbenchStyle::Font;
 using ForestWorkbenchStyle::Color;
 static FString L(const TCHAR* CN,const TCHAR* EN){return ForestLanguage::Pick(CN,EN);}
 static const FSlateBrush* Plate(int32 Chapter,bool Narrow)
 {
  static TSharedPtr<FSlateDynamicImageBrush> Plates[8];
  auto& PlateBrush=Plates[Chapter+(Narrow?4:0)];
  if(!PlateBrush)
  {
   const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/FString::Printf(TEXT("UI/Textures/Epilogue/Volume%d.png"),Chapter));
   if(!IFileManager::Get().FileExists(*File))return nullptr;
   PlateBrush=MakeShared<FSlateDynamicImageBrush>(FName(*File),FVector2D(1600,900));
   if(Narrow)PlateBrush->SetUVRegion(FBox2f(FVector2f(.5f,0),FVector2f(1,1)));
  }
  return PlateBrush.Get();
 }

 TSharedRef<SWidget> Build(const FVolume& V,int32& TextPage)
 {
  const auto Ink=Color(TEXT("1D3148")),Blue=Color(TEXT("395169")),Ivory=Color(TEXT("FBF2DE")),Gold=Color(TEXT("E6D0A1"));
  const int32 C=FMath::Clamp(V.Chapter,0,3);
  const FString Names[]={L(TEXT("森林与你"),TEXT("The Forest")),TEXT("Natta"),TEXT("Fawnia"),TEXT("Morganna")};
  const FString Roles[]={L(TEXT("旅程终章"),TEXT("Journey's End")),L(TEXT("铁匠"),TEXT("Blacksmith")),L(TEXT("传信人"),TEXT("Messenger")),L(TEXT("小说家"),TEXT("Novelist"))};
  const FString Numerals[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV")};
  const float Offset=V.Narrow?800.f:0.f;
  auto Board=SNew(SOverlay);
  const auto* Art=Plate(C,V.Narrow);
  Board->AddSlot()[SNew(SImage).Image(Art?Art:ForestTheme::Fill()).ColorAndOpacity(Art?FLinearColor::White:Ivory).Visibility(EVisibility::HitTestInvisible)];
  auto Put=[&](float X,float Y,float W,float H,TSharedRef<SWidget> Widget)
  {
   Board->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(X-Offset,Y,0,0)
    [SNew(SBox).WidthOverride(W).HeightOverride(H).Clipping(EWidgetClipping::ClipToBounds)[Widget]];
  };
  auto Label=[](const FString& S,int32 Px,FLinearColor Tint)
  {
   return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Center).VAlign(VAlign_Center)
    [SNew(STextBlock).Text(FText::FromString(S)).Font(Font(Px)).ColorAndOpacity(Tint)];
  };
  static const auto Styles=[](){
   TArray<FButtonStyle> List;
   for(const TCHAR* Hex:{TEXT("00000000"),TEXT("283E56"),TEXT("52687F"),TEXT("203950")})
   {
    FButtonStyle B;
    B.SetNormal(FSlateRoundedBoxBrush(Color(Hex),1.f,Color(TEXT("DFCAA0")),List.Num()==3?2.f:0.f));
    B.SetHovered(FSlateRoundedBoxBrush(Color(List.IsEmpty()?TEXT("BD9E603D"):TEXT("3F5971")),2.f,Color(TEXT("CAB484")),1.f));
    B.SetPressed(B.Hovered);B.SetDisabled(B.Normal);B.SetNormalPadding(FMargin(0));B.SetPressedPadding(FMargin(0));List.Add(B);
   }
   return List;
  }();
  auto Link=[&](float X,float Y,float W,float H,const FString& S,FLinearColor Tint,TFunction<void()> Action,int Style=0,bool Enabled=true)
  {
   Put(X,Y,W,H,SNew(SButton).ButtonStyle(&Styles[Style]).ContentPadding(FMargin(7,2)).IsEnabled(Enabled)
    .OnClicked_Lambda([Action](){if(Action)Action();return FReply::Handled();})[Label(S,22,Tint)]);
  };
  if(!V.Narrow)
  {
   Put(194,622,500,74,Label(Names[C],55,Ink));
   Put(237,700,414,43,Label(TEXT("—    ")+Roles[C]+TEXT("    —"),22,Blue));
  }
  Put(920,106,460,44,Label(L(TEXT("后日谈　"),TEXT("EPILOGUE   "))+Numerals[C],20,Blue));
  Put(886,151,516,66,Label(V.Narrow?Names[C]:Roles[C],40,Ink));
  // Use the actual Slate block to measure paragraph and sentence breaks, including English wrapping.
  auto Prose=SNew(STextBlock).Tag(TEXT("EndingProse")).Font(Font(23)).ColorAndOpacity(Ink)
    .WrapTextAt(555).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).LineHeightPercentage(1.18f);
  const FString Story=ForestDisplayText::Format(V.Prose,ForestDisplayText::ELayout::Book);
  auto Fits=[&](int Begin,int End){
   Prose->SetText(FText::FromString(Story.Mid(Begin,End-Begin).TrimStartAndEnd()));
   Prose->SlatePrepass(1.f);
   const auto D=Prose->GetDesiredSize();return D.Y<=411 && D.X<=562;
  };
  int32 From=0;
  TArray<FString> Pages;
  for(int End:ForestDawnPages::Breaks(Story,Story.Len(),Fits))
  {
   FString Part=Story.Mid(From,End-From).TrimStartAndEnd();From=End;
   if(!Part.IsEmpty())Pages.Add(MoveTemp(Part));
  }
  if(Pages.IsEmpty())Pages.Add(FString());
  TextPage=FMath::Clamp(TextPage,0,Pages.Num()-1);
  Prose->SetText(FText::FromString(Pages[TextPage]));
  Put(864,226,565,423,Prose);
  const auto Go=V.Navigate;
  const int32 Current=TextPage;
  Link(928,669,137,57,L(TEXT("上一页"),TEXT("Previous")),Blue,[Go,C,Current](){Go(C,Current-1);},0,Current>0);
  Put(1070,669,139,57,Label(FString::Printf(TEXT("%d  /  %d"),Current+1,Pages.Num()),21,Ink));
  Link(1214,669,137,57,L(TEXT("下一页"),TEXT("Next")),Blue,[Go,C,Current](){Go(C,Current+1);},0,Current+1<Pages.Num());
  for(int32 I=0;I<4;++I)
  {
   const float W=I==C?109:79;
   Link(1593-W,235+I*77,W,60,Numerals[I],I==C?Gold:Ivory,[Go,I](){Go(I,0);},I==C?3:2,V.Ready[I]);
  }
  Link(1322,0,150,60,V.History?L(TEXT("合上书"),TEXT("Close book")):L(TEXT("返回"),TEXT("Back")),Ivory,V.Close,1);
  if(!V.Status.IsEmpty())Put(887,728,485,39,Label(V.Status,18,Blue));
  float X=V.Narrow?815:106;
  if(V.History)Link(X,824,168,54,L(TEXT("旅程回顾"),TEXT("Journey record")),Ivory,V.History);
  if(V.Save)Link(X+172,824,196,54,L(TEXT("保存结局快照"),TEXT("Save snapshot")),Ivory,V.Save);
  if(V.Retry)Link(X+172,824,196,54,L(TEXT("重试未完成篇章"),TEXT("Retry missing")),Ivory,V.Retry,1);
  int32 Prev=C-1,Next=C+1;
  while(Prev>=0 && !V.Ready[Prev])--Prev;
  while(Next<4 && !V.Ready[Next])++Next;
  if(Prev>=0)Link(1202,824,157,54,L(TEXT("‹  上一章"),TEXT("‹  Prev. chapter")),Ivory,[Go,Prev](){Go(Prev,0);});
  if(Next<4)Link(1365,824,168,54,L(TEXT("下一章  ›"),TEXT("Next chapter  ›")),Gold,[Go,Next](){Go(Next,0);});
  else if(V.Quit && V.Save)Link(1365,824,168,54,L(TEXT("退出游戏"),TEXT("Quit game")),Gold,V.Quit);
  return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::Both)
   [SNew(SBox).WidthOverride(1600-Offset).HeightOverride(900)[Board]];
 }
}
