#include "ForestDawnJournal.h"
#include "ForestDawnPages.h"
#include "ForestDisplayText.h"
#include "ForestNarrativePrompt.h"
#include "ForestTerminationNotice.h"
#include "ForestWorkbenchStyle.h"
#include "ForestElementCodex.h"
#include "ForestMinimap.h"
#include "ForestWorldZones.h"
#include "ForestNPCDialogueSubsystem.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "ForestFieldStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

namespace DawnBook
{
 using ForestWorkbenchStyle::Color;
 using ForestWorkbenchStyle::Font;
 using ForestLanguage::Pick;
 const FLinearColor Ink=Color(TEXT("402916")),Pine=Color(TEXT("234b3c")),Rust=Color(TEXT("963b22")),
  Brown=Color(TEXT("754424")),Cream=Color(TEXT("fff1c9")),Rule=Color(TEXT("996c4299"));
 const TCHAR* const Keys[]={TEXT("fire"),TEXT("wind"),TEXT("water")};
 const TCHAR* const Names[]={TEXT("火"),TEXT("风"),TEXT("水")};
 const TCHAR* const English[]={TEXT("Fire"),TEXT("Wind"),TEXT("Water")};
 FString Element(int32 I){return Pick(Names[I],English[I]);}
 struct FCaption {const TCHAR *Task,*TaskEn,*Title,*TitleEn,*Goal,*GoalEn;};
 // Illustrations and headings describe the commission only, never a generated ending.
 const FCaption Captions[]={
 {TEXT("烘干新炉壁"),TEXT("Drying the furnace"),TEXT("半块砖"),TEXT("Half a Brick"),TEXT("新砌的炉壁得从里到外干透，才能开炉。炉膛本来就通风，药里只需要能透进厚砖的热。"),TEXT("The new bricks must dry all the way through. The flue draws well enough. Natta needs heat that reaches the core.")},
 {TEXT("校正旧铁件"),TEXT("Straightening iron"),TEXT("铁砧上的旧物"),TEXT("On the Anvil"),TEXT("旧铁得烧到能在砧上敲正，风只须带走闷气。铁得留住形状，眼下还不到淬水的时候。"),TEXT("Heat must soften the old iron for hammering. A breeze clears the stuffy air. The iron must hold its shape. Quenching comes later.")},
 {TEXT("接合旧铁件"),TEXT("Joining old iron"),TEXT("拆下的旧铁"),TEXT("Salvaged Iron"),TEXT("先把拆下的铁件浸透，洗净缝里的旧污。再用风带动风箱，把接缝烧红，趁热锻接。"),TEXT("Soak the pieces to free dirt from the seams. Wind drives the bellows until the joints are red hot for forge welding.")},
 {TEXT("借风送信"),TEXT("Wind for the sail"),TEXT("比山路快的风"),TEXT("The River Road"),TEXT("水面平静，风得撑满小帆，带得动她和一袋信。船上用不着火，信袋也得保持干燥。"),TEXT("A small sail must carry Fawnia and her mail across still water. The letters must stay dry. No heat is needed.")},
 {TEXT("运送药粉"),TEXT("A cargo of herbs"),TEXT("码头上的药包"),TEXT("At the Landing"),TEXT("货舟沉，需要强风撑帆。包口的封条只要一点水就能贴牢，不能让水浸进药粉里。"),TEXT("The laden boat needs a strong wind. A little moisture seals the packets, but the powder inside must stay dry.")},
 {TEXT("修整歇脚处"),TEXT("A place to rest"),TEXT("林间的屋檐"),TEXT("Under the Eaves"),TEXT("烟道里的积烟要吹净，补屋顶的泥得和透。屋里还得留一份能煨熟热食的火。"),TEXT("Wind must clear the flue, water must soak the clay for the roof, and the fire must simmer a meal.")},
 {TEXT("晾干旧稿"),TEXT("Drying old pages"),TEXT("没写完的那句"),TEXT("An Unfinished Line"),TEXT("潮纸和墨迹得慢慢干透，热度要轻，风刚好能掀起纸角。多添一点水，都可能洇开原来的字。"),TEXT("Gentle heat should dry the ink. A breeze should barely lift the corners. More water could make the words run.")},
 {TEXT("备墨留字"),TEXT("Preparing ink"),TEXT("砚台边"),TEXT("By the Inkstone"),TEXT("先用适量的水把墨研匀，落笔后再用温和的火收干纸页。只留一丝风，免得纸张翻动。"),TEXT("Water is needed to grind the ink. Once the words are down, gentle heat and the faintest breeze dry the page.")},
 {TEXT("把字留在木上"),TEXT("A wooden cover"),TEXT("木封面"),TEXT("The Wooden Cover"),TEXT("水要把纸浆浸透，风要带走新纸的潮气。木封面上的字要烙得清楚，火候又不能烧穿木头。"),TEXT("Water soaks the pulp and wind dries the new sheets. The cover needs heat to brand the wood without burning through.")}
 };
 void Put(SOverlay& P,float X,float Y,float W,float H,TSharedRef<SWidget> Child)
 {
  P.AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(X,Y,0,0)
   [SNew(SBox).WidthOverride(W).HeightOverride(H)[Child]];
 }
 TSharedRef<SWidget> InkBox(FLinearColor Tint)
 {
  return SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Tint);
 }
 TSharedRef<STextBlock> Prose(const FString& S,int32 Px,float Width,FLinearColor Tint=Ink)
 {
  return SNew(STextBlock).Text(FText::FromString(S)).Font(Font(Px)).ColorAndOpacity(Tint)
   .WrapTextAt(Width).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).LineHeightPercentage(1.12f);
 }
 TSharedRef<SWidget> Fit(const FString& S,int32 Px,FLinearColor Tint=Ink,float Width=0,EHorizontalAlignment Align=HAlign_Center)
 {
  return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
   .HAlign(Align).VAlign(VAlign_Center)[Prose(S,Px,Width,Tint)];
 }
 TSharedRef<SWidget> Button(const FString& S,TFunction<void()> Click,int32 Px=22,FLinearColor Tint=Pine,bool Enabled=true)
 {
  return SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
   .IsEnabled(Enabled).HAlign(HAlign_Fill).VAlign(VAlign_Fill).ContentPadding(2)
   .OnClicked_Lambda([Click](){Click();return FReply::Handled();})[Fit(S,Px,Tint)];
 }
 const FSlateBrush* Art(const FString& File,int32 Part=0,int32 Cols=1,int32 Rows=1)
 {
  static TMap<FString,TSharedPtr<FSlateDynamicImageBrush>> Brushes;
  const FString Key=File+FString::Printf(TEXT("_%d_%d_%d"),Part,Cols,Rows);
  if(auto* B=Brushes.Find(Key))return B->Get();
  const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/DawnJournal")/(File+TEXT(".png")));
  if(!IFileManager::Get().FileExists(*Path))return ForestTheme::Fill();
  auto Image=MakeShared<FSlateDynamicImageBrush>(FName(*Path),FVector2D(512,512));
  const FVector2D UV(double(Part%Cols)/Cols,double(Part/Cols)/Rows);
  Image->SetUVRegion(FBox2d(UV,UV+FVector2D(1./Cols,1./Rows)));
  Brushes.Add(Key,Image);return &Image.Get();
 }
 const FForestCodexEntry* Find(UForestElementCodex* Book,int32 I,int32 Value)
 {
  return Book?Book->Entries.FindByPredicate([=](const auto& E){return E.Element==Keys[I] && E.Strength==Value;}):nullptr;
 }
 FString ValueLabel(UForestElementCodex* Book,int32 I,int32 Value)
 {
  const auto* E=Find(Book,I,Value);
  return FString::FromInt(Value)+(E?FString(TEXT("  "))+E->Title:FString());
 }
 FString Difference(int32 Delta)
 {
  if(!Delta)return Pick(TEXT("符合"),TEXT("Match"));
  return FString::Format(*(Delta>0?Pick(TEXT("多 {0}"),TEXT("{0} extra")):Pick(TEXT("少 {0}"),TEXT("{0} short"))),{FMath::Abs(Delta)});
 }
 FString State(int32 I)
 {
  const TCHAR* const StateEn[]={TEXT("Normal"),TEXT("Mild damage"),TEXT("Damaged"),TEXT("Severe damage")};
  return ForestLanguage::IsEnglish()?FString(StateEn[FMath::Clamp(I,0,3)]):ForestOutcome::StateName(I);
 }
 FString Zone(const FForestWorldOutcome& O)
 {
  return O.Region==TEXT("fire")?Pick(TEXT("火区"),TEXT("Fire woods")):O.Region==TEXT("wind")?Pick(TEXT("风区"),TEXT("Wind woods")):Pick(TEXT("水区"),TEXT("Water woods"));
 }
 FString Impact(const FForestWorldOutcome& O,bool Final)
 {
  if(Final)return Pick(TEXT("这是旅程结束时，这片林地留下的模样。"),TEXT("This is how the woods stand at the end of your journey."));
  if(O.NextState==0)return Pick(TEXT("入口和两片采集地都可以照常采集。"),TEXT("Both gathering areas and the entrance are undisturbed."));
  if(O.AvailabilityB<1)return Pick(TEXT("两片采集地的物产都少了些，入口仍可照常采集。"),TEXT("Both areas have fewer gathering spots. The entrance is unaffected."));
  return Pick(TEXT("采集区 A 的物产有所减少，入口和 B 区仍可照常采集。"),TEXT("Area A has fewer gathering spots. The entrance and area B are unaffected."));
 }
}
using namespace DawnBook;
FString SForestDawnJournal::TaskLabel(int32 Id)
{
 if(Id<1 || Id>static_cast<int32>(UE_ARRAY_COUNT(Captions)))return {};
 const auto& Row=Captions[Id-1];
 return Pick(Row.Task,Row.TaskEn);
}
void SForestDawnJournal::Construct(const FArguments&){SetCanTick(true);}
void SForestDawnJournal::UpdateReceipt(UForestAlchemy& Source,const FForestBrewRecord& Receipt)
{
 Owner=&Source;
 if(ReceiptKey!=Receipt.ReceiptId)
 {
  ReceiptKey=Receipt.ReceiptId;Index=StoryIndex=0;Guide=INDEX_NONE;bMap=bRight=bChooseLanguage=false;Error.Reset();PageSource.Reset();
 }
 const auto All=Source.GetBrewRecords();
 const auto Required=Source.RequiredCommissions(Receipt.Day);
 Records.Reset();
 for(int32 Id:Required)
  if(const auto* R=All.FindByPredicate([&](const auto& I){return I.Day==Receipt.Day && I.CommissionId==Id && I.Result.bValid;}))
   Records.Add(*R);
 if(Records.Num()!=Required.Num())Records.Reset();
 bFinal=Receipt.Day==3 || Source.AllLinesDisconnectedAfter(Receipt.Day);
 Index=FMath::Clamp(Index,0,FMath::Max(Records.Num()-1,0));
 Rebuild();
}
void SForestDawnJournal::Tick(const FGeometry& G,double Time,float Delta)
{
 SCompoundWidget::Tick(G,Time,Delta);
 const FVector2D S=G.GetLocalSize();
 if(S.X<=0 || S.Y<=0 || !Owner.IsValid())return;
 const bool Narrow=S.X<1.22*S.Y;
 const float Scale=G.GetAccumulatedLayoutTransform().GetScale()*FMath::Min(S.X/(Narrow?836.:1672.),S.Y/941.);
 if(Narrow!=bSingle || bEnglish!=ForestLanguage::IsEnglish() || !FMath::IsNearlyEqual(Scale,TextScale,.005f))
 {
  bSingle=Narrow;TextScale=Scale;PageSource.Reset();Rebuild();
 }
}
void SForestDawnJournal::Move(int32 Step)
{
 if(Records.IsEmpty() || !Owner.IsValid())return;
 if(Index+Step>=Records.Num()){Error.Reset();Owner->FinishResult();
  if(Owner.IsValid() && Owner->PendingResult()){Error=ForestLanguage::Display(Owner->Status);Rebuild();}
  return;}
 if(Index+Step<0)return;
 Index+=Step;StoryIndex=0;bRight=bMap=bChooseLanguage=false;Guide=INDEX_NONE;PageSource.Reset();Rebuild();
}
bool SForestDawnJournal::HandleKey(const FKeyEvent& E)
{
 if(E.IsRepeat() || (Owner.IsValid() && (Owner->bNarrativePending || !Owner->IsDayResolved(Owner->GetDay()))))return true;
 const auto Key=E.GetKey();
 if(Key==EKeys::Escape){bMap=bChooseLanguage=false;Guide=INDEX_NONE;Rebuild();return true;}
 if(Key==EKeys::Left || Key==EKeys::Right)
 {
  const int32 Step=Key==EKeys::Right?1:-1;
  if(!bMap && (!bSingle || bRight) && Pages.IsValidIndex(StoryIndex+Step)){StoryIndex+=Step;Rebuild();}
  else if(bSingle && (bRight==(Step<0))){bRight=!bRight;Rebuild();}
  else if(Records.IsValidIndex(Index+Step))Move(Step);
  return true;
 }
 return false;
}
void SForestDawnJournal::Rebuild()
{
 if(!Owner.IsValid())return;
 const bool EnglishNow=ForestLanguage::IsEnglish();
 if(EnglishNow!=bEnglish){bEnglish=EnglishNow;StoryIndex=0;PageSource.Reset();}
 const float W=bSingle?836:1672;
 auto Canvas=SNew(SOverlay);
 Put(*Canvas,0,0,W,941,SNew(SImage).Image(Art(TEXT("book"),bSingle && bRight?1:0,bSingle?2:1)));
 const auto* Receipt=Owner->PendingResult();
 if(Receipt && (Owner->bNarrativePending || !Owner->IsDayResolved(Receipt->Day)))
 {
  // The story and scores stay sealed until every active commission has been delivered.
  bRight=false;
  const auto Required=Owner->RequiredCommissions(Receipt->Day);
  int32 Count=0;
  for(int32 Id:Required)if(Owner->IsCommissionResolved(Id))++Count;
  const float X=bSingle?137:890;
  const float Y=bSingle?405:234;
  Put(*Canvas,155,bSingle?166:252,605,79,Fit(Pick(TEXT("今夜的委托"),TEXT("Tonight's commissions")),35,Pine));
  for(int32 I=0;I<Required.Num();++I)
  {
   const int32 Id=Required[I];
   const FString Name=ForestDialogue::NpcName(ForestOutcome::PersonaForCommission(Id));
   const FString Stage=Owner->IsCommissionResolved(Id)?Pick(TEXT("已封瓶"),TEXT("Sealed")):
    Owner->IsCommissionAccepted(Id)?Pick(TEXT("待调配"),TEXT("To brew")):Pick(TEXT("尚未接取"),TEXT("Not accepted"));
   Put(*Canvas,198,(bSingle?245:350)+I*50,266,48,Fit(Name,24,Ink,0,HAlign_Left));
   Put(*Canvas,468,(bSingle?245:350)+I*50,233,48,Fit(Stage,21,Brown));
  }
  Put(*Canvas,X,Y,545,68,Fit(FString::Printf(TEXT("%d / %d"),Count,Required.Num()),33,Pine));
  const FString Progress=Count==Required.Num()?Pick(TEXT("天快亮了。药效正慢慢显现……"),TEXT("Dawn is near. The brews are taking effect…")):
   Pick(TEXT("药已封好。等今晚的委托都交付了，破晓时再翻开手札，看看这几瓶药起了什么作用。"),TEXT("Your brew is sealed. Finish tonight's commissions to see how the potions worked at dawn."));
  Put(*Canvas,X,Y+79,548,142,Fit(Progress,24,Ink,540));
  if(Owner->bNarrativePending && Count<Required.Num())Put(*Canvas,X,Y+225,543,66,Fit(Pick(TEXT("正在封存……"),TEXT("Sealing…")),21,Brown));
  if(!Owner->bNarrativePending)
  {
   Put(*Canvas,X,Y+225,543,66,Button(Pick(TEXT("继续今日委托  ›"),TEXT("Continue tonight's work  ›")),[this](){if(Owner.IsValid())Owner->FinishResult();},24));
   Put(*Canvas,X,Y+298,548,69,Fit(ForestLanguage::Display(Owner->Status),17,Rust,530));
  }
 }
 else if(Records.IsValidIndex(Index))
 {
  const auto& R=Records[Index];
  if(!bSingle || !bRight){auto L=SNew(SOverlay);Summary(*L,R);Put(*Canvas,153,110,623,670,L);}
  if(!bSingle || bRight)
  {
   auto Right=SNew(SOverlay);if(bMap)Region(*Right,R);else Story(*Right,R);
   Put(*Canvas,bSingle?60:896,110,623,670,Right);
  }
  Navigation(*Canvas,W);
 }
 else Put(*Canvas,160,355,536,170,Button(Pick(TEXT("重新读取委托结果"),TEXT("Reload results")),[this](){if(Owner.IsValid())Owner->RefreshUI();}));
 ChildSlot[SNew(SOverlay)
  +SOverlay::Slot()[InkBox(Color(TEXT("17231A")))]
  +SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
   [SNew(SBox).WidthOverride(W).HeightOverride(941)[Canvas]]]];
}

void SForestDawnJournal::Summary(SOverlay& P,const FForestBrewRecord& R)
{
 const int32 Row=ForestDawnPages::IllustrationRow(R.CommissionId,R.Day);
 if(Row<0)return;
 const auto& Desc=Captions[R.CommissionId-1];
 const auto& O=R.WorldOutcome;
 auto* Book=Owner->GetWorld()->GetSubsystem<UForestElementCodex>();
 if(Book)Book->EnsureLanguage();
 const auto& T=R.Result.Target;const auto& A=R.Result.Actual;
 const int32 Target[]={T.Fire,T.Wind,T.Water},Actual[]={A.Fire,A.Wind,A.Water};
 const FString Name=ForestDialogue::NpcName(ForestOutcome::PersonaForCommission(R.CommissionId));
 if(Guide!=INDEX_NONE)
 {
  Put(P,70,15,483,62,Fit(Pick(TEXT("药性图鉴"),TEXT("Element guide")),35,Pine));
  for(int32 I=0;I<3;++I)
  {
   if(I==Guide)Put(P,67+170*I,81,149,58,InkBox(Color(TEXT("875c3225"))));
   Put(P,70+170*I,84,50,50,SNew(SImage).Image(ForestTheme::ElementIcon(I)));
   Put(P,121+170*I,84,91,50,Button(Element(I),[this,I](){Guide=I;Rebuild();}));
  }
  auto Scroll=SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle());
  auto Explain=[&](const FString& What,int V)
  {
   Scroll->AddSlot().Padding(0,17,0,8)[Prose(What+TEXT("   ")+Element(Guide)+TEXT(" ")+ValueLabel(Book,Guide,V),24,592,Brown)];
   const auto* Entry=Find(Book,Guide,V);
   const FString Other=V==0?Pick(TEXT("不额外加入，也不抽走这种元素。"),TEXT("None of this element is added or removed.")):
    V<0?Pick(TEXT("药剂会抽走这种元素。"),TEXT("The brew draws this element out.")):
    Pick(TEXT("图鉴只收录了一到十档，请以实际药性为准。"),TEXT("The guide covers levels one through ten. The measured strength is shown above."));
   Scroll->AddSlot()[Prose(Entry?Entry->Description:Other,21,590)];
  };
  if(Target[Guide]==Actual[Guide])Explain(Pick(TEXT("需要与调出相同"),TEXT("Needed and brewed")),Actual[Guide]);
  else {Explain(Pick(TEXT("需要"),TEXT("Needed")),Target[Guide]);Explain(Pick(TEXT("调出"),TEXT("Brewed")),Actual[Guide]);}
  Put(P,0,149,623,386,Scroll);
  Put(P,155,584,320,60,Button(Pick(TEXT("‹  返回委托"),TEXT("‹  Back to commission")),[this](){Guide=INDEX_NONE;Rebuild();}));
  return;
 }
 const FString Role=Row==0?Pick(TEXT("铁匠"),TEXT("Blacksmith")):Row==1?Pick(TEXT("传信人"),TEXT("Messenger")):Pick(TEXT("小说家"),TEXT("Novelist"));
 const FString Date=bFinal?Pick(TEXT("旅程终章"),TEXT("Journey's end")):FString::Format(*Pick(TEXT("第 {0} 天 · 破晓"),TEXT("DAY {0} · DAWN")),{R.Day+1});
 Put(P,21,0,193,193,SNew(SImage).Image(Art(Name)));
 Put(P,240,16,378,40,Fit(Date,20,Brown,0,HAlign_Left));
 Put(P,240,52,380,76,Fit(Pick(Desc.Task,Desc.TaskEn),bEnglish?35:42,Pine,0,HAlign_Left));
 Put(P,240,130,379,46,Fit(Name+TEXT("   ")+Role,26,Ink,0,HAlign_Left));
 Put(P,0,199,623,103,Fit(Pick(Desc.Goal,Desc.GoalEn),22,Ink,615,HAlign_Left));
 Put(P,0,309,623,44,InkBox(Color(TEXT("a4723026"))));
 const int32 Col[]={0,122,308,494,623};
 // Keep the neighbouring English effect names distinct even at full width.
 for(int32 C=1;C<4;++C)Put(P,Col[C],309,1.4f,224,InkBox(Rule));
 const TCHAR* const Zh[]={TEXT("药性"),TEXT("她需要"),TEXT("你调出"),TEXT("差异")};
 const TCHAR* const En[]={TEXT("Element"),TEXT("Needed"),TEXT("Brewed"),TEXT("Difference")};
 for(int32 C=0;C<4;++C)Put(P,Col[C],309,Col[C+1]-Col[C],44,Fit(Pick(Zh[C],En[C]),20,Brown));
 int32 First=INDEX_NONE;

 for(int32 I=0;I<3;++I)
 {
  const int32 Delta=Actual[I]-Target[I];
  if(Delta)
  {
   if(First==INDEX_NONE)First=I;

  }
  const float Y=353+I*60;
  Put(P,0,Y,623,1,InkBox(Rule));
  Put(P,4,Y+6,48,48,SNew(SImage).Image(ForestTheme::ElementIcon(I)));
  Put(P,52,Y,70,60,Fit(Element(I),21));
  Put(P,Col[1]+9,Y,Col[2]-Col[1]-18,60,Fit(ValueLabel(Book,I,Target[I]),22));
  Put(P,Col[2]+9,Y,Col[3]-Col[2]-18,60,Fit(ValueLabel(Book,I,Actual[I]),22));
  Put(P,494,Y,129,60,Fit(Difference(Delta),21,Delta?Rust:Pine));
  Put(P,0,Y,623,60,SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
   .ToolTipText(FText::FromString(Pick(TEXT("查阅药性图鉴"),TEXT("Compare effects"))))
   .OnClicked_Lambda([this,I](){Guide=I;Rebuild();return FReply::Handled();}));
 }
 Put(P,0,533,623,1,InkBox(Rule));
 const int32 Grade=FMath::Clamp(O.Grade,0,4);
 const TCHAR* const Grades[]={TEXT("Exact match"),TEXT("Fulfilled"),TEXT("Off target"),TEXT("Wide miss"),TEXT("Trust lost")};
 const FLinearColor Tint=Grade<=1?Pine:Rust;
 const FString Label=O.Revision?(bEnglish?FString(Grades[Grade]):(Grade==4?FString(TEXT("不再委托")):ForestOutcome::GradeName(Grade))):ForestLanguage::Display(R.Result.Verdict);
 Put(P,85,555,149,49,SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Tint).Padding(1.5f)
  [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Color(TEXT("f8dcaa"))).Padding(4)[Fit(Label,22,Tint)]]);
 const FString Note=ForestNarrativePrompt::PublicResult(R,bEnglish);
 Put(P,252,537,370,92,Fit(Note,20,Ink,368,HAlign_Left));
 Put(P,330,629,292,42,Button(Pick(TEXT("查阅药性图鉴  ›"),TEXT("Element guide  ›")),[this,First,Row](){Guide=First==INDEX_NONE?Row:First;Rebuild();},21));
}

void SForestDawnJournal::SetStory(const FString& Source)
{
 if(PageSource==Source && !Pages.IsEmpty())return;
 PageSource=Source;Pages.Reset();
 // Budget for the page controls before measuring. Never estimate CJK lines with a character count.
 auto Probe=Prose(TEXT(""),22,610);
 auto Fits=[&](int Start,int End)
 {
  Probe->SetText(FText::FromString(Source.Mid(Start,End-Start).TrimStartAndEnd()));
  Probe->SlatePrepass(TextScale);
  const FVector2D Extent=Probe->GetDesiredSize();
  return Extent.Y<=209.f && Extent.X<=620.f;
 };
 int Start=0;
 for(int End:ForestDawnPages::Breaks(Source,Source.Len(),Fits))
 {
  const FString Part=Source.Mid(Start,End-Start).TrimStartAndEnd();
  if(!Part.IsEmpty())Pages.Add(Part);
  Start=End;
 }
 if(Pages.IsEmpty())Pages.Add(FString());
 StoryIndex=FMath::Clamp(StoryIndex,0,Pages.Num()-1);
}
void SForestDawnJournal::Story(SOverlay& P,const FForestBrewRecord& R)
{
 const int32 Row=ForestDawnPages::IllustrationRow(R.CommissionId,R.Day);
 if(Row<0)return;
 const auto& D=Captions[R.CommissionId-1];
 const auto& O=R.WorldOutcome;
 Put(P,40,0,530,63,Fit(Pick(D.Title,D.TitleEn),37,Pine));
 Put(P,56,66,510,170,SNew(SImage).Image(Art(FString::Printf(TEXT("Day%d"),R.Day),Row,1,3))
  .ColorAndOpacity(Color(TEXT("ffe6bc"))));
 if(!R.bNarrativeFallback)Owner->EnsureEnglishHistory(R.ReceiptId);
 const bool Missing=!R.bNarrativeFallback && R.NarrativeFor(bEnglish).IsEmpty() && !R.NarrativeFor(!bEnglish).IsEmpty();
 const bool Waiting=Owner->IsHistoryTranslationPending(R.ReceiptId);
 FString Text=R.NarrativeFor(bEnglish);
 if(Missing)Text=Waiting?Pick(TEXT("正在翻译这段故事……"),TEXT("Translating this story…")):
   Pick(TEXT("暂时无法翻译这篇故事。可以重试，或切换回原文。"),TEXT("Translation unavailable. Retry or switch to the original language."));
 else if(Text.IsEmpty() || R.bNarrativeFallback)
 {
  Text=Pick(TEXT("这次没能读到她的故事。左页记下了药效，下面可以查看林地的变化。"),TEXT("Her story is unavailable. The left page records the brew's effects. The changes in the woods are below."));
 }
 if(O.bDisconnected)
 {
  const FString FinalNotice=R.NoticeFor(bEnglish).IsEmpty() || R.bPlayerNoticeFallback?
   ForestTerminationNotice::Fallback(R,bEnglish):R.NoticeFor(bEnglish);
  Text+=TEXT("\n\n")+FinalNotice;
 }
 SetStory(ForestDisplayText::Format(Text,ForestDisplayText::ELayout::Book));
 // No UI-catalog rewriting of AI text. Allow scrolling only as a font fallback safety net.
 Put(P,0,243,623,216,SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot()[Prose(Pages[StoryIndex],22,610)]);
 if(Pages.Num()>1)
 {
  Put(P,130,459,138,43,Button(Pick(TEXT("‹  前文"),TEXT("‹  Back")),[this](){StoryIndex=FMath::Max(0,StoryIndex-1);Rebuild();},20,Pine,StoryIndex>0));
  Put(P,269,459,100,43,Fit(FString::Printf(TEXT("%d / %d"),StoryIndex+1,Pages.Num()),19,Brown));
  Put(P,370,459,145,43,Button(Pick(TEXT("续读  ›"),TEXT("Read on  ›")),[this](){StoryIndex=FMath::Min(StoryIndex+1,Pages.Num()-1);Rebuild();},20,Pine,StoryIndex+1<Pages.Num()));
 }
 if(Missing && !Waiting)Put(P,0,459,120,43,Button(Pick(TEXT("重试"),TEXT("Retry")),[this,Id=R.ReceiptId](){if(Owner.IsValid())Owner->RetryEnglishHistory(Id);},19));
 if(!O.Revision)return;
 Put(P,0,510,623,1,InkBox(Rule));
 Put(P,0,518,380,49,Fit(Zone(O)+TEXT("   ·   ")+State(O.NextState),24,Pine,0,HAlign_Left));
 Put(P,395,518,222,49,Button(bFinal?Pick(TEXT("查看林地  ›"),TEXT("View woods  ›")):Pick(TEXT("查看采集地  ›"),TEXT("View area  ›")),[this](){bMap=true;Rebuild();},21));
 Put(P,0,569,531,90,Fit(Impact(O,bFinal),21,Ink,528,HAlign_Left));
}

void SForestDawnJournal::Region(SOverlay& P,const FForestBrewRecord& R)
{
 const auto& O=R.WorldOutcome;
 Put(P,20,6,573,55,Fit(Zone(O),35,Pine));
 auto* Zones=Owner->GetWorld()->GetSubsystem<UForestWorldZones>();
 const auto* Map=GetDefault<UForestMinimapWidget>();
 const FString Root=O.Region.ToString();
 const FName Ids[]={FName(*(Root+TEXT("_entry_safe"))),FName(*(Root+TEXT("_gather_a"))),FName(*(Root+TEXT("_gather_b")))};
 const auto All=Zones?Zones->GetZones():TArray<FForestWorldZone>();
 const auto* Anchor=All.FindByPredicate([&](const auto& Z){return Z.ZoneId==Ids[0];});
 const FString Entry=Pick(TEXT("入口"),TEXT("Entry"));
 if(Anchor && Map->MapTexture && Map->WorldWidth>0)
 {
  constexpr double Zoom=22.;
  const FVector2D Half=FVector2D(270,150)*Zoom/Map->WorldWidth;
  auto UV=Map->WorldToMapUV(Anchor->Center);
  UV.X=FMath::Clamp(UV.X,Half.X,1.-Half.X);UV.Y=FMath::Clamp(UV.Y,Half.Y,1.-Half.Y);
  MapBrush.SetResourceObject(Map->MapTexture.Get());MapBrush.ImageSize=FVector2D(540,300);
  MapBrush.DrawAs=ESlateBrushDrawType::Image;MapBrush.SetUVRegion(FBox2d(UV-Half,UV+Half));
  Put(P,41,76,540,300,SNew(SImage).Image(&MapBrush));
  // All three sectors share an anchor. Label only verified points in the visible crop.
  TArray<FVector2D> Samples[3];
  for(int Y=30;Y<=270;Y+=20)for(int X=50;X<=490;X+=20)
  {
   const FVector2D V=UV+FVector2D(X-270,Y-150)*Zoom/Map->WorldWidth;
   const FVector WorldPoint(Map->WorldCenter.X+(.5-V.Y)*Map->WorldWidth,Map->WorldCenter.Y+(V.X-.5)*Map->WorldWidth,Anchor->Center.Z);
   const FName Id=Zones->GetZoneAtLocation(WorldPoint);
   for(int I=0;I<3;++I)if(Id==Ids[I])Samples[I].Emplace(X,Y);
  }
  TArray<FVector2D> Used;
  for(int I=0;I<3;++I)
  {
   if(Samples[I].IsEmpty())continue;
   FVector2D Center(0,0);
   for(const auto& V:Samples[I])Center+=V;
   Center/=Samples[I].Num();
   Samples[I].Sort([&](const auto& A,const auto& B){return (A-Center).SizeSquared()<(B-Center).SizeSquared();});
   for(const auto& V:Samples[I])
   {
    if(Used.ContainsByPredicate([&](const auto& U){return FMath::Abs(V.X-U.X)<84 && FMath::Abs(V.Y-U.Y)<47;}))continue;
    Used.Add(V);
    Put(P,V.X+1,V.Y+55,80,42,InkBox(Pine));
    Put(P,V.X+1,V.Y+55,80,42,Fit(I==0?Entry:I==1?TEXT("A"):TEXT("B"),21,Cream));
    break;
   }
  }
 }
 else Put(P,41,76,540,300,Fit(Pick(TEXT("暂时无法读取地图"),TEXT("Map unavailable")),22));
 Put(P,0,390,620,51,Fit(State(O.PreviousState)+TEXT("   →   ")+State(O.NextState),24,Brown));
 if(!bFinal)
 {
  Put(P,0,454,620,48,Fit(Pick(TEXT("预计可采比例"),TEXT("Expected share of available gathering spots")),21,Pine));
  Put(P,0,507,620,55,Fit(Entry+FString::Printf(TEXT(" 100%%       A  %d%%       B  %d%%"),FMath::RoundToInt(O.AvailabilityA*100),FMath::RoundToInt(O.AvailabilityB*100)),24));
 }
 else Put(P,0,450,620,96,Fit(Impact(O,true),23,Ink,602));
 Put(P,122,591,380,65,Button(Pick(TEXT("‹  返回故事"),TEXT("‹  Back to story")),[this](){bMap=false;Rebuild();}));
}

void SForestDawnJournal::Navigation(SOverlay& Canvas,float Width)
{
 if(bChooseLanguage)
 {
  Put(Canvas,Width/2-335,852,305,64,Button(bEnglish?TEXT("切换到中文"):TEXT("Switch to English"),[this](){
   bChooseLanguage=false;
   Error=ForestLanguage::Confirm(bEnglish?TEXT("zh-Hans"):TEXT("en"))?FString():Pick(TEXT("语言切换未能保存，请重试。"),TEXT("Language change could not be saved. Try again."));
   Rebuild();
  },24,Cream));
  Put(Canvas,Width/2+45,852,220,64,Button(Pick(TEXT("取消"),TEXT("Cancel")),[this](){bChooseLanguage=false;Rebuild();},22,Cream));
  return;
 }
 const bool Last=Index+1==Records.Num();
 const FString Advance=Last?(bFinal?Pick(TEXT("进入结局"),TEXT("Epilogue")):Pick(TEXT("开始下一天"),TEXT("Begin next day"))):Pick(TEXT("下一份委托  ›"),TEXT("Next commission  ›"));
 Put(Canvas,22,851,192,63,Button(Pick(TEXT("‹  上一份委托"),TEXT("‹  Previous")),[this](){Move(-1);},22,Cream,Index>0));
 Put(Canvas,Width-216,851,195,63,Button(Advance,[this](){Move(1);},22,Cream));
 Put(Canvas,bSingle?219:360,851,100,63,Fit(FString::Printf(TEXT("%d / %d"),Index+1,Records.Num()),21,Cream));
 if(bSingle)Put(Canvas,322,851,165,63,Button(bRight?Pick(TEXT("查看药性"),TEXT("Brew")):Pick(TEXT("查看故事"),TEXT("Story")),[this](){bRight=!bRight;Rebuild();},21,Cream));
 Put(Canvas,bSingle?490:1170,851,125,63,Button(Pick(TEXT("中 / EN"),TEXT("EN / 中")),[this](){bChooseLanguage=true;Rebuild();},20,Cream));
 if(!Error.IsEmpty())Put(Canvas,Width*.5f-300,794,600,42,Fit(Error,18,Rust));
}
