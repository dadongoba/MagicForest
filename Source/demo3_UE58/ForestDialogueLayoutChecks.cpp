#include "ForestLanguage.h"
#if WITH_EDITOR
#include "ForestHarvestMagic.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestNPCInteraction.h"
#include "ForestWhisperWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Interfaces/ISlateRHIRendererModule.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "RenderingThread.h"
#include "RHI.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Slate/WidgetRenderer.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

FString UForestLanguageChecks::CaptureDialogueLayoutChecks()
{
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 if(!FSlateApplication::IsInitialized())
 {
  auto& Module=FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>(TEXT("SlateRHIRenderer"));
  FSlateApplication::InitializeAsStandaloneApplication(Module.CreateSlateRHIRenderer());
 }
 // No GameInstance::Init, gameplay tick, profile, request, acceptance or answer callback.
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);
 if(!W)return TEXT("{\"passed\":false,\"error\":\"fixture world\"}");
 auto* GI=NewObject<UGameInstance>();
 W->SetGameInstance(GI);
 const FString Before=ForestLanguage::Current();
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("DialogueLayoutChecks");
 IFileManager::Get().MakeDirectory(*Dir,true);
 FWidgetRenderer Renderer(false);
 TArray<TSharedPtr<FJsonValue>> Rows;
 bool Passed=true;
 using ForestLanguage::Pick;
 using ForestMessenger::EStep;
 for(const FString Locale:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})
 {
  ForestLanguage::WithPreviewLanguage(Locale,[&](){
   for(FVector2D Size:{FVector2D(1280,800),FVector2D(720,900)})
   {
    auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);
    if(!RT){Passed=false;continue;}
    const auto G=FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform());
    auto Fits=[Size](const SWidget& Widget){
     const auto& Geo=Widget.GetCachedGeometry();
     const auto P=Geo.GetAbsolutePosition(),S=Geo.GetAbsoluteSize();
     return S.X>0 && S.Y>0 && P.X>=-1 && P.Y>=-1 && P.X+S.X<=Size.X+1 && P.Y+S.Y<=Size.Y+1;
    };
    auto Capture=[&](const TCHAR* Name,TSharedRef<SWidget> Slate,TFunctionRef<bool()> Validate){
     for(int32 Pass=0;Pass<4;++Pass)
     {
      Slate->SlatePrepass();
      Renderer.DrawWidget(RT,Slate,Size,0.f);
      FlushRenderingCommands();
     }
     const bool GeometryOK=Validate();
     const FString File=FString::Printf(TEXT("%s_%d_%d_%s.png"),*Locale,int32(Size.X),int32(Size.Y),Name);
     TArray<FColor> Pixels;
     TArray64<uint8> PNG;
     bool ImageOK=RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) &&
      Pixels.Num()==int32(Size.X*Size.Y) &&
      Pixels.ContainsByPredicate([](const FColor& C){return C.A>100 && C.R>160 && C.G>120;});
     if(ImageOK)
     {
      FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);
      ImageOK=!PNG.IsEmpty() && FFileHelper::SaveArrayToFile(PNG,*(Dir/File));
     }
     auto Row=MakeShared<FJsonObject>();
     Row->SetStringField(TEXT("file"),File);
     Row->SetBoolField(TEXT("geometry_and_text"),GeometryOK);
     Row->SetBoolField(TEXT("rendered"),ImageOK);
     Rows.Add(MakeShared<FJsonValueObject>(Row));
     Passed &= GeometryOK && ImageOK;
    };
    // Drive the real lesson getters with session-only reading progress. Do not call
    // BeginConversation, SpeakLesson or AdvanceMessengerLesson (they persist gameplay).
    auto* D=NewObject<UForestNPCDialogueSubsystem>(GI);
    D->ActiveNpc=TEXT("fawnia");
    auto* Talk=NewObject<UForestNPCInteractionWidget>(W);
    if(!Talk->Initialize()){Passed=false;continue;}
    Talk->PreviewDialogue=D;
    auto Tree=Talk->TakeWidget();
    auto ShowLesson=[&](EStep Step,int32 Mask){
     D->Lesson=Step;
     D->Topics.ReadMask=Mask;
     Talk->ShowConversation(TEXT("Fawnia"),D->MessengerLine(),FString(),false);
     Talk->NativeTick(G,0.f);
    };
    auto CheckTopics=[&](){
     bool OK=Talk->TopicList->GetVisibility().IsVisible() && Fits(*Talk->TopicList) &&
      !Talk->InputRow->GetVisibility().IsVisible() &&
      Talk->LessonButton->GetVisibility().IsVisible()==D->Topics.Complete();
     for(int32 I=0;I<ForestMessenger::TopicCount;++I)
      OK &= Fits(*Talk->TopicLabels[I]) && !Talk->TopicLabels[I]->GetText().IsEmpty() &&
       Talk->TopicLabels[I]->GetText().ToString()==D->MessengerTopicLabel(I) &&
       (!ForestLanguage::IsEnglish() || !Talk->TopicLabels[I]->GetText().ToString().Contains(TEXT("’s")));
     return OK;
    };
    ShowLesson(EStep::Topics,0);
    Capture(TEXT("FawniaTopics"),Tree,[&](){
     return CheckTopics() && !Talk->Message->GetText().IsEmpty() && Talk->Message->GetDesiredSize().X>250;
    });
    ShowLesson(EStep::Topics,(1<<ForestMessenger::TopicCount)-1);
    Capture(TEXT("FawniaTopicsRead"),Tree,[&](){
     return CheckTopics() && Fits(*Talk->LessonButton) && !Talk->Message->GetVisibility().IsVisible();
    });
    ShowLesson(EStep::Questions,1);
    Capture(TEXT("FawniaQuestions"),Tree,[&](){
     return !Talk->TopicList->GetVisibility().IsVisible() && Fits(*Talk->LessonButton) &&
      Talk->LessonHint->GetText().ToString().Contains(TEXT("Q")) &&
      Talk->Message->GetDesiredSize().X>250 && !Talk->Message->GetText().ToString().Contains(TEXT("\n"));
    });
    auto& Lines=D->ReadbackByNpc.FindOrAdd(D->ActiveNpc);
    auto AddLine=[&](const TCHAR* Role,const FString& Text){
     auto& M=Lines.AddDefaulted_GetRef();M.Role=Role;M.Content=Text;
    };
    AddLine(TEXT("user"),Pick(TEXT("我能在林子里\r\n  \n找到材料吗？"),TEXT("Can I find\r\n  \ningredients in the woods?")));
    AddLine(TEXT("assistant"),D->MessengerLine());
    AddLine(TEXT("user"),D->MessengerQuestion());
    D->Lesson=EStep::Extract;
    AddLine(TEXT("assistant"),D->MessengerLine());
    Talk->ShowHistory(TEXT("Fawnia"),TEXT("Unused fallback"));
    Talk->NativeTick(G,0.f);
    Capture(TEXT("FawniaReadback"),Tree,[&](){
     auto* Children=Talk->HistoryLines->GetChildren();
     if(!Talk->IsReadingHistory() || Talk->HistoryText->GetVisibility().IsVisible() ||
        !Children || Children->Num()!=Lines.Num()*2 || !Fits(*Talk->HistoryScroll))return false;
     for(int32 Index=1;Index<Children->Num();Index+=2)
     {
      if(Children->GetChildAt(Index)->GetType()!=FName(TEXT("STextBlock")))return false;
      auto Line=StaticCastSharedRef<STextBlock>(Children->GetChildAt(Index));
      if(Line->GetText().IsEmpty() || Line->GetText().ToString().Contains(TEXT("\n")) ||
         Line->GetDesiredSize().X<70)return false;
     }
     return true;
    });
    Talk->HidePanel();
    // The Q panel is not registered as a live interaction. Real Redraw/NativeTick
    // retain their proximity and player checks. Feed only the shared display routines.
    for(bool Shell:{false,true})
    {
     auto* Bag=NewObject<UForestHarvestMagic>(W);
     Bag->bLayoutBag=true;
     Bag->Ledger=NewObject<UForestMagicItemSave>(Bag);
     auto* Q=NewObject<UForestWhisperWidget>(W);
     Q->Bag=Bag;
     Q->Resource=Shell?TEXT("fixture_shell"):TEXT("fixture_mushroom");
     if(!Q->Initialize()){Passed=false;continue;}
     auto WhisperTree=Q->TakeWidget();
     Q->SizeTranscript(G);
     const FString Speaker=UForestWhisperWidget::SpeciesLabel(Shell,!Shell);
     auto& Log=Q->Log();
     Log.Questions.Add(Pick(TEXT("你能\r\n \n做些什么？"),TEXT("What can\r\n \nyou do?")));
     Log.References.Add(FString());
     Log.Answers.Add(Shell?
      Pick(TEXT("把耳朵贴近一点，\n \n你能听见浪拍在我壳里的声音吗？"),TEXT("Listen closely.\n \nCan you hear the waves breaking inside my shell?")):
      Pick(TEXT("我喜欢钻进冷掉的炉灰里。\r\n \n一碰上还没熄透的炭火，我就给它呵一口暖气。"),
           TEXT("I like to nestle in the cold ashes.\r\n \nIf I find an ember still glowing underneath, I breathe a little warmth into it until it glows bright enough to light the dry twigs.")));
     if(Shell)
     {
      Log.Questions.Add(Pick(TEXT("那这件小物呢？"),TEXT("What about this trinket?")));
      Log.References.Add(Pick(TEXT("潮汐纽扣"),TEXT("Tide button")));
      Log.Answers.Add(Pick(TEXT("它能让一片叶子在水上打旋。\n\n我嘛，倒是能把那片叶子轻轻送到对岸。"),
       TEXT("That button can spin a leaf around in a puddle.\n\nI could carry the same leaf across the stream without letting a single drop spill over its edge.")));
     }
     Q->DrawTranscript(Speaker);
     Capture(Shell?TEXT("ShellTwoReplies"):TEXT("MushroomOneReply"),WhisperTree,[&](){
      auto* Children=Q->Body->GetChildren();
      if(!Children || Children->Num()!=(Shell?5:2) || !Fits(*Q->Transcript) ||
         !Fits(*Q->Heading) || !Fits(*Q->Counter) || Q->Heading->GetText().ToString()!=Speaker ||
         Q->Entry->IsEnabled()==Shell || (!Shell && !Fits(*Q->Entry)))return false;
      for(int32 Index=0;Index<Children->Num();++Index)
      {
       if(Children->GetChildAt(Index)->GetType()!=FName(TEXT("STextBlock")))return false;
       auto Line=StaticCastSharedRef<STextBlock>(Children->GetChildAt(Index));
       const FString Text=Line->GetText().ToString();
       if(Text.IsEmpty() || Text.Contains(TEXT("\n")) || Text.Contains(TEXT("\r")))return false;
       if(Index==1 && Line->GetDesiredSize().X<260)return false;
      }
      return true;
     });
    }
   }
  });
 }
 W->DestroyWorld(false);
 auto Result=MakeShared<FJsonObject>();
 Result->SetBoolField(TEXT("passed"),Passed && Rows.Num()==24 && ForestLanguage::Current()==Before);
 Result->SetArrayField(TEXT("frames"),Rows);
 FString Out;
 FJsonSerializer::Serialize(Result,TJsonWriterFactory<>::Create(&Out));
 return Out;
}
#endif
