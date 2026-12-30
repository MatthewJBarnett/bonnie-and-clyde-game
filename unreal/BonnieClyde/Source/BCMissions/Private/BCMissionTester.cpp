#include "BCMissionTester.h"

#include "BCDataSubsystem.h"
#include "BCEncounterDirector.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCMissionRun.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "BCStoryTest.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	APlayerState* FirstPlayer(const UWorld* World)
	{
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		if (State)
		{
			for (APlayerState* Player : State->PlayerArray)
			{
				if (Player && BCMissionWorld::PersonOf(Player))
				{
					return Player;
				}
			}
		}
		return nullptr;
	}

	UBCMissionsComponent* ServerMissions(const UWorld* World)
	{
		UBCMissionsComponent* Missions = World ? UBCMissionsComponent::Get(World) : nullptr;
		if (!Missions || !Missions->IsServer())
		{
			UE_LOG(LogBC, Warning, TEXT("This command works in a running game on the host or the server."));
			return nullptr;
		}
		return Missions;
	}
}

bool UBCMissionTester::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCMissionTester::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCMissionTester, STATGROUP_Tickables);
}

void UBCMissionTester::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("BCMissionTest")) && InWorld.GetNetMode() != NM_Client)
	{
		FString Filter;
		FParse::Value(FCommandLine::Get(), TEXT("BCMissionFilter="), Filter);
		Start(Filter, true);
	}
	FString What;
	if ((FParse::Value(FCommandLine::Get(), TEXT("BCStoryTest="), What) || FParse::Param(FCommandLine::Get(), TEXT("BCStoryTest"))) && InWorld.GetNetMode() != NM_Client)
	{
		StartStory(What, FParse::Param(FCommandLine::Get(), TEXT("BCStoryResume")), true);
	}
#endif
}

void UBCMissionTester::StartStory(const FString& What, bool bResume, bool bInQuit)
{
	bRunning = false;
	bQuit = bInQuit;
	Story = MakeShared<FBCStoryPlayer>(GetWorld(), What, bResume);
}

void UBCMissionTester::Start(const FString& Filter, bool bInQuit)
{
	Only = Filter;
	bQuit = bInQuit;
	bRunning = true;
	bFilled = false;
	Jobs.Reset();
	Reports.Reset();
	Job = 0;
	Run.Reset();
	JobSince = GetWorld()->GetTimeSeconds();
	// Modules add their components in the first moments of a world.
	WaitUntil = GetWorld()->GetTimeSeconds() + 3.0;
}

void UBCMissionTester::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Story.IsValid())
	{
		if (!Story->Tick(DeltaTime))
		{
			const int32 Faults = Story->GetFaults();
			Story.Reset();
			if (bQuit)
			{
				FPlatformMisc::RequestExitWithStatus(false, Faults > 0 ? 1 : 0);
			}
		}
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	UBCMissionsComponent* Missions = UBCMissionsComponent::Get(this);
	APlayerState* Player = FirstPlayer(GetWorld());
	if (!bRunning || Now < WaitUntil)
	{
		return;
	}
	if (!Missions || !Player)
	{
		if (Now - JobSince > 60.0)
		{
			Report = FReport();
			Report.Id = TEXT("world");
			Report.Problem = TEXT("no player or no missions component after a minute");
			Reports.Add(Report);
			Finish();
		}
		return;
	}
	if (!bFilled)
	{
		bFilled = true;
		Missions->SetEncountersBlocked(TEXT("test"), true);
		for (const TArray<TSharedPtr<FBCMissionDef>>* List : { &Missions->GetLibrary().GetMissions(), &Missions->GetLibrary().GetEncounters() })
		{
			for (const TSharedPtr<FBCMissionDef>& Def : *List)
			{
				if (!Only.IsEmpty() && !Def->Id.ToString().Contains(Only))
				{
					continue;
				}
				int32 Answers = 1;
				for (const FBCStageDef& Stage : Def->Stages)
				{
					Answers = FMath::Max(Answers, Stage.Options.Num());
				}
				for (int32 Option = 0; Option < Answers; ++Option)
				{
					FJob& New = Jobs.AddDefaulted_GetRef();
					New.Def = Def.Get();
					New.Option = Option;
				}
			}
		}
		UE_LOG(LogBC, Display, TEXT("Mission test: %d runs."), Jobs.Num());
	}

	ABCMissionRun* Current = Run.Get();
	if (!Current || Current->IsOver())
	{
		if (!Jobs.IsValidIndex(Job))
		{
			Finish();
			return;
		}
		// Whatever began by itself makes room.
		if (ABCMissionRun* Other = Missions->FindRunOf(Player))
		{
			Other->GiveUp();
			WaitUntil = Now + 0.5;
			return;
		}
		const FJob& Task = Jobs[Job];
		Report = FReport();
		Report.Id = Task.Def->Id.ToString();
		Report.Option = Task.Option;
		SeenStage = INDEX_NONE;
		StageSince = Now;
		JobSince = Now;
		Visited.Reset();
		const APawn* Person = BCMissionWorld::PersonOf(Player);
		Current = Missions->StartRun(*Task.Def, Player, { Player }, Person->GetActorLocation() + FVector(6000.0, 0.0, 0.0));
		Run = Current;
		if (!Current)
		{
			EndJob(TEXT("did not start"));
			return;
		}
		Current->SetTesting(true);
		return;
	}

	if (Current->Phase == EBCRunPhase::Passed)
	{
		Current->GiveUp();
		EndJob(FString());
		return;
	}
	if (Current->Phase == EBCRunPhase::Failed)
	{
		const FString Reason = Current->Result.Text;
		Current->GiveUp();
		EndJob(TEXT("failed by itself: ") + Reason);
		return;
	}
	if (Now - JobSince > 600.0)
	{
		const int32 Stage = Current->StageIndex;
		Current->GiveUp();
		EndJob(FString::Printf(TEXT("still at stage %d after ten minutes"), Stage));
		return;
	}
	if (!Current->DebugIsStageOpen())
	{
		return;
	}
	if (Current->StageIndex != SeenStage)
	{
		SeenStage = Current->StageIndex;
		StageSince = Now;
		++Report.Stages;
		if (Report.Stages > 400)
		{
			Current->GiveUp();
			EndJob(TEXT("goes round in circles"));
			return;
		}
		// Travel to where the task is, so that its people wake up.
		if (Current->Markers.Num() > 0)
		{
			APawn* Person = BCMissionWorld::PersonOf(Player);
			const FVector Where = FVector(Current->Markers[0].Position) + FVector(300.0, 0.0, 120.0);
			if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
			{
				Character->TeleportCharacter(Where, FRotator::ZeroRotator);
			}
			else
			{
				Person->TeleportTo(Where, FRotator::ZeroRotator);
			}
		}
		return;
	}
	// Everybody who is near should have appeared within a few seconds.
	const int32 Missing = Current->CountMissing();
	if (Now - StageSince < 0.35 || (Missing > 0 && Now - StageSince < 2.5))
	{
		return;
	}
	Report.Missing = FMath::Max(Report.Missing, Missing);
	Current->DebugCompleteStage(Jobs[Job].Option);
}

void UBCMissionTester::EndJob(const FString& Problem)
{
	Report.Problem = Problem;
	Report.Seconds = static_cast<float>(GetWorld()->GetTimeSeconds() - JobSince);
	Reports.Add(Report);
	if (Problem.IsEmpty())
	{
		UE_LOG(LogBC, Display, TEXT("Mission test: %s, answer %d: %d stages, %d missing"), *Report.Id, Report.Option, Report.Stages, Report.Missing);
	}
	else
	{
		UE_LOG(LogBC, Error, TEXT("Mission test: %s, answer %d: %s"), *Report.Id, Report.Option, *Problem);
	}
	++Job;
	Run.Reset();
	WaitUntil = GetWorld()->GetTimeSeconds() + 0.4;
	JobSince = GetWorld()->GetTimeSeconds();
}

void UBCMissionTester::Finish()
{
	bRunning = false;
	int32 Bad = 0;
	TArray<TSharedPtr<FJsonValue>> Values;
	for (const FReport& Item : Reports)
	{
		const TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("id"), Item.Id);
		Object->SetNumberField(TEXT("answer"), Item.Option);
		Object->SetNumberField(TEXT("stages"), Item.Stages);
		Object->SetNumberField(TEXT("missing"), Item.Missing);
		Object->SetNumberField(TEXT("seconds"), Item.Seconds);
		Object->SetStringField(TEXT("problem"), Item.Problem);
		Values.Add(MakeShared<FJsonValueObject>(Object));
		Bad += Item.Problem.IsEmpty() ? 0 : 1;
	}
	FString Text;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Text);
	FJsonSerializer::Serialize(Values, Writer);
	const FString Path = FPaths::ProjectSavedDir() / TEXT("MissionTest.json");
	FFileHelper::SaveStringToFile(Text, *Path);
	UE_LOG(LogBC, Display, TEXT("Mission test: %d runs, %d with problems. %s"), Reports.Num(), Bad, *Path);
	if (UBCMissionsComponent* Missions = UBCMissionsComponent::Get(this))
	{
		Missions->SetEncountersBlocked(TEXT("test"), false);
	}
	if (bQuit)
	{
		FPlatformMisc::RequestExitWithStatus(false, Bad > 0 || Reports.IsEmpty() ? 1 : 0);
	}
}

// ---------------------------------------------------------------- console

#if !UE_BUILD_SHIPPING

namespace
{
	void StartCommand(const TArray<FString>& Args, UWorld* World)
	{
		UBCMissionsComponent* Missions = ServerMissions(World);
		APlayerState* Player = FirstPlayer(World);
		const FBCMissionDef* Def = Missions && Args.Num() > 0 ? Missions->GetLibrary().Find(FName(*Args[0])) : nullptr;
		if (!Def || !Player)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Mission.Start <id>: no such mission, or no player."));
			return;
		}
		if (ABCMissionRun* Old = Missions->FindRunOf(Player))
		{
			Old->GiveUp();
		}
		TArray<APlayerState*> Crew;
		for (APlayerState* Friend : World->GetGameState()->PlayerArray)
		{
			if (Friend && BCMissionWorld::PersonOf(Friend) && !Missions->FindRunOf(Friend))
			{
				Crew.Add(Friend);
			}
		}
		const APawn* Person = BCMissionWorld::PersonOf(Player);
		Missions->StartRun(*Def, Player, Crew, Person->GetActorLocation() + Person->GetActorForwardVector() * (Def->bEncounter ? 5000.0 : 0.0));
	}

	void NextCommand(const TArray<FString>& Args, UWorld* World)
	{
		UBCMissionsComponent* Missions = ServerMissions(World);
		if (ABCMissionRun* Run = Missions ? Missions->FindRunOf(FirstPlayer(World)) : nullptr)
		{
			Run->DebugCompleteStage(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0);
		}
	}

	void ListCommand(const TArray<FString>& Args, UWorld* World)
	{
		const UBCMissionsComponent* Missions = ServerMissions(World);
		if (!Missions)
		{
			return;
		}
		for (const TSharedPtr<FBCMissionDef>& Def : Missions->GetLibrary().GetMissions())
		{
			FString Refusal;
			const TCHAR* State = Missions->IsMissionDone(Def->Id) ? TEXT("done") : (Missions->IsAvailable(*Def, nullptr, Refusal) ? TEXT("open") : TEXT("-"));
			UE_LOG(LogBC, Display, TEXT("%-32s %-5s %s %s"), *Def->Id.ToString(), State, *Def->Title, *Refusal);
		}
	}

	void TestCommand(const TArray<FString>& Args, UWorld* World)
	{
		UBCMissionTester* Tester = ServerMissions(World) ? World->GetSubsystem<UBCMissionTester>() : nullptr;
		if (Tester)
		{
			Tester->Start(Args.Num() > 0 ? Args[0] : FString(), false);
		}
	}

	void StoryCommand(const TArray<FString>& Args, UWorld* World)
	{
		UBCMissionTester* Tester = ServerMissions(World) ? World->GetSubsystem<UBCMissionTester>() : nullptr;
		if (Tester)
		{
			Tester->StartStory(Args.Num() > 0 ? Args[0] : FString(), false, false);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs GStoryTest(TEXT("BC.Story.Test"), TEXT("BC.Story.Test <story|side|part of an id>: plays them in order by their real conditions and writes Saved/StoryTest.txt. The progress of this game is lost."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StoryCommand));
	FAutoConsoleCommandWithWorldAndArgs GMissionStart(TEXT("BC.Mission.Start"), TEXT("BC.Mission.Start <id>: starts a mission or encounter for everybody, whatever its requirements."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&StartCommand));
	FAutoConsoleCommandWithWorldAndArgs GMissionNext(TEXT("BC.Mission.Next"), TEXT("BC.Mission.Next <answer>: finishes the current stage. The number picks the answer of a choice, from 0."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&NextCommand));
	FAutoConsoleCommandWithWorldAndArgs GMissionList(TEXT("BC.Mission.List"), TEXT("BC.Mission.List: every mission and whether it can be had now."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ListCommand));
	FAutoConsoleCommandWithWorldAndArgs GMissionTest(TEXT("BC.Mission.Test"), TEXT("BC.Mission.Test <part of an id>: plays all of them by itself and writes Saved/MissionTest.json."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TestCommand));
}

#endif

// ---------------------------------------------------------------- automation: the files alone, no world needed

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	TArray<TSharedPtr<FJsonValue>> ReadDataFile(FName Name)
	{
		TArray<TSharedPtr<FJsonValue>> Values;
		FString Text;
		if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data") / (Name.ToString().ToLower() + TEXT(".json"))), FFileHelper::EHashOptions::None, FILEREAD_Silent))
		{
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
			FJsonSerializer::Deserialize(Reader, Values);
		}
		return Values;
	}

	TSet<FName> ReadIds(FName Name)
	{
		TSet<FName> Ids;
		for (const TSharedPtr<FJsonValue>& Value : ReadDataFile(Name))
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			FString Id;
			if (Value.IsValid() && Value->TryGetObject(Object) && (*Object)->TryGetStringField(TEXT("id"), Id))
			{
				Ids.Add(FName(*Id));
			}
		}
		return Ids;
	}
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FBCMissionDataTest, "BC.Missions.Data", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

void FBCMissionDataTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
	OutBeautifiedNames.Add(TEXT("Fields"));
	OutTestCommands.Add(FString());
	for (const FName Bucket : { FName(TEXT("missions")), FName(TEXT("encounters")) })
	{
		TArray<FString> Ids;
		for (const FName Id : ReadIds(Bucket))
		{
			Ids.Add(Id.ToString());
		}
		Ids.Sort();
		for (const FString& Id : Ids)
		{
			OutBeautifiedNames.Add(Id);
			OutTestCommands.Add(Id);
		}
	}
}

bool FBCMissionDataTest::RunTest(const FString& Parameters)
{
	static FBCMissionLibrary Library;
	Library.Load([](FName Bucket) { return ReadDataFile(Bucket); });
	TArray<FString> Problems;
	if (Parameters.IsEmpty())
	{
		TestTrue(TEXT("missions.json has missions"), Library.GetMissions().Num() > 0);
		Problems = Library.GetProblems();
	}
	else if (const FBCMissionDef* Def = Library.Find(FName(*Parameters)))
	{
		Def->Check(ReadIds(TEXT("locations")), ReadIds(TEXT("cast")), Problems);
		for (const FName Needed : Def->NeedMissions)
		{
			if (!Library.Find(Needed))
			{
				Problems.Add(TEXT("requires a mission that does not exist: ") + Needed.ToString());
			}
		}
	}
	else
	{
		Problems.Add(TEXT("not found: ") + Parameters);
	}
	for (const FString& Problem : Problems)
	{
		AddError(Problem);
	}
	return Problems.IsEmpty();
}

#endif
