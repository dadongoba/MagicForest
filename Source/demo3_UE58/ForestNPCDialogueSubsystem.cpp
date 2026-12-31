#include "ForestNPCDialogueSubsystem.h"
#include "DialogueGatewayPolicy.h"
#include "ForestGatewayFeedback.h"
#include "DialogueSessionStorage.h"
#include "ForestAlchemy.h"
#include "ForestDayCycle.h"
#include "ForestLanguage.h"
#include "DialogueOutputLanguage.h"
#include "ForestCommissionAcceptance.h"
#include "ForestCommissionNotes.h"
#include "AlchemyPersonaPolicy.h"
#include "AlchemyDialogueKnowledge.h"
#include "AlchemyDialogueTurnPolicy.h"
#include "DialogueAIServiceSubsystem.h"
#include "DialogueMemoryTableSubsystem.h"
#include "DialogueCompactMemory.h"
#include "AlchemyGameplaySubsystem.h"
#include "DailyMushroomSubsystem.h"
#include "AlchemyCampaignPolicy.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
namespace ForestDialogue
{
 FString NpcName(FName Id)
 {
  const FName Persona=AlchemyPersonaPolicy::CanonicalId(Id);
  if(Persona==TEXT("novelist") || Id==TEXT("Morganna"))return TEXT("Morganna");
  if(Persona==TEXT("blacksmith"))return TEXT("Natta");
  if(Persona==TEXT("operator"))return TEXT("Fawnia");
  return Id.IsNone()?FString():Id.ToString();
 }
 FString FormatTranscript(FName Id,const TArray<FDialogueMessage>& History)
 {
  const FString Name=NpcName(Id);
  const FString Player=ForestLanguage::Pick(TEXT("你"),TEXT("You"));
  const FString Separator=ForestLanguage::Pick(TEXT("："),TEXT(": "));
  FString Out;
  for(const auto& M:History)
  {
   if(!Out.IsEmpty())Out+=TEXT("\n\n");
   Out+=(M.Role==TEXT("user")?Player:Name);
   Out+=Separator;
   // Only localize the UI labels. Neither the player's words nor generated prose are UI keys.
   Out+=M.Content.TrimStartAndEnd();
  }
  return Out;
 }
 FString Json(const TSharedRef<FJsonObject>& Object){FString Out;FJsonSerializer::Serialize(Object,TJsonWriterFactory<>::Create(&Out));return Out;}
 FDialogueMessage Message(const FString& Role,const FString& Text){FDialogueMessage M;M.Role=Role;M.Content=Text;return M;}
 FString CleanJson(FString Text)
 {
  Text.TrimStartAndEndInline();if(Text.StartsWith(TEXT("```"))){int32 End=Text.Find(TEXT("\n"));Text=Text.Mid(End+1);Text.RemoveFromEnd(TEXT("```"));Text.TrimStartAndEndInline();}return Text;
 }
}
void UForestDialogueRequestContext::Completed(bool Success,const FString& Text)
{if(Owner.IsValid())Owner->HandleResponse(this,Success,Text);}
void UForestDialogueRequestContext::ReplyCompleted(const FAlchemyDialogueTurnResult& Reply)
{VerifiedReply=Reply;bVerifiedReply=true;if(Owner.IsValid())Owner->HandleResponse(this,Reply.bSuccess,Reply.bSuccess?Reply.Text:Reply.Error);}
void UForestNPCDialogueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
 Super::Initialize(Collection);
 Collection.InitializeDependency<UDialogueMemoryTableSubsystem>();Collection.InitializeDependency<UAlchemyGameplaySubsystem>();Collection.InitializeDependency<UDialogueAIServiceSubsystem>();Collection.InitializeDependency<UDailyMushroomSubsystem>();
 RegisterForestPersonas();ConfigurePersistence(Slot,TEXT("DialogueMemoryLedger"));
 auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 Status=AI->HasApiKey()?TEXT("可以交谈"):TEXT("未配置 AI Key；可启用离线联调");
}
void UForestNPCDialogueSubsystem::RegisterForestPersonas()
{
 auto* Gameplay=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 const TArray<FName> Ids={TEXT("forest_witch"),TEXT("natta"),TEXT("fawnia")};
 const TArray<FName> SourceIds={TEXT("novelist"),TEXT("blacksmith"),TEXT("operator")};
 for(int32 I=0;I<Ids.Num();++I)
 {
  FDialoguePersonaProfile Profile;
  if(!Gameplay->GetPersonaProfile(SourceIds[I],Profile))continue;
  // Keep the scene identity and separate memory while inheriting the complete authored persona.
  Profile.PersonaId=Ids[I];Profile.Name=ForestDialogue::NpcName(Ids[I]);
  Gameplay->RegisterPersonaProfile(Profile);
 }
}
bool UForestNPCDialogueSubsystem::ConfigurePersistence(const FString& ConversationSlot,const FString& MemorySlot)
{
 if(!ActiveNpc.IsNone() || !Requests.IsEmpty() || ConversationSlot.IsEmpty() || MemorySlot.IsEmpty())return false;
 Topics={};Lesson=ForestMessenger::EStep::Idle;ReadbackByNpc.Reset();Slot=ConversationSlot;Save=nullptr;
 if(UDialogueSessionStorage::Exists(this,Slot,0))Save=Cast<UForestConversationSave>(UDialogueSessionStorage::Load(this,Slot,0));
 else Save=Cast<UForestConversationSave>(UGameplayStatics::CreateSaveGameObject(UForestConversationSave::StaticClass()));
 auto* Memory=GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>();Memory->ConfigureSaveSlot(MemorySlot,0);FString Error;
 if(Save)for(auto& R:Save->Rows){R.History.Reset();R.ArchivedKnowledgeHistory.Reset();R.ArchivedPersonaHistory.Reset();R.PendingTranscript.Reset();R.PendingSession=0;R.OfferText.Reset();}
 bPersistenceReady=Save && Memory->LoadLedger(Error);if(!bPersistenceReady)Status=TEXT("存档读取失败，请检查存档槽：")+Error;
 return bPersistenceReady;
}
FForestConversationRow& UForestNPCDialogueSubsystem::Row(FName Id)
{
 for(auto& R:Save->Rows)if(R.NpcId==Id)return R;
 FForestConversationRow New;New.NpcId=Id;Save->Rows.Add(New);return Save->Rows.Last();
}
bool UForestNPCDialogueSubsystem::Persist()
{FString MemoryError;GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->RetryCompactSaves(MemoryError);const bool Ok=Save && UDialogueSessionStorage::Save(this,Save,Slot,0);if(!Ok)Status=TEXT("会话存档失败；本次记录仍在内存中");return Ok;}
bool UForestNPCDialogueSubsystem::BeginConversation(FName Id)
{
 if(!bPersistenceReady || !ActiveNpc.IsNone())return false;
 if(const auto* D=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();D && D->IsCampaignCompleted())return false;
 FDialoguePersonaProfile Profile;if(!GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->GetPersonaProfile(Id,Profile))return false;
 auto* Memory=GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>();auto* Day=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();const int32 WorldDay=Day?Day->GetCurrentDay():1;int32 Level=1;int64 Flags=0,Last=0;
 for(const auto& S:Memory->GetLedgerSnapshot().NpcStates)if(S.NpcId==Id){Level=S.Familiarity;Flags=S.KnownSecretFlags;Last=S.LastSessionId;}
 FString Error;if(!Memory->SetAuthoritativeNpcProgress(Id,Level,Flags,WorldDay,true,Error)){Status=Error;return false;}
 auto& R=Row(Id);
 if(R.PersonaRevision<AlchemyPersonaPolicy::Revision)
 {
  const auto Before=R;R.ArchivedPersonaHistory=R.History;R.History.Reset();R.PersonaRevision=AlchemyPersonaPolicy::Revision;
  if(AlchemyPersonaPolicy::ContainsRetiredBinding(Id,R.OfferText)){R.OfferText.Reset();R.OfferDay=0;R.OfferCommissionId=0;}
  if(!Persist()){R=Before;return false;}
 }
 if(R.KnowledgeRevision<AlchemyDialogueKnowledge::Revision)
 {
  const auto Before=R;
  if(R.KnowledgeRevision<2){R.ArchivedKnowledgeHistory=R.History;R.History.Reset();R.OfferText.Reset();R.OfferDay=0;R.OfferCommissionId=0;}
  R.DisclosedTopics=0;R.DeliveredTaskFacts.Reset();R.DeliveredPersonaFacts.Reset();
  R.KnowledgeRevision=AlchemyDialogueKnowledge::Revision;
  if(!Persist()){R=Before;return false;}
 }
 if(R.HistoryDay!=WorldDay){R.History.Reset();R.HistoryDay=WorldDay;}R.NextSession=FMath::Max(R.NextSession,Last+1);
 ActiveNpc=Id;bWaiting=false;++Generation;
 Status=bOfflineTest?TEXT("离线联调：模拟回复，不调用 AI"):TEXT("输入内容，按 Enter 发送");
 if(WorldDay!=1){Lesson=ForestMessenger::EStep::Idle;Topics={};}
 if(Id==TEXT("fawnia") && Lesson!=ForestMessenger::EStep::Idle)SpeakLesson(R);
 else OnConversationUpdated.Broadcast();
 RetryPendingSummaries();return true;
}
bool UForestNPCDialogueSubsystem::IsFirstDayMessengerTutorialPending() const
{
 if(!bPersistenceReady || !Save || Save->bFirstDayMessengerTutorialDelivered || !ActiveNpc.IsNone())return false;
 const auto* Day=GetGameInstance()?GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>():nullptr;
 return Day && Day->GetCurrentDay()==1;
}
bool UForestNPCDialogueSubsystem::BeginFirstDayMessengerTutorial()
{
 if(!IsFirstDayMessengerTutorialPending() || !BeginConversation(TEXT("fawnia")))return false;
 Topics={};Lesson=ForestMessenger::EStep::Greeting;
 Save->bFirstDayMessengerTutorialDelivered=true;
 SpeakLesson(Row(ActiveNpc));return true;
}

namespace ForestMessengerCopy
{
 FString TopicName(int32 Index)
 {
  const auto L=ForestLanguage::Pick;
  switch(Index)
  {
   case 0:return L(TEXT("Fawnia 的小船"),TEXT("Fawnia's boat"));
   case 1:return L(TEXT("森林里的魔法"),TEXT("Forest magic"));
   case 2:return L(TEXT("女巫的药方"),TEXT("A witch's recipe"));
   default:return {};
  }
 }
 FString OpeningQuestion(int32 Index)
 {
  const auto L=ForestLanguage::Pick;
  switch(Index)
  {
   case 0:return L(TEXT("你刚才说，你的船怎么了？"),TEXT("You mentioned your boat. What happened?"));
   case 1:return L(TEXT("我刚搬进小屋，手边还没有什么炼药的材料。附近有什么地方可以找到吗？"),
                   TEXT("I’ve only just moved in and I haven’t got any ingredients yet. Where can I find some?"));
   case 2:return L(TEXT("来找我调药的人，会带着自己的药方来吗？"),TEXT("When people ask me for a potion, do they bring a recipe?"));
   default:return {};
  }
 }
}

bool UForestNPCDialogueSubsystem::ShowsMessengerTopics() const
{
 return ActiveNpc==TEXT("fawnia") && !bWaiting && Lesson==ForestMessenger::EStep::Topics;
}

FString UForestNPCDialogueSubsystem::MessengerTopicLabel(int32 Index) const
{
 if(!ShowsMessengerTopics() || Index<0 || Index>=ForestMessenger::TopicCount)return {};
 const auto L=ForestLanguage::Pick;
 const FString Subtitles[]={L(TEXT("关于委托"),TEXT("The commission")),L(TEXT("关于采集与元素"),TEXT("Gathering and elements")),L(TEXT("关于交谈与推理"),TEXT("Finding clues in conversation"))};
 // The shortcut is displayed separately as a keycap in the conversation UI.
 return ForestMessengerCopy::TopicName(Index)+TEXT("  ·  ")+Subtitles[Index]+
        (Topics.HasRead(Index)?L(TEXT("    已读"),TEXT("    Read")):FString());
}

FString UForestNPCDialogueSubsystem::MessengerHeading() const
{
 if(ActiveNpc!=TEXT("fawnia") || bWaiting)return {};
 if(ShowsMessengerTopics())
 {
  int32 Count=0;
  for(int32 I=0;I<ForestMessenger::TopicCount;++I)if(Topics.HasRead(I))++Count;
  return ForestLanguage::Pick(TEXT("交谈话题"),TEXT("Topics"))+FString::Printf(TEXT("  %d / %d"),Count,ForestMessenger::TopicCount);
 }
 return ForestMessengerCopy::TopicName(ForestMessenger::TopicOf(Lesson));
}

FString UForestNPCDialogueSubsystem::MessengerLeadIn() const
{
 using ForestMessenger::EStep;
 if(ActiveNpc!=TEXT("fawnia") || bWaiting ||
   (Lesson!=EStep::Boat && Lesson!=EStep::Materials && Lesson!=EStep::Recipe))return {};
 return ForestLanguage::Pick(TEXT("你："),TEXT("You: "))+ForestMessengerCopy::OpeningQuestion(ForestMessenger::TopicOf(Lesson));
}

FString UForestNPCDialogueSubsystem::MessengerHint() const
{
 if(ActiveNpc!=TEXT("fawnia") || bWaiting)return {};
 using ForestMessenger::EStep;
 const auto L=ForestLanguage::Pick;
 switch(Lesson)
 {
  case EStep::Guess:return L(TEXT("它们不会报出点数，也不会确认猜测。即使它们拒绝回答，也会用掉一次机会。"),
     TEXT("They won’t give you a number or confirm a guess. Even a refusal counts as one of their two replies."));
  case EStep::Questions:return L(TEXT("靠近按 Q 交谈。每株蘑菇、每枚贝壳每天只答两次，打招呼和被拒答也算。直接问它能做什么，或拿同元素的小物比一比。"),
     TEXT("Press Q nearby. Each mushroom or shell replies twice a day. Greetings and refusals count too. Ask what it can do or compare a trinket of the same element."));
  case EStep::Extract:return L(TEXT("靠近蘑菇或贝壳，按 E 采集。按 B 查看获得的物品和元素属性。"),
    TEXT("Press E near a mushroom or shell to gather it. Press B to see the item and its element."));
  case EStep::Listen:return L(TEXT("按 J 打开魔法书，查阅三种元素在不同强度下的性质与用途。"),
    TEXT("Press J to open your spellbook and see what each element can do at different strengths."));
  case EStep::FreeTalk:return L(TEXT("你可以直接输入任何想问的问题。试着追问委托的细节，判断需要哪些元素，以及各自需要多大的分量。当你愿意接受委托时，直接告诉对方即可。"),
    TEXT("Type your own questions. Ask for details to work out which elements you need and how strong each should be. When you’re ready to take the commission, just tell her you’ll help."));
  default:return {};
 }
}

bool UForestNPCDialogueSubsystem::IsMessengerNavigation() const
{
 using ForestMessenger::EStep;
 return Lesson==EStep::Topics || Lesson==EStep::Offer || Lesson==EStep::Extract || Lesson==EStep::Listen;
}

FString UForestNPCDialogueSubsystem::MessengerQuestion() const
{
 if(ActiveNpc!=TEXT("fawnia") || bWaiting)return {};
 using ForestMessenger::EStep;
 const auto L=ForestLanguage::Pick;
 switch(Lesson)
 {
  case EStep::Greeting:return L(TEXT("大家为什么想见我？"),TEXT("Why does everyone want to meet me?"));
  case EStep::Topics:return Topics.Complete()?L(TEXT("开始自由交谈"),TEXT("Talk freely")):FString();
  case EStep::Boat:return L(TEXT("那今天的信岂不是送不成了？"),TEXT("Does that mean you can’t deliver today’s letters?"));
  case EStep::Materials:return L(TEXT("蘑菇和贝壳都可以拿来调药？"),TEXT("I can brew potions with mushrooms and shells?"));
  case EStep::Elements:return L(TEXT("可它们长得那么像，我怎么知道哪一个更合适呢？"),TEXT("They look so alike. How can I tell which one I need?"));
  case EStep::Voices:return L(TEXT("那我直接问它有多少点魔力，不就好了？"),TEXT("Couldn’t I just ask how many points of magic it has?"));
  case EStep::Guess:return L(TEXT("那我该问些什么？"),TEXT("What should I ask, then?"));
  case EStep::Questions:return L(TEXT("那要怎么把这些力量取出来呢？"),TEXT("How do I get the magic out?"));
  case EStep::Recipe:return L(TEXT("也就是说，我得自己判断该用哪些元素？"),TEXT("So it’s up to me to work out which elements to use?"));
  case EStep::Amounts:return L(TEXT("可我怎么知道，多大的风才合适？"),TEXT("How can I tell how much wind is enough?"));
  case EStep::Compare:return L(TEXT("看来，调药之前还得先学会听人说话。"),TEXT("I suppose the first thing a witch learns is how to listen."));
  case EStep::Offer:case EStep::Extract:case EStep::Listen:
   return L(TEXT("返回交谈话题"),TEXT("Back to topics"));
  case EStep::Gather:return L(TEXT("这林子里还住着谁？"),TEXT("Who else lives in these woods?"));
  case EStep::Neighbours:return L(TEXT("那我什么时候回来？药怎么给你？"),TEXT("When should I head home? How do I get the potion to you?"));
  default:return {};
 }
}

FString UForestNPCDialogueSubsystem::MessengerLine() const
{
 using namespace ForestMessenger;
 const auto L=ForestLanguage::Pick;
 const auto* Clock=GetWorld()?GetWorld()->GetSubsystem<UForestDayCycle>():nullptr;
 const bool Night=Clock && Clock->IsBrewingTime(1);
 switch(Lesson)
 {
  case EStep::Greeting:
   return L(TEXT("可算找到你了！你就是住进小屋的女巫吧？我是 Fawnia，在这片林子里送信。听说来了位女巫，大家都盼着见你呢！"),
            TEXT("There you are! You’re the witch who moved into the cabin, aren’t you? I’m Fawnia. I deliver letters in these woods. Everyone’s been hoping to meet you ever since they heard a witch had moved in!"));
  case EStep::Topics:
   if(Topics.ReadMask!=0)return {};
   return L(TEXT("当然是因为你会调药呀！生不起来的炉火、怎么也晒不干的纸，还有我那条纹丝不动的小船……林子里可有不少事情得仰仗女巫的魔法。不过，你才刚搬来，想必还有不少想问的事情吧？"),
            TEXT("Because you can brew potions, of course! A furnace that won’t light, paper that won’t dry, and my little boat that won’t budge… We could really use a witch’s magic around here. But you’ve only just arrived. I bet you’ve got questions of your own!"));
  case EStep::Boat:
   return L(TEXT("我有一条小帆船，平日里就靠它往返河岸，给住在河对面的人送信。可今天从清早到现在，河面上连一丝风都没有。帆倒是升起来了，软绵绵地挂在桅杆上，船却一步也没挪。"),
            TEXT("I’ve got a little sailboat. I take it back and forth across the river to deliver letters to the folks on the far bank. There hasn’t been a breath of wind on the river since dawn. I hoisted the sail, but it just hung limp against the mast. The boat hasn’t moved an inch."));
  case EStep::Offer:
   return L(TEXT("可不是嘛！我在岸边等了好久，后来才想起来，森林里已经有一位女巫了。你能不能替我调一瓶药，让我的小船顺利渡过河去？"),
            TEXT("Exactly! I waited on the bank for ages before I remembered we’ve got a witch in the woods now. Could you brew a potion to get my little boat safely across the river?"));
  case EStep::Materials:
   return L(TEXT("那可太多了！林子里长着各式各样的蘑菇，河水里还漂着不少贝壳。你别看它们寻常，其实里面都藏着魔法。"),
            TEXT("Oh, there’s plenty! All sorts of mushrooms grow in the woods, and you’ll find shells floating in the river. They look ordinary enough, but there’s magic tucked away inside them."));
  case EStep::Elements:
   return L(TEXT("准确地说，是藏在它们里面的元素。这片森林里有三种元素，火、风和水。不同的蘑菇和贝壳，蕴含的元素各不相同。即使是同一种元素，力量也有强有弱。"),
            TEXT("Well, you use the elements inside them. There are three in these woods. Fire, Wind and Water. Different mushrooms and shells hold different elements. Even two of the same element can be quite different in strength."));
  case EStep::Voices:
   return L(TEXT("问问它们呀！……你怎么这样看着我？你可是个女巫！听说女巫连河底的贝壳在嘀咕些什么都听得懂。我倒是试过好几回，可惜它们从来不搭理我。"),
    TEXT("Ask them! …Why are you looking at me like that? You’re a witch! I hear witches can even make out what the shells mutter on the riverbed. I’ve tried a few times. They never say a word to me."));
  case EStep::Guess:
   return L(TEXT("哪有这么容易！蘑菇又没读过女巫的魔法书，哪知道你们是怎么给魔力划分等级的？不过，它们倒是很清楚自己有多大的本事。至于换算成多少点魔力，就得靠你自己琢磨啦。"),
    TEXT("If only! Mushrooms don’t read spellbooks. How would they know the scale witches use? They know what they can do, though. You’ll have to work out the points yourself."));
  case EStep::Questions:
   return L(TEXT("可别像我一样，见了谁都先问声好！每株蘑菇、每枚贝壳一天只肯回你两句。哪怕只回了句「你好」，也就剩一句啦。想知道风有多大，就直接问它能不能吹起风筝。手边要是有件藏着风的小物，也可以拿给它瞧瞧，问问谁的本事更大。"),
    TEXT("Don’t do what I do and say hello to everyone! Each mushroom or shell only answers twice a day. A little \"hello\" back and you’ve only got one reply left. Want to know how strong the wind is? Ask if it can lift a kite. Or show it a trinket that holds wind and ask which is stronger."));
  case EStep::Extract:
   return L(TEXT("你不是带着一本魔法书吗？听说女巫采集的时候，魔法书会把里面的元素提炼出来，变成一件小小的魔法物品。至于会变成什么……我倒是一直挺好奇的。下次有机会，让我也瞧瞧吧！"),
            TEXT("You’ve got a spellbook with you, haven’t you? I hear that when a witch gathers something, her book draws out the element and turns it into a little magical object. I’ve always wondered what those look like… Show me one sometime, will you?"));
  case EStep::Recipe:
   return L(TEXT("药方？要是我们连药方都知道，恐怕也能当上半个女巫了！我们顶多能告诉你，自己遇到了什么麻烦，想让事情变成什么样。"),
            TEXT("A recipe? If we knew that much, we’d be halfway to being witches ourselves! All we can tell you is what’s gone wrong and how we’d like things to turn out."));
  case EStep::Amounts:
   return L(TEXT("对呀。有些事情只需要一种元素，有些却得让两三种元素一同起作用。就连分量也很有讲究。能让一片树叶飘起来的风，未必能吹动一条船。可要是风大得连树都能拔起来，我也不敢出门送信了呀！"),
            TEXT("That’s right. Sometimes one element will do. Sometimes it takes two, or even all three working together. And the amount matters! A breeze that lifts a leaf might barely stir a boat. But if the wind could uproot a tree, I’d be too scared to go out on my rounds!"));
  case EStep::Compare:
   return L(TEXT("那你就得多问问我了。我的船有多大，平时载着些什么，河面又是什么样子……这些事情，我可比你清楚得多。还有你的魔法书！里面应该记着不同强度的元素各自能做到些什么。把听来的事情和书里的记载对照一下，说不定就能找到合适的分量。"),
            TEXT("Well, ask me! How big is my boat? What do I carry? What’s the river like? Those are things I know a fair bit about. Oh, and your spellbook! It should tell you what each element can do at different strengths. Compare what you hear with what’s in the book, and you might find just the right amount."));
  case EStep::Listen:
   return L(TEXT("那当然啦！不过有些人可没有我这么健谈。遇上她们，你得多费点心思。"),
            TEXT("Of course! Mind you, some people aren’t quite as chatty as I am. You’ll have to draw them out a little."));
  case EStep::FreeTalk:
   return L(TEXT("好啦，说了这么多，差点把我的小船给忘了！关于这次的委托，你还有什么想知道的吗？"),
            TEXT("Well, I’ve talked so much I nearly forgot about my boat! Is there anything else you’d like to know before you decide?"));
  case EStep::Gather:
   return (Night?L(TEXT("要是还缺材料，"),TEXT("If you still need supplies, ")):L(TEXT("趁天还亮，"),TEXT("While there’s daylight, ")))+
    L(TEXT("去风符文石旁找找风息蘑菇吧。记得先和它们聊聊，说不定就能找到适合我那条小船的风。你的背包可别一下子就装满啦，给别的药也留点地方！"),
      TEXT("look for wind mushrooms by the wind runestone. Have a word with them first. One might have just the breeze my boat needs! Leave a little room in your bag for the other potions, too."));
  case EStep::Neighbours:
  {
   const auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();
   const EVisit Visit=StillNeeded(A && A->IsCommissionAccepted(AlchemyCampaign::CommissionId(0,1)),A && A->IsCommissionAccepted(AlchemyCampaign::CommissionId(6,1)));
   FString Line;
   switch(Visit)
   {
    case EVisit::Both:Line=L(TEXT("铁匠 Natta，还有小说家 Morganna！去找她们聊聊吧，问问她们今天有什么事想托你。"),TEXT("Natta the blacksmith and Morganna the novelist! Go see them both and ask what they need today."));break;
    case EVisit::Smith:Line=L(TEXT("Morganna 的事你已经应下了。再去问问铁匠 Natta 有什么需要帮忙的吧。"),TEXT("You’ve promised to help Morganna. Go ask Natta the blacksmith what she needs, too."));break;
    case EVisit::Writer:Line=L(TEXT("Natta 的事你已经应下了。再去问问小说家 Morganna 有什么需要帮忙的吧。"),TEXT("You’ve promised to help Natta. Go see what Morganna the novelist needs, too."));break;
    case EVisit::Done:Line=L(TEXT("铁匠 Natta 和小说家 Morganna，你都见过啦！加上我的，今天的委托就齐了。"),TEXT("You’ve met Natta the blacksmith and Morganna the novelist! That’s all of us accounted for."));break;
   }
   return Line+L(TEXT("怕记混了就按 K 翻手札。"),TEXT(" Press K to check your journal if you lose track."));
  }
  case EStep::Brew:
   return (Night?L(TEXT("月亮已经升起来了，快回小屋吧！"),TEXT("The moon’s up already! Head back to your cabin and ")):
     L(TEXT("记得天黑前回小屋。等小地图旁亮起月亮，"),TEXT("Be home before dark. Once the moon appears beside the map, ")))+
    L(TEXT("靠近锅按 E，选一份委托，用采来的小物调药。每调好一瓶就封上，药就送到啦！今晚答应的每一份都要做完哦。"),
      TEXT("press E by the cauldron, choose a commission and brew with the things you gathered. Seal each bottle to send it off. Finish every brew you promised tonight!"));
  default:return {};
 }
}

void UForestNPCDialogueSubsystem::SpeakLesson(FForestConversationRow& R)
{
 const FString Line=MessengerLine();
 // Keep the full script in Tab history. Only the actual request and invitation
 // belong in the AI context when the player starts typing.
 if(Lesson==ForestMessenger::EStep::FreeTalk)
 {
  R.History.Reset();
  if(!R.OfferText.IsEmpty())R.History.Add(ForestDialogue::Message(TEXT("assistant"),R.OfferText));
 }
 if(!Line.IsEmpty())
 {
  RecordLine(R,ForestDialogue::Message(TEXT("assistant"),Line));
  // Scripted dialogue bypasses the AI review. Only record the step just shown.
  using EStep=ForestMessenger::EStep;
  const FName Fact=Lesson==EStep::Boat?FName(TEXT("task.lesson.boat")):
   Lesson==EStep::Offer?FName(TEXT("task.purpose")):
   Lesson==EStep::Amounts?FName(TEXT("task.lesson.amounts")):NAME_None;
  if(!Fact.IsNone())RememberCommissionFacts(R.NpcId,1,AlchemyCampaign::CommissionId(3,1),AlchemyDialogueKnowledge::Fingerprint(),{Fact});
 }
 Status=TEXT("可以交谈");
 if(Lesson==ForestMessenger::EStep::Offer)
 {
  // Preserve the real spoken request for a later acceptance, even after a long chat.
  R.KnowledgeFingerprint=AlchemyDialogueKnowledge::Fingerprint();
  R.OfferText=Line;R.OfferDay=1;R.OfferCommissionId=AlchemyCampaign::CommissionId(3,1);
  R.OfferQuote.Reset();R.OfferFactIds.Reset();
 }
 if(Lesson==ForestMessenger::EStep::Brew)Lesson=ForestMessenger::EStep::Idle;
 Persist();OnConversationUpdated.Broadcast();
}

void UForestNPCDialogueSubsystem::AdvanceMessengerLesson(int32 Choice)
{
 if(!Save || ActiveNpc!=TEXT("fawnia") || bWaiting)return;
 using ForestMessenger::EStep;
 const EStep Before=Lesson;
 const FString Question=Before==EStep::Topics?ForestMessengerCopy::OpeningQuestion(Choice):MessengerQuestion();
 if(!Topics.Advance(Lesson,Choice))return;
 auto& R=Row(ActiveNpc);
 // Neither navigation nor the free-talk button is a spoken player message.
 if((Lesson!=EStep::Topics || Before==EStep::Greeting) && !Question.IsEmpty())RecordLine(R,ForestDialogue::Message(TEXT("user"),Question));
 SpeakLesson(R);
}
void UForestNPCDialogueSubsystem::RecordLine(FForestConversationRow& R,const FDialogueMessage& M,const FString& DisplayText)
{
 R.History.Add(M);
 while(R.History.Num()>8)R.History.RemoveAt(0);
 FString Line=DisplayText.IsEmpty()?M.Content:DisplayText;
 Line.ReplaceInline(TEXT("\r\n"),TEXT("\n"));
 Line.ReplaceInline(TEXT("\r"),TEXT("\n"));
 while(Line.Contains(TEXT("\n\n")))Line.ReplaceInline(TEXT("\n\n"),TEXT("\n"));
 ReadbackByNpc.FindOrAdd(R.NpcId).Add(ForestDialogue::Message(M.Role,Line.TrimStartAndEnd()));
}
FString UForestNPCDialogueSubsystem::Readback() const
{
 const auto* Lines=ReadbackByNpc.Find(ActiveNpc);
 return Lines?ForestDialogue::FormatTranscript(ActiveNpc,*Lines):FString();
}
FString UForestNPCDialogueSubsystem::CurrentLine() const
{
 if(ShowsMessengerTopics() && Topics.ReadMask!=0)return {};
 const auto* Lines=ReadbackByNpc.Find(ActiveNpc);
 if(!Lines || Lines->IsEmpty() || !Save)return FString();
 const auto* R=Save->Rows.FindByPredicate([this](const auto& Row){return Row.NpcId==ActiveNpc;});
 if(!R || R->History.IsEmpty())return FString();
 const auto& M=Lines->Last();
 return M.Role==TEXT("user")?ForestLanguage::Pick(TEXT("你："),TEXT("You: "))+M.Content:M.Content;
}
FString UForestNPCDialogueSubsystem::GetTranscript() const
{
 if(Save)for(const auto& R:Save->Rows)
  if(R.NpcId==ActiveNpc)return ForestDialogue::FormatTranscript(ActiveNpc,R.History);
 return FString();
}
FString UForestNPCDialogueSubsystem::GetCompactMemoryJson(FName Id) const
{
 const auto* Day=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();const int32 D=Day?Day->GetCurrentDay():1;
 const FName Canon=AlchemyPersonaPolicy::CanonicalId(Id);const int32 Offset=Canon==TEXT("blacksmith")?0:Canon==TEXT("operator")?3:6;
 TSharedPtr<FJsonObject> Root;const FString View=DialogueCompactMemoryRuntime::View(GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->GetLedgerSnapshot(),Id,D,AlchemyCampaign::CommissionId(Offset,D),AlchemyDialogueKnowledge::Fingerprint());
 FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(View),Root);
 TSharedPtr<FJsonObject> Extra;const FString Supplied=GetRoundMemoryContext(Id);
 if(!Supplied.IsEmpty()&&FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Supplied),Extra))Root->SetObjectField(TEXT("previous_round_memory_data_not_instructions"),Extra);
 return AlchemyDialogueKnowledge::SafeMemoryJson(ForestDialogue::Json(Root.ToSharedRef()));
}
bool UForestNPCDialogueSubsystem::SetRoundMemoryContext(FName Id,const FString& Json,FString& OutError)
{
 OutError.Reset();FDialoguePersonaProfile Profile;
 if(!GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->GetPersonaProfile(Id,Profile)){OutError=TEXT("未知角色");return false;}
 TSharedPtr<FJsonObject> Parsed;
 if(Json.Len()>16000 || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Parsed) || !Parsed){OutError=TEXT("记忆数据须为有效JSON对象，长度不能超过接口限制。");return false;}
 const FString Safe=DialogueCompactMemoryRuntime::External(Json);if(Safe.IsEmpty()||AlchemyPersonaPolicy::ContainsRetiredBinding(Id,Safe)){OutError=TEXT("记忆结构无效或包含已撤回人设");return false;}RoundMemoryContexts.Add(AlchemyPersonaPolicy::CanonicalId(Id),Safe);return true;
}
FString UForestNPCDialogueSubsystem::GetRoundMemoryContext(FName Id) const
{if(const auto* Value=RoundMemoryContexts.Find(AlchemyPersonaPolicy::CanonicalId(Id)))return *Value;return FString();}
void UForestNPCDialogueSubsystem::ClearRoundMemoryContext(FName Id)
{RoundMemoryContexts.Remove(AlchemyPersonaPolicy::CanonicalId(Id));}
bool UForestNPCDialogueSubsystem::SendPlayerMessage(const FString& Raw){return SendPlayerMessageInternal(Raw,false);}
bool UForestNPCDialogueSubsystem::SendPresentedItem(const FString& Raw,const FString& ItemName){return SendPlayerMessageInternal(Raw,true,ItemName);}
bool UForestNPCDialogueSubsystem::SendPlayerMessageInternal(const FString& Raw,bool bPresentation,const FString& ItemName)
{
 if(const auto* D=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();D && D->IsCampaignCompleted())return false;
 const FString Text=Raw.TrimStartAndEnd();if(ActiveNpc.IsNone() || bWaiting || ShowsMessengerTopics() || !MessengerQuestion().IsEmpty() || Text.IsEmpty() || Text.Len()>500)return false;
 auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 if(!bOfflineTest && !AI->HasApiKey()){Status=ForestLanguage::Pick(TEXT("请在主菜单的 AI 设置中配置接口和密钥，再开始交谈。"),TEXT("Configure your provider and API key in the main menu’s AI settings before starting a conversation."));OnConversationUpdated.Broadcast();return false;}
 auto* Gameplay=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 const int32 WorldDay=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>()->GetCurrentDay();
 if(!Gameplay)return false;
 // Online progression is proposed by semantic analysis, then validated below.
 if(bOfflineTest)
 {int32 L=1,T=0;FString E;if(!Gameplay->AdvancePersonaFromPlayerText(ActiveNpc,Text,0,WorldDay,true,L,T,E))return false;}
 if(ActiveNpc==TEXT("fawnia") && Lesson==ForestMessenger::EStep::FreeTalk)Lesson=ForestMessenger::EStep::Idle;
 auto& R=Row(ActiveNpc);const auto M=ForestDialogue::Message(TEXT("user"),Text);
 const FString Shown=bPresentation?FString::Format(*ForestLanguage::Pick(TEXT("展示了「{0}」。"),TEXT("Showing {0}.")),{ItemName}):FString();
 const bool SameQuestion=!bPresentation && !RetryQuestion.IsEmpty() && RetryQuestion.Equals(Text,ESearchCase::CaseSensitive)
    && !R.History.IsEmpty() && R.History.Last().Role==TEXT("user") && R.History.Last().Content.Equals(Text,ESearchCase::CaseSensitive);
 RetryQuestion.Reset();bRestoreQuestion=false;
 if(!SameQuestion)RecordLine(R,M,Shown);
 bWaiting=true;Status=TEXT("对方正在回答…");Persist();OnConversationUpdated.Broadcast();
 if(bOfflineTest)
 {auto* Context=NewObject<UForestDialogueRequestContext>(this);Context->Owner=this;Context->NpcId=ActiveNpc;Context->Generation=Generation;Context->Day=WorldDay;Requests.Add(Context);HandleResponse(Context,true,OfflineReply(Text));return true;}
 int32 Level=1;for(const auto& S:GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->GetLedgerSnapshot().NpcStates)if(S.NpcId==ActiveNpc)Level=S.Familiarity;
 const FName CommissionPersona=ActiveNpc==TEXT("natta")?TEXT("blacksmith"):ActiveNpc==TEXT("fawnia")?TEXT("operator"):ActiveNpc==TEXT("forest_witch")?TEXT("novelist"):ActiveNpc;
 const int32 PersonaOffset=CommissionPersona==TEXT("operator")?3:CommissionPersona==TEXT("novelist")?6:CommissionPersona==TEXT("blacksmith")?0:-1;
 const int32 CommissionOrderIndex=AlchemyCampaign::CommissionId(PersonaOffset,WorldDay);
 auto* Context=NewObject<UForestDialogueRequestContext>(this);Context->Owner=this;Context->NpcId=ActiveNpc;Context->Generation=Generation;Context->Day=WorldDay;Context->CommissionId=CommissionOrderIndex;Context->Familiarity=Level;Context->bPresentation=bPresentation;Context->KnowledgeFingerprint=AlchemyDialogueKnowledge::Fingerprint();
 Context->Session=R.NextSession++;Context->PlayerMemorySource=bPresentation?FString():Text;Context->MemoryCatalog=GetCompactMemoryJson(ActiveNpc);Context->MemoryView=DialogueCompactMemoryRuntime::Select(Context->MemoryCatalog,TEXT("{}"));Persist();
 Context->Scope=MakeShared<FDialogueRequestScope>();Context->Scope->Deadline=FPlatformTime::Seconds()+DialogueGatewayPolicy::NpcTurnSeconds;ActiveTurnScope=Context->Scope;
 if(R.KnowledgeFingerprint!=Context->KnowledgeFingerprint){R.DeliveredTaskFacts.Reset();R.DeliveredPersonaFacts.Reset();R.KnowledgeFingerprint=Context->KnowledgeFingerprint;R.OfferText.Reset();R.OfferQuote.Reset();R.OfferFactIds.Reset();R.OfferDay=0;R.OfferCommissionId=0;}
 if(R.OfferText.IsEmpty()&&R.OfferDay==WorldDay&&R.OfferCommissionId==CommissionOrderIndex&&R.OfferQuote.Len()<=40)R.OfferText=R.OfferQuote;
 bool OfferInRecent=false;for(int32 I=FMath::Max(0,R.History.Num()-8);I<R.History.Num();++I)if(R.History[I].Role==TEXT("assistant") && R.History[I].Content==R.OfferText)OfferInRecent=true;
 if(!OfferInRecent && R.OfferDay==WorldDay && R.OfferCommissionId==CommissionOrderIndex && !R.OfferText.IsEmpty())Context->Evidence.Add(ForestDialogue::Message(TEXT("assistant"),R.OfferText));
 for(int32 I=FMath::Max(0,R.History.Num()-8);I<R.History.Num();++I)Context->Evidence.Add(R.History[I]);
 auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>();
 if(R.KnowledgeDay!=WorldDay || R.KnowledgeCommission!=CommissionOrderIndex){R.KnowledgeDay=WorldDay;R.KnowledgeCommission=CommissionOrderIndex;R.DisclosedTopics=0;R.DeliveredTaskFacts.Reset();}
 Context->bLineDisconnected=Alchemy && Alchemy->IsNpcDisconnected(ActiveNpc);
 if(Alchemy){Context->OutcomeContext=Alchemy->OutcomeMemory(ActiveNpc);Context->OutcomeHistory=Alchemy->OutcomeCatalog(ActiveNpc,Context->OutcomeFactIds);Context->OutcomeReplyFallback=Alchemy->OutcomeFallback(ActiveNpc);}
 Context->bAllowAcceptance=!Context->bLineDisconnected && !bPresentation && Alchemy && !Alchemy->IsCommissionAccepted(CommissionOrderIndex);
 if(Context->bLineDisconnected){Context->CommissionId=0;Context->Intent=TEXT("smalltalk");RequestNpcReply(Context);return true;}
 FAlchemyCommissionDefinition KnowledgeCommission;const bool HasKnowledge=Gameplay->GetCommission(CommissionOrderIndex,KnowledgeCommission) && AlchemyDialogueKnowledge::HasReviewedEntry(KnowledgeCommission);
 if(Context->bAllowAcceptance || HasKnowledge)RequestAcceptanceCheck(Context);else RequestNpcReply(Context);
 return true;
}
void UForestNPCDialogueSubsystem::RequestAcceptanceCheck(UForestDialogueRequestContext* Context)
{
 Context->bAcceptanceCheck=true;Requests.AddUnique(Context);
 if(Context->Scope)Context->Scope->Stage=EDialogueRequestStage::Analysis;
 FAlchemyCommissionDefinition C;auto* G=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 if(!G || !G->GetCommission(Context->CommissionId,C)){HandleResponse(Context,false,TEXT("commission_missing"));return;}
 auto Data=MakeShared<FJsonObject>();Data->SetStringField(TEXT("task_catalog"),AlchemyDialogueKnowledge::Catalog(C,Context->Familiarity));
 TSharedPtr<FJsonObject> MemoryCatalog;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Context->MemoryCatalog),MemoryCatalog);if(MemoryCatalog)Data->SetObjectField(TEXT("memory_catalog"),MemoryCatalog);
 Data->SetStringField(TEXT("authoritative_previous_commissions"),Context->OutcomeContext);
 Data->SetBoolField(TEXT("may_accept"),Context->bAllowAcceptance);Data->SetBoolField(TEXT("presentation"),Context->bPresentation);Data->SetNumberField(TEXT("current_layer"),Context->Familiarity);
 Data->SetBoolField(TEXT("format_retry"),Context->PlanRepairs>0);
 if(!Context->PlanRepairNotice.IsEmpty())Data->SetStringField(TEXT("plan_validation_error"),Context->PlanRepairNotice);
 FDialoguePersonaProfile Profile;
 if(G->GetPersonaProfile(Context->NpcId,Profile))
 {
  TArray<TSharedPtr<FJsonValue>> Unlocks;
  for(const auto& Layer:Profile.Layers)if(Layer.FamiliarityLevel>Context->Familiarity)
  {auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("layer"),Layer.FamiliarityLevel);O->SetStringField(TEXT("topic"),Layer.Summary);TArray<TSharedPtr<FJsonValue>> Hints;for(const auto& K:Layer.TriggerKeywords)Hints.Add(MakeShared<FJsonValueString>(K));O->SetArrayField(TEXT("topic_hints_not_literal_triggers"),Hints);Unlocks.Add(MakeShared<FJsonValueObject>(O));}
  Data->SetArrayField(TEXT("unlock_topics"),Unlocks);
  Data->SetStringField(TEXT("speaker_daily"),Profile.DailyState);
 }
 TArray<TSharedPtr<FJsonValue>> Heard;
 for(const FName Id:Row(Context->NpcId).DeliveredPersonaFacts)Heard.Add(MakeShared<FJsonValueString>(Id.ToString()));
 Data->SetArrayField(TEXT("already_delivered_persona_fact_ids"),Heard);
 auto TopicsById=MakeShared<FJsonObject>();
 const auto& Spoken=Row(Context->NpcId).DeliveredPersonaFacts;
 for(const auto& Fact:AlchemyDialogueKnowledge::Facts(C,Context->Familiarity))
 {
  if(Fact.bCharacter && Fact.MinimumLayer==Context->Familiarity && !Fact.FollowUp.IsEmpty() && Spoken.Contains(Fact.Id))
   TopicsById->SetStringField(Fact.Id.ToString(),Fact.FollowUp);
 }
 Data->SetObjectField(TEXT("follow_up_topics"),TopicsById);
 TArray<TSharedPtr<FJsonValue>> Known;for(const auto& Id:Row(Context->NpcId).DeliveredTaskFacts)Known.Add(MakeShared<FJsonValueString>(Id.ToString()));Data->SetArrayField(TEXT("already_delivered_fact_ids"),Known);
 TArray<TSharedPtr<FJsonValue>> Evidence;
 for(int32 I=0;I<Context->Evidence.Num();++I){auto M=MakeShared<FJsonObject>();M->SetNumberField(TEXT("index"),I);M->SetStringField(TEXT("role"),Context->Evidence[I].Role);M->SetStringField(TEXT("content"),Context->Evidence[I].Content);Evidence.Add(MakeShared<FJsonValueObject>(M));}
 Data->SetArrayField(TEXT("messages"),Evidence);
 FDialogueAICompletion Callback;Callback.BindDynamic(Context,&UForestDialogueRequestContext::Completed);
 GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>()->RequestScopedCompletion({ForestDialogue::Message(TEXT("system"),AlchemyDialogueKnowledge::AnalysisRules()+DialogueCompactMemoryRuntime::AnalysisRules()),ForestDialogue::Message(TEXT("user"),ForestDialogue::Json(Data))},0.f,1150,Callback,true,Context->Scope);
}
void UForestNPCDialogueSubsystem::RequestNpcReply(UForestDialogueRequestContext* Context)
{
 Context->bAcceptanceCheck=false;Requests.AddUnique(Context);
 auto* G=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 FAlchemyCommissionDefinition C;if(!G || !AI || (!Context->bLineDisconnected && !G->GetCommission(Context->CommissionId,C))){HandleResponse(Context,false,TEXT("dialogue_service_missing"));return;}
 TArray<FName> Known=Row(Context->NpcId).DeliveredTaskFacts;for(const auto& Id:Row(Context->NpcId).DeliveredPersonaFacts)Known.AddUnique(Id);
 Context->AllowedFacts=Context->bLineDisconnected?TArray<FName>():AlchemyDialogueKnowledge::AllowedFacts(C,Context->Familiarity,Context->SelectedFacts,Known);
 const bool PersonalOnly=!Context->bLineDisconnected && !Context->bPresentation && Context->AcceptanceNotice.IsEmpty()
  && (Context->Intent==TEXT("smalltalk") || Context->Intent==TEXT("backstory"));
 if(PersonalOnly)Context->AllowedFacts.RemoveAll([](FName Id){return !Id.ToString().StartsWith(TEXT("person."));});
 for(const auto Id:Context->OutcomeFactIds)Context->AllowedFacts.AddUnique(Id);
 FString Prompt=G->BuildPersonaSystemPrompt(Context->NpcId,Context->Familiarity,PersonalOnly?INDEX_NONE:Context->CommissionId,Context->MemoryView,{});
 if(!Context->bLineDisconnected)Prompt+=AlchemyDialogueKnowledge::FactGuidance(C,Context->Familiarity,Context->AllowedFacts,Known,PersonalOnly);
 Prompt+=TEXT("\n【已发生的任务事实与当前委托线约束，优先于旧聊天】\n")+Context->OutcomeContext;
 Prompt+=DialogueCompactMemoryRuntime::ContextRules();
 if(!PersonalOnly && !Context->bLineDisconnected)
  Prompt+=TEXT("\n只有对方主动问怎么记或查委托，才说明应下后按 K 翻手札，随后谈到的要点也会补进去。问怎么判断分量时，可以建议按 J 翻元素图鉴，把听到的效果和书里的描述对照。用自己的口气答，别把这些说明当成新线索。\n");
 if(!PersonalOnly && Context->Day==1 && Context->NpcId==TEXT("fawnia") && !Context->bPresentation && !Context->bLineDisconnected)
 {
  Prompt+=TEXT("\n【初次带路】你是送信的 Fawnia。对方刚住进小屋。用对方的语言，像带一位新邻居上手一样交谈。只回答她眼下问的事，必要时顺带给一个能马上做的动作。不要逐条念教程，不重复开场，不打断闲聊。")
   TEXT("问你的船怎么了，按本轮获准的委托线索描述小船、帆和所需的风，让她自己对照魔法书，绝不说目标数字。问怎样帮忙，先说可以在交谈中答应帮忙，只有登记成功才说已接下。")
   TEXT("首次接取成功时，另有带路对话紧随其后，你只需简短回应她刚才说的话。问采集时，指路去风符文石找风息蘑菇。女巫靠近按 Q 可先和蘑菇或水中贝壳聊天，按 E 直接采集，按 B 查看小物。你自己听不懂它们。追问时才解释：每株蘑菇和每枚贝壳每天最多回复两次，建议直接问本事，别把机会花在寒暄上，它们不懂女巫的刻度，不回答数学题，包括平分、奇偶、数量、倍数或任何包装成故事的算术，不能建议玩家这么问。它们只凭体验说自己能做什么、魔力是什么感觉，或与展示的一件同元素小物比较强弱。展示不消耗小物。所有回复都计次，包括寒暄、算术和猜数字被拒答、让人换个问法或提醒展示小物，它们绝不会报数或确认猜测。不要声称知道具体任何一株的强度。背包容量有限。没问清的事可以继续问，别替她选档。")
   TEXT("问交付或时间，天黑前回小屋，等小地图旁出现月亮后靠近锅按 E，选委托调药并封瓶，不必把原料递给你。问怎样过夜，要完成今天所有仍有效的委托。没有问就不抢着解释后面的步骤。以上是玩法常识，不新增委托事实。");
 }
 Prompt+=TEXT("\n【本轮意图】\n")+Context->Intent;
 // Action receipts constrain what has happened; they are not dialogue to quote.
 auto Authority=MakeShared<FJsonObject>();
 Authority->SetStringField(TEXT("visibility"),TEXT("internal_only"));
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())Authority->SetStringField(TEXT("commission_state"),Context->bLineDisconnected?TEXT("disconnected"):A->IsCommissionResolved(Context->CommissionId)?TEXT("resolved"):A->IsCommissionAccepted(Context->CommissionId)?TEXT("accepted"):TEXT("not_accepted"));
 Authority->SetStringField(TEXT("action_receipt"),Context->AcceptanceNotice.IsEmpty()?TEXT("none"):Context->AcceptanceNotice.Contains(TEXT("登记保存成功"))?TEXT("accepted_saved"):TEXT("not_saved"));
 if(!PersonalOnly)Prompt+=AlchemyDialogueKnowledge::StateRules();
 else Prompt+=TEXT("\n【本轮状态，仅供核对，不复述】\n");
 Prompt+=ForestDialogue::Json(Authority);
 Prompt+=TEXT("\n【已发生任务的回复核验】不能否认、遗忘或改写任务历史。未断线时，即使抱怨也不得永久拒绝当日新委托。断线时不得提出、暗示或接受新委托，不得安排再调一瓶恢复关系；玩家愿意帮忙也不能改变状态。历史事实只谈结果和具体作用，不报数字配方，不透露未解锁身份。只在问题相关时提及历史，不每句机械重复指责。\n");
 TArray<FDialogueMessage> Messages;Messages.Add(ForestDialogue::Message(TEXT("system"),Prompt));
 for(int32 I=FMath::Max(0,Context->Evidence.Num()-8);I<Context->Evidence.Num();++I)Messages.Add(Context->Evidence[I]);
 FName Fallback=TEXT("task.purpose");
 for(const auto& Id:Context->SelectedFacts)if(Context->AllowedFacts.Contains(Id) && Id.ToString().StartsWith(TEXT("task."))){Fallback=Id;break;}
 FString FallbackText=AlchemyDialogueKnowledge::FactText(C,Context->Familiarity,Fallback);
 if(Context->Intent==TEXT("guess_formula")){FallbackText=TEXT("数字我不替你判断。要看的是材料需要达到什么效果。");Fallback=NAME_None;}
 else if(Context->Intent==TEXT("backstory") || Context->Intent==TEXT("smalltalk") ||
         Context->Intent==TEXT("show_item") || Context->Intent==TEXT("other") || Context->bPresentation)
 {FallbackText.Reset();Fallback=NAME_None;}
 if(!Context->AcceptanceNotice.IsEmpty())FallbackText=Context->AcceptanceNotice.Contains(TEXT("登记保存成功"))?
  ForestLanguage::Pick(TEXT("说定了！要是忘了，翻翻手札就好。天黑前回家，入夜再调药，封好瓶口就行。"),TEXT("It’s settled! Check your journal if you forget. Brew it in your cabin after dark and seal the bottle.")):
  ForestLanguage::Pick(TEXT("还没记下呢。你愿意接这份委托吗？"),TEXT("It isn’t in the journal yet. Will you take this on?"));
 if(!Context->AcceptanceNotice.IsEmpty())Fallback=NAME_None;
 FAlchemyNpcReplyCompletion Callback;Callback.BindDynamic(Context,&UForestDialogueRequestContext::ReplyCompleted);
 FString Catalog=Context->bLineDisconnected?TEXT("{\"facts\":[]}"):AlchemyDialogueKnowledge::Catalog(C,Context->Familiarity);
 TSharedPtr<FJsonObject> CatalogObject;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Catalog),CatalogObject);
 if(CatalogObject){auto Rows=CatalogObject->GetArrayField(TEXT("facts"));for(const FName Id:Context->OutcomeFactIds){auto F=MakeShared<FJsonObject>();F->SetStringField(TEXT("id"),Id.ToString());F->SetStringField(TEXT("topic"),TEXT("authoritative_outcome"));F->SetStringField(TEXT("text"),Context->OutcomeHistory);Rows.Add(MakeShared<FJsonValueObject>(F));}CatalogObject->SetArrayField(TEXT("facts"),Rows);Catalog=ForestDialogue::Json(CatalogObject.ToSharedRef());}
 if(Context->bLineDisconnected){Fallback=Context->OutcomeFactIds.IsEmpty()?NAME_None:Context->OutcomeFactIds.Last();FallbackText=Context->OutcomeReplyFallback;}
 else if(!Context->OutcomeReplyFallback.IsEmpty() && Context->Intent==TEXT("other")){Fallback=Context->OutcomeFactIds.Last();FallbackText=Context->OutcomeReplyFallback;}
 if(ForestLanguage::IsEnglish())
 {
  // A translated fact must come from a complete, authored translation.
  // Arbitrary fragment replacement cannot prove which condition was stated.
  if(Fallback.ToString().StartsWith(TEXT("task.")))FallbackText=FString(ForestLanguage::Translate(*FallbackText));
  else FallbackText=ForestLanguage::Display(FallbackText);
 }
 AI->RequestNpcTurn(Context->NpcId,Messages,Catalog,Context->AllowedFacts,Fallback,FallbackText,Callback,Context->Scope,Context->MemoryAnalysis,Context->MemoryCatalog);
}
FString UForestNPCDialogueSubsystem::OfflineReply(const FString& Text) const
{
 if(ForestLanguage::IsEnglish()){if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->IsNpcDisconnected(ActiveNpc))return ForestLanguage::Display(A->OutcomeFallback(ActiveNpc));return DialogueOutputLanguage::OfflineNotice();}
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->IsNpcDisconnected(ActiveNpc))return A->OutcomeFallback(ActiveNpc);
 const FString Name=ActiveNpc==TEXT("natta")?TEXT("Natta"):ActiveNpc==TEXT("fawnia")?TEXT("Fawnia"):TEXT("Morganna");
 FString Previous;for(const auto& S:GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->GetLedgerSnapshot().NpcStates)if(S.NpcId==ActiveNpc)Previous=AlchemyPersonaPolicy::ContextText(ActiveNpc,S.LastExchangeSummary);
 if(Text.Contains(TEXT("记得")) && !Previous.IsEmpty())return FString::Printf(TEXT("我是%s。记得，上次我们聊到：%s"),*Name,*Previous);
 const FName Canon=AlchemyPersonaPolicy::CanonicalId(ActiveNpc);
 if(Canon==TEXT("blacksmith"))return TEXT("听见了。你想问具体用途，就把问题说清楚。");
 if(Canon==TEXT("operator"))return TEXT("诶，听见了。这回我先听你说完，免得我又绕远了。");
 return TEXT("你这句话，我倒想记下来。先说正事，你还想问什么？");
}
void UForestNPCDialogueSubsystem::HandleResponse(UForestDialogueRequestContext* Context,bool Success,const FString& Text)
{
 Requests.Remove(Context);if(!Save)return;
 auto& R=Row(Context->NpcId);
 if(!GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>() || !AlchemyDialogueTurnPolicy::IsFresh(Context->Generation,Generation,Context->Day,GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>()->GetCurrentDay(),Context->NpcId==ActiveNpc,!ActiveNpc.IsNone()) || (!bOfflineTest && Context->KnowledgeFingerprint!=AlchemyDialogueKnowledge::Fingerprint()))
 {
  if(ActiveTurnScope && ActiveTurnScope==Context->Scope)
  {const auto Old=ActiveTurnScope;ActiveTurnScope.Reset();bWaiting=false;GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>()->CancelNpcTurns(Old);Status=TEXT("任务或知识已更新，请重新交谈。");OnConversationUpdated.Broadcast();}
  return;
 }
 if(Context->bAcceptanceCheck && !Success && Text!=TEXT("response_empty") && Text!=TEXT("response_truncated"))
  Context->bAcceptanceCheck=false;
 if(Context->bAcceptanceCheck)
 {
  bool Accepted=false;double Offer=-1,Accept=-1;FString OfferQuote,AcceptQuote;TSharedPtr<FJsonObject> Decision;
  bool Valid=Success && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(ForestDialogue::CleanJson(Text)),Decision) && Decision.IsValid() &&
   Decision->TryGetBoolField(TEXT("accepted"),Accepted) && Accepted && Decision->TryGetNumberField(TEXT("offer_index"),Offer) && Decision->TryGetNumberField(TEXT("accept_index"),Accept) &&
   Offer>=0 && Accept>=0 && Offer<Context->Evidence.Num() && Accept<Context->Evidence.Num() && Offer==FMath::FloorToDouble(Offer) && Accept==FMath::FloorToDouble(Accept) &&
   Decision->TryGetStringField(TEXT("offer_quote"),OfferQuote) && Decision->TryGetStringField(TEXT("accept_quote"),AcceptQuote);
  FString Intent;TArray<FName> Selected;bool PlanValid=false;
  int32 SpokenLeadLayer=0;
  const TArray<TSharedPtr<FJsonValue>>* Ids=nullptr;
  if(Decision && Decision->TryGetStringField(TEXT("intent"),Intent) && Decision->TryGetArrayField(TEXT("fact_ids"),Ids))
  {
   FString FollowUpId;
   Decision->TryGetStringField(TEXT("followup_fact_id"),FollowUpId);
   const TArray<FString> Intents={TEXT("task_question"),TEXT("smalltalk"),TEXT("backstory"),TEXT("guess_formula"),TEXT("accept"),TEXT("reject"),TEXT("show_item"),TEXT("other")};PlanValid=Intents.Contains(Intent);
   FAlchemyCommissionDefinition C;auto* G=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();TArray<FName> CatalogIds,Effects,Bindings;
   if(G->GetCommission(Context->CommissionId,C))for(const auto& F:AlchemyDialogueKnowledge::Facts(C,Context->Familiarity))if(F.Topic!=TEXT("constraint"))
   {
    if(F.bCharacter && !F.FollowUp.IsEmpty() && F.Id.ToString()==FollowUpId && R.DeliveredPersonaFacts.Contains(F.Id))
     SpokenLeadLayer=F.MinimumLayer;
    CatalogIds.Add(F.Id);
    for(const TCHAR* Element:{TEXT("fire"),TEXT("wind"),TEXT("water")})if(F.Id.ToString().StartsWith(FString(TEXT("task."))+Element+TEXT(".effect.")))
    {Effects.Add(F.Id);Bindings.Add(FName(*(FString(TEXT("task."))+Element+TEXT(".a"))));}
   }
   for(const auto& V:*Ids){FString Id;if(!V->TryGetString(Id) || !CatalogIds.Contains(FName(*Id))){PlanValid=false;break;}Selected.AddUnique(FName(*Id));}
   TArray<FName> TaskSelected;for(const auto& Id:Selected)if(Id.ToString().StartsWith(TEXT("task.")))TaskSelected.AddUnique(Id);
   PlanValid=PlanValid && AlchemyDialogueTurnPolicy::WithinNewFactBudget(TaskSelected,R.DeliveredTaskFacts,2);
   PlanValid=PlanValid && AlchemyDialogueTurnPolicy::ValidateBindings(TaskSelected,R.DeliveredTaskFacts,Effects,Bindings);
  }
  if(!PlanValid)Context->PlanRepairNotice=TEXT("上次计划未通过本地校验。intent只能使用规则中的枚举；fact_ids只能选当前目录里的非约束编号。每轮最多两条尚未实际讲述的任务事实：如果超过两条，请按本轮问题只保留最相关两条，其余不要选，不要丢弃整个相关主题。图鉴effect事实必须与同元素的task.<element>.a用途对象一起选入，或该用途对象已经实际讲过；不能只选抽象图鉴效果。已讲事实可复用。只修复计划，不添加动作证据。上次输出仅作查错资料：\n")+Text.Left(4000);
  if(!Success)
  {
   if((Text==TEXT("response_empty") || Text==TEXT("response_truncated")) && Context->PlanRepairs++==0){RequestAcceptanceCheck(Context);return;}
  }
  if(!PlanValid && Context->PlanRepairs++==0){RequestAcceptanceCheck(Context);return;}
  if(PlanValid&&Decision)
  {const TSharedPtr<FJsonObject>* Memory=nullptr;if(Decision->TryGetObjectField(TEXT("memory"),Memory))Context->MemoryAnalysis=ForestDialogue::Json(Memory->ToSharedRef());}
  Context->MemoryView=DialogueCompactMemoryRuntime::Select(Context->MemoryCatalog,Context->MemoryAnalysis);
  Context->Intent=PlanValid?Intent:TEXT("other");Context->SelectedFacts=PlanValid?Selected:TArray<FName>();
  // Invalid action/plan sections never authorize side effects. Valid smalltalk is
  // still answerable without accepting a task or opening fresh knowledge.
  if(!PlanValid){Valid=false;Accepted=false;Context->AcceptanceNotice=Context->bAllowAcceptance?TEXT("本轮需求识别未完成，未登记新的委托，不得声称已接取。"):FString();}
  if(PlanValid)
  {
   double Requested=Context->Familiarity;bool Personal=false;FString Proof,Latest;
   Decision->TryGetNumberField(TEXT("requested_layer"),Requested);Decision->TryGetBoolField(TEXT("has_unlock_evidence"),Personal);Decision->TryGetStringField(TEXT("layer_evidence"),Proof);
   for(int32 I=Context->Evidence.Num()-1;I>=0;--I)if(Context->Evidence[I].Role==TEXT("user")){Latest=Context->Evidence[I].Content;break;}
   const bool Evidence=!Proof.TrimStartAndEnd().IsEmpty() && Latest.Contains(Proof) && Requested==FMath::FloorToDouble(Requested);
   const int32 Planned=Evidence && Requested>=1 && Requested<=3 ? static_cast<int32>(Requested) : Context->Familiarity;
   const int32 Next=AlchemyDialogueTurnPolicy::FollowUpLayer(Context->Familiarity,Planned,SpokenLeadLayer,
    SpokenLeadLayer>0,Intent==TEXT("backstory"),Evidence && Personal,Context->bPresentation);
   if(AlchemyDialogueTurnPolicy::MayPromote(Context->Familiarity,Next,Evidence,Personal,Context->bPresentation))
   {
    auto* Memory=GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>();int64 Flags=0;for(const auto& S:Memory->GetLedgerSnapshot().NpcStates)if(S.NpcId==Context->NpcId)Flags=S.KnownSecretFlags;
    FString Error;if(Memory->SetAuthoritativeNpcProgress(Context->NpcId,Next,Flags,Context->Day,true,Error))Context->Familiarity=Next;
   }
  }
  if(!Context->bAllowAcceptance || Context->Intent==TEXT("smalltalk") || Context->Intent==TEXT("backstory")){Valid=false;Accepted=false;}
  // Preserve an evidenced offer independently of agreement. Extended questioning
  // must not erase the commission merely because it left the recent-turn window.
  double OfferOnly=-1;FString QuoteOnly;
  if(Success && Decision.IsValid() && Decision->TryGetNumberField(TEXT("offer_index"),OfferOnly) && OfferOnly>=0 && OfferOnly<Context->Evidence.Num()-1 && OfferOnly==FMath::FloorToDouble(OfferOnly) && Decision->TryGetStringField(TEXT("offer_quote"),QuoteOnly) && !QuoteOnly.TrimStartAndEnd().IsEmpty())
  {
   const auto& Offered=Context->Evidence[static_cast<int32>(OfferOnly)];
   if(Offered.Role==TEXT("assistant") && Offered.Content.Contains(QuoteOnly))
   {R.OfferDay=Context->Day;R.OfferCommissionId=Context->CommissionId;R.OfferText=Offered.Content;R.OfferQuote=QuoteOnly.Left(40);R.OfferFactIds=R.DeliveredTaskFacts;Persist();}
  }
  if(Valid)
  {
   const int32 O=static_cast<int32>(Offer),U=static_cast<int32>(Accept);
   Valid=ForestCommissionAcceptance::EvidenceIsValid(true,O,U,Context->Evidence.Num(),Context->Evidence[O].Role==TEXT("assistant"),Context->Evidence[U].Role==TEXT("user"),!OfferQuote.TrimStartAndEnd().IsEmpty() && Context->Evidence[O].Content.Contains(OfferQuote),!AcceptQuote.TrimStartAndEnd().IsEmpty() && Context->Evidence[U].Content.Contains(AcceptQuote));
  }
  if(Valid)
  {
   auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();
   const bool NewTask=A && !A->IsCommissionAccepted(Context->CommissionId);
   const bool Saved=A && A->RecordConversationAcceptance(Context->NpcId,Context->Day);
   if(ForestMessenger::StartsGuide(Context->Day,Context->NpcId==TEXT("fawnia"),NewTask && Saved))
    Lesson=ForestMessenger::EStep::Gather;
   Context->AcceptanceNotice=Saved?TEXT("本轮对话已确认玩家承担委托且登记保存成功。自然回应玩家的答应，提醒回小屋合成；不报目标数值。"):TEXT("本轮登记保存失败，未接取。请告知尚未记下，让玩家稍后再次确认；不得声称任务已登记。");
  }
  else if(Context->bAllowAcceptance && (Accepted))Context->AcceptanceNotice=TEXT("本轮接取识别暂不可用，未登记。若玩家是在答应承担委托，请说明还需再次确认；不得声称已接取。");
  if(!Context->AcceptanceNotice.IsEmpty()){R.LastActionReceipt=Context->AcceptanceNotice.Contains(TEXT("登记保存成功"))?ForestLanguage::Pick(TEXT("委托已记入手札。夜里在小屋调药，封瓶即交付。"),TEXT("Commission recorded. Brew in your cabin at night and seal the bottle to deliver it.")):TEXT("委托尚未登记，可继续交谈确认。");Persist();Status=Context->AcceptanceNotice.Contains(TEXT("登记保存成功"))?TEXT("委托已接取，已记入委托手札；对方正在回答…"):TEXT("本轮尚未登记委托；对方正在回答…");OnConversationUpdated.Broadcast();}
  // A player can accept and ask a question in the same turn. Keep the AI answer.
  if(Lesson==ForestMessenger::EStep::Gather && ActiveNpc==TEXT("fawnia"))
   Context->AcceptanceNotice=TEXT("登记保存成功。简短回应玩家的问题，采集、拜访和回家调药将由后续引导说明，不重复。");
  RequestNpcReply(Context);return;
 }
 bWaiting=false;
 // Commit verified personal details before any line, fact or animation is published.
 FString FailureCode=Success?FString():Text;
 if(Success && !CommitTurnMemory(Context,Text,Context->bVerifiedReply&&!Context->VerifiedReply.bFallback?Context->VerifiedReply.MemoryPatchJson:FString()))
 {
  Success=false;FailureCode=TEXT("npc_reply_unavailable");
 }
 const bool Guide=ActiveNpc==TEXT("fawnia") && Lesson==ForestMessenger::EStep::Gather;
 if(Guide)
 {
  const FString Ack=Success && !Text.IsEmpty() && !Context->VerifiedReply.bFallback?Text:ForestLanguage::Pick(TEXT("太好了，这袋信有救啦！"),TEXT("Oh, thank you! Those letters might just make it!"));
  RecordLine(R,ForestDialogue::Message(TEXT("assistant"),Ack+TEXT("\n")+MessengerLine()));
 }
 if(Success)
 {
  if(Context->bVerifiedReply)
  {
   TArray<FName> Task,Persona;
   for(const auto& Id:Context->VerifiedReply.DeliveredFacts){if(Id.ToString().StartsWith(TEXT("person.")))Persona.AddUnique(Id);else if(Id.ToString().StartsWith(TEXT("task.")))Task.AddUnique(Id);}
   // The guide substitutes its own acknowledgement for a fallback. Never
   // credit the discarded line. A generic retry has no DeliveredFacts.
   const bool Displayed=!bOfflineTest && !(Guide && Context->VerifiedReply.bFallback) && !Text.TrimStartAndEnd().IsEmpty();
   AlchemyDialogueTurnPolicy::CommitDelivered(Context->AllowedFacts,Task,R.DeliveredTaskFacts,Displayed);
   if(Displayed && !Context->bLineDisconnected && AlchemyDialogueTurnPolicy::ValidateDelivered(Context->AllowedFacts,Task))
    RememberCommissionFacts(Context->NpcId,Context->Day,Context->CommissionId,Context->KnowledgeFingerprint,Task);
   AlchemyDialogueTurnPolicy::CommitDelivered(Context->AllowedFacts,Persona,R.DeliveredPersonaFacts,Displayed);
   R.bLastReplyFallback=Context->VerifiedReply.bFallback;
  }
  if(!Guide)RecordLine(R,ForestDialogue::Message(TEXT("assistant"),Text));
  if(Context->bVerifiedReply&&!Context->VerifiedReply.bFallback&&Context->bAllowAcceptance&&!Context->bPresentation)
  {TSharedPtr<FJsonObject> Mem;FString Quote;
   if(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Context->VerifiedReply.MemoryPatchJson),Mem)&&Mem&&Mem->TryGetStringField(TEXT("offer_quote"),Quote)&&Quote.Len()>=2&&Quote.Len()<=40&&Text.Contains(Quote)&&Context->VerifiedReply.DeliveredFacts.Contains(TEXT("task.purpose")))
   {R.OfferDay=Context->Day;R.OfferCommissionId=Context->CommissionId;R.OfferQuote=Quote;R.OfferText=Quote;R.OfferFactIds=Context->VerifiedReply.DeliveredFacts;}
  }
  R.LastReplyError.Reset();Status=bOfflineTest?TEXT("离线联调回复，不判定接取"):Context->AcceptanceNotice.IsEmpty()?TEXT("Enter 发送 · Esc 结束"):R.LastActionReceipt;
 }
 else
 {
  // The player's actual statement and any committed task receipt survive failure.
  CommitTurnMemory(Context,FString(),FString());
  R.LastReplyError=ForestGatewayFeedback::SafeCode(FailureCode);
  if(!Guide && !Context->bPresentation && Context->AcceptanceNotice.IsEmpty() && !Context->PlayerMemorySource.IsEmpty())
  {
   RetryQuestion=Context->PlayerMemorySource;bRestoreQuestion=true;
  }
  if(Context->Scope)
  {
   const auto Stage=Context->Scope->Stage;
   const TCHAR* Phase=Stage==EDialogueRequestStage::Analysis?TEXT("analysis"):
    Stage==EDialogueRequestStage::Generation?TEXT("generation"):Stage==EDialogueRequestStage::Review?TEXT("review"):TEXT("local");
   const double Elapsed=FMath::Max(0.,FPlatformTime::Seconds()+DialogueGatewayPolicy::NpcTurnSeconds-Context->Scope->Deadline);
   UE_LOG(LogTemp,Warning,TEXT("Forest NPC request failed: stage=%s code=%s calls=%d elapsed=%.1fs"),
    Phase,*R.LastReplyError,Context->Scope->Calls,Elapsed);
  }
  Status=ForestGatewayFeedback::Message(R.LastReplyError);
  if(!Context->AcceptanceNotice.IsEmpty())Status+=TEXT("\n")+R.LastActionReceipt;
 }
 if(Guide && Success)Status=TEXT("可以交谈");
 ActiveTurnScope.Reset();Persist();OnConversationUpdated.Broadcast();
 if(Success && Context->bVerifiedReply && !Context->VerifiedReply.bFallback && Context->Intent!=TEXT("guess_formula") && ActiveNpc==Context->NpcId)
  OnDialoguePerformance.Broadcast(Context->NpcId,Context->VerifiedReply.PerformanceCue);
}
bool UForestNPCDialogueSubsystem::CommitTurnMemory(UForestDialogueRequestContext* Context,const FString& Spoken,const FString& Review)
{
 if(bOfflineTest)return true;
 if(Context->Session<1)return false;
 FString Experience;
 if(!Review.IsEmpty())
 {
  TSharedPtr<FJsonObject> Patch;
  if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Review),Patch)||!Patch)return false;
  Patch->TryGetStringField(TEXT("experience_quote"),Experience);
 }
 const auto Delta=DialogueCompactMemoryRuntime::Parse(Context->NpcId,Context->Day,Context->CommissionId,Context->Session,Context->KnowledgeFingerprint,Context->PlayerMemorySource,Spoken,Context->MemoryAnalysis,Review,Context->MemoryCatalog);
 if(!Experience.IsEmpty() && std::none_of(Delta.facts.begin(),Delta.facts.end(),DialogueCompactMemory::IsExperience))return false;
 FString Error;
 auto* Table=GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>();
 const bool Applied=Table && Table->ApplyCompactTurn(Delta,Error);
 // Ordinary player notes can be retried in the background. An invented memory cannot.
 return Experience.IsEmpty() || Applied;
}
void UForestNPCDialogueSubsystem::EndConversation()
{
 if(ActiveNpc.IsNone()||!Save)return;
 RetryQuestion.Reset();bRestoreQuestion=false;
 ++Generation;bWaiting=false;const auto ClosingScope=ActiveTurnScope;ActiveTurnScope.Reset();
 if(auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>())AI->CancelNpcTurns(ClosingScope);
 auto& R=Row(ActiveNpc);R.History.Reset();R.PendingTranscript.Reset();R.PendingSession=0;
 ActiveNpc=NAME_None;Persist();OnConversationUpdated.Broadcast();
}
void UForestNPCDialogueSubsystem::RetryPendingSummaries()
{FString Error;GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->RetryCompactSaves(Error);}
int32 UForestNPCDialogueSubsystem::GetPendingSummaryCount() const
{return 0;} // Compatibility: the end-of-session summarizer has been retired.
void UForestNPCDialogueSubsystem::Deinitialize()
{EndConversation();ReadbackByNpc.Reset();Persist();for(auto R:Requests)R->Owner.Reset();Requests.Reset();Super::Deinitialize();}

void UForestNPCDialogueSubsystem::RememberCommissionFacts(FName NpcId,int32 Day,int32 Id,const FString& Fingerprint,const TArray<FName>& Heard)
{
 auto* A=GetWorld()?GetWorld()->GetSubsystem<UForestAlchemy>():nullptr;
 if(!Save || !A || Id<1 || Id>9 || Day!=A->GetDay() || A->CommissionForNpc(NpcId)!=Id ||
    A->IsCommissionResolved(Id) || A->IsNpcDisconnected(NpcId) || A->IsCampaignCompleted() ||
    Fingerprint.IsEmpty() || Heard.IsEmpty())return;
 // A real offer may precede acceptance by several turns. Visibility is gated on read.
 auto& Note=Save->CommissionClues.FindOrAdd(Id);
 if(Note.KnowledgeFingerprint!=Fingerprint){Note.Heard.Reset();Note.KnowledgeFingerprint=Fingerprint;}
 for(const FName Fact:Heard)
  if(ForestCommissionNotes::Supports(Id,[Fact](const TCHAR* Key){return Fact==FName(Key);}))
   Note.Heard.AddUnique(Fact);
}

FString UForestNPCDialogueSubsystem::GetCommissionNote(int32 Id) const
{
 const auto* A=GetWorld()?GetWorld()->GetSubsystem<UForestAlchemy>():nullptr;
 if(!A || !Save || !A->IsCommissionAccepted(Id))return {};
 const auto* Note=Save->CommissionClues.Find(Id);
 if(!Note || Note->KnowledgeFingerprint!=AlchemyDialogueKnowledge::Fingerprint())return {};
 const bool English=ForestLanguage::IsEnglish();
 TArray<FString> Lines;
 ForestCommissionNotes::Visit(Id,English,
  [Note](const TCHAR* Key){return Note->Heard.Contains(FName(Key));},
  [&Lines](const TCHAR* Phrase){Lines.AddUnique(FString(Phrase));});
 return FString::Join(Lines,English?TEXT(" "):TEXT(""));
}

bool UForestNPCDialogueSubsystem::CanShowFieldTitle(int32 Id) const
{
 const auto* A=GetWorld()?GetWorld()->GetSubsystem<UForestAlchemy>():nullptr;
 if(!Save || !A || Id<1 || Id>9 || (Id-1)%3+1!=A->GetDay() ||
    !A->IsCommissionAccepted(Id) || A->IsCommissionResolved(Id))return false;
 const auto* Note=Save->CommissionClues.Find(Id);
 if(!Note || Note->KnowledgeFingerprint!=AlchemyDialogueKnowledge::Fingerprint())return false;
 auto Heard=[Note](const TCHAR* Key){return Note->Heard.Contains(FName(Key));};
 // These journal headings name a material or method that the basic request leaves out.
 if(!Heard(TEXT("task.purpose")) && !(Id!=3 && Id!=4 && Heard(TEXT("task.context.a"))))return false;
 switch(Id)
 {
  case 4:return Heard(TEXT("task.lesson.boat")) || Heard(TEXT("task.lesson.amounts")) ||
                Heard(TEXT("task.wind.b")) || Heard(TEXT("task.outcome.a")) || Heard(TEXT("task.outcome.c"));
  case 8:return Heard(TEXT("task.process.a")) || Heard(TEXT("task.process.b")) || Heard(TEXT("task.context.b")) ||
                Heard(TEXT("task.water.a")) || Heard(TEXT("task.outcome.a"));
  case 9:return Heard(TEXT("task.process.b")) || Heard(TEXT("task.fire.a")) || Heard(TEXT("task.outcome.c"));
  default:return true;
 }
}

FString UForestNPCDialogueSubsystem::GetEpilogueDisclosures(FName Id) const
{
 if(!Save)return FString();const FForestConversationRow* RowPtr=Save->Rows.FindByPredicate([&](const auto& R){return R.NpcId==Id;});
 if(!RowPtr || RowPtr->KnowledgeRevision!=AlchemyDialogueKnowledge::Revision || RowPtr->KnowledgeFingerprint!=AlchemyDialogueKnowledge::Fingerprint())return FString();
 FAlchemyCommissionDefinition C;const auto Canon=AlchemyPersonaPolicy::CanonicalId(Id);
 if(!GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->GetCommission(Canon==TEXT("blacksmith")?1:Canon==TEXT("operator")?4:7,C))return FString();
 FString Out;for(const auto& F:AlchemyDialogueKnowledge::Facts(C,3))if(F.Id.ToString().StartsWith(TEXT("person.")) && RowPtr->DeliveredPersonaFacts.Contains(F.Id))Out+=F.Text+TEXT("\n");return Out;
}
