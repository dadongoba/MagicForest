#include "ForestFrontEnd.h"
#include "ForestEndingArchive.h"
#include "ForestAlchemy.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
#include "ForestElementCodex.h"
#include "ForestHarvestMagic.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestNPCInteraction.h"
#include "ForestTutorial.h"
#include "DialogueSessionStorage.h"
#include "DialogueAIServiceSubsystem.h"
#include "DialogueMemoryTableSubsystem.h"
#include "DailyMushroomSubsystem.h"
#include "ForestReadingPages.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Brushes/SlateNoResource.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "InputCoreTypes.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"
namespace
{
 FString L(const TCHAR* C,const TCHAR* E){return ForestLanguage::Pick(C,E);}
 TSharedRef<STextBlock> Text(const FString& S,int N=20,bool Bold=false,FLinearColor Color=ForestTheme::Ink)
 {return SNew(STextBlock).Text(FText::FromString(S)).Font(ForestTheme::Font(N,Bold)).ColorAndOpacity(Color).AutoWrapText(true);}
 TSharedRef<SButton> Button(const FString& S,FOnClicked Action,bool Primary=false)
 {return SNew(SButton).ButtonStyle(Primary?&ForestTheme::PrimaryButton():&ForestTheme::SecondaryButton()).ContentPadding(FMargin(16,10)).OnClicked(Action)[Text(S,18,false,Primary?ForestTheme::OnMoss:ForestTheme::Ink)];}
 const FSlateBrush* Cover(){static FSlateDynamicImageBrush B(FName(*(FPaths::ProjectContentDir()/TEXT("UI/Textures/Title/ForestCover.png"))),FVector2D(1670,942));return &B;}
 FString Disclosure()
 {
  return L(TEXT("本局进度、对话和精简人物记忆只保留在运行内存中，退出游戏后清除，不提供跨次启动的进度续玩。完整结束一局并生成全部四篇结局后，结局快照才会永久保存在本机；语言偏好单独保存。\n\nAI 交互会将必要的对话和游戏情境发送至你配置的服务商。服务商是否记录或保留请求，由其政策决定，本游戏无法代其承诺删除。API 密钥仅保留在本次运行中，不写入结局或设置文件。"),TEXT("Run progress, conversations and compact character memories are held in runtime memory only and cleared when you exit. There is no progress continuation across launches. Only a fully concluded run with all four epilogue chapters can be saved as a permanent local ending snapshot. Language preferences are saved separately.\n\nAI interactions send the necessary dialogue and game context to your configured provider. That provider's logging and retention follow its own policies; this game cannot promise deletion on its behalf. Your API key stays in memory for this launch and is not written to endings or settings files."));
 }
 bool OtherMenu(UWorld* W)
 {auto* A=W->GetSubsystem<UForestAlchemy>();auto* H=W->GetSubsystem<UForestHarvestMagic>();auto* B=W->GetSubsystem<UForestElementCodex>();if(UForestTutorial::Blocking(W)||ForestLanguage::IsChoosing()||(A&&(A->IsWorkbenchOpen()||A->IsMajorDrawRevealOpen()))||(H&&(H->IsInventoryOpen()||H->IsNoticeVisible()))||(B&&(B->IsOpen()||B->IsTaskJournalOpen())))return true;for(TActorIterator<AForestNPCInteraction>I(W);I;++I)if(I->IsDialogueOpen()||I->IsFinderActive())return true;return false;}
}
void UForestFrontEnd::Initialize(FSubsystemCollectionBase& C){Super::Initialize(C);C.InitializeDependency<UForestEndingArchive>();C.InitializeDependency<UDialogueAIServiceSubsystem>();}
bool UForestFrontEnd::Playing(const UObject* C){auto* GI=C?Cast<UGameInstance>(const_cast<UObject*>(C)):nullptr;if(!GI&&C&&C->GetWorld())GI=C->GetWorld()->GetGameInstance();auto* F=GI?GI->GetSubsystem<UForestFrontEnd>():nullptr;return !F||F->IsPlaying;}
void UForestFrontEnd::Open(const UObject* C){if(C&&C->GetWorld()&&C->GetWorld()->GetGameInstance())C->GetWorld()->GetGameInstance()->GetSubsystem<UForestFrontEnd>()->Show(C->GetWorld());}
void UForestFrontEnd::Show(UWorld* W)
{
 if(Widget||!W)return;auto* PC=UGameplayStatics::GetPlayerController(W,0);if(!PC||!PC->GetPawn())return;
 Player=PC;UnderlyingMenu=OtherMenu(W);OldCursor=PC->bShowMouseCursor;PreviousFocus=FSlateApplication::Get().GetKeyboardFocusedWidget();PausedByMenu=!UGameplayStatics::IsGamePaused(W);IsPlaying=false;
 Widget=CreateWidget<UForestFrontEndWidget>(PC);Widget->Owner=this;Widget->AddToViewport(10000);PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);PC->StopMovement();PC->bShowMouseCursor=true;FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());PC->SetInputMode(Mode);if(PausedByMenu)UGameplayStatics::SetGamePaused(W,true);
}
void UForestFrontEnd::Close()
{
 if(!Widget)return;auto* W=Widget->GetWorld();Widget->RemoveFromParent();Widget=nullptr;
 if(auto* PC=Player.Get()){PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false);PC->bShowMouseCursor=OldCursor;if(UnderlyingMenu&&PreviousFocus.IsValid()){FInputModeUIOnly M;M.SetWidgetToFocus(PreviousFocus.Pin());PC->SetInputMode(M);}else PC->SetInputMode(FInputModeGameOnly());}if(PausedByMenu&&W)UGameplayStatics::SetGamePaused(W,false);Player.Reset();PreviousFocus.Reset();
}
void UForestFrontEnd::Resume(){if(!HasRun)return;IsPlaying=true;Close();}
void UForestFrontEnd::Start(bool Fresh)
{
 if(HasRun&&!Fresh){Resume();return;}
 auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();if(!AI->HasApiKey()){if(Widget){Widget->Message=L(TEXT("请先配置 AI 接口，才能与森林居民交谈。"),TEXT("Configure an AI connection before meeting the forest's residents."));Widget->Page=2;Widget->Refresh();}return;}
 if(ForestLanguage::NeedsInitialChoice()){if(Widget)Widget->Language(true);return;}
 auto* W=Widget?Widget->GetWorld():GetWorld();
 if(Fresh&&HasRun)
 {
  auto* A=W?W->GetSubsystem<UForestAlchemy>():nullptr;if(!A||!A->IsCampaignCompleted()){Notice=L(TEXT("当前旅程尚未结束。退出游戏会丢弃本局进度。"),TEXT("This journey has not ended. Exiting discards its progress."));if(Widget)Widget->Refresh();return;}
  if(!GetGameInstance()->GetSubsystem<UForestEndingArchive>()->Capture(A,true)){Notice=L(TEXT("请先完成全部后日谈并保存结局快照，再开始新旅程。"),TEXT("Finish all epilogue chapters and save the ending before starting a new journey."));if(Widget)Widget->Refresh();return;}
  auto* NPC=GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>();NPC->EndConversation();AI->CancelAllRequests();GetGameInstance()->GetSubsystem<UDialogueSessionStorage>()->NewRun();GetGameInstance()->GetSubsystem<UForestEndingArchive>()->Status.Reset();
  GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>()->ConfigureSaveSlot(TEXT("WorldDayState"),0);
  NPC->ConfigurePersistence(TEXT("ForestNPCConversations"),TEXT("DialogueMemoryLedger"));for(FName Id:{FName(TEXT("natta")),FName(TEXT("fawnia")),FName(TEXT("forest_witch"))})NPC->ClearRoundMemoryContext(Id);
  const FString Map=UGameplayStatics::GetCurrentLevelName(W,true);IsPlaying=true;HasRun=true;Close();UGameplayStatics::OpenLevel(W,FName(*Map));return;
 }
 HasRun=true;IsPlaying=true;GetGameInstance()->GetSubsystem<UDialogueSessionStorage>()->RunId();Close();
}
void UForestFrontEnd::Quit(){GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>()->CancelAllRequests();GetGameInstance()->GetSubsystem<UDialogueSessionStorage>()->Discard();if(auto* PC=Player.Get())UKismetSystemLibrary::QuitGame(PC,PC,EQuitPreference::Quit,false);}
void UForestFrontEnd::Deinitialize(){Close();Super::Deinitialize();}
void UForestFrontEndWorld::Tick(float)
{auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC||!PC->GetPawn())return;auto* F=GetWorld()->GetGameInstance()->GetSubsystem<UForestFrontEnd>();if(!F)return;if(!F->HasRun || (PC->WasInputKeyJustPressed(EKeys::F9)&&!OtherMenu(GetWorld())))F->Show(GetWorld());}
TStatId UForestFrontEndWorld::GetStatId()const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestFrontEndWorld,STATGROUP_Tickables);}
TSharedRef<SWidget> UForestFrontEndWidget::RebuildWidget(){SetIsFocusable(true);auto R=SNew(SOverlay)+SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[SNew(SImage).Image(Cover())]]+SOverlay::Slot()[SAssignNew(Root,SVerticalBox)];Refresh();return R;}
void UForestFrontEndWidget::Refresh()
{
 if(!Root)return;Root->ClearChildren();
 if(Page==0){Home();return;}
 auto Body=SNew(SVerticalBox);Body->AddSlot().AutoHeight().Padding(0,0,0,14)[Text(Page==1?L(TEXT("语言"),TEXT("Language")):Page==2?L(TEXT("AI 设置与数据声明"),TEXT("AI settings & disclosure")):L(TEXT("结局收藏"),TEXT("Ending gallery")),26,true)];
 auto Content=SNew(SVerticalBox);TSharedPtr<SWidget> ReadingActions;
 if(Page==1)
 {
  Content->AddSlot().AutoHeight()[Text(L(TEXT("选择界面、图鉴和 AI 叙事的语言，确认后生效。"),TEXT("Choose the language for the interface, guides and AI stories, then confirm.")))];
  auto Choices=SNew(SHorizontalBox);for(const FString Locale:{TEXT("zh-Hans"),TEXT("en")})Choices->AddSlot().FillWidth(1).Padding(0,14,12,14)[Button(Locale==TEXT("en")?TEXT("English"):TEXT("中文"),FOnClicked::CreateLambda([this,Locale](){PendingLanguage=Locale;Refresh();return FReply::Handled();}),PendingLanguage==Locale)];Content->AddSlot().AutoHeight()[Choices];
 }
 if(Page==2)
 {
  auto* AI=GetGameInstance()?GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>():nullptr;
  Content->AddSlot().AutoHeight()[Text(L(TEXT("使用兼容 Chat Completions、支持 JSON 输出的接口。同一接口下，密钥留空会沿用本次配置；更换接口地址须重新填写密钥。"),TEXT("Use a Chat Completions-compatible provider with JSON output support. For the same endpoint, a blank key keeps this launch’s key. Re-enter the key when changing endpoints.")),16)];
  auto Field=[&](const FString& Label,TSharedPtr<SEditableTextBox>& Box,const FString& Value,bool Secret=false){Content->AddSlot().AutoHeight().Padding(0,12,0,4)[Text(Label,17,true)];Content->AddSlot().AutoHeight()[SAssignNew(Box,SEditableTextBox).Style(&ForestTheme::InputStyle()).Text(FText::FromString(Value)).IsPassword(Secret).Font(ForestTheme::Font(19))];};
  Field(L(TEXT("接口地址"),TEXT("Base URL")),Url,AI?AI->GetGatewayBaseUrl():TEXT("https://api.deepseek.com/v1"));Field(L(TEXT("模型名称"),TEXT("Model name")),Model,AI?AI->GetGatewayModel():TEXT("deepseek-chat"));Field(TEXT("API Key"),Key,TEXT(""),true);
  Content->AddSlot().AutoHeight().Padding(0,10)[Text(AI&&AI->HasApiKey()?L(TEXT("本次运行已配置密钥；密钥不会回显或写入文件。"),TEXT("A key is configured for this launch; it is never displayed or written to files.")):L(TEXT("本次运行尚未配置密钥。"),TEXT("No key is configured for this launch.")),16)];
  Content->AddSlot().AutoHeight().Padding(0,12)[Text(Disclosure(),16)];
 }
 if(Page==3)
 {
  const auto& Rows=this->Rows();if(Rows.IsEmpty())Content->AddSlot().AutoHeight()[Text(L(TEXT("还没有结局快照。完整结束一局并生成全部四篇后日谈后，这里才会留下记录。中途退出不会产生结局。"),TEXT("No ending snapshots yet. Complete a run and all four epilogue chapters to leave a record here. Quitting midway does not create an ending.")))];
  for(int I=Rows.Num()-1;I>=0;--I)Content->AddSlot().AutoHeight().Padding(0,5)[Button(FString::Printf(TEXT("%d · %s UTC"),I+1,*Rows[I].CompletedUtc.ToString(TEXT("%Y-%m-%d %H:%M"))),FOnClicked::CreateLambda([this,I](){EndingIndex=I;Chapter=0;TextPage=0;Page=4;Refresh();return FReply::Handled();}))];
 }
 if(Page==4)
 {
  const auto& Rows=this->Rows();if(!Rows.IsValidIndex(EndingIndex)){Page=3;Refresh();return;}
  const auto& E=Rows[EndingIndex];const auto& Preferred=ForestLanguage::IsEnglish()?E.English:E.Chinese;const auto& P=Preferred.Num()==4?Preferred:(E.Chinese.Num()==4?E.Chinese:E.English);
  if(Preferred.Num()!=4)Content->AddSlot().AutoHeight()[Text(L(TEXT("此快照未保存当前语言，以下显示原始结局。"),TEXT("This snapshot has no version in the selected language. Showing the saved original.")),16)];
  auto Tabs=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,8));const TArray<FString> Names={L(TEXT("森林与你"),TEXT("The forest & you")),TEXT("Natta"),TEXT("Fawnia"),TEXT("Morganna")};
  for(int I=0;I<4;++I)Tabs->AddSlot()[Button(Names[I],FOnClicked::CreateLambda([this,I](){Chapter=I;TextPage=0;Refresh();return FReply::Handled();}),Chapter==I)];Content->AddSlot().AutoHeight()[Tabs];
  const float ReadWidth=FMath::Max(160.f,FMath::Min(1120.f,Width-48)-156.f),ReadHeight=FMath::Max(80.f,FMath::Min(500.f,Height-410));auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();auto Font=ForestTheme::Font(22);float LineHeight=FMath::Max(28.f,Measure->Measure(TEXT("国"),Font).Y*1.45f);std::u16string Input;for(TCHAR C:P[Chapter])Input.push_back(static_cast<char16_t>(C));
  const auto Pages=ForestReadingPages::Split(Input,ReadWidth,FMath::Max(1,FMath::FloorToInt(ReadHeight/LineHeight)),[&](char16_t C){TCHAR G[2]={static_cast<TCHAR>(C),0};return Measure->Measure(G,Font).X;});TextPage=FMath::Clamp(TextPage,0,FMath::Max(0,int(Pages.size())-1));FString Prose;if(!Pages.empty())for(char16_t C:Pages[TextPage])Prose.AppendChar(TCHAR(C));
  Content->AddSlot().AutoHeight().Padding(0,18)[SNew(STextBlock).Tag(TEXT("EndingProse")).Text(FText::FromString(Prose)).Font(Font).ColorAndOpacity(ForestTheme::Ink).WrapTextAt(ReadWidth).AutoWrapText(true).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).LineHeightPercentage(1.45f)];
  auto Turn=SNew(SHorizontalBox);Turn->AddSlot().AutoWidth()[Button(L(TEXT("上一页"),TEXT("Previous")),FOnClicked::CreateLambda([this](){TextPage=FMath::Max(0,TextPage-1);Refresh();return FReply::Handled();}))];Turn->AddSlot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Text(FString::Printf(TEXT("%d / %d"),TextPage+1,int(Pages.size())),16)];Turn->AddSlot().AutoWidth()[Button(L(TEXT("下一页"),TEXT("Next")),FOnClicked::CreateLambda([this,Count=int(Pages.size())](){TextPage=FMath::Min(FMath::Max(0,Count-1),TextPage+1);Refresh();return FReply::Handled();}))];ReadingActions=Turn;
 }
 Body->AddSlot().FillHeight(1)[SNew(SScrollBox)+SScrollBox::Slot()[Content]];
 if(ReadingActions)Body->AddSlot().AutoHeight().Padding(0,8)[ReadingActions.ToSharedRef()];
 if(!Message.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,10)[Text(Message,16)];
 auto Actions=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10,8));
 if(Page==1)Actions->AddSlot()[Button(L(TEXT("确认"),TEXT("Apply")),FOnClicked::CreateLambda([this](){if(!ForestLanguage::Confirm(PendingLanguage)){Message=L(TEXT("语言设置保存失败。"),TEXT("Could not save language."));Refresh();return FReply::Handled();}bool Start=StartAfterLanguage;Page=0;Refresh();if(Start&&Owner.IsValid())Owner->Start();return FReply::Handled();}),true)];
 if(Page==2)
 {
  Actions->AddSlot()[Button(L(TEXT("应用本次配置"),TEXT("Apply for this launch")),FOnClicked::CreateLambda([this](){ApplyModel();return FReply::Handled();}),true)];
  Actions->AddSlot()[Button(L(TEXT("测试连接 · 一次请求"),TEXT("Test connection · one request")),FOnClicked::CreateLambda([this](){if(Testing||!ApplyModel())return FReply::Handled();Testing=true;auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();FDialogueMessage M;M.Role=TEXT("user");M.Content=TEXT("Return only the JSON object {\"ok\":true}.");FDialogueAICompletion C;C.BindDynamic(this,&UForestFrontEndWidget::ModelTestFinished);TestScope=MakeShared<FDialogueRequestScope>();auto Scope=TestScope;Scope->Deadline=FPlatformTime::Seconds()+20;Scope->MaxCalls=1;AI->RequestScopedCompletion({M},0,48,C,true,Scope);return FReply::Handled();}))];
  Actions->AddSlot()[Button(L(TEXT("清除本次密钥"),TEXT("Clear session key")),FOnClicked::CreateLambda([this](){auto* A=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();A->SetGatewayConfig(A->GetGatewayBaseUrl(),TEXT(""),A->GetGatewayModel());Message=L(TEXT("密钥已清除。"),TEXT("Session key cleared."));Refresh();return FReply::Handled();}))];
 }
 Actions->AddSlot()[Button(L(TEXT("返回"),TEXT("Back")),FOnClicked::CreateLambda([this](){Message.Reset();StartAfterLanguage=false;Page=Page==4?3:0;Refresh();return FReply::Handled();}))];Body->AddSlot().AutoHeight().Padding(0,14,0,0)[Actions];
 Root->AddSlot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)[SAssignNew(Frame,SBox).WidthOverride(FMath::Max(1.f,FMath::Min(1120.f,Width-48))).HeightOverride(FMath::Max(1.f,FMath::Min(780.f,Height-48)))[SNew(SForestPaperBorder).Padding(28)[Body]]];
}
void UForestFrontEndWidget::Home()
{
 auto Menu=SNew(SVerticalBox);const FLinearColor Ivory(.96f,.92f,.83f);
 Menu->AddSlot().AutoHeight().Padding(0,0,0,24)[Text(L(TEXT("命运余烬"),TEXT("The Remainder\nof Fate")),Width<800?36:48,false,Ivory)];
 static const FButtonStyle Plain=FButtonStyle().SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource());
 auto Link=[&](const FString& Label,FOnClicked Action){Menu->AddSlot().AutoHeight().Padding(0,5)[SNew(SButton).ButtonStyle(&Plain).ContentPadding(FMargin(4,12)).OnClicked(Action)[Text(Label,22,false,Ivory)]];};
 Link(Owner.IsValid()&&Owner->HasRun?L(TEXT("返回游戏"),TEXT("Return to game")):L(TEXT("开始游戏"),TEXT("Start game")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->Start();return FReply::Handled();}));
 Link(L(TEXT("结局收藏"),TEXT("Ending gallery")),FOnClicked::CreateLambda([this](){Page=3;Refresh();return FReply::Handled();}));
 Link(L(TEXT("语言"),TEXT("Language")),FOnClicked::CreateLambda([this](){Language();return FReply::Handled();}));
 Link(L(TEXT("AI 设置与声明"),TEXT("AI settings & disclosure")),FOnClicked::CreateLambda([this](){Page=2;Refresh();return FReply::Handled();}));
 if(Owner.IsValid()&&Owner->HasRun)if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A&&A->IsCampaignCompleted())Link(L(TEXT("开始新旅程"),TEXT("Start a new journey")),FOnClicked::CreateLambda([this](){Owner->Start(true);return FReply::Handled();}));
 Link(L(TEXT("退出游戏"),TEXT("Exit game")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->Quit();return FReply::Handled();}));
 Menu->AddSlot().AutoHeight().Padding(0,18)[Text(L(TEXT("局内记录仅在本次运行中保留，退出后清除。\n完整结局可留存为本机快照。"),TEXT("Run data lasts only for this launch and is cleared on exit.\nCompleted endings can be kept as local snapshots.")),14,false,Ivory)];
 if(Owner.IsValid()&&!Owner->Notice.IsEmpty())Menu->AddSlot().AutoHeight()[Text(Owner->Notice,16,false,Ivory)];
 Root->AddSlot().FillHeight(1).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(Width<800?28:Width*.08f,24,20,24))[SNew(SBox).WidthOverride(Width<800?Width-56:FMath::Min(540.f,Width*.38f))[SNew(SScrollBox)+SScrollBox::Slot()[Menu]]];
}
void UForestFrontEndWidget::Language(bool Start){PendingLanguage=ForestLanguage::Current();StartAfterLanguage=Start;Page=1;Message.Reset();Refresh();}
bool UForestFrontEndWidget::ApplyModel()
{
 if(!Url||!Model||!Key)return false;FString U=UDialogueAIServiceSubsystem::NormalizeBaseUrl(Url->GetText().ToString()),M=Model->GetText().ToString().TrimStartAndEnd();auto* A=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 if((!U.StartsWith(TEXT("https://"))&&!U.StartsWith(TEXT("http://")))||U.Contains(TEXT(" "))||U.Contains(TEXT("@"))||U.Contains(TEXT("?"))||U.Contains(TEXT("#"))||M.IsEmpty()||(Key->GetText().IsEmpty()&&(!A->HasApiKey()||U!=A->GetGatewayBaseUrl()))){Message=L(TEXT("请填写有效接口地址、模型名称和 API Key。"),TEXT("Enter a valid base URL, model name and API key."));Refresh();return false;}
 A->ConfigureForSession(U,M,Key->GetText().ToString());Key->SetText(FText::GetEmpty());Message=L(TEXT("已应用到全部游戏 AI 功能，仅本次运行有效。"),TEXT("Applied to all game AI features for this launch only."));Refresh();return true;
}
void UForestFrontEndWidget::ModelTestFinished(bool Success,const FString& Value){Testing=false;TestScope.Reset();TSharedPtr<FJsonObject> O;bool Good=false;if(Success&&FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Value),O)&&O)O->TryGetBoolField(TEXT("ok"),Good);Message=Good?L(TEXT("连接与 JSON 输出测试通过。"),TEXT("Connection and JSON output test passed.")):L(TEXT("连接或 JSON 输出测试未通过，请检查服务与配置。"),TEXT("Connection or JSON output test failed. Check your provider and settings."));if(Page==2)Refresh();}
void UForestFrontEndWidget::NativeTick(const FGeometry& G,float DT){Super::NativeTick(G,DT);auto S=G.GetLocalSize();if(S.X>0&&S.Y>0&&(FMath::Abs(Width-S.X)>1||FMath::Abs(Height-S.Y)>1)){Width=S.X;Height=S.Y;Refresh();}}
FReply UForestFrontEndWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E){if(E.GetKey()==EKeys::Escape){if(Page){Page=Page==4?3:0;Message.Reset();Refresh();}else if(Owner.IsValid()&&Owner->HasRun)Owner->Resume();return FReply::Handled();}return Super::NativeOnPreviewKeyDown(G,E);}
void UForestFrontEndWidget::Settings(){Page=2;Refresh();}void UForestFrontEndWidget::Gallery(){Page=3;Refresh();}void UForestFrontEndWidget::Read(){Page=4;Refresh();}

const TArray<FForestEndingSnapshot>& UForestFrontEndWidget::Rows()const
{
#if WITH_EDITOR
 if(Preview)return PreviewEndings;
#endif
 auto* A=GetGameInstance()?GetGameInstance()->GetSubsystem<UForestEndingArchive>():nullptr;static const TArray<FForestEndingSnapshot> Empty;return A?A->Entries():Empty;
}
