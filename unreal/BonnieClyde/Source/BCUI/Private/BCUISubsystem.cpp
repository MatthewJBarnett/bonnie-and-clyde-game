#include "BCUISubsystem.h"

#include "BCCsv.h"
#include "BCDates.h"
#include "BCTestMap.h"

#include "BCCollision.h"
#include "BCCoreTags.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameUserSettings.h"
#include "BCGameFramework.h"
#include "BCInputSubsystem.h"
#include "BCLog.h"
#include "BCReady.h"
#include "BCNotes.h"
#include "BCUISettings.h"
#include "BCUIStyle.h"
#include "BCUIWidgets.h"
#include "BCWholeWorld.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "CommonInputSubsystem.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "InputActionValue.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SBCHud.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/UObjectIterator.h"

namespace
{
	const FName UISource(TEXT("UI"));
	const FName WheelSource(TEXT("WeaponWheel"));

	constexpr float PingLife = 8.f;
	constexpr double OverheardRange = 2600.0;

	/** The mapping used for both the eyes and the ears: a full circle, clockwise from straight ahead. */
	float SideOf(const FVector& From, float ViewYaw, const FVector& What)
	{
		const FVector D = What - From;
		return FMath::FindDeltaAngleDegrees(ViewYaw, static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X))));
	}
}

// ---------------------------------------------------------------- life

void UBCUISubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (IsRunningDedicatedServer() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UBCUISubsystem::Tick), 0.f);
	Notes = MakeShared<FBCNotes>(*this);
	if (UBCGameUserSettings* Graphics = UBCGameUserSettings::Get())
	{
		Graphics->OnPictureLowered.AddUObject(this, &UBCUISubsystem::OnPictureLowered);
	}
}

void UBCUISubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	Notes.Reset();
	Detach();
	Super::Deinitialize();
}

void UBCUISubsystem::HideNames()
{
	TArray<TPair<FString, FString>> Swaps;
	for (FBCCrewView& Member : Hud.Crew)
	{
		const APlayerState* Player = Member.Player.Get();
		const FString Real = Player ? Player->GetPlayerName() : Member.Name;
		if (!Real.IsEmpty())
		{
			Swaps.Emplace(Real, Member.CastId.IsNone() ? FString(TEXT("A friend")) : GetCastName(Member.CastId));
		}
	}
	const auto Swap = [&Swaps](FString& Text)
	{
		for (const TPair<FString, FString>& Pair : Swaps)
		{
			Text.ReplaceInline(*Pair.Key, *Pair.Value);
		}
	};
	for (FBCCrewView& Member : Hud.Crew)
	{
		Swap(Member.Name);
	}
	for (FBCUIMarker& Marker : Hud.Markers)
	{
		Swap(Marker.Label);
	}
	for (FBCWorldSign& Sign : Hud.Signs)
	{
		Swap(Sign.Text);
		Swap(Sign.Sub);
	}
	for (FBCUIPrompt& Prompt : Hud.Prompts)
	{
		Swap(Prompt.Text);
	}
	Swap(Hud.PromptName);
	Swap(Hud.Objective.Text);
	for (FBCToast& Toast : Toasts)
	{
		Swap(Toast.Text);
	}
	for (FBCSubtitleLine& Line : Subtitles)
	{
		Swap(Line.Speaker);
	}
}

APlayerController* UBCUISubsystem::GetController() const
{
	const ULocalPlayer* Local = GetLocalPlayer();
	return Local ? Local->PlayerController.Get() : nullptr;
}

UWorld* UBCUISubsystem::GetPlayWorld() const
{
	const APlayerController* Controller = GetController();
	return Controller ? Controller->GetWorld() : nullptr;
}

APlayerState* UBCUISubsystem::GetLocalState() const
{
	const APlayerController* Controller = GetController();
	return Controller ? Controller->PlayerState.Get() : nullptr;
}

APawn* UBCUISubsystem::GetPerson() const
{
	APlayerController* Controller = GetController();
	if (const IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(Controller))
	{
		if (APawn* Person = Player->GetPlayerCharacter())
		{
			return Person;
		}
	}
	return Controller ? ToRawPtr(Controller->GetPawn()) : nullptr;
}

UBCOnlineServiceBase* UBCUISubsystem::GetOnline() const
{
	return UBCOnlineServiceBase::Get(GetPlayWorld());
}

bool UBCUISubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Interface);
	APlayerController* Controller = GetController();
	UWorld* World = Controller ? Controller->GetWorld() : nullptr;
	const bool bUsable = World && World->IsGameWorld() && World->HasBegunPlay() && !World->bIsTearingDown && Controller->IsLocalController();
	if (!bUsable)
	{
		Detach();
		return true;
	}
	if (Bound.Get() != Controller || BoundWorld.Get() != World || !Layout)
	{
		Detach();
		AttachTo(Controller);
	}
	if (!bInputBound && Controller->InputComponent)
	{
		BindInput(Controller);
	}
	if (!Map.IsValid() && MapLoading.IsValid() && MapLoading.IsReady())
	{
		Map = MapLoading.Get();
		MapLoading = TFuture<TSharedPtr<FBCMapData>>();
	}
	if (const UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(GetLocalPlayer()))
	{
		const bool bPad = Input->GetCurrentInputType() == ECommonInputType::Gamepad;
		if (bPad != bGamepad)
		{
			bGamepad = bPad;
			Hud.Hint = FillKeys(HintText);
		}
	}

	ProviderWait -= DeltaTime;
	if (ProviderWait <= 0.f)
	{
		ProviderWait = 1.f;
		FindProviders();
	}
	PollWait -= DeltaTime;
	if (PollWait <= 0.f)
	{
		PollWait = 0.1f;
		Poll();
		SayNow();
		PollPages();
	}
	DropOldHiders(DeltaTime);
	DropOrphans(DeltaTime);
	Gather(DeltaTime);
	WatchHud(DeltaTime);
	UpdateTimers(DeltaTime);
	UpdateCrewNews();
	OfferPages();
	UpdateCurtain(DeltaTime);
	TeachFirstSteps(DeltaTime);
	UpdatePause();
	WatchBlocks(DeltaTime);
	if (Notes.IsValid())
	{
		Notes->Tick(DeltaTime);
	}
	return true;
}

void UBCUISubsystem::AttachTo(APlayerController* Controller)
{
	UWorld* World = Controller->GetWorld();
	Bound = Controller;
	BoundWorld = World;
	bInputBound = false;

	if (!Map.IsValid() && !MapLoading.IsValid())
	{
		BCStyle::Preload();
		MapLoading = FBCMapData::Load(UBCDataSubsystem::Get(World));
	}
	UBCUISettings::Get()->Apply(World);

	Layout = CreateWidget<UBCRootLayout>(Controller, UBCRootLayout::StaticClass());
	if (Layout)
	{
		Layout->Setup(this);
		Layout->AddToPlayerScreen(100);
	}

	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(World))
	{
		const auto Listen = [this, Events](const TCHAR* Name, void (UBCUISubsystem::*Handler)(const FBCEvent&))
		{
			// A tag that does not exist belongs to a module that is not in this build.
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(Name, false);
			if (Tag.IsValid())
			{
				EventHandles.Emplace(Tag, Events->Listen(Tag, FBCEventDelegate::FDelegate::CreateUObject(this, Handler)));
			}
		};
		Listen(TEXT("BC.Event.AI.Speech"), &UBCUISubsystem::OnSpeech);
		Listen(TEXT("BC.Event.Player.MoneyChanged"), &UBCUISubsystem::OnMoney);
		Listen(TEXT("BC.Event.Life.News"), &UBCUISubsystem::OnPaper);
		Listen(TEXT("BC.Event.CharacterFX.Call"), &UBCUISubsystem::OnCall);
		Listen(TEXT("BC.Event.CharacterFX.Point"), &UBCUISubsystem::OnPoint);
		Listen(TEXT("BC.Event.CombatFX.Shot"), &UBCUISubsystem::OnLoudNoise);
		Listen(TEXT("BC.Event.CombatFX.Explosion"), &UBCUISubsystem::OnLoudNoise);
	}
	if (UBCOnlineServiceBase* Online = GetOnline())
	{
		OnlineSource = Online;
		OnlineHandle = Online->OnNotice.AddUObject(this, &UBCUISubsystem::OnOnlineNotice);
		// Thrown out, or the host ended it: back to the first page, which says why.
		if (bTitleDone && Online->GetState() == EBCOnlineState::Offline && !Online->GetError().IsEmpty())
		{
			bTitleDone = false;
			bTitleShown = false;
			bCastOffered = false;
		}
		const EBCOnlineState Now = Online->GetState();
		if (Now == EBCOnlineState::Connecting || Now == EBCOnlineState::Reconnecting || Now == EBCOnlineState::Migrating)
		{
			// Coming into somebody's world: black, with the line that says what is happening, until there is a body to stand in. The streets fill up behind it.
			DrawCurtain();
		}
	}
	ProviderWait = PollWait = RouteWait = PlaceWait = 0.f;
	AnswerReady();
}

void UBCUISubsystem::Detach()
{
	if (!Bound.IsValid() && !BoundWorld.IsValid() && !Layout)
	{
		return;
	}
	if (Hud.bWheel)
	{
		CloseWheel(false);
	}
	if (UWorld* World = BoundWorld.Get())
	{
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(World))
		{
			for (const TPair<FGameplayTag, FDelegateHandle>& Pair : EventHandles)
			{
				Events->StopListening(Pair.Key, Pair.Value);
			}
		}
		if (bPausedByUs)
		{
			UGameplayStatics::SetGamePaused(World, false);
		}
	}
	bPausedByUs = false;
	if (IBCPlayerInterface* Player = Pages.IsEmpty() ? nullptr : Cast<IBCPlayerInterface>(Bound.Get()))
	{
		// The pages go without a word, and the controller may stay.
		Player->SetInputBlocked(UISource, false);
	}
	EventHandles.Reset();
	if (UBCOnlineServiceBase* Online = OnlineSource.Get())
	{
		Online->OnNotice.Remove(OnlineHandle);
	}
	BindCombat(nullptr);
	PromptSource.Reset();
	OnlineSource.Reset();
	// Of the world that is left behind.
	HelpMarks.Reset();
	HintsWaiting.Reset();
	MissionTold = NAME_None;
	ChoiceTold = NAME_None;
	bOurFlag = false;

	Pages.Reset();
	if (Layout)
	{
		Layout->RemoveFromParent();
		Layout = nullptr;
	}
	Bound.Reset();
	BoundWorld.Reset();
	bInputBound = false;
	Providers.Reset();
	ProviderPrompts.Reset();
	SourcePrompts.Reset();
	MarkerActors.Reset();
	SmoothPlaces.Reset();
	KnownCrew.Reset();
	ShoutsSeen.Reset();
	PingsSeen.Reset();
	bCrewKnown = false;
	bTitleShown = false;
	// The first question of the next game has the same number as the one that was put away in this.
	ChoicePutAway = StopAsked = NAME_None;
	ChoiceAgain = 0.f;
	MissionShownPhase = 0;
	Subtitles.Reset();
	Hiders.Reset();
	HiderAge.Reset();
	PaintedAt = MapPaintedAt = 0.0;
	Unpainted = TitleGone = 0.f;
	HudRenewed = 0;
	bPhoto = false;
	bMission = bChoice = bShop = false;
	MissionShown = ChoiceShown = ShopShown = NAME_None;
	LastTown = NAME_None;
	LastMoney = -1;
	LastObjective.Reset();
	FadeTarget = 0.f;
	Hud = FBCHudData();
}

// ---------------------------------------------------------------- keys

void UBCUISubsystem::BindInput(APlayerController* Controller)
{
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(Controller->InputComponent);
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(Controller);
	if (!Input || !Keys)
	{
		// Asked again with every frame.
		BCReady::Silent(TEXT("keys of the pages"), TEXT("The player controller has no Enhanced Input component yet: no page can be opened with a key."));
		return;
	}
	bInputBound = true;
	Keys->SetContextActive(GetLocalPlayer(), BCInput::ContextCommon, true);

	Input->BindAction(Keys->GetAction(BCInput::Menu), ETriggerEvent::Started, this, &UBCUISubsystem::OnMenuKey);
	Input->BindAction(Keys->GetAction(BCInput::Map), ETriggerEvent::Started, this, &UBCUISubsystem::OnMapKey);
	Input->BindAction(Keys->GetAction(BCInput::Journal), ETriggerEvent::Started, this, &UBCUISubsystem::OnJournalKey);
	Input->BindAction(Keys->GetAction(BCInput::Help), ETriggerEvent::Started, this, &UBCUISubsystem::OnHelpKey);
	Input->BindAction(Keys->GetAction(BCInput::PhotoMode), ETriggerEvent::Started, this, &UBCUISubsystem::OnPhotoKey);
	Input->BindAction(Keys->GetAction(BCInput::TellUs), ETriggerEvent::Started, this, &UBCUISubsystem::OnTellKey);
	Input->BindAction(Keys->GetAction(BCInput::Ping), ETriggerEvent::Started, this, &UBCUISubsystem::OnPingStart);
	Input->BindAction(Keys->GetAction(BCInput::Ping), ETriggerEvent::Completed, this, &UBCUISubsystem::OnPingStop);
	Input->BindAction(Keys->GetAction(BCInput::Ping), ETriggerEvent::Canceled, this, &UBCUISubsystem::OnPingStop);
	// A gamepad has no button left for the calls: from the weapon wheel.
	Input->BindAction(Keys->GetAction(BCInput::SwitchCharacter), ETriggerEvent::Started, this, &UBCUISubsystem::OnWheelCalls);
	Input->BindAction(Keys->GetAction(BCInput::PushToTalk), ETriggerEvent::Started, this, &UBCUISubsystem::OnTalkStart);
	Input->BindAction(Keys->GetAction(BCInput::PushToTalk), ETriggerEvent::Completed, this, &UBCUISubsystem::OnTalkStop);
	Input->BindAction(Keys->GetAction(BCInput::PushToTalk), ETriggerEvent::Canceled, this, &UBCUISubsystem::OnTalkStop);
	Input->BindAction(Keys->GetAction(BCInput::WeaponWheel), ETriggerEvent::Started, this, &UBCUISubsystem::OnWheelStart);
	Input->BindAction(Keys->GetAction(BCInput::WeaponWheel), ETriggerEvent::Completed, this, &UBCUISubsystem::OnWheelStop);
	Input->BindAction(Keys->GetAction(BCInput::WeaponWheel), ETriggerEvent::Canceled, this, &UBCUISubsystem::OnWheelStop);
	Input->BindAction(Keys->GetAction(BCInput::Look), ETriggerEvent::Triggered, this, &UBCUISubsystem::OnWheelLook);
	Input->BindAction(Keys->GetAction(BCInput::NextWeapon), ETriggerEvent::Started, this, &UBCUISubsystem::OnWheelNext);
	Input->BindAction(Keys->GetAction(BCInput::PreviousWeapon), ETriggerEvent::Started, this, &UBCUISubsystem::OnWheelPrevious);
	// A gamepad has no wheel of its own, and a second gun in the same place could not be reached.
	Input->BindAction(Keys->GetAction(BCInput::Reload), ETriggerEvent::Started, this, &UBCUISubsystem::OnWheelNext);
}

bool UBCUISubsystem::CanUseGameKeys() const
{
	return Pages.IsEmpty() && Hiders.IsEmpty() && bTitleDone;
}

void UBCUISubsystem::OnMenuKey()
{
	if (Hud.bWheel)
	{
		CloseWheel(false);
	}
	else if (Pages.IsEmpty())
	{
		if (RunAction(TEXT("screen.close")))
		{
			// A game on a table, a photograph in the hand: Esc puts away what lies on the screen before it opens anything.
			return;
		}
		// Also during a cutscene: the settings must always be within reach.
		OpenPage(EBCUIPage::Pause);
	}
}

void UBCUISubsystem::OnMapKey()
{
	if (CanUseGameKeys())
	{
		OpenPage(EBCUIPage::Map);
	}
}

void UBCUISubsystem::OnJournalKey()
{
	if (CanUseGameKeys())
	{
		OpenPage(EBCUIPage::Journal);
	}
}

void UBCUISubsystem::OnTellKey()
{
	// Also in a scene. On a page the letter belongs to whoever types; there F8 and the pause page do the same.
	if (Notes.IsValid() && Pages.IsEmpty() && bTitleDone)
	{
		Notes->Begin();
	}
}

void UBCUISubsystem::OnPhotoKey()
{
	if (CanUseGameKeys() && GetPerson())
	{
		OpenPage(EBCUIPage::Photo);
	}
}

void UBCUISubsystem::OnTalkStart()
{
	if (UBCOnlineServiceBase* Online = GetOnline())
	{
		Online->SetTalking(true);
	}
}

void UBCUISubsystem::OnTalkStop()
{
	if (UBCOnlineServiceBase* Online = GetOnline())
	{
		Online->SetTalking(false);
	}
}

void UBCUISubsystem::OnPingStart()
{
	if (Hud.bWheel)
	{
		CloseWheel(true);
		return;
	}
	PingSince = CanUseGameKeys() ? FPlatformTime::Seconds() : 0.0;
}

void UBCUISubsystem::OnPingStop()
{
	const bool bShort = PingSince > 0.0;
	PingSince = 0.0;
	if (Hud.bWheel && Hud.bCalls)
	{
		if (GetSetting(TEXT("input.wheel_toggle"), 0.f) < 0.5f)
		{
			CloseWheel(true);
		}
	}
	else if (bShort)
	{
		PointAtView();
	}
}

void UBCUISubsystem::OnWheelCalls()
{
	if (Hud.bWheel && !Hud.bCalls)
	{
		OpenCalls();
	}
}

void UBCUISubsystem::OpenCalls()
{
	// Clockwise from the top. In the car left means left and right means right.
	static const uint8 OnFoot[8] = { 8, 0, 5, 3, 1, 2, 6, 4 };
	static const uint8 Inside[8] = { 7, 0, 5, 8, 1, 2, 6, 4 };
	static const uint8 AtWheel[8] = { 19, 3, 20, 14, 8, 6, 21, 22 };
	static const uint8 Beside[8] = { 10, 15, 11, 16, 13, 6, 12, 14 };
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(GetPlayWorld());
	const bool bRobbing = Economy && Economy->GetRobberies().ContainsByPredicate([](const FBCRobberyView& Job) { return Job.Phase == EBCRobberyPhase::Inside; });
	const uint8 (&Set)[8] = Hud.bDriving ? AtWheel : Hud.bInCar ? Beside : bRobbing ? Inside : OnFoot;
	for (int32 Place = 0; Place < 8; ++Place)
	{
		Hud.Calls[Place] = Set[Place];
	}
	Hud.CallPlace = INDEX_NONE;
	Hud.bCalls = true;
	Hud.bWheel = true;
	WheelAim = FVector2f::ZeroVector;
	IBCPlayerInterface* Player = bWheelBlocks ? nullptr : Cast<IBCPlayerInterface>(GetController());
	if (Player)
	{
		Player->SetInputBlocked(WheelSource, true);
		bWheelBlocks = true;
	}
	PlaySound(TEXT("ui_hover"));
}

void UBCUISubsystem::PointAtView()
{
	const APlayerController* Controller = GetController();
	UWorld* World = GetPlayWorld();
	if (!CanUseGameKeys() || !Controller || !World)
	{
		return;
	}
	FVector From;
	FRotator View;
	Controller->GetPlayerViewPoint(From, View);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCPing), false, GetPerson());
	if (Controller->GetPawn())
	{
		Query.AddIgnoredActor(ToRawPtr(Controller->GetPawn()));
	}
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, From, From + View.Vector() * 60000.0, ECC_Visibility, Query))
	{
		return;
	}
	const AActor* What = Hit.GetActor();
	EBCPing Kind = EBCPing::Look;
	if (What)
	{
		if (Cast<IBCVehicleInterface>(What))
		{
			Kind = EBCPing::Car;
		}
		else if (Cast<IBCBagInterface>(What))
		{
			Kind = EBCPing::Loot;
		}
		else if (const IBCAIPerson* Somebody = Cast<IBCAIPerson>(What))
		{
			Kind = Somebody->GetFaction() == EBCAIFaction::Police || Somebody->GetFaction() == EBCAIFaction::Ranger || Somebody->GetFaction() == EBCAIFaction::Guard ? EBCPing::Danger : EBCPing::Look;
		}
	}
	Ping(Kind, Hit.ImpactPoint);
}

void UBCUISubsystem::Ping(EBCPing Kind, const FVector& Position)
{
	if (UBCCrewComponent* Crew = UBCCrewComponent::Get(GetLocalState()))
	{
		Crew->RequestPing(Kind, Position);
	}
}

void UBCUISubsystem::Shout(uint8 Line)
{
	if (UBCCrewComponent* Crew = UBCCrewComponent::Get(GetLocalState()))
	{
		Crew->RequestShout(Line);
	}
}

// ---------------------------------------------------------------- weapon wheel

void UBCUISubsystem::OnWheelStart()
{
	if (Hud.bWheel)
	{
		CloseWheel(true);
	}
	else if (CanUseGameKeys() && Hud.Condition == EBCCondition::Able)
	{
		OpenWheel();
	}
}

void UBCUISubsystem::OnWheelStop()
{
	if (Hud.bWheel && GetSetting(TEXT("input.wheel_toggle"), 0.f) < 0.5f)
	{
		CloseWheel(true);
	}
}

void UBCUISubsystem::GatherWheel()
{
	for (TArray<FBCWheelItem>& Place : Hud.Wheel)
	{
		Place.Reset();
	}
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(GetPerson());
	if (!Combatant)
	{
		return;
	}
	TArray<FBCLoadoutEntry> Owned;
	Combatant->GetLoadout(Owned);
	const FName Fists(TEXT("fists"));
	if (!Owned.ContainsByPredicate([Fists](const FBCLoadoutEntry& Entry) { return Entry.Weapon == Fists; }))
	{
		FBCLoadoutEntry& Hands = Owned.InsertDefaulted_GetRef(0);
		Hands.Weapon = Fists;
	}
	for (const FBCLoadoutEntry& Entry : Owned)
	{
		FBCWheelItem& Item = Hud.Wheel[FMath::Clamp(BCWeapons::WheelPlace(Entry.Weapon), 0, 7)].AddDefaulted_GetRef();
		Item.Weapon = Entry.Weapon;
		Item.Clip = Entry.Clip;
		Item.Reserve = Entry.Reserve;
	}
}

void UBCUISubsystem::OpenWheel()
{
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(GetPerson());
	if (!Combatant)
	{
		return;
	}
	GatherWheel();
	const FName Now = Combatant->IsHolstered() ? FName(TEXT("fists")) : Combatant->GetEquipped();
	for (int32 Place = 0; Place < 8; ++Place)
	{
		Hud.WheelItem[Place] = 0;
		for (int32 Item = 0; Item < Hud.Wheel[Place].Num(); ++Item)
		{
			if (Hud.Wheel[Place][Item].Weapon == Now)
			{
				Hud.WheelPlace = Place;
				Hud.WheelItem[Place] = Item;
			}
		}
	}
	WheelAim = FVector2f::ZeroVector;
	Hud.bWheel = true;
	if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(GetController()))
	{
		Player->SetInputBlocked(WheelSource, true);
		bWheelBlocks = true;
	}
	SlowTime(true);
	PlaySound(TEXT("ui_hover"));
}

void UBCUISubsystem::SlowTime(bool bOn)
{
	UWorld* World = GetPlayWorld();
	if (bOn == bSlowed || !World || (bOn && !IsAlone()))
	{
		return;
	}
	bSlowed = bOn;
	World->GetWorldSettings()->SetTimeDilation(bOn ? 0.25f : 1.f);
}

void UBCUISubsystem::CloseWheel(bool bChoose)
{
	SlowTime(false);
	const bool bCalls = Hud.bCalls;
	Hud.bWheel = false;
	Hud.bCalls = false;
	if (bWheelBlocks)
	{
		bWheelBlocks = false;
		if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(Bound.Get()))
		{
			Player->SetInputBlocked(WheelSource, false);
		}
	}
	if (bCalls)
	{
		if (bChoose && Hud.CallPlace >= 0 && Hud.CallPlace < 8)
		{
			Shout(Hud.Calls[Hud.CallPlace]);
		}
		return;
	}
	const TArray<FBCWheelItem>& Items = Hud.Wheel[Hud.WheelPlace];
	IBCCombatantInterface* Combatant = bChoose ? IBCCombatantInterface::Get(GetPerson()) : nullptr;
	if (Combatant && Items.IsValidIndex(Hud.WheelItem[Hud.WheelPlace]))
	{
		const FName Weapon = Items[Hud.WheelItem[Hud.WheelPlace]].Weapon;
		Combatant->SelectWeapon(Weapon);
		Combatant->SetHolstered(Weapon == TEXT("fists"));
		PlaySound(TEXT("ui_click"));
	}
}

void UBCUISubsystem::OnWheelLook(const FInputActionValue& Value)
{
	if (!Hud.bWheel)
	{
		return;
	}
	const FVector2D Input = Value.Get<FVector2D>();
	// Up on the screen: a mouse moved away from the body and a stick pushed forward are both positive Y.
	const FVector2f Move(static_cast<float>(Input.X), static_cast<float>(-Input.Y));
	if (bGamepad)
	{
		WheelAim = Move.Size() > 0.45f ? Move : WheelAim;
	}
	else
	{
		WheelAim += Move * 0.06f;
		if (WheelAim.Size() > 1.f)
		{
			WheelAim = WheelAim.GetSafeNormal();
		}
	}
	if (WheelAim.Size() > 0.4f)
	{
		const float Angle = FMath::RadiansToDegrees(FMath::Atan2(WheelAim.X, -WheelAim.Y));
		const int32 Place = (FMath::RoundToInt32(Angle / 45.f) + 8) % 8;
		int32& Now = Hud.bCalls ? Hud.CallPlace : Hud.WheelPlace;
		if (Place != Now)
		{
			Now = Place;
			PlaySound(TEXT("ui_hover"));
		}
	}
}

void UBCUISubsystem::OnWheelNext()
{
	if (Hud.bWheel && !Hud.bCalls && Hud.Wheel[Hud.WheelPlace].Num() > 1)
	{
		Hud.WheelItem[Hud.WheelPlace] = (Hud.WheelItem[Hud.WheelPlace] + 1) % Hud.Wheel[Hud.WheelPlace].Num();
		PlaySound(TEXT("ui_hover"));
	}
}

void UBCUISubsystem::OnWheelPrevious()
{
	if (Hud.bWheel && !Hud.bCalls && Hud.Wheel[Hud.WheelPlace].Num() > 1)
	{
		const int32 Num = Hud.Wheel[Hud.WheelPlace].Num();
		Hud.WheelItem[Hud.WheelPlace] = (Hud.WheelItem[Hud.WheelPlace] + Num - 1) % Num;
		PlaySound(TEXT("ui_hover"));
	}
}

// ---------------------------------------------------------------- asking the modules

void UBCUISubsystem::FindProviders()
{
	Providers.Reset();
	const auto Add = [this](UObject* Object)
	{
		if (IsValid(Object) && Object->GetClass()->ImplementsInterface(UBCUIProvider::StaticClass()))
		{
			Providers.AddUnique(Object);
		}
	};
	const auto AddActor = [&Add](AActor* Actor)
	{
		if (IsValid(Actor))
		{
			Add(Actor);
			for (UActorComponent* Component : Actor->GetComponents())
			{
				Add(Component);
			}
		}
	};
	UWorld* World = GetPlayWorld();
	if (!World)
	{
		return;
	}
	AddActor(World->GetGameState());
	AddActor(GetController());
	AddActor(GetLocalState());
	AddActor(GetPerson());
	if (GetController()->GetPawn() != GetPerson())
	{
		AddActor(GetController()->GetPawn());
	}
	for (TObjectIterator<UWorldSubsystem> It; It; ++It)
	{
		if (!It->IsTemplate() && It->GetWorld() == World)
		{
			Add(*It);
		}
	}
	for (TObjectIterator<UGameInstanceSubsystem> It; It; ++It)
	{
		if (!It->IsTemplate() && It->GetOuter() == World->GetGameInstance())
		{
			Add(*It);
		}
	}
}

bool UBCUISubsystem::VisitProviders(TFunctionRef<bool(IBCUIProvider&)> Visit) const
{
	// Copied: an action may open a page or travel, and that asks for providers again.
	const TArray<TWeakObjectPtr<UObject>> List = Providers;
	for (const TWeakObjectPtr<UObject>& Item : List)
	{
		if (IBCUIProvider* Provider = Cast<IBCUIProvider>(Item.Get()))
		{
			if (Visit(*Provider))
			{
				return true;
			}
		}
	}
	return false;
}

bool UBCUISubsystem::RunAction(FName Action, FName Id, int32 Amount)
{
	APlayerController* Controller = GetController();
	const bool bTaken = Controller && VisitProviders([Controller, Action, Id, Amount](IBCUIProvider& Provider) { return Provider.RunUIAction(Controller, Action, Id, Amount); });
	if (!bTaken)
	{
		UE_LOG(LogBC, Verbose, TEXT("UI: nobody took the action %s %s"), *Action.ToString(), *Id.ToString());
	}
	return bTaken;
}

void UBCUISubsystem::Poll()
{
	const APlayerController* Controller = GetController();
	ProviderPrompts.Reset();
	SourcePrompts.Reset();
	TArray<FBCUIMarker> Markers;
	VisitProviders([this, Controller, &Markers](IBCUIProvider& Provider)
	{
		// The one with the live prompt is read every frame in GatherPrompt; from here only what it adds: stand up, put down.
		Provider.GetUIPrompts(Controller, PromptSource.IsValid() && Cast<UObject>(&Provider) == PromptSource.Get() ? SourcePrompts : ProviderPrompts);
		Provider.GetUIMarkers(Controller, Markers);
		return false;
	});
	ProviderPrompts.StableSort([](const FBCUIPrompt& A, const FBCUIPrompt& B) { return A.Priority > B.Priority; });

	// Actors are kept as weak references: this data is not seen by the garbage collector.
	MarkerActors.Reset();
	for (FBCUIMarker& Marker : Markers)
	{
		MarkerActors.Add(Marker.Actor.Get());
		Marker.Label = BCStyle::Plain(Marker.Label);
		if (Marker.Actor)
		{
			Marker.Position = Marker.Actor->GetActorLocation();
		}
		Marker.Actor = nullptr;
	}
	if (BCTestMap::IsTownGame(GetPlayWorld()))
	{
		for (int32 Index = Markers.Num() - 1; Index >= 0; --Index)
		{
			if (!MarkerActors[Index].IsValid() && !BCTestMap::IsSpotHere(GetPlayWorld(), Markers[Index].Position))
			{
				Markers.RemoveAt(Index);
				MarkerActors.RemoveAt(Index);
			}
		}
	}
	const IBCMissionsInterface* TownJobs = BCTestMap::IsTownGame(GetPlayWorld()) ? IBCMissionsInterface::Get(GetPlayWorld()) : nullptr;
	if (TownJobs && !TownJobs->IsMissionDone(BCTestMap::GetSliceMission(GetPlayWorld())))
	{
		// Until the bank job is done a bed is of no use, and one mark more to wonder about.
		for (int32 Index = Markers.Num() - 1; Index >= 0; --Index)
		{
			if (Markers[Index].Kind == TEXT("safehouse"))
			{
				Markers.RemoveAt(Index);
				MarkerActors.RemoveAt(Index);
			}
		}
	}
	Hud.Markers = MoveTemp(Markers);
	AddStoreGoal();
	ChooseGoal();

	FBCUIObjective Objective;
	Hud.bObjective = VisitProviders([Controller, &Objective](IBCUIProvider& Provider) { return Provider.GetUIObjective(Controller, Objective); });
	Objective.Text = FillKeys(Objective.Text);
	if (Hud.bObjective && Objective.Text != LastObjective)
	{
		LastObjective = Objective.Text;
		Hud.ObjectiveShown = 6.f;
		FBCMissionView Told;
		if (const IBCMissionsInterface* Story = IBCMissionsInterface::Get(GetPlayWorld()); !Story || !Story->GetMissionView(GetLocalState(), Told))
		{
			// A mission has its own few notes of music for a new task.
			PlaySound(TEXT("ui_note"));
		}
	}
	if (!Hud.bObjective)
	{
		LastObjective.Reset();
	}
	Hud.Objective = MoveTemp(Objective);
}

bool UBCUISubsystem::AreHandsFull() const
{
	return Hud.bInCar || Hud.Heat > 0.05f || !Hud.bHolstered || SinceBodyChange < 6.f || Hud.Condition != EBCCondition::Able;
}

void UBCUISubsystem::AskChoice()
{
	// One page for all questions. The one that was put away waits behind every other: whoever holds E at a till gets the list of the till.
	const APlayerController* Controller = GetController();
	FBCUIChoice NewChoice;
	FBCUIChoice Waiting;
	FBCUIChoice Talk;
	const FName LifeTalk(TEXT("life_talk"));
	const FName MindTalk(TEXT("mind_talk"));
	bool bWaiting = false;
	bool bLeaving = false;
	bChoice = VisitProviders([this, Controller, &NewChoice, &Waiting, &bWaiting, &bLeaving, &Talk, LifeTalk, MindTalk](IBCUIProvider& Provider)
	{
		FBCUIChoice One;
		if (!Provider.GetUIChoice(Controller, One))
		{
			return false;
		}
		if (One.Id == LifeTalk || One.Id == MindTalk)
		{
			// Small talk makes room for a question of the job or of an officer.
			if (One.Id == ChoicePutAway)
			{
				// The goodbye is on its way to the host.
				bLeaving = true;
			}
			else if (Talk.Id.IsNone())
			{
				Talk = MoveTemp(One);
			}
			return false;
		}
		if (One.Id == ChoicePutAway || One.bOnlyAsked)
		{
			Waiting = MoveTemp(One);
			bWaiting = true;
			return false;
		}
		NewChoice = MoveTemp(One);
		return true;
	});
	if (!Talk.Id.IsNone())
	{
		if (bChoice)
		{
			RunAction(TEXT("choice.leave"), Talk.Id);
		}
		else
		{
			bChoice = true;
			NewChoice = MoveTemp(Talk);
		}
	}
	if (!bChoice && bWaiting)
	{
		bChoice = true;
		NewChoice = MoveTemp(Waiting);
	}
	else if (!bChoice && !bLeaving)
	{
		ChoicePutAway = NAME_None;
	}
	Choice = MoveTemp(NewChoice);
}

void UBCUISubsystem::PollPages()
{
	const APlayerController* Controller = GetController();

	const FName TillList = TEXT("interact");
	AskChoice();
	const bool bChoiceOpen = Pages.ContainsByPredicate([](const FOpenPage& Open) { return Open.Page == EBCUIPage::Choice; });
	if (bChoice && ChoiceShown == TillList && Choice.Id != TillList)
	{
		// The other way round: a question of the mission or of an officer takes the page, and the list is over instead of coming back later under somebody's finger.
		RunAction(TEXT("choice.leave"), TillList);
	}
	if (!bChoice)
	{
		ChoiceShown = NAME_None;
		if (bChoiceOpen)
		{
			ClosePage(EBCUIPage::Choice);
		}
	}
	else if (!bChoiceOpen && Pages.IsEmpty() && bTitleDone)
	{
		// A new question opens by itself, once. One that was put away does not come back: it waits in the menu, and a line says so. A list of what one may do waits there from the start.
		// A friend who wants to wait for the evening does not take the wheel out of anybody's hands. Questions of a task and of a policeman do not wait.
		if (Choice.bOnlyAsked)
		{
			ChoiceShown = NAME_None;
		}
		else if (Choice.Id.ToString().StartsWith(TEXT("wait_")) && AreHandsFull())
		{
			if (ChoiceTold != Choice.Id)
			{
				ChoiceTold = Choice.Id;
				ShowToast(Choice.Question + TEXT("  [") + GetKeyLabel(BCInput::Menu) + TEXT("]"), EBCUITone::Plain, TEXT("phone"), TEXT("wait"));
			}
		}
		else if (ChoicePutAway == Choice.Id)
		{
			// Not at once: most questions are gone a moment after they were put away.
			if (ChoiceAgain <= 0.f && ChoiceTold != Choice.Id && !Choice.bAdvice)
			{
				ChoiceTold = Choice.Id;
				ShowToast(TEXT("A question is waiting: [") + GetKeyLabel(BCInput::Menu) + TEXT("]"), EBCUITone::Plain, NAME_None, TEXT("wait"));
			}
		}
		else
		{
			ChoiceShown = Choice.Id;
			ChoicePutAway = NAME_None;
			OpenPage(EBCUIPage::Choice);
		}
	}
	else if (bChoiceOpen && Choice.bOnlyAsked && ChoiceShown != Choice.Id)
	{
		// A question opened this page, and it is answered: the page goes, and the feet are free.
		ChoiceShown = NAME_None;
		ClosePage(EBCUIPage::Choice);
	}
	else if (bChoiceOpen)
	{
		ChoiceShown = Choice.Id;
		// Fetched back by hand from the pause page.
		ChoicePutAway = ChoicePutAway == Choice.Id ? FName() : ChoicePutAway;
	}
	else if (Hud.Custody == EBCCustody::Held)
	{
		// An officer asks, and his patience has an end: no map, paper or shop lies over that question.
		const EBCUIPage Top = GetPage();
		if (Top == EBCUIPage::Shop || Top == EBCUIPage::Map || Top == EBCUIPage::Journal || Top == EBCUIPage::Newspaper || Top == EBCUIPage::Pockets)
		{
			PageClosed(Top);
		}
	}

	FBCUIShop NewShop;
	bShop = VisitProviders([Controller, &NewShop](IBCUIProvider& Provider) { return Provider.GetUIShop(Controller, NewShop); });
	Shop = MoveTemp(NewShop);
	if (!bShop)
	{
		if (!ShopShown.IsNone())
		{
			ClosePage(EBCUIPage::Shop);
		}
		ShopShown = NAME_None;
	}
	else if (ShopShown != Shop.Id && Pages.IsEmpty() && bTitleDone)
	{
		ShopShown = Shop.Id;
		OpenPage(EBCUIPage::Shop);
	}

	FBCUIMission NewMission;
	bMission = VisitProviders([Controller, &NewMission](IBCUIProvider& Provider) { return Provider.GetUIMission(Controller, NewMission); });
	Mission = MoveTemp(NewMission);
	const uint8 Phase = !bMission ? 0 : Mission.bFailed ? 3 : Mission.bFinished ? 2 : 1;
	if (Phase == 1 && GetPage() == EBCUIPage::Briefing)
	{
		// Opened by hand from the notice page: seen is seen.
		MissionShown = Mission.Id;
		MissionShownPhase = Phase;
	}
	if (Phase == 0)
	{
		if (MissionShownPhase != 0)
		{
			ClosePage(EBCUIPage::Briefing);
			ClosePage(EBCUIPage::Result);
		}
		MissionShown = NAME_None;
		MissionShownPhase = 0;
	}
	else if ((MissionShown != Mission.Id || MissionShownPhase != Phase) && bTitleDone && (Pages.IsEmpty() || MissionShownPhase != 0))
	{
		if (Phase == 1 && Mission.Giver.IsEmpty() && (IsBusy() || Hud.Custody != EBCCustody::Free))
		{
			// The next chapter lets people finish their sentence. Whoever asked for work gets the page at once.
			return;
		}
		// An offer never takes the keys away from somebody who drives, fights or runs. It waits, and stands on the notice page.
		if (Phase == 1 && AreHandsFull())
		{
			if (MissionTold != Mission.Id)
			{
				MissionTold = Mission.Id;
				ShowToast(TEXT("New job: ") + Mission.Title + TEXT("  [") + GetKeyLabel(BCInput::Menu) + TEXT("]"), EBCUITone::Plain, TEXT("mission_side"), TEXT("offer"));
			}
			return;
		}
		MissionShown = Mission.Id;
		MissionShownPhase = Phase;
		ClosePage(EBCUIPage::Briefing);
		ClosePage(EBCUIPage::Result);
		StopAsked = NAME_None;
		OpenPage(Phase == 1 ? EBCUIPage::Briefing : EBCUIPage::Result);
	}
}

void UBCUISubsystem::OfferPages()
{
	UWorld* World = GetPlayWorld();
	if (const UBCOnlineServiceBase* Failed = bTitleDone && !bCastOffered ? GetOnline() : nullptr; Failed && !Failed->IsRealGame() && Failed->GetState() == EBCOnlineState::Offline && !Failed->GetError().IsEmpty())
	{
		// The game that was asked for did not open. Without the first page one would stand in a town that is nobody's.
		bTitleDone = bTitleShown = false;
	}
	if (!bTitleDone)
	{
		// Test sessions in the editor and machines that have already joined somebody go straight into the world.
		// -BCSkipTitle, or -bcplay: no title, and no page to choose a character either.
		const bool bSkip = World->IsPlayInEditor() || FParse::Param(FCommandLine::Get(), TEXT("BCSkipTitle")) || FParse::Param(FCommandLine::Get(), TEXT("bcplay"));
		if (World->GetNetMode() == NM_Client || bSkip)
		{
			bTitleDone = true;
			bCastOffered |= bSkip;
		}
		else if (PrepareTown())
		{
			return;
		}
		else if (!bTitleShown)
		{
			bTitleShown = true;
			OpenPage(EBCUIPage::Title);
		}
	}
	const UBCOnlineServiceBase* Online = GetOnline();
	const bool bSettled = !Online || Online->GetState() == EBCOnlineState::Offline || Online->GetState() == EBCOnlineState::Hosting || Online->GetState() == EBCOnlineState::Joined;
	if (bTitleDone && !bCastOffered && Pages.IsEmpty() && bSettled && Hud.Crew.Num() > 0 && GetPerson())
	{
		bCastOffered = true;
		// Somebody who begins the story alone begins as Bonnie, in the first scene. Whom one can be is a question for later, or for friends.
		const IBCMissionsInterface* Story = IBCMissionsInterface::Get(World);
		const bool bVeryFirst = BCTestMap::HasStory(World) && World->GetNetMode() != NM_Client && Hud.Crew.Num() == 1 && Story && !Story->IsMissionDone(TEXT("st_01_hot_chocolate"));
		if (!bVeryFirst)
		{
			OpenPage(EBCUIPage::Cast);
		}
	}
}

bool UBCUISubsystem::PrepareTown()
{
	// Once in each run of the program: a second world of the same town has everything already.
	static bool bPrepared = false;
	APlayerController* Player = GetController();
	if (bPrepared || !Player)
	{
		return false;
	}
	if (!bPreparing)
	{
		if (FApp::IsUnattended() || !FApp::CanEverRender() || FParse::Param(FCommandLine::Get(), TEXT("BCNoPrepare")))
		{
			bPrepared = true;
			return false;
		}
		bPreparing = true;
		PickStill();
		Still.Help = TEXT("Only the first start takes this long.");
	}
	const bool bDone = Preparing.Step(*Player) || (Preparing.MaySkip() && Player->IsInputKeyDown(EKeys::SpaceBar));
	if (bDone)
	{
		Preparing.Finish(Player);
		bPreparing = false;
		bPrepared = true;
		if (FParse::Param(FCommandLine::Get(), TEXT("BCPrepareOnly")))
		{
			// Scripts/second_mac.sh: the shaders are made at the end of the installation, and the player's first start is short.
			UE_LOG(LogBC, Display, TEXT("Preparing: done, and that was all"));
			FPlatformMisc::RequestExit(false);
		}
		SetFade(0.f, 1.2f);
	}
	return !bDone;
}

void UBCUISubsystem::OnPictureLowered()
{
	// Nobody has to do anything about it, so the screen says nothing. The page of the settings shows what is set.
}

FString UBCUISubsystem::DescribeHud() const
{
	TArray<FString> Why;
	if (!Layout) { Why.Add(TEXT("it was never made")); }
	if (!Bound.IsValid()) { Why.Add(TEXT("no player")); }
	if (!GetPerson()) { Why.Add(TEXT("no body")); }
	if (!bTitleDone) { Why.Add(TEXT("the first page is not over")); }
	if (bPreparing) { Why.Add(TEXT("the town is being prepared")); }
	if (bMending) { Why.Add(TEXT("the town is not whole")); }
	if (bPhoto) { Why.Add(TEXT("photo mode")); }
	if (Curtain > 0.f) { Why.Add(TEXT("the curtain is down")); }
	if (Hud.Letterbox >= 0.5f) { Why.Add(TEXT("the bars of a scene")); }
	if (Hud.Fade > 0.5f) { Why.Add(TEXT("the screen is black")); }
	for (const FOpenPage& Open : Pages) { Why.Add(FString::Printf(TEXT("page %d is open"), static_cast<int32>(Open.Page))); }
	for (const TPair<FName, bool>& Hider : Hiders) { Why.Add(TEXT("hidden by ") + Hider.Key.ToString()); }
	return Why.IsEmpty() ? FString(TEXT("on")) : TEXT("OFF or covered: ") + FString::Join(Why, TEXT(", "));
}

void UBCUISubsystem::EnterGame()
{
	Farewell.Reset();
	bTitleDone = true;
	bCastOffered = false;
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(GetPlayWorld()))
	{
		Audio->SetMusic(NAME_None);
	}
	ClosePage(EBCUIPage::None);
}

void UBCUISubsystem::GetHelp(EBCWholeHelp Help)
{
	UBCOnlineServiceBase* Online = GetOnline();
	if (Help == EBCWholeHelp::LoadAnew && Online && (Online->GetState() == EBCOnlineState::Hosting || Online->GetState() == EBCOnlineState::Offline) && IsAlone())
	{
		// Offline: a game that nobody else can join. Only alone: a friend must not lose the world because this computer cannot show it. Then the host leaves, and the game goes on with the others.
		// As "Continue" on the first page does. The photograph stays: the same wait for whoever looks at it.
		EnterGame();
		CastDone();
		DrawCurtain();
		if (Online->LoadLastSave())
		{
			return;
		}
	}
	const bool bGuest = GetPlayWorld() && GetPlayWorld()->GetNetMode() == NM_Client;
	LeaveGame();
	Farewell = bGuest ? TEXT("The town didn't load completely. You can join your friends again.") : TEXT("The town didn't load completely, but nothing you saved is lost.");
}

void UBCUISubsystem::LeaveGame()
{
	if (UBCOnlineServiceBase* Online = GetOnline())
	{
		Online->Leave();
	}
	else
	{
		RunAction(TEXT("online.leave"));
	}
	// Whoever joins the next game chooses a character again.
	bCastOffered = false;
	bTitleDone = false;
	bTitleShown = false;
	ClosePage(EBCUIPage::None);
}

// ---------------------------------------------------------------- pages

void UBCUISubsystem::OpenPage(EBCUIPage Page)
{
	if (!Layout || Page == EBCUIPage::None)
	{
		return;
	}
	if (Hud.bWheel)
	{
		CloseWheel(false);
	}
	const int32 Already = Pages.IndexOfByPredicate([Page](const FOpenPage& Open) { return Open.Page == Page; });
	if (Already != INDEX_NONE)
	{
		CloseDownTo(Already + 1);
		return;
	}
	if (Page == EBCUIPage::Choice)
	{
		// Whoever opens it has just got a question, and the page must not begin with an older one.
		AskChoice();
		ChoiceShown = bChoice ? Choice.Id : FName();
	}
	if (UBCPageWidget* Widget = Layout->PushPage(Page))
	{
		FOpenPage& Open = Pages.AddDefaulted_GetRef();
		Open.Page = Page;
		Open.Widget = Widget;
		PlaySound(TEXT("paper"));
		PagesChanged();
	}
}

void UBCUISubsystem::CloseDownTo(int32 Count)
{
	if (Pages.Num() <= Count)
	{
		return;
	}
	while (Pages.Num() > Count)
	{
		// Taken off the list first: closing calls back into this class.
		const FOpenPage Open = Pages.Pop();
		if (UBCPageWidget* Widget = Open.Widget.Get())
		{
			Widget->DeactivateWidget();
		}
	}
	PagesChanged();
}

void UBCUISubsystem::ClosePage(EBCUIPage Page)
{
	if (Page == EBCUIPage::None)
	{
		CloseDownTo(0);
		return;
	}
	const int32 Index = Pages.IndexOfByPredicate([Page](const FOpenPage& Open) { return Open.Page == Page; });
	if (Index != INDEX_NONE)
	{
		CloseDownTo(Index);
	}
}

bool UBCUISubsystem::IsInTitle() const
{
	const UBCOnlineServiceBase* Online = GetOnline();
	return !bTitleDone || (Online && Online->GetState() == EBCOnlineState::Opening);
}

bool UBCUISubsystem::IsBusy() const
{
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(GetPlayWorld());
	const APawn* Me = GetPerson();
	return Curtain > 0.f || Hud.TitleLife > 0.f || Hud.HintLife > 0.f || Hud.bHidden || (Missions && Me && Missions->IsHushed(Me->GetActorLocation()))
		|| Subtitles.ContainsByPredicate([](const FBCSubtitleLine& Line) { return !Line.bAmbient; })
		|| Toasts.ContainsByPredicate([](const FBCToast& Toast) { return Toast.Age < 2.5f; });
}

void UBCUISubsystem::UpdateCurtain(float DeltaTime)
{
	// Also behind the curtain of a map that has just been opened, while the person is held: the curtain waits for that, and help comes from there.
	// One rule for every map: nobody sees a half town. While they play, or when they were put somewhere and it takes longer than a blink.
	APlayerController* Mine = GetController();
	const bool bWatched = Mine && FBCWholeWorld::Watch(*Mine, bTitleDone && !bPreparing && (Curtain <= 0.f || Hud.Arriving > 0.f));
	const bool bLost = bTitleDone && !bPreparing && (bWatched || Hud.Arriving > 0.7f);
	if (const EBCWholeHelp Help = FBCWholeWorld::TakeHelp(); Help != EBCWholeHelp::None)
	{
		GetHelp(Help);
		return;
	}
	if (bLost != bMending)
	{
		bMending = bLost;
		if (bMending)
		{
			PickStill();
		}
		else
		{
			SetFade(0.f, 0.6f);
		}
	}
	if (bPreparing || bMending)
	{
		Hud.Fade = 1.f;
		SetFade(1.f, 0.f);
		return;
	}
	if (Curtain <= 0.f)
	{
		// The photograph goes with the curtain, and does not come back with the next black of a scene.
		bStill &= Hud.Fade > 0.01f && FadeTarget < 0.5f;
		return;
	}
	// A long frame while a map loads is not time that somebody has waited.
	const float Step = FMath::Min(DeltaTime, 0.1f);
	Curtain -= Step;
	const UBCOnlineServiceBase* Online = GetOnline();
	const EBCOnlineState State = Online ? Online->GetState() : EBCOnlineState::Offline;
	if (Online && State == EBCOnlineState::Offline && !Online->GetError().IsEmpty() && CurtainWorld.IsValid() && CurtainWorld.Get() == GetPlayWorld())
	{
		// The world could not be opened. Back to the first page, which says why.
		bTitleDone = false;
		bTitleShown = false;
		Curtain = 0.f;
	}
	const bool bThere = bTitleDone && State != EBCOnlineState::Opening && State != EBCOnlineState::Connecting && GetPerson() && Hud.Crew.Num() > 0;
	if (bThere)
	{
		CurtainSeen += Step;
		const IBCMissionsInterface* Story = IBCMissionsInterface::Get(GetPlayWorld());
		const bool bVeryFirst = BCTestMap::HasStory(GetPlayWorld()) && Story && GetPlayWorld()->GetNetMode() != NM_Client && !Story->IsMissionDone(TEXT("st_01_hot_chocolate"));
		const IBCAIService* Town = IBCAIService::Get(GetPlayWorld());
		// A saved game: as soon as the feet are on the ground and the street has its people. Also when the first scene has the camera: it is not played behind the dark.
		if (bVeryFirst ? (!Hiders.IsEmpty() || Hud.bObjective || CurtainSeen > 14.f) : CurtainSeen > 1.f && (CurtainSeen > 14.f || !Hiders.IsEmpty() || !Town || Town->IsStreetFull()))
		{
			Curtain = 0.f;
		}
	}
	if (Curtain <= 0.f || !Pages.IsEmpty())
	{
		// Also for the title page, which comes back with the reason when no world could be opened.
		Curtain = 0.f;
		SetFade(0.f, 1.2f);
		return;
	}
	Hud.Fade = 1.f;
	SetFade(1.f, 0.f);
}

EBCUIPage UBCUISubsystem::GetPage() const
{
	return Pages.IsEmpty() ? EBCUIPage::None : Pages.Last().Page;
}

void UBCUISubsystem::PageClosed(EBCUIPage Page)
{
	switch (Page)
	{
	case EBCUIPage::Title:
		// There is nothing behind it.
		return;
	case EBCUIPage::Shop:
		RunAction(TEXT("shop.close"), Shop.Id);
		break;
	case EBCUIPage::Choice:
		// Walked away: a conversation ends, a question of a mission comes back later. No answer is sent.
		if (IBCLifePlayerInterface* Life = IBCLifePlayerInterface::Get(GetLocalState()); Life && !Life->GetTalk().Resident.IsNone())
		{
			Life->RequestEndTalk();
		}
		RunAction(TEXT("choice.leave"), Choice.Id);
		if (Choice.Id != TEXT("interact"))
		{
			ChoiceAgain = 2.f;
			ChoiceTold = NAME_None;
			ChoicePutAway = Choice.Id;
		}
		break;
	case EBCUIPage::Briefing:
		RunAction(TEXT("mission.decline"), Mission.Id);
		break;
	case EBCUIPage::Result:
		if (Mission.bFailed)
		{
			// Twice, because it throws the job away. The first press marks the button and says so on it.
			if (Mission.bCanAnswer && IsStopAsked())
			{
				StopAsked = NAME_None;
				RunAction(TEXT("mission.quit"), Mission.Id);
			}
			else if (Mission.bCanAnswer)
			{
				StopAsked = Mission.Id;
			}
			return;
		}
		RunAction(TEXT("mission.continue"), Mission.Id);
		if (Mission.Id == TEXT("st_37_two_cups"))
		{
			ClosePage(Page);
			OpenPage(EBCUIPage::Epilogue);
			return;
		}
		break;
	default:
		break;
	}
	ClosePage(Page);
}

void UBCUISubsystem::PagesChanged()
{
	const bool bOpen = !Pages.IsEmpty();
	if (APlayerController* Controller = GetController())
	{
		Controller->SetShowMouseCursor(bOpen);
		if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(Controller))
		{
			Player->SetInputBlocked(UISource, bOpen);
		}
	}
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(GetPlayWorld()))
	{
		const EBCUIPage Top = GetPage();
		Audio->SetMixState(EBCMixState::Menu, UISource, bOpen && Top != EBCUIPage::Choice && Top != EBCUIPage::Photo);
		if (Top == EBCUIPage::Title)
		{
			Audio->SetMusic(TEXT("menu"));
		}
	}
	OnPageChanged.Broadcast(GetPage());
}

void UBCUISubsystem::WatchBlocks(float DeltaTime)
{
	if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(GetController()))
	{
		// Said again in every frame: what is not said again is let go by the controller.
		if (!Pages.IsEmpty())
		{
			Player->SetInputBlocked(UISource, true);
		}
		if (bWheelBlocks)
		{
			Player->SetInputBlocked(WheelSource, true);
		}
	}
	// The longest that anybody wants is 14 seconds, between two places of a story.
	BlackFor = FadeTarget > 0.5f && Curtain <= 0.f && !bPreparing && !bMending ? BlackFor + FMath::Min(DeltaTime, 0.1f) : 0.f;
	if (BlackFor > 18.f)
	{
		UE_LOG(LogBC, Warning, TEXT("Stuck: the screen was black for 18 s and nobody ended it. Let go."));
		BlackFor = 0.f;
		SetFade(0.f, 0.5f);
	}
}

bool UBCUISubsystem::IsAlone() const
{
	const UWorld* World = GetPlayWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	if (!State || World->GetNetMode() == NM_Client || State->PlayerArray.Num() > 1)
	{
		return false;
	}
	const UNetDriver* Driver = World->GetNetDriver();
	return !Driver || Driver->ClientConnections.Num() == 0;
}

void UBCUISubsystem::UpdatePause()
{
	// Never in a shared world. Somebody who is on the way in ends the pause at once.
	UWorld* World = GetPlayWorld();
	// An answer is counted by the world, so the world must move again as soon as it is given: "Try again" would otherwise wait for ever.
	const EBCUIPage Top = GetPage();
	const bool bMoves = Top == EBCUIPage::Choice ? !bChoice || !Choice.bStopsTheGame : Top == EBCUIPage::Result && Mission.bFailed && !Mission.bCanAnswer;
	// Somebody who is held until the town is there is let go by the clock of the world, and the black goes by it as well: new graphics in the settings are seen behind the page.
	const bool bWant = bTitleDone && ((!Pages.IsEmpty() && !bMoves && HeldAgo > 1.6f && GetSetting(TEXT("game.pause_alone"), 1.f) > 0.5f) || FBCWholeWorld::MayPause()) && IsAlone();
	if (bWant != bPausedByUs)
	{
		bPausedByUs = bWant;
		UGameplayStatics::SetGamePaused(World, bWant);
	}
}

// ---------------------------------------------------------------- what the modules tell us

namespace
{
	/** The ten messages of the Grapevine game (docs/unreal/ui.md, "Messages"): five words at most. Everything else is said by a sound, a mark, a number or the thing itself. False: not on the screen. */
	bool ShortenForTown(FString& Words, FName Key)
	{
		static const TPair<const TCHAR*, const TCHAR*> Kept[] = {
			TPair<const TCHAR*, const TCHAR*>(TEXT("A friend can still free you"), TEXT("A friend can free you")), TPair<const TCHAR*, const TCHAR*>(TEXT("enough money"), TEXT("Not enough money")), TPair<const TCHAR*, const TCHAR*>(TEXT("took your weapons"), TEXT("The police took your weapons")), TPair<const TCHAR*, const TCHAR*>(TEXT("Silent alarm"), TEXT("Silent alarm!")),
			TPair<const TCHAR*, const TCHAR*>(TEXT("Your things are at the police station"), TEXT("The police have your things")), TPair<const TCHAR*, const TCHAR*>(TEXT("saved on your desktop"), TEXT("Saved on your desktop")), TPair<const TCHAR*, const TCHAR*>(TEXT("saved in the game's folder"), TEXT("Saved in the game's folder")),
			TPair<const TCHAR*, const TCHAR*>(TEXT("couldn't be written"), TEXT("Not saved")), TPair<const TCHAR*, const TCHAR*>(TEXT("Waiting for your friend"), TEXT("Waiting for your friend")) };
		if (Words.StartsWith(TEXT("Wanted: ")) || Words.StartsWith(TEXT("A question is waiting")) || Key.GetPlainNameString() == TEXT("shout"))
		{
			return true;
		}
		if (Words.EndsWith(TEXT(" has joined the game.")) || Words.EndsWith(TEXT(" has left the game.")))
		{
			Words = Words.Replace(TEXT(" has joined the game."), TEXT(" joined")).Replace(TEXT(" has left the game."), TEXT(" left"));
			return true;
		}
		for (const TPair<const TCHAR*, const TCHAR*>& One : Kept)
		{
			if (Words.Contains(One.Key))
			{
				Words = One.Value;
				return true;
			}
		}
		return false;
	}
}

void UBCUISubsystem::ShowToast(const FString& Said, EBCUITone Tone, FName Icon, FName Key)
{
	FString Text = Said;
	if (Text.IsEmpty())
	{
		return;
	}
	LastToast = Text;
	if (Notes.IsValid())
	{
		Notes->Remember(TEXT("message: ") + Text);
	}
	if (BCTestMap::IsTownGame(GetPlayWorld()) && !ShortenForTown(Text, Key))
	{
		// The log and the tests still have it. A key that did nothing is heard.
		if (Tone == EBCUITone::Bad)
		{
			PlaySound(TEXT("ui_error"));
			// The first sentence is the reason. What is longer than that is no reason but a lesson.
			FString Reason = Said;
			int32 End = INDEX_NONE;
			if (Reason.FindChar(TEXT('.'), End))
			{
				Reason.LeftInline(End);
			}
			TArray<FString> Parts;
			if (Reason.ParseIntoArrayWS(Parts) > 0 && Parts.Num() <= 7)
			{
				Hud.Refusal = Reason;
				Hud.RefusalLife = 2.f;
				Hud.bRefusalAt = Hud.bPromptAt && !Hud.Prompts.IsEmpty();
				Hud.RefusalScreen = Hud.PromptScreen;
			}
		}
		return;
	}
	// The same words again only stay longer. A newer one of the same kind takes the place of one that has been read, never of one that has just come.
	FBCToast* Toast = Toasts.FindByPredicate([Key, &Text](const FBCToast& Item) { return Item.Text == Text || (!Key.IsNone() && Item.Key == Key && Item.Age > 1.6f); });
	if (Toast)
	{
		Toast->Age = FMath::Min(Toast->Age, 0.18f);
	}
	else
	{
		const auto IsUrgent = [](EBCUITone Some) { return Some == EBCUITone::Bad || Some == EBCUITone::Law; };
		int32 At = Toasts.Num();
		if (IsUrgent(Tone))
		{
			// Danger does not queue behind small talk.
			At = FMath::Min(MostToasts, Toasts.Num());
			while (Toasts.IsValidIndex(At) && IsUrgent(Toasts[At].Tone))
			{
				++At;
			}
		}
		Toasts.Insert(FBCToast(), At);
		if (Toasts.Num() > 8)
		{
			const int32 Last = Toasts.Num() - 1;
			Toasts.RemoveAt(Last);
			if (At == Last)
			{
				return;
			}
		}
		Toast = &Toasts[At];
	}
	Toast->Text = Text;
	Toast->Tone = Tone;
	Toast->Icon = Icon;
	Toast->Key = Key;
	Toast->Life = (3.5f + 0.045f * Text.Len()) * GetSetting(TEXT("subtitles.time"), 100.f) / 100.f;
}

void UBCUISubsystem::ShowTitleCard(const FString& Title, const FString& Sub, float Seconds)
{
	Hud.TitleText = Title;
	Hud.TitleSub = Sub;
	Hud.TitleAge = 0.f;
	Hud.TitleLife = FMath::Clamp(Seconds, 0.5f, 12.f);
}

void UBCUISubsystem::ShowSubtitle(const FString& Speaker, const FString& Text, float Seconds, const AActor* SpeakerActor)
{
	AddSubtitle(Speaker, Text, Seconds, SpeakerActor, false);
}

void UBCUISubsystem::AddSubtitle(const FString& Speaker, const FString& Text, float Seconds, const AActor* Actor, bool bAmbient)
{
	if (Text.IsEmpty())
	{
		return;
	}
	if (Seconds <= 0.f)
	{
		Seconds = 1.2f + 0.055f * Text.Len();
		Seconds *= GetSetting(TEXT("subtitles.time"), 100.f) / 100.f;
	}
	// One line at a time, and the story first.
	if (!bAmbient)
	{
		Subtitles.Reset();
	}
	else
	{
		Subtitles.RemoveAll([Actor](const FBCSubtitleLine& Line) { return Line.bAmbient && Line.Actor.Get() == Actor; });
		int32 Count = 0;
		for (const FBCSubtitleLine& Line : Subtitles)
		{
			Count += Line.bAmbient ? 1 : 0;
		}
		if (Subtitles.ContainsByPredicate([](const FBCSubtitleLine& Other) { return !Other.bAmbient; }))
		{
			// Somebody of the story speaks: what passers-by say is not written.
			return;
		}
		if (Count >= 1)
		{
			Subtitles.RemoveAt(Subtitles.IndexOfByPredicate([](const FBCSubtitleLine& Line) { return Line.bAmbient; }));
		}
	}
	FBCSubtitleLine Line;
	Line.Speaker = Speaker;
	// Always whole, also when the ears ring after a shot: that is heard. A line with gaps looked like a mistake of the game.
	Line.Text = Text;
	Line.Actor = Actor;
	Line.Left = FMath::Clamp(Seconds, 0.5f, 30.f);
	Line.bAmbient = bAmbient;
	if (!bAmbient)
	{
		LastWords = Line;
		LastWordsUntil = FPlatformTime::Seconds() + Line.Left;
	}
	// Overheard lines stand above the story.
	if (bAmbient)
	{
		Subtitles.Insert(MoveTemp(Line), 0);
	}
	else
	{
		Subtitles.Add(MoveTemp(Line));
	}
}

const FBCSubtitleLine* UBCUISubsystem::GetLastWords() const
{
	return FPlatformTime::Seconds() < LastWordsUntil + 6.0 && !LastWords.Text.IsEmpty() ? &LastWords : nullptr;
}

void UBCUISubsystem::ClearSubtitles()
{
	Subtitles.Reset();
}

void UBCUISubsystem::ShowHint(FName Id, const FString& Text, float Seconds, bool bAgain)
{
	if (GetSetting(TEXT("hud.hints"), 1.f) < 0.5f || (!bAgain && UBCUISettings::Get()->WasHintSeen(Id)))
	{
		return;
	}
	if (bAgain)
	{
		PutHint(Id, Text, Seconds);
		return;
	}
	// Advice waits until nobody shoots and nobody speaks. TeachFirstSteps takes it from here.
	if (HintsWaiting.Num() < 4 && !HintsWaiting.ContainsByPredicate([Id](const FHintWaiting& Item) { return Item.Id == Id; }))
	{
		HintsWaiting.Add({ Id, Text, Seconds });
	}
}

void UBCUISubsystem::PutHint(FName Id, const FString& Text, float Seconds)
{
	UBCUISettings::Get()->MarkHintSeen(Id);
	HintId = Id;
	HintText = Text;
	Hud.Hint = FillKeys(Text);
	Hud.HintAge = 0.f;
	Hud.HintLife = FMath::Clamp(Seconds, 1.f, 20.f) * GetSetting(TEXT("subtitles.time"), 100.f) / 100.f;
	PlaySound(TEXT("ui_hover"));
}

FString UBCUISubsystem::FillKeys(const FString& Text) const
{
	FString Result;
	int32 From = 0;
	while (From < Text.Len())
	{
		const int32 Open = Text.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, From);
		const int32 Close = Open == INDEX_NONE ? INDEX_NONE : Text.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open);
		if (Close == INDEX_NONE)
		{
			Result += Text.Mid(From);
			break;
		}
		Result += Text.Mid(From, Open - From) + TEXT("[") + GetKeyLabel(FName(*Text.Mid(Open + 1, Close - Open - 1))) + TEXT("]");
		From = Close + 1;
	}
	return Result;
}

void UBCUISubsystem::SetHudHidden(FName Source, bool bHidden, bool bLetterbox)
{
	if (bHidden)
	{
		Hiders.Add(Source, bLetterbox);
		HiderAge.Add(Source, 0.f);
	}
	else
	{
		Hiders.Remove(Source);
		HiderAge.Remove(Source);
	}
}

void UBCUISubsystem::SetFade(float Target, float Seconds)
{
	FadeTarget = FMath::Clamp(Target, 0.f, 1.f);
	FadeRate = 1.f / FMath::Max(Seconds, 0.001f);
	BlackUnasked = 0.f;
}

void UBCUISubsystem::Point(const FVector& Position)
{
	SetWaypoint(Position);
	bOurFlag = true;
}

void UBCUISubsystem::SetWaypoint(const FVector& Position)
{
	bOurFlag = false;
	if (UBCCrewComponent* Crew = UBCCrewComponent::Get(GetLocalState()))
	{
		Crew->RequestWaypoint(true, Position);
	}
	RouteWait = 0.3f;
}

void UBCUISubsystem::ClearWaypoint()
{
	bOurFlag = false;
	if (UBCCrewComponent* Crew = UBCCrewComponent::Get(GetLocalState()))
	{
		Crew->RequestWaypoint(false, FVector::ZeroVector);
	}
	Hud.Route.Reset();
	RouteWait = 0.3f;
}

bool UBCUISubsystem::GetWaypoint(FVector& OutPosition) const
{
	const UBCCrewComponent* Crew = UBCCrewComponent::Get(GetLocalState());
	return Crew && Crew->GetWaypoint(OutPosition);
}

float UBCUISubsystem::GetSetting(FName Key, float Default) const
{
	return UBCUISettings::Get()->GetValue(Key, Default);
}

void UBCUISubsystem::SettingsChanged()
{
	UBCUISettings::Get()->Apply(GetPlayWorld());
	Hud.Hint = FillKeys(HintText);
	OnSettingsChanged.Broadcast();
}

void UBCUISubsystem::PlaySound(FName Sound) const
{
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(GetPlayWorld()))
	{
		if (Audio->HasSound(Sound))
		{
			Audio->PlayFlat(Sound);
		}
	}
}

FString UBCUISubsystem::GetCastName(FName CastId) const
{
	UBCDataSubsystem* Data = UBCDataSubsystem::Get(GetPlayWorld());
	const TSharedPtr<FJsonObject> Entry = Data && !CastId.IsNone() ? Data->FindEntry(TEXT("cast"), CastId) : nullptr;
	FString Name;
	return Entry.IsValid() && Entry->TryGetStringField(TEXT("name"), Name) ? Name : FString();
}

FString UBCUISubsystem::GetKeyLabel(const FKey& Key)
{
	static const TMap<FKey, FString> Short = {
		{ EKeys::Gamepad_FaceButton_Bottom, TEXT("A") }, { EKeys::Gamepad_FaceButton_Right, TEXT("B") }, { EKeys::Gamepad_FaceButton_Left, TEXT("X") }, { EKeys::Gamepad_FaceButton_Top, TEXT("Y") },
		{ EKeys::Gamepad_LeftShoulder, TEXT("LB") }, { EKeys::Gamepad_RightShoulder, TEXT("RB") }, { EKeys::Gamepad_LeftTrigger, TEXT("LT") }, { EKeys::Gamepad_RightTrigger, TEXT("RT") },
		{ EKeys::Gamepad_LeftTriggerAxis, TEXT("LT") }, { EKeys::Gamepad_RightTriggerAxis, TEXT("RT") }, { EKeys::Gamepad_LeftThumbstick, TEXT("L3") }, { EKeys::Gamepad_RightThumbstick, TEXT("R3") },
		{ EKeys::Gamepad_DPad_Up, TEXT("\u2191") }, { EKeys::Gamepad_DPad_Down, TEXT("\u2193") }, { EKeys::Gamepad_DPad_Left, TEXT("\u2190") }, { EKeys::Gamepad_DPad_Right, TEXT("\u2192") },
		{ EKeys::Gamepad_Special_Right, TEXT("Menu") }, { EKeys::Gamepad_Special_Left, TEXT("View") }, { EKeys::Gamepad_Left2D, TEXT("L") }, { EKeys::Gamepad_LeftX, TEXT("L") }, { EKeys::Gamepad_Right2D, TEXT("R") },
		{ EKeys::LeftMouseButton, TEXT("Left click") }, { EKeys::RightMouseButton, TEXT("Right click") }, { EKeys::MiddleMouseButton, TEXT("Middle click") }, { EKeys::Mouse2D, TEXT("Mouse") },
		{ EKeys::MouseScrollUp, TEXT("Wheel up") }, { EKeys::MouseScrollDown, TEXT("Wheel down") }, { EKeys::Escape, TEXT("Esc") }, { EKeys::SpaceBar, TEXT("Space") },
		{ EKeys::LeftShift, TEXT("Shift") }, { EKeys::LeftControl, TEXT("Ctrl") }, { EKeys::RightShift, TEXT("Right Shift") }, { EKeys::Enter, PLATFORM_MAC ? TEXT("Return") : TEXT("Enter") }, { EKeys::LeftAlt, PLATFORM_MAC ? TEXT("Option") : TEXT("Alt") }, { EKeys::CapsLock, TEXT("Caps Lock") }, { EKeys::Tab, TEXT("Tab") }, { EKeys::BackSpace, PLATFORM_MAC ? TEXT("Delete") : TEXT("Backspace") }, { EKeys::Comma, TEXT(",") }, { EKeys::Period, TEXT("Period") }, { EKeys::PageUp, TEXT("Page up") }, { EKeys::PageDown, TEXT("Page down") },
		{ EKeys::Up, TEXT("\u2191") }, { EKeys::Down, TEXT("\u2193") }, { EKeys::Left, TEXT("\u2190") }, { EKeys::Right, TEXT("\u2192") } };
	if (const FString* Found = Short.Find(Key))
	{
		return *Found;
	}
	return Key.IsValid() ? Key.GetDisplayName(false).ToString() : FString(TEXT("?"));
}

bool UBCUISubsystem::HasKey(FName InputAction) const
{
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(GetPlayWorld());
	return Keys && Keys->GetKey(InputAction, bGamepad).IsValid();
}

FString UBCUISubsystem::GetKeyLabel(FName InputAction) const
{
	const UBCInputSubsystem* Keys = UBCInputSubsystem::Get(GetPlayWorld());
	if (!Keys)
	{
		return TEXT("?");
	}
	if (!bGamepad && Keys->IsOneHand() && GetSetting(TEXT("input.mouse_now"), 0.f) < 0.5f)
	{
		InputAction = InputAction == BCInput::Aim ? FName(TEXT("Aim.Key")) : InputAction;
		if (InputAction == BCInput::Fire && Keys->GetKey(InputAction, false) == EKeys::LeftMouseButton)
		{
			// There is only one, on a trackpad.
			return TEXT("Click");
		}
	}
	if (InputAction == BCInput::Horn && !bGamepad && !Keys->GetKey(InputAction, false).IsValid())
	{
		// Without a key of its own it is a click.
		InputAction = BCInput::Fire;
	}
	FKey Key = Keys->GetKey(InputAction, bGamepad);
	if (!Key.IsValid())
	{
		Key = Keys->GetKey(InputAction, !bGamepad);
	}
	return GetKeyLabel(Key);
}

// ---------------------------------------------------------------- events

void UBCUISubsystem::OnHit(bool bKilled, bool bHead, bool bVehicle)
{
	// Heard at any distance, but not for every bullet of a burst.
	const UBCAudioServiceBase* Known = UBCAudioServiceBase::Get(GetPlayWorld());
	if (UBCAudioServiceBase* Audio = const_cast<UBCAudioServiceBase*>(Known); Audio && (bKilled || bHead || Hud.HitAge > 0.09f))
	{
		Audio->PlayFlat(bVehicle ? FName(TEXT("impact_metal")) : FName(TEXT("impact_flesh")), bKilled ? 0.7f : 0.4f, bKilled ? 0.85f : 1.1f);
	}
	Hud.HitAge = 0.f;
	Hud.bHitKill = bKilled;
	Hud.bHitHead = bHead;
	Hud.bHitCar = bVehicle;
}

void UBCUISubsystem::OnHurt(FVector From, float Amount)
{
	if (Hud.Hurts.Num() >= 6)
	{
		Hud.Hurts.RemoveAt(0);
	}
	FBCHurtMark& Mark = Hud.Hurts.AddDefaulted_GetRef();
	Mark.From = From;
	Mark.Strength = FMath::Clamp(0.75f + Amount / 60.f, 0.75f, 1.f);
	// The same shooter again: one mark that lasts, not six on top of each other.
	Hud.Hurts.RemoveAll([From](const FBCHurtMark& Old) { return Old.Age > 0.f && FVector::DistSquared2D(Old.From, From) < FMath::Square(150.0); });
	SinceBodyChange = 0.f;
	// Whoever fired is red on the small map at once.
	BlipWait = 0.f;
}

void UBCUISubsystem::OnOnlineNotice(const FString& Text, bool bBad)
{
	ShowToast(Text, bBad ? EBCUITone::Bad : EBCUITone::Plain, TEXT("phone"), NAME_None);
}

void UBCUISubsystem::OnPaper(const FBCEvent& Event)
{
	const IBCLifeInterface* Life = IBCLifeInterface::Get(GetPlayWorld());
	if (!Life || !bTitleDone || Curtain > 0.f)
	{
		return;
	}
	TArray<FBCNewsStory> Stories;
	Life->GetNews(NAME_None, 1, Stories);
	if (BCTestMap::IsTownGame(GetPlayWorld()))
	{
		// Nobody has it for nothing: the drugstore sells it.
		ShowHint(TEXT("paper_town"), TEXT("The drugstore sells the newspaper."), 8.f, false);
		return;
	}
	const bool bLine = Stories.Num() > 0 && !Stories[0].Headline.IsEmpty();
	ShowToast(bLine ? TEXT("In the morning paper: \u201c") + Stories[0].Headline + TEXT("\u201d") : FString(TEXT("The morning paper is out.")), EBCUITone::Plain, TEXT("news"), TEXT("paper"));
	ShowHint(TEXT("paper"), TEXT("Read it: {Menu}, then More, then Newspaper."), 8.f, false);
}

void UBCUISubsystem::OnSpeech(const FBCEvent& Event)
{
	// Nor does anybody in the street write over the words of a scene.
	if (!bTitleDone || Curtain > 0.f || Hud.Letterbox > 0.f)
	{
		return;
	}
	const IBCAIPerson* Person = Cast<IBCAIPerson>(Event.Instigator.Get());
	if (!Person)
	{
		return;
	}
	// Said to this player's face: an answer, a clerk, an officer. As large as the story, long enough to read, and also for whoever has switched off what other people say.
	const FVector There = Event.Instigator->GetActorLocation();
	const APlayerController* Mine = GetController();
	// What one has asked for goes before everything else that is said.
	if (Mine && Mine->GetPawn() && Person->GetLastAsker() == Mine->GetPawn())
	{
		AddSubtitle(Person->GetPersonName(), Person->GetLastLine(), FMath::Max(2.8f, 1.6f + 0.065f * Person->GetLastLine().Len()) * GetSetting(TEXT("subtitles.time"), 100.f) / 100.f, Event.Instigator.Get(), false);
		return;
	}
	if (Person->GetLastRank() == EBCVoiceRank::Fear)
	{
		// A cry is heard, and written it would only cover the picture.
		return;
	}
	if (FVector::DistSquared(There, Hud.Place) < FMath::Square(450.0) && FMath::Abs(SideOf(Hud.Place, Hud.ViewYaw, There)) < 50.f
		&& !Subtitles.ContainsByPredicate([&Event](const FBCSubtitleLine& Line) { return !Line.bAmbient && Line.Actor.Get() != Event.Instigator; }))
	{
		AddSubtitle(Person->GetPersonName(), Person->GetLastLine(), FMath::Max(2.8f, 1.6f + 0.065f * Person->GetLastLine().Len()) * GetSetting(TEXT("subtitles.time"), 100.f) / 100.f, Event.Instigator.Get(), false);
		return;
	}
	if (Person->GetLastRank() == EBCVoiceRank::Direct && GetSetting(TEXT("subtitles.ambient"), 1.f) > 0.5f && FVector::DistSquared(Event.Instigator->GetActorLocation(), Hud.Place) < FMath::Square(OverheardRange))
	{
		AddSubtitle(Person->GetPersonName(), Person->GetLastLine(), 0.f, Event.Instigator.Get(), true);
	}
}

void UBCUISubsystem::OnMoney(const FBCEvent& Event)
{
	if (Event.Instigator && Event.Instigator.Get() == GetLocalState())
	{
		// Several payments in a row are shown as one sum.
		Hud.MoneyChange = (Hud.MoneyShown > 1.f ? Hud.MoneyChange : 0) + static_cast<int64>(FMath::RoundToDouble(Event.Amount));
		Hud.MoneyShown = 3.f;
	}
}

float UBCUISubsystem::GetDeafness() const
{
	const IBCHearingInterface* Hearing = IBCHearingInterface::Get(GetPlayWorld());
	const IBCPlayerInterface* Me = Hearing ? Cast<IBCPlayerInterface>(GetController()) : nullptr;
	return Me ? Hearing->GetDeafness(Me->GetPlayerCharacter()) * FMath::Clamp(GetSetting(TEXT("access.deafness"), 100.f) * 0.01f, 0.f, 1.f) : 0.f;
}

void UBCUISubsystem::OnLoudNoise(const FBCEvent& Event)
{
	if (GetDeafness() > 0.75f)
	{
		return;
	}
	const double Distance = FVector::Dist(Event.Position, Hud.Place);
	const bool bShot = Event.Id.GetTagName().ToString().EndsWith(TEXT("Shot"));
	if (GetSetting(TEXT("access.sound_signs"), 0.f) < 0.5f || Distance < 250.0 || Distance > (bShot ? 15000.0 : 40000.0))
	{
		return;
	}
	// One sign for each direction
	const float Side = SideOf(Hud.Place, Hud.ViewYaw, Event.Position);
	for (FBCSoundSign& Sign : Hud.Sounds)
	{
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(SideOf(Hud.Place, Hud.ViewYaw, Sign.From), Side)) < 18.f)
		{
			Sign.Age = 0.f;
			return;
		}
	}
	FBCSoundSign& Sign = Hud.Sounds.AddDefaulted_GetRef();
	Sign.From = Event.Position;
	Sign.Icon = bShot ? TEXT("i_gun") : TEXT("i_danger");
}

void UBCUISubsystem::BindCombat(APawn* Person)
{
	IBCCombatantInterface* New = IBCCombatantInterface::Get(Person);
	UActorComponent* Component = Cast<UActorComponent>(New);
	if (Component == CombatSource.Get() && Component)
	{
		return;
	}
	if (IBCCombatantInterface* Old = Cast<IBCCombatantInterface>(CombatSource.Get()))
	{
		Old->OnHitConfirmed().Remove(HitHandle);
		Old->OnHurt().Remove(HurtHandle);
	}
	CombatSource = Component;
	if (New)
	{
		HitHandle = New->OnHitConfirmed().AddUObject(this, &UBCUISubsystem::OnHit);
		HurtHandle = New->OnHurt().AddUObject(this, &UBCUISubsystem::OnHurt);
	}
}

// ---------------------------------------------------------------- every frame

void UBCUISubsystem::Gather(float DeltaTime)
{
	APlayerController* Controller = GetController();
	UWorld* World = GetPlayWorld();
	APawn* Person = GetPerson();
	Hud.bPlaying = Person != nullptr && bTitleDone;
	Hud.Time = static_cast<float>(FMath::Fmod(FPlatformTime::Seconds(), 1000.0));

	bool bLetterbox = false;
	for (const TPair<FName, bool>& Hider : Hiders)
	{
		bLetterbox |= Hider.Value;
	}
	Hud.bHidden = !Hiders.IsEmpty() || bPhoto || (!Pages.IsEmpty() && GetPage() != EBCUIPage::Choice);
	Hud.Letterbox = FMath::FInterpConstantTo(Hud.Letterbox, bLetterbox ? 1.f : 0.f, DeltaTime, 2.5f);
	Hud.Fade = FMath::FInterpConstantTo(Hud.Fade, FadeTarget, DeltaTime, FadeRate);

	FVector ViewPlace;
	FRotator View;
	Controller->GetPlayerViewPoint(ViewPlace, View);
	Hud.ViewYaw = static_cast<float>(View.Yaw);
	Hud.VerticalFov = 50.f;
	if (Controller->PlayerCameraManager)
	{
		// The camera's angle is horizontal
		const FVector2D Screen = UWidgetLayoutLibrary::GetViewportSize(Controller);
		const double Half = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Controller->PlayerCameraManager->GetFOVAngle(), 5.f, 170.f) * 0.5));
		if (Screen.X > 1.0)
		{
			Hud.VerticalFov = static_cast<float>(FMath::RadiansToDegrees(2.0 * FMath::Atan(Half * Screen.Y / Screen.X)));
		}
	}

	BindCombat(Person);
	if (!Person)
	{
		Hud.Arriving = 0.f;
	}
	if (Person)
	{
		Hud.Place = Person->GetActorLocation();
		if (const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person))
		{
			Hud.Stamina = Body->GetStaminaFraction();
			Hud.Breath = Body->GetBreathFraction();
			Hud.Arriving = Body->IsHeldForGround() ? Hud.Arriving + DeltaTime : 0.f;
			HeldAgo = Body->IsHeldForGround() ? 0.f : HeldAgo + DeltaTime;
			Hud.BleedOut = Body->GetBleedOutFraction();
			Hud.Revive = Body->GetReviveFraction();
			AActor* Seat = Body->GetSeat().Vehicle;
			const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Seat);
			Hud.bInCar = Car != nullptr;
			Hud.bDriving = Car && Car->GetOccupant(0) == Person;
			if (Car)
			{
				Hud.Car = FBCVehicleReadout();
				Car->GetReadout(Hud.Car);
				Hud.Place = Seat->GetActorLocation();
				const UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(World);
				Hud.Station = Audio ? Audio->GetStationName(Seat) : FString();
			}
		}
		if (const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
		{
			const float Health = Combatant->GetMaxHealth() > 0.f ? Combatant->GetHealth() / Combatant->GetMaxHealth() : 1.f;
			if (!FMath::IsNearlyEqual(Health, Hud.Health, 0.002f))
			{
				SinceBodyChange = 0.f;
			}
			Hud.Health = FMath::Clamp(Health, 0.f, 1.f);
			Hud.Condition = Combatant->GetCondition();
			Hud.bBeingHeld = Combatant->IsBeingHeld();
			const bool bWasAway = Hud.bHolstered;
			Hud.Weapon = Combatant->GetEquipped();
			Hud.bHolstered = Combatant->IsHolstered();
			Hud.WeaponNamed = !Hud.bHolstered && (bWasAway || Hud.Weapon != LastWeapon) ? 2.f : FMath::Max(0.f, Hud.WeaponNamed - DeltaTime);
			Hud.bAiming = Combatant->IsAimingWeapon();
			Hud.bReloading = Combatant->IsReloading();
			Hud.Clip = Combatant->GetClip();
			Hud.Reserve = Combatant->GetReserve();
			Hud.Spread = Combatant->GetSpreadDegrees();
			Hud.Suppression = Combatant->GetSuppression();
			if (Hud.Weapon != LastWeapon || Hud.Clip != LastClip)
			{
				LastWeapon = Hud.Weapon;
				LastClip = Hud.Clip;
				SinceWeaponChange = 0.f;
			}
		}
	}

	Hud.Sight = EBCSight::Nothing;
	if (const IBCCombatantInterface* Mine = Hud.bHolstered ? nullptr : IBCCombatantInterface::Get(Person))
	{
		// Combat knows it as the bullet flies. A line from the camera needs a physics asset and does not see passers-by who are only figures.
		Hud.Sight = Mine->GetSight();
	}

	const APlayerState* State = GetLocalState();
	if (const IBCLawInterface* Law = IBCLawInterface::Get(World))
	{
		const bool bStars = Hud.Heat >= 1.f;
		Hud.Heat = State ? Law->GetHeat(State) : 0.f;
		Hud.Hunter = Law->GetHunterStage();
		Hud.Custody = State ? Law->GetCustody(State) : EBCCustody::Free;
		if (UBCAudioServiceBase* Ears = Hud.bPlaying && bStars != (Hud.Heat >= 1.f) ? UBCAudioServiceBase::Get(World) : nullptr)
		{
			// One sound when they come after you, another when you have got away.
			if (!bStars)
			{
				Ears->PlaySting(TEXT("star"));
			}
			else if (Hud.Custody == EBCCustody::Free && Hud.Condition == EBCCondition::Able)
			{
				Ears->PlaySting(TEXT("evaded"));
			}
		}
		Hud.bWanted = Law->IsWanted(Person);
	}
	Hud.JailLeft = 0.f;
	Hud.JailFine = 0;
	if (const IBCLawPlayerInterface* Papers = State && Hud.Custody == EBCCustody::Jailed ? IBCLawPlayerInterface::Get(State) : nullptr)
	{
		const AGameStateBase* Game = World->GetGameState();
		Hud.JailLeft = Game ? FMath::Max(0.f, Papers->GetJail().ReleaseTime - static_cast<float>(Game->GetServerWorldTimeSeconds())) : 0.f;
		Hud.JailFine = Papers->GetJail().Fine;
	}
	Hud.Hunt = 0;
	Hud.HuntOver = 0.f;
	Hud.bCarKnown = false;
	if (const IBCLawPlayerInterface* File = State && Hud.Custody == EBCCustody::Free ? IBCLawPlayerInterface::Get(State) : nullptr; File && File->GetStars() >= 1.f)
	{
		const FBCLawZone& Zone = File->GetZone();
		Hud.Hunt = File->IsSeen() || Zone.Radius5 == 0 ? 1 : Zone.bInside ? 2 : 3;
		Hud.HuntOver = Hud.Hunt > 1 ? Zone.Progress / 100.f : 0.f;
		Hud.bCarKnown = Hud.bInCar && File->GetBulletin().Cars.ContainsByPredicate([this](const FBCLawLook& Look) { return !Look.Plate.IsNone() && Look.Plate.ToString() == Hud.Car.Plate; });
	}
	if (const ABCPlayerState* Player = Cast<ABCPlayerState>(State))
	{
		Hud.Money = Player->Money;
	}

	SinceBodyChange += DeltaTime;
	SinceWeaponChange += DeltaTime;
	const bool bCalm = GetSetting(TEXT("hud.quiet"), 0.f) > 0.5f;
	const bool bBody = !bCalm || SinceBodyChange < 5.f || Hud.Health < 0.6f || Hud.Stamina < 0.97f || Hud.Breath < 0.99f || !Hud.bHolstered;
	const bool bWeapon = !bCalm || SinceWeaponChange < 3.f || !Hud.bHolstered;
	Hud.HealthShown = FMath::FInterpConstantTo(Hud.HealthShown, bBody ? 1.f : 0.f, DeltaTime, 4.f);
	Hud.WeaponShown = FMath::FInterpConstantTo(Hud.WeaponShown, bWeapon ? 1.f : 0.f, DeltaTime, 4.f);
	if (PingSince > 0.0 && FPlatformTime::Seconds() - PingSince > 0.25)
	{
		PingSince = 0.0;
		if (!Hud.bWheel && CanUseGameKeys() && Hud.Condition == EBCCondition::Able)
		{
			OpenCalls();
		}
	}
	if (Hud.bWheel)
	{
		Hud.MoneyShown = FMath::Max(Hud.MoneyShown, 1.f);
		if (Hud.Condition != EBCCondition::Able)
		{
			CloseWheel(false);
		}
	}

	// Smooth between two answers of the modules
	for (int32 Index = 0; Index < Hud.Markers.Num() && Index < MarkerActors.Num(); ++Index)
	{
		if (const AActor* Actor = MarkerActors[Index].Get())
		{
			Hud.Markers[Index].Position = Actor->GetActorLocation();
		}
	}
	ChooseGoal();

	GatherCrew();
	GatherPrompt();
	GatherSigns();
	GatherBlips(DeltaTime);
	GatherShops(DeltaTime);
	GatherRing();
	GatherStrip();
	const UBCOnlineServiceBase* Keeper = GetOnline();
	Hud.Saving = Keeper ? Keeper->GetSavingShown() : 0.f;
	ShareScreen(DeltaTime);
	RouteWait -= DeltaTime;
	if (FVector::Dist2D(Hud.Place, RouteFrom) > 1500.0 || FVector::Dist2D(Hud.Way3, RouteTo) > 300.0)
	{
		// After a jump, or with another goal, the old line would lead from where one was.
		RouteWait = 0.f;
	}
	if (RouteWait <= 0.f)
	{
		RouteWait = 1.f;
		RouteFrom = Hud.Place;
		RouteTo = Hud.Way3;
		GatherRoute();
	}
	UpdatePlaceName(DeltaTime);
}

void UBCUISubsystem::GatherCrew()
{
	UWorld* World = GetPlayWorld();
	const AGameStateBase* State = World->GetGameState();
	const APlayerState* Me = GetLocalState();
	Hud.Crew.Reset();
	Hud.Pings.Reset();
	if (!State)
	{
		return;
	}
	const float ServerNow = static_cast<float>(State->GetServerWorldTimeSeconds());

	TArray<FBCCrewMember> Members;
	if (const UBCOnlineServiceBase* Online = GetOnline())
	{
		Online->GetCrew(Members);
	}
	// Without the online module, or in its first moments, the player states say enough.
	for (const APlayerState* Player : State->PlayerArray)
	{
		if (Player && !Player->IsInactive() && !Members.ContainsByPredicate([Player](const FBCCrewMember& Member) { return Member.PlayerId == Player->GetPlayerId(); }))
		{
			FBCCrewMember& Member = Members.AddDefaulted_GetRef();
			Member.PlayerId = Player->GetPlayerId();
			Member.PlayerState = const_cast<APlayerState*>(Player);
			Member.Name = Player->GetPlayerName();
			if (const ABCPlayerState* Ours = Cast<ABCPlayerState>(Player))
			{
				Member.CastId = Ours->CastId;
			}
		}
	}

	const IBCLawInterface* Law = IBCLawInterface::Get(World);
	const float DeltaTime = static_cast<float>(FMath::Min(FApp::GetDeltaTime(), 0.1));
	for (const FBCCrewMember& Member : Members)
	{
		FBCCrewView& One = Hud.Crew.AddDefaulted_GetRef();
		One.PlayerId = Member.PlayerId;
		One.Name = Member.Name;
		One.CastId = Member.CastId;
		One.bHost = Member.bHost;
		One.bAway = Member.bAway;
		One.AwayLeft = FMath::Max(0.f, Member.AwayUntil - ServerNow);
		One.bWeakLine = Member.bWeakLine;
		One.bTalking = Member.bTalking;
		if (const FVector* Known = SmoothPlaces.Find(Member.PlayerId))
		{
			One.bHasPlace = true;
			One.Place = *Known;
		}
		APlayerState* Player = Member.PlayerState;
		if (!IsValid(Player))
		{
			continue;
		}
		One.Player = Player;
		One.bLocal = Player == Me;
		One.Ping = FMath::RoundToInt32(Player->GetPingInMilliseconds());
		if (const ABCPlayerState* Ours = Cast<ABCPlayerState>(Player))
		{
			One.Money = Ours->Money;
			One.CastId = Ours->CastId.IsNone() ? One.CastId : Ours->CastId;
		}
		if (Law)
		{
			One.Heat = Law->GetHeat(Player);
			One.Custody = Law->GetCustody(Player);
		}

		APawn* Person = One.bLocal ? GetPerson() : nullptr;
		const UBCCrewComponent* Crew = UBCCrewComponent::Get(Player);
		if (Crew)
		{
			One.Slot = Crew->GetSlot();
			One.bWaypoint = Crew->GetWaypoint(One.Waypoint);
			Person = Person ? Person : Crew->GetPerson();
			if (Crew->HasPlace())
			{
				One.bHasPlace = true;
				One.Place = Crew->GetPlace();
				One.Yaw = Crew->GetPlaceYaw();
			}
			const FBCPingRep& Pointed = Crew->GetPing();
			const float Age = ServerNow - Pointed.Time;
			if (Pointed.Time > 0.f && Age < PingLife)
			{
				FBCPingView& Mark = Hud.Pings.AddDefaulted_GetRef();
				Mark.Position = Pointed.Position;
				Mark.Kind = Pointed.Kind;
				Mark.Slot = One.Slot;
				Mark.Age = FMath::Max(0.f, Age);
				float& Seen = PingsSeen.FindOrAdd(Member.PlayerId);
				if (Seen != Pointed.Time)
				{
					Seen = Pointed.Time;
					PlaySound(TEXT("ui_hover"));
				}
			}
			const FBCShoutRep& Shouted = Crew->GetShout();
			float& Heard = ShoutsSeen.FindOrAdd(Member.PlayerId);
			if (Shouted.Time > 0.f && ServerNow - Shouted.Time < 4.f && UBCCrewComponent::Lines().IsValidIndex(Shouted.Line))
			{
				One.Said = UBCCrewComponent::Lines()[Shouted.Line];
			}
			if (Shouted.Time > 0.f && Heard != Shouted.Time)
			{
				Heard = Shouted.Time;
				if (ServerNow - Shouted.Time < 6.f && UBCCrewComponent::Lines().IsValidIndex(Shouted.Line))
				{
					ShowToast(One.Name + TEXT(": ") + UBCCrewComponent::Lines()[Shouted.Line], EBCUITone::Plain, TEXT("phone"), FName(TEXT("shout"), Member.PlayerId));
				}
			}
		}
		if (IsValid(Person))
		{
			// The body is smoother than the twice-a-second place, unless it was left behind: somebody in a car too far away to exist here.
			const FVector Body = Person->GetActorLocation();
			if (One.bLocal || !One.bHasPlace || FVector::DistSquared2D(Body, One.Place) < FMath::Square(4500.0))
			{
				One.bHasPlace = true;
				One.Place = One.bLocal ? Hud.Place : Body;
				One.Yaw = static_cast<float>(Person->GetActorRotation().Yaw);
			}
			if (const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
			{
				One.Health = Combatant->GetMaxHealth() > 0.f ? FMath::Clamp(Combatant->GetHealth() / Combatant->GetMaxHealth(), 0.f, 1.f) : 1.f;
				One.Condition = Combatant->GetCondition();
			}
			if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
			{
				One.BleedOut = Character->GetBleedOutFraction();
				One.Revive = Character->GetReviveFraction();
				One.bInCar = Character->GetSeat().Vehicle != nullptr;
			}
		}
		if (One.bHasPlace)
		{
			FVector& Smooth = SmoothPlaces.FindOrAdd(Member.PlayerId, One.Place);
			Smooth = One.bLocal || FVector::DistSquared(Smooth, One.Place) > FMath::Square(8000.0) ? One.Place : FMath::VInterpTo(Smooth, One.Place, DeltaTime, 8.f);
			One.Place = Smooth;
		}
	}
	Hud.Crew.Sort([](const FBCCrewView& A, const FBCCrewView& B) { return A.Slot != B.Slot ? A.Slot < B.Slot : A.PlayerId < B.PlayerId; });
}

void UBCUISubsystem::GatherPrompt()
{
	Hud.Prompts.Reset();
	Hud.PromptName.Reset();
	Hud.bPromptAt = false;
	Hud.bPromptBody = false;
	Hud.Below.Reset();
	Hud.Dots.Reset();
	APlayerController* Controller = GetController();

	if (!PromptSource.IsValid())
	{
		if (IBCPromptInterface* Found = BCInteract::Find<IBCPromptInterface>(Controller))
		{
			// Its notices arrive as toasts already.
			PromptSource = Cast<UObject>(Found);
		}
	}
	if (const IBCPromptInterface* Source = Cast<IBCPromptInterface>(PromptSource.Get()))
	{
		TArray<AActor*> Carried;
		Source->GetCarried(Carried);
		Hud.Bags = Carried.Num();

		const FBCPromptView& Seen = Source->GetPrompt();
		if (Seen.bListOpen)
		{
			// The list is a page of its own.
			return;
		}
		const auto Place = [Controller](const FVector& World, FVector2f& OutScreen)
		{
			FVector2D Spot;
			const bool bThere = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Controller, World, Spot, false);
			OutScreen = BCStyle::V2(Spot);
			return bThere;
		};
		if (const APawn* Self = Controller && !Hud.bInCar ? Controller->GetPawn() : nullptr; Self && Controller->PlayerCameraManager)
		{
			const FVector Eye = Controller->PlayerCameraManager->GetCameraLocation();
			const FVector Middle = Self->GetActorLocation();
			// From closer than that it is the first person, or their body is left out of the picture.
			if (FVector::DistSquared2D(Eye, Middle) > FMath::Square(85.0))
			{
				const FVector Wide = FRotationMatrix(Controller->PlayerCameraManager->GetCameraRotation()).GetUnitAxis(EAxis::Y) * 32.0;
				const FVector Half(0.0, 0.0, Self->GetSimpleCollisionHalfHeight());
				FVector2f Top, Foot, Left, Right;
				// All four, or a body half out of the picture has no edges.
				const bool bTop = Place(Middle + Half, Top);
				const bool bLeft = Place(Middle - Wide, Left);
				const bool bRight = Place(Middle + Wide, Right);
				Hud.bPromptBody = bTop && bLeft && bRight;
				Hud.BodyTop = Top.Y;
				Hud.BodyFoot = Place(Middle - Half, Foot) ? Foot.Y : UE_BIG_NUMBER;
				Hud.BodyLeft = FMath::Min(Left.X, Right.X);
				Hud.BodyRight = FMath::Max(Left.X, Right.X);
			}
		}
		const auto Beside = [this, Controller](const FVector& Thing)
		{
			const APawn* Self = Controller ? Controller->GetPawn() : nullptr;
			if (!Hud.bPromptBody || !Self)
			{
				return;
			}
			// What lies nearer than the body is not behind it.
			const FVector Eye = Controller->PlayerCameraManager->GetCameraLocation();
			const FVector Look = Controller->PlayerCameraManager->GetCameraRotation().Vector();
			Hud.bPromptBody = FVector::DotProduct(Thing - Eye, Look) > FVector::DotProduct(Self->GetActorLocation() - Eye, Look) - 20.0;
			// The side on which the thing lies. In the middle it stays where it was, or it would jump to and fro.
			const float Off = Hud.PromptScreen.X - (Hud.BodyLeft + Hud.BodyRight) * 0.5f;
			if (FMath::Abs(Off) > (Hud.BodyRight - Hud.BodyLeft) * 0.15f)
			{
				Hud.PromptSide = Off > 0.f ? 1.f : -1.f;
			}
		};
		// A button for what the hands reach, or nothing (docs/unreal/HUD.md).
		const bool bNothing = !Seen.Target.IsValidTarget() || Seen.Options.IsEmpty();
		if (bNothing)
		{
			Hud.Prompts.Append(SourcePrompts);
		}
		else
		{
			const int32 Now = Seen.Options.IsValidIndex(Seen.Holding) ? Seen.Holding : 0;
			const FBCPromptThing& Thing = Seen.Things[Now];
			const FBCInteractOption& Option = Seen.Options[Now];
			Hud.PromptName = Thing.Name.ToString();
			FVector2D Screen;
			Hud.bPromptAt = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Controller, Thing.Location, Screen, false);
			Hud.PromptScreen = BCStyle::V2(Screen);
			Beside(Thing.Location);
			FBCUIPrompt& Prompt = Hud.Prompts.AddDefaulted_GetRef();
			Prompt.Text = Option.Label.ToString();
			Prompt.Detail = Option.Refusal.ToString();
			Prompt.bEnabled = Option.Refusal.IsEmpty();
			Prompt.bCrime = Option.bCrime;
			Prompt.Progress = Seen.Holding != INDEX_NONE ? Seen.Progress : -1.f;
			if (Seen.Holding == INDEX_NONE && Prompt.bEnabled)
			{
				if (Seen.bSecondKey)
				{
					FBCUIPrompt& Second = Hud.Below.AddDefaulted_GetRef();
					Second.InputAction = BCInput::EnterVehicle;
					Second.Text = Seen.GetWords(1);
					Second.bCrime = Seen.Options[1].bCrime;
				}
				if (const int32 Rest = Seen.GetRest(); Rest > 0)
				{
					FBCUIPrompt& Held = Hud.Below.AddDefaulted_GetRef();
					Held.bHold = true;
					Held.Text = Rest == 1 ? Seen.GetWords(Seen.Options.Num() - 1) : FString(TEXT("More"));
					Held.bCrime = Rest == 1 && Seen.Options.Last().bCrime;
				}
			}
		}
	}
	Hud.Prompts.Append(ProviderPrompts);
	// Never two buttons for one key. A tap and a hold of the same thing become one, with the other in the line below.
	for (int32 Index = Hud.Prompts.Num() - 1; Index > 0; --Index)
	{
		const FBCUIPrompt Later = Hud.Prompts[Index];
		const int32 Same = Hud.Prompts.IndexOfByPredicate([&Later](const FBCUIPrompt& One) { return One.InputAction == Later.InputAction; });
		if (Same >= Index)
		{
			continue;
		}
		FBCUIPrompt& Keep = Hud.Prompts[Same];
		if (Later.Progress >= 0.f)
		{
			// The second way is being held right now: that is what the button shows.
			Keep = Later;
		}
		else if (Keep.Detail.IsEmpty() && Keep.Progress < 0.f && Keep.bHold != Later.bHold && Later.bEnabled)
		{
			Keep.Detail = (Later.bHold ? TEXT("Hold: ") : TEXT("Tap: ")) + Later.Text + (Later.bCrime ? TEXT(" (crime)") : TEXT(""));
		}
		Hud.Prompts.RemoveAt(Index);
	}
}

void UBCUISubsystem::AddSign(const FVector& World, FName Icon, const FString& Text, const FString& Sub, const FLinearColor& Colour, bool bEdge, float Alpha, float Bar, int32 Goal)
{
	const APlayerController* Controller = GetController();
	const FVector2f Screen = BCStyle::V2(UWidgetLayoutLibrary::GetViewportSize(GetController())) / FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(GetController()));
	constexpr float Border = 70.f;

	FBCWorldSign Sign;
	Sign.Icon = Icon;
	Sign.Text = Text;
	Sign.Sub = Sub;
	Sign.Colour = Colour;
	Sign.Alpha = Alpha;
	Sign.Bar = Bar;
	Sign.Goal = Goal;
	// Not under the instruments: the strip and the task at the top, the small map, the gun and the dials of the car.
	const auto KeepClear = [&Screen, this](FVector2f& At)
	{
		At.Y = FMath::Max(At.Y, At.X < Screen.X / 3.f || At.X > Screen.X * 2.f / 3.f ? 225.f : 125.f);
		At.Y = FMath::Min(At.Y, Screen.Y - (At.X < 350.f ? 380.f : At.X < Screen.X - 340.f ? 170.f : Hud.bInCar ? 400.f : 240.f));
	};

	FVector ViewPlace;
	FRotator View;
	Controller->GetPlayerViewPoint(ViewPlace, View);
	const FVector Local = View.UnrotateVector(World - ViewPlace);
	FVector2D Spot;
	if (Local.X > 10.0 && UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetController(), World, Spot, false))
	{
		Sign.Screen = BCStyle::V2(Spot);
		if (Sign.Screen.X > Border && Sign.Screen.Y > Border && Sign.Screen.X < Screen.X - Border && Sign.Screen.Y < Screen.Y - Border)
		{
			if (bEdge)
			{
				KeepClear(Sign.Screen);
			}
			Hud.Signs.Add(Sign);
			return;
		}
	}
	if (!bEdge)
	{
		return;
	}
	// On an oval just inside the screen, on the side one has to turn to
	FVector2f Way(static_cast<float>(Local.Y), static_cast<float>(-Local.Z));
	if (Local.X < 0.0)
	{
		Way.Y = FMath::Max(Way.Y, 0.f) + static_cast<float>(-Local.X) * 0.35f;
	}
	Way = Way.GetSafeNormal();
	if (Way.IsNearlyZero())
	{
		Way = FVector2f(0.f, 1.f);
	}
	Sign.bEdge = true;
	Sign.Angle = FMath::RadiansToDegrees(FMath::Atan2(Way.X, -Way.Y));
	Sign.Screen = Screen * 0.5f + FVector2f(Way.X * (Screen.X * 0.5f - Border - 30.f), Way.Y * (Screen.Y * 0.5f - Border - 30.f));
	KeepClear(Sign.Screen);
	Hud.Signs.Add(Sign);
}

namespace
{
	/** Somebody or something that the running job wants stopped. */
	bool IsFoe(const FBCUIMarker& Marker)
	{
		return Marker.Kind == TEXT("danger") && Marker.Id.ToString().StartsWith(TEXT("run"));
	}
}

void UBCUISubsystem::GatherSigns()
{
	Hud.Signs.Reset();
	if (!Hud.bPlaying || Hud.bHidden)
	{
		return;
	}
	for (const FBCCrewView& Member : Hud.Crew)
	{
		if (Member.bLocal || !Member.bHasPlace || GetSetting(TEXT("hud.names"), 2.f) < 0.5f)
		{
			continue;
		}
		// The name over the head, and an arrow at the edge.
		const bool bDown = Member.Condition == EBCCondition::Down;
		AddSign(Member.Place + FVector(0.0, 0.0, Member.bInCar ? 150.0 : 115.0), bDown ? FName(TEXT("i_down")) : NAME_None, Member.Name, FString(), BCStyle::FriendBlue, true, (Hud.bAiming ? 0.35f : 1.f) * (Member.bAway ? 0.5f : 1.f), -1.f);
	}
	const double Clock = GetPlayWorld()->GetTimeSeconds();
	HelpMarks.RemoveAll([Clock](const FHelpMark& Mark) { return Clock > Mark.Until; });
	for (const FHelpMark& Mark : HelpMarks)
	{
		const FVector Where = Mark.Actor.IsValid() ? Mark.Actor->GetActorLocation() : Mark.Position;
		AddSign(Where + FVector(0.0, 0.0, 70.0), Mark.Icon, FString(), FString(), BCStyle::EnemyRed, true, FMath::Clamp(static_cast<float>(Mark.Until - Clock), 0.f, 1.f), -1.f);
	}
	static const FName PingIcons[] = { TEXT("i_ping"), TEXT("i_danger"), TEXT("i_loot"), TEXT("i_car") };
	for (const FBCPingView& Mark : Hud.Pings)
	{
		// What a friend points at.
		AddSign(Mark.Position + FVector(0.0, 0.0, 40.0), PingIcons[FMath::Clamp(static_cast<int32>(Mark.Kind), 0, 3)], FString(), FString(), BCStyle::FriendBlue, true, FMath::Clamp((PingLife - Mark.Age) / 1.5f, 0.f, 1.f), -1.f);
	}
	for (const FBCUIMarker& Marker : Hud.Markers)
	{
		if (IsFoe(Marker))
		{
			// Those whom the job wants stopped: each has a red mark until they are out.
			AddSign(Marker.Position + FVector(0.0, 0.0, 130.0), TEXT("i_way"), FString(), FString(), BCStyle::EnemyRed, true, Hud.bAiming ? 0.6f : 1.f, -1.f);
		}
	}
	if (Hud.bWay)
	{
		// One mark, over the place, from any distance and through all houses.
		const double Distance = FVector::Dist(Hud.Way3, Hud.Place);
		AddSign(Hud.Way3 + FVector(0.0, 0.0, 150.0), TEXT("i_way"), FString(), Distance > 400.0 ? BCStyle::Distance(Distance) : FString(), FLinearColor::White, true, Hud.bAiming ? 0.6f : 1.f, -1.f, 0);
	}
}

void UBCUISubsystem::ChooseGoal()
{
	Hud.GoalOf = INDEX_NONE;
	double Best = 0.0;
	for (int32 Index = 0; Index < Hud.Markers.Num(); ++Index)
	{
		const FBCUIMarker& Marker = Hud.Markers[Index];
		if (Marker.Kind == TEXT("danger") || Marker.Kind == TEXT("police") || !Marker.Id.ToString().StartsWith(TEXT("run")))
		{
			continue;
		}
		// The nearest. The one that was shown stays unless another is clearly nearer, or it would jump to and fro. What is done only "if there is time" comes last.
		const double Away = FVector::Dist(Marker.Position, Hud.Place) * (Marker.Id == GoalId ? 0.75 : 1.0) + (Marker.bEdge ? 0.0 : 1.0e7);
		if (Hud.GoalOf == INDEX_NONE || Away < Best)
		{
			Hud.GoalOf = Index;
			Best = Away;
		}
	}
	GoalId = Hud.GoalOf != INDEX_NONE ? Hud.Markers[Hud.GoalOf].Id : FName();
	Hud.JobOf = INDEX_NONE;
	for (int32 Index = 0; Index < Hud.Markers.Num() && !Hud.bObjective; ++Index)
	{
		const FBCUIMarker& Marker = Hud.Markers[Index];
		if (Marker.Card.Title.IsEmpty())
		{
			continue;
		}
		// The one that was chosen has an edge.
		const double Away = FVector::Dist2D(Marker.Position, Hud.Place) * (Marker.Id == JobId ? 0.75 : 1.0) + (Marker.bEdge ? 0.0 : 1.0e7);
		if (Hud.JobOf == INDEX_NONE || Away < Best)
		{
			Hud.JobOf = Index;
			Best = Away;
		}
	}
	JobId = Hud.JobOf != INDEX_NONE ? Hud.Markers[Hud.JobOf].Id : FName();

	const FBCCrewView* Guide = nullptr;
	Hud.bWay = true;
	if (Hud.Hunt > 0 && Hud.GoalOf == INDEX_NONE)
	{
		// First one gets away. There is no place for that.
		Hud.bWay = false;
	}
	else if (Hud.GoalOf != INDEX_NONE)
	{
		Hud.Way3 = Hud.Markers[Hud.GoalOf].Position;
	}
	else if (GetWaypoint(Hud.Way3))
	{
		// The map does not know heights.
		Hud.Way3.Z = Hud.Place.Z + 60.0;
	}
	else if ((Guide = FindGuide()) != nullptr)
	{
		Hud.Way3 = Guide->Waypoint;
		Hud.Way3.Z = Hud.Place.Z + 60.0;
	}
	else if (Hud.JobOf != INDEX_NONE)
	{
		Hud.Way3 = Hud.Markers[Hud.JobOf].Position;
	}
	else
	{
		Hud.bWay = false;
	}
}

void UBCUISubsystem::GatherStrip()
{
	Hud.Strip.Reset();
	if (!Hud.bPlaying || Hud.bHidden)
	{
		return;
	}
	const auto Add = [this](const FVector& To, FName Icon, const FLinearColor& Colour, float Size, bool bGoal)
	{
		const FVector D = To - Hud.Place;
		FBCStripMark& Mark = Hud.Strip.AddDefaulted_GetRef();
		Mark.Side = FMath::FindDeltaAngleDegrees(Hud.ViewYaw, static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X))));
		Mark.Icon = Icon;
		Mark.Colour = Colour;
		Mark.Size = Size;
		Mark.bGoal = bGoal;
	};
	for (const FBCBlip& Blip : Hud.Blips)
	{
		if (Blip.Actor.IsValid() && Blip.Kind == FBCBlip::EKind::Police)
		{
			Add(Blip.Actor->GetActorLocation(), TEXT("i_police"), BCStyle::PoliceBlink(true), 24.f, false);
		}
	}
	for (const FBCUIMarker& Marker : Hud.Markers)
	{
		if (IsFoe(Marker))
		{
			Add(Marker.Position, TEXT("i_goal"), BCStyle::EnemyRed, 22.f, false);
		}
	}
	if (Hud.bWay)
	{
		Add(Hud.Way3, TEXT("i_goal"), FLinearColor::White, 28.f, true);
	}
}

const FBCCrewView* UBCUISubsystem::FindGuide() const
{
	if (!Hud.bDriving)
	{
		return nullptr;
	}
	return Hud.Crew.FindByPredicate([this](const FBCCrewView& Member)
	{
		return !Member.bLocal && Member.bInCar && Member.bWaypoint && Member.bHasPlace && FVector::Dist(Member.Place, Hud.Place) < 400.0 && FVector::Dist2D(Member.Waypoint, Hud.Place) > 2500.0;
	});
}

void UBCUISubsystem::GatherBlips(float DeltaTime)
{
	BlipWait -= DeltaTime;
	if (BlipWait > 0.f)
	{
		return;
	}
	BlipWait = 0.25f;
	Hud.Blips.Reset();
	const APawn* Me = GetPerson();
	if (!Me || !Hud.bPlaying)
	{
		return;
	}
	const auto Add = [this](const AActor* Who, FBCBlip::EKind Kind)
	{
		FBCBlip& Blip = Hud.Blips.AddDefaulted_GetRef();
		Blip.Actor = Who;
		Blip.Kind = Kind;
	};
	TSet<const AActor*> Foes;
	for (int32 Index = 0; Index < Hud.Markers.Num(); ++Index)
	{
		if (const AActor* Foe = IsFoe(Hud.Markers[Index]) && MarkerActors.IsValidIndex(Index) ? MarkerActors[Index].Get() : nullptr)
		{
			// Red from the beginning, not only once they shoot.
			Foes.Add(Foe);
			Add(Foe, FBCBlip::EKind::Enemy);
		}
	}
	for (TActorIterator<APawn> It(GetPlayWorld()); It; ++It)
	{
		const APawn* Pawn = *It;
		if (Pawn == Me || Foes.Contains(Pawn) || FVector::DistSquared2D(Pawn->GetActorLocation(), Hud.Place) > FMath::Square(20000.0))
		{
			continue;
		}
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Pawn);
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Pawn);
		if (Body && Body->IsPlayerSide())
		{
			// Friends are on the maps by themselves. A partner without a player is not.
			if (!Hud.Crew.ContainsByPredicate([Pawn](const FBCCrewView& Member) { return Member.bLocal ? false : FVector::DistSquared2D(Member.Place, Pawn->GetActorLocation()) < FMath::Square(150.0); }))
			{
				Add(Pawn, FBCBlip::EKind::Friend);
			}
			continue;
		}
		if (!Person || !Person->IsAliveAndUp())
		{
			continue;
		}
		const EBCAIFaction Side = Person->GetFaction();
		if (Hud.Hurts.ContainsByPredicate([Pawn](const FBCHurtMark& Hurt) { return FVector::DistSquared2D(Hurt.From, Pawn->GetActorLocation()) < FMath::Square(150.0); }))
		{
			// They have just hit the player, whatever else they are.
			Add(Pawn, FBCBlip::EKind::Enemy);
		}
		else if (Side == EBCAIFaction::Police || Side == EBCAIFaction::Ranger)
		{
			if (Hud.Heat > 0.05f)
			{
				Add(Pawn, FBCBlip::EKind::Police);
			}
		}
		else if (Person->GetBehavior() == EBCAIBehavior::Combat)
		{
			// The host knows whom they fight. Two strangers who fight each other are nobody's enemy here.
			const IBCCharacterInterface* Whom = Cast<IBCCharacterInterface>(Person->GetEnemyActor());
			if (!Person->GetEnemyActor() || (Whom && Whom->IsPlayerSide()))
			{
				Add(Pawn, FBCBlip::EKind::Enemy);
			}
		}
	}
}

void UBCUISubsystem::AddStoreGoal()
{
	UWorld* World = GetPlayWorld();
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World);
	if (First.bStoreDone || !Economy || !BCTestMap::IsTownGame(World) || !IsTownOpen())
	{
		return;
	}
	if (const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World))
	{
		FBCMissionView View;
		const FName Job = Work->GetMissionView(GetLocalState(), View) && !View.bEncounter ? View.Id : FName();
		if (Job != First.Job)
		{
			if (!First.Job.IsNone() && !Work->IsMissionDone(First.Job))
			{
				First.Left.Add(First.Job);
			}
			First.Job = Job;
		}
	}
	const FName Bank(TEXT("grapevine_bank"));
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World);
	const FBCLocation* Middle = Data ? Data->FindLocation(Bank) : nullptr;
	First.bStoreDone = Economy->GetPlaceNotes().ContainsByPredicate([Bank](const FBCPlaceNote& Note) { return Note.Place != Bank && Note.TimesRobbed > 0; })
		|| Economy->GetRobberies().ContainsByPredicate([Bank](const FBCRobberyView& Job) { return Job.Place != Bank && Job.Taken > 0; })
		|| (Middle && FVector::Dist2D(Middle->Position, Hud.Place) > 60000.0);
	FVector Own;
	if (First.bStoreDone || Hud.Hunt > 0 || Hud.Tills.IsEmpty() || bMission || GetWaypoint(Own))
	{
		// First one gets away; at night all stores are closed. A job that is going on, and a mark of one's own, come first.
		return;
	}
	if (Hud.Markers.ContainsByPredicate([this](const FBCUIMarker& Marker) { return !Marker.Card.Title.IsEmpty() && Marker.Card.WhyNot.IsEmpty() && !First.Left.Contains(Marker.Id); }))
	{
		// Somebody has a job that can be had now. Never two things at once: the stores come after it, or once the player has walked away from it.
		return;
	}
	if (!Hud.Tills.ContainsByPredicate([this](const FBCShopSign& Till) { return Till.Place.Equals(First.StoreAt, 10.0); }))
	{
		First.StoreAt = Hud.Tills[0].Place;
	}
	FBCUIMarker& Goal = Hud.Markers.AddDefaulted_GetRef();
	// "run": one of the marks among which ChooseGoal looks.
	Goal.Id = TEXT("run_store");
	Goal.Position = First.StoreAt;
	Goal.bInWorld = Goal.bEdge = true;
	MarkerActors.AddDefaulted();
}

void UBCUISubsystem::GatherShops(float DeltaTime)
{
	ShopWait -= DeltaTime;
	if (ShopWait > 0.f)
	{
		return;
	}
	ShopWait = 3.f;
	static const TMap<FName, FName> Signs = {
		{ TEXT("cafe"), TEXT("i_food") }, { TEXT("bakery"), TEXT("i_food") }, { TEXT("butcher"), TEXT("i_food") }, { TEXT("bar"), TEXT("i_drink") }, { TEXT("speakeasy"), TEXT("i_drink") },
		{ TEXT("general"), TEXT("i_shop") }, { TEXT("grocery"), TEXT("i_shop") }, { TEXT("store"), TEXT("i_shop") }, { TEXT("market"), TEXT("i_shop") }, { TEXT("hardware"), TEXT("i_shop") }, { TEXT("feed"), TEXT("i_shop") },
		{ TEXT("dry"), TEXT("i_shop") }, { TEXT("radio"), TEXT("i_shop") }, { TEXT("tailor"), TEXT("i_wear") }, { TEXT("shoes"), TEXT("i_wear") }, { TEXT("barber"), TEXT("i_wear") },
		{ TEXT("guns"), TEXT("i_gun") }, { TEXT("drugs"), TEXT("i_doctor") }, { TEXT("hospital"), TEXT("i_doctor") }, { TEXT("garage"), TEXT("i_garage") }, { TEXT("parts"), TEXT("i_garage") },
		{ TEXT("hotel"), TEXT("i_bed") }, { TEXT("motel"), TEXT("i_bed") }, { TEXT("jail"), TEXT("i_police") }, { TEXT("train_station"), TEXT("i_station") }, { TEXT("bank"), TEXT("i_bank") }, { TEXT("pawn"), TEXT("i_money") } };
	const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(GetPlayWorld());
	if (!Houses)
	{
		return;
	}
	TArray<const FBCPlace*> Near;
	Houses->GetPlacesNear(Hud.Place, 60000.f, Near);
	Hud.Shops.Reset();
	Hud.Tills.Reset();
	Hud.Houses.Reset();
	// As in shops.json: each of these has a till worth a robbery.
	static const TSet<FName> Robbed = { TEXT("general"), TEXT("bakery"), TEXT("butcher"), TEXT("cafe"), TEXT("drugs"), TEXT("dry"), TEXT("feed"), TEXT("hardware"), TEXT("parts"), TEXT("shoes"), TEXT("barber") };
	const bool bFree = BCTestMap::IsTownGame(GetPlayWorld()) && IsTownOpen() && !Hud.bObjective;
	const ABCGameState* Clock = GetPlayWorld()->GetGameState<ABCGameState>();
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(GetPlayWorld());
	const IBCLifeInterface* Life = IBCLifeInterface::Get(GetPlayWorld());
	const auto HasMoney = [Clock, Economy, Life](const FBCPlace& House)
	{
		FBCPlaceState Now;
		if (Life && Life->GetPlaceState(House.Id, Now) && (Now.bShut || Now.bBoarded || Now.bBurnt))
		{
			return false;
		}
		return Clock && Economy && House.bEnter && !House.bBoarded && Robbed.Contains(House.Use) && House.IsOpenAt(Clock->Hour)
			&& !Economy->GetPlaceNotes().ContainsByPredicate([&House, Clock](const FBCPlaceNote& Note) { return Note.Place == House.Id && Note.ClosedUntil > Clock->GetTotalHours(); });
	};
	for (const FBCPlace* House : Near)
	{
		FBCMapHouse& Ground = Hud.Houses.AddDefaulted_GetRef();
		Ground.Middle = FBCMapData::FromWorld(House->Transform.GetLocation());
		Ground.Size = FVector2f(static_cast<float>(House->HalfSize.Y), static_cast<float>(House->HalfSize.X)) * 0.02f;
		Ground.Yaw = static_cast<float>(House->Transform.Rotator().Yaw);
		if (bFree && HasMoney(*House))
		{
			FBCShopSign& Till = Hud.Tills.AddDefaulted_GetRef();
			Till.Place = House->GetDoorLocation();
			Till.Icon = TEXT("i_money");
			Till.Name = House->Name;
		}
		// The places of the map have a sign of their own, see SBCMap.
		const FName* Icon = Signs.Find(House->Use);
		if (Icon && House->bEnter && !House->bBoarded && House->LocationId.IsNone())
		{
			FBCShopSign& Sign = Hud.Shops.AddDefaulted_GetRef();
			Sign.Place = House->GetDoorLocation();
			Sign.Icon = *Icon;
			Sign.Name = House->Name;
		}
	}
	const FVector Here = Hud.Place;
	Hud.Tills.Sort([Here](const FBCShopSign& A, const FBCShopSign& B) { return FVector::DistSquared2D(A.Place, Here) < FVector::DistSquared2D(B.Place, Here); });
}

void UBCUISubsystem::GatherRing()
{
	Hud.Ring.Reset();
	Hud.RingTop.Reset();
	const int32 At = Hud.GoalOf != INDEX_NONE ? Hud.GoalOf : Hud.JobOf;
	const APlayerController* Controller = GetController();
	UWorld* World = GetPlayWorld();
	if (!Hud.bPlaying || Hud.bHidden || !Controller || !World || !Hud.Markers.IsValidIndex(At) || (MarkerActors.IsValidIndex(At) && Cast<IBCVehicleInterface>(MarkerActors[At].Get())))
	{
		// A car is large enough.
		return;
	}
	const FVector Goal = Hud.Way3;
	if (FVector::Dist(Goal, Hud.Place) > 5000.0)
	{
		return;
	}
	FVector Eye;
	FRotator Look;
	Controller->GetPlayerViewPoint(Eye, Look);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCRing), false, GetPerson());
	if (MarkerActors.IsValidIndex(At) && MarkerActors[At].IsValid())
	{
		Query.AddIgnoredActor(MarkerActors[At].Get());
	}
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Goal + FVector(0.0, 0.0, 80.0), Goal - FVector(0.0, 0.0, 500.0), ECC_Visibility, Query))
	{
		return;
	}
	const FVector Middle = Hit.ImpactPoint + FVector(0.0, 0.0, 6.0);
	if (World->LineTraceSingleByChannel(Hit, Eye, Middle + FVector(0.0, 0.0, 60.0), ECC_Visibility, Query))
	{
		// Light does not go through houses. The mark above it does.
		return;
	}
	const double Radius = Hud.bInCar ? 330.0 : 140.0;
	constexpr int32 Parts = 28;
	for (int32 Index = 0; Index <= Parts; ++Index)
	{
		const double Angle = UE_DOUBLE_TWO_PI * (Index % Parts) / Parts;
		const FVector Foot = Middle + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Radius;
		FVector2D Low;
		FVector2D High;
		if (FVector::DotProduct(Foot - Eye, Look.Vector()) < 30.0 || !UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetController(), Foot, Low, false)
			|| !UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetController(), Foot + FVector(0.0, 0.0, 70.0), High, false))
		{
			// One stands in it.
			Hud.Ring.Reset();
			Hud.RingTop.Reset();
			return;
		}
		Hud.Ring.Add(BCStyle::V2(Low));
		Hud.RingTop.Add(BCStyle::V2(High));
	}
}

void UBCUISubsystem::GatherRoute()
{
	Hud.Route.Reset();
	if (bOurFlag && Hud.bObjective)
	{
		// What a hint pointed at is not more important than what there is to do now.
		ClearWaypoint();
		return;
	}
	FVector Flag;
	if (GetWaypoint(Flag) && FVector::Dist2D(Flag, Hud.Place) < (Hud.bInCar ? 2500.0 : 1200.0))
	{
		ClearWaypoint();
	}
	const FVector Goal = Hud.Way3;
	const bool bGoal = Hud.bWay;
	if (!bGoal || GetSetting(TEXT("map.route"), 1.f) < 0.5f || FVector::Dist2D(Goal, Hud.Place) < 3000.0)
	{
		return;
	}
	const FVector2f From = FBCMapData::FromWorld(Hud.Place);
	const FVector2f To = FBCMapData::FromWorld(Goal);
	const float Straight = FVector2f::Distance(From, To);
	const bool bShortWalk = !Hud.bInCar && Straight < 150.f;
	// The town's streets and the county's roads lie on one another without meeting, so a route can lead far out of the town and back. A wrong way is worse than none.
	const float Most = bShortWalk ? Straight * 1.5f : Straight * 2.f + 100.f;
	const auto LengthOf = [&From, &To](const TArray<FVector2f>& Way)
	{
		float Length = FVector2f::Distance(From, Way[0]) + FVector2f::Distance(Way.Last(), To);
		for (int32 Index = 1; Index < Way.Num(); ++Index)
		{
			Length += FVector2f::Distance(Way[Index - 1], Way[Index]);
		}
		return Length;
	};
	TArray<FVector2f> Best;
	float Shortest = Most;
	const auto Take = [&Best, &Shortest, &LengthOf](TArray<FVector2f>& Way)
	{
		const float Length = Way.Num() > 1 ? LengthOf(Way) : TNumericLimits<float>::Max();
		if (Length <= Shortest)
		{
			Shortest = Length;
			Best = MoveTemp(Way);
		}
	};
	TArray<FVector2f> Way;
	if (Straight < 800.f && FindStreetRoute(From, To, Way))
	{
		Take(Way);
	}
	if (Best.IsEmpty())
	{
		UWorld* World = GetPlayWorld();
		const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(World);
		const IBCAIService* People = IBCAIService::Get(World);
		for (int32 Asked = 0; Asked < 2; ++Asked)
		{
			TArray<FVector> Path;
			const bool bFound = Asked == 0 ? Vehicles && Vehicles->FindRoute(Hud.Place, Goal, Path) : People && People->FindRoadRoute(Hud.Place, Goal, Path);
			if (bFound)
			{
				Way.Reset();
				for (const FVector& Point : Path)
				{
					Way.Add(FBCMapData::FromWorld(Point));
				}
				Take(Way);
			}
		}
	}
	if (Best.IsEmpty() && bShortWalk)
	{
		// Across the yard.
		Best.Add(From);
	}
	if (!Best.IsEmpty())
	{
		Hud.Route = MoveTemp(Best);
		// From the road to the door.
		Hud.Route.Add(To);
	}
}

bool UBCUISubsystem::FindStreetRoute(const FVector2f& From, const FVector2f& To, TArray<FVector2f>& Out) const
{
	Out.Reset();
	const TSharedPtr<FBCMapData>& Sheet = GetMap();
	if (!Sheet.IsValid())
	{
		return false;
	}
	// A knot every ten metres of road around the two places. Roads whose knots nearly touch meet there, also where the drawing has a gap.
	constexpr float Step = 10.f;
	constexpr float Meets = 9.f;
	constexpr int32 MostKnots = 700;
	const float Around = FVector2f::Distance(From, To) * 0.5f + 150.f;
	const FVector2f Middle = (From + To) * 0.5f;
	TArray<FVector2f> Knots;
	TArray<int32> LineOf;
	for (int32 Index = 0; Index < Sheet->Lines.Num(); ++Index)
	{
		const FBCMapLine& Line = Sheet->Lines[Index];
		if (Line.Kind == EBCMapLine::River || Line.Kind == EBCMapLine::Rail || Line.Max.X < Middle.X - Around || Line.Min.X > Middle.X + Around || Line.Max.Y < Middle.Y - Around || Line.Min.Y > Middle.Y + Around)
		{
			continue;
		}
		// Another number for each piece inside the circle, so that a road that leaves it and comes back is not joined across.
		int32 Piece = Index * 100;
		bool bWasInside = false;
		for (int32 Point = 1; Point < Line.Points.Num(); ++Point)
		{
			const FVector2f A = Line.Points[Point - 1];
			const FVector2f B = Line.Points[Point];
			const int32 Parts = FMath::Clamp(FMath::CeilToInt32(FVector2f::Distance(A, B) / Step), 1, 1000);
			for (int32 Part = Point == 1 ? 0 : 1; Part <= Parts; ++Part)
			{
				const FVector2f At = FMath::Lerp(A, B, static_cast<float>(Part) / Parts);
				const bool bInside = FVector2f::Distance(At, Middle) < Around;
				if (bInside)
				{
					if (Knots.Num() >= MostKnots)
					{
						return false;
					}
					Piece += bWasInside ? 0 : 1;
					Knots.Add(At);
					LineOf.Add(Piece);
				}
				bWasInside = bInside;
			}
		}
	}
	int32 Start = INDEX_NONE;
	int32 End = INDEX_NONE;
	for (int32 Index = 0; Index < Knots.Num(); ++Index)
	{
		Start = Start == INDEX_NONE || FVector2f::DistSquared(Knots[Index], From) < FVector2f::DistSquared(Knots[Start], From) ? Index : Start;
		End = End == INDEX_NONE || FVector2f::DistSquared(Knots[Index], To) < FVector2f::DistSquared(Knots[End], To) ? Index : End;
	}
	if (Start == INDEX_NONE || FVector2f::Distance(Knots[Start], From) > 90.f || FVector2f::Distance(Knots[End], To) > 90.f)
	{
		return false;
	}
	TArray<float> Cost;
	TArray<int32> CameBy;
	TArray<bool> Done;
	Cost.Init(TNumericLimits<float>::Max(), Knots.Num());
	CameBy.Init(INDEX_NONE, Knots.Num());
	Done.Init(false, Knots.Num());
	Cost[Start] = 0.f;
	while (true)
	{
		int32 At = INDEX_NONE;
		for (int32 Index = 0; Index < Knots.Num(); ++Index)
		{
			if (!Done[Index] && Cost[Index] < TNumericLimits<float>::Max() && (At == INDEX_NONE || Cost[Index] < Cost[At]))
			{
				At = Index;
			}
		}
		if (At == INDEX_NONE)
		{
			return false;
		}
		if (At == End)
		{
			break;
		}
		Done[At] = true;
		for (int32 Index = 0; Index < Knots.Num(); ++Index)
		{
			const bool bNext = FMath::Abs(Index - At) == 1 && LineOf[Index] == LineOf[At];
			const float Gap = Done[Index] ? 0.f : FVector2f::Distance(Knots[Index], Knots[At]);
			if (!Done[Index] && (bNext || Gap < Meets) && Cost[At] + Gap < Cost[Index])
			{
				Cost[Index] = Cost[At] + Gap;
				CameBy[Index] = At;
			}
		}
	}
	for (int32 At = End; At != INDEX_NONE; At = CameBy[At])
	{
		Out.Insert(Knots[At], 0);
	}
	if (Out.Num() == 1)
	{
		// Both are at the same spot of the road.
		Out.Insert(FVector2f(From), 0);
	}
	return true;
}

void UBCUISubsystem::TellNewDate(int32 Day, const FString& Date)
{
	const UWorld* World = GetPlayWorld();
	if (DayWorld.Get() != World || !bTitleDone || !Hud.bPlaying)
	{
		// A world that has just opened, or a saved game: that is not time that has passed.
		DayWorld = World;
		DayShown = bTitleDone && Hud.bPlaying ? Day : INDEX_NONE;
		return;
	}
	const int32 Passed = DayShown == INDEX_NONE ? 0 : Day - DayShown;
	if (Passed < 2)
	{
		DayShown = Day;
		return;
	}
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(World);
	const APawn* Me = GetPerson();
	// Nor over a death: "3 weeks later" can wait a minute.
	if (Curtain > 0.f || Hud.bHidden || Hud.TitleLife > 0.f || !Pages.IsEmpty() || (Missions && Me && Missions->IsHushed(Me->GetActorLocation())))
	{
		// When there is nothing in front of it. The title of a chapter says the date itself.
		if (Hud.TitleLife > 0.f && Hud.TitleSub == Date)
		{
			DayShown = Day;
		}
		return;
	}
	DayShown = Day;
	ShowTitleCard(Date, Passed >= 700 && Passed < 760 ? FString(TEXT("Two years later")) : Passed < 14 ? FString::Printf(TEXT("%d days later"), Passed) : Passed < 60 ? FString::Printf(TEXT("%d weeks later"), FMath::RoundToInt32(Passed / 7.f)) : FString::Printf(TEXT("%d months later"), FMath::RoundToInt32(Passed / 30.4f)), 4.5f);
}

void UBCUISubsystem::UpdatePlaceName(float DeltaTime)
{
	Hud.PlaceAge += DeltaTime;
	PlaceWait -= DeltaTime;
	if (PlaceWait > 0.f)
	{
		return;
	}
	PlaceWait = 1.f;
	const ABCGameState* State = GetPlayWorld()->GetGameState<ABCGameState>();
	if (State)
	{
		const FDateTime Date = State->GetDate();
		const FString TimeNow = BCDates::TimeText(Date.GetHour(), Date.GetMinute() / 5 * 5);
		Hud.ClockText = BCDates::LongText(Date) + TEXT(", ") + TimeNow;
		const IBCMissionsInterface* Story = IBCMissionsInterface::Get(GetPlayWorld());
		if (const FString Note = Story && State->IsDateWaiting() ? Story->GetDateNote() : FString(); !Note.IsEmpty())
		{
			// Said once; afterwards it stands in the journal.
			ShowHint(TEXT("date_waits"), Note, 11.f, false);
		}
		if (const FString Outside = Story ? Story->GetRememberedDate() : FString(); !Outside.IsEmpty())
		{
			Hud.ClockText = Outside + TEXT(", ") + TimeNow;
		}
		TellNewDate(State->GetDateDay(), BCDates::Text(Date));
	}
	if (!Map.IsValid() || !Hud.bPlaying)
	{
		return;
	}
	const FVector2f Here = FBCMapData::FromWorld(Hud.Place);
	Hud.Street = Map->FindStreet(Here);
	const FBCMapPlace* Town = Map->FindTown(Here);
	const FName Now = Town ? Town->Id : NAME_None;
	if (Now != LastTown)
	{
		// The first place after arriving in the world counts as well.
		LastTown = Now;
		if (Town)
		{
			Hud.PlaceName = Town->Name;
			const IBCLawInterface* Law = IBCLawInterface::Get(GetPlayWorld());
			const FString Region = Law ? FName::NameToDisplayString(Law->GetRegion(Hud.Place).ToString(), false) : FString();
			Hud.PlaceSub = Region.IsEmpty() || Region == TEXT("None") ? Hud.ClockText : Region + TEXT(".  ") + Hud.ClockText;
			Hud.PlaceAge = 0.f;
		}
	}
}

void UBCUISubsystem::UpdateTimers(float DeltaTime)
{
	Hud.HitAge += DeltaTime;
	Hud.ObjectiveShown = FMath::Max(0.f, Hud.ObjectiveShown - DeltaTime);
	Hud.MoneyShown = FMath::Max(0.f, Hud.MoneyShown - DeltaTime);
	if (HintId == TEXT("town_work") && Hud.HintLife > 0.f && Hud.HintAge > 1.f && (Hud.Route.Num() < 2 || Hud.Hunt > 0))
	{
		// It speaks of the yellow line, and the line is gone.
		Hud.HintLife = 0.f;
	}
	const APlayerController* Hands = GetController();
	Hud.SkipShown = Hud.Letterbox > 0.99f && Hands && Hands->IsInputKeyDown(EKeys::AnyKey) ? 2.f : FMath::Max(0.f, Hud.SkipShown - DeltaTime);
	Hud.RefusalLife = FMath::Max(0.f, Hud.RefusalLife - DeltaTime);
	ChoiceAgain -= DeltaTime;
	for (FBCHurtMark& Hurt : Hud.Hurts)
	{
		Hurt.Age += DeltaTime;
	}
	Hud.Hurts.RemoveAll([](const FBCHurtMark& Hurt) { return Hurt.Age > 1.5f; });
	for (FBCSoundSign& Sound : Hud.Sounds)
	{
		Sound.Age += DeltaTime;
	}
	Hud.Sounds.RemoveAll([](const FBCSoundSign& Sound) { return Sound.Age > 1.2f; });

	if (Hud.TitleLife > 0.f)
	{
		Hud.TitleAge += DeltaTime;
		if (Hud.TitleAge > Hud.TitleLife)
		{
			Hud.TitleLife = 0.f;
		}
	}
	// Notes wait while a page covers them.
	if (!Hud.bHidden)
	{
		for (int32 Index = 0; Index < Toasts.Num(); ++Index)
		{
			FBCToast& Toast = Toasts[Index];
			if (Index >= MostToasts || !Hud.bNewsShown)
			{
				Toast.Waited += DeltaTime;
				continue;
			}
			if (!Toast.bShown)
			{
				Toast.bShown = true;
				if (Toast.Tone != EBCUITone::Money)
				{
					// Coins have a sound of their own.
					PlaySound(TEXT("ui_click"));
				}
			}
			Toast.Age += DeltaTime;
		}
		// News that has waited too long is none.
		Toasts.RemoveAll([](const FBCToast& Toast) { return Toast.Age > Toast.Life || (!Toast.bShown && Toast.Waited > 15.f); });
		if (Hud.HintLife > 0.f && Hud.bHintShown)
		{
			Hud.HintAge += DeltaTime;
			const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(GetPlayWorld());
			const APawn* Me = GetPerson();
			// Advice goes when somebody dies in front of it.
			if (Hud.HintAge > Hud.HintLife || (Missions && Me && Missions->IsHushed(Me->GetActorLocation())))
			{
				Hud.HintLife = 0.f;
			}
		}
	}
	for (FBCSubtitleLine& Line : Subtitles)
	{
		// Whoever speaks stands still as well while the game is stopped.
		Line.Left -= bPausedByUs ? 0.f : DeltaTime;
		Line.Side = 0.f;
		if (const AActor* Actor = Line.Actor.Get())
		{
			const float Side = SideOf(Hud.Place, Hud.ViewYaw, Actor->GetActorLocation());
			Line.Side = FMath::Abs(Side) > 48.f ? FMath::Sign(Side) : 0.f;
		}
	}
	Subtitles.RemoveAll([](const FBCSubtitleLine& Line) { return Line.Left <= 0.f; });
}

void UBCUISubsystem::UpdateCrewNews()
{
	TMap<int32, FString> Now;
	for (const FBCCrewView& Member : Hud.Crew)
	{
		Now.Add(Member.PlayerId, Member.Name);
	}
	if (bCrewKnown)
	{
		for (const TPair<int32, FString>& Pair : Now)
		{
			if (!KnownCrew.Contains(Pair.Key))
			{
				ShowToast(Pair.Value + TEXT(" has joined the game."), EBCUITone::Good, TEXT("person"), NAME_None);
			}
		}
		for (const TPair<int32, FString>& Pair : KnownCrew)
		{
			if (!Now.Contains(Pair.Key))
			{
				ShowToast(Pair.Value + TEXT(" has left the game."), EBCUITone::Plain, TEXT("person"), NAME_None);
				SmoothPlaces.Remove(Pair.Key);
			}
		}
	}
	bCrewKnown = bCrewKnown || Now.Num() > 0;
	KnownCrew = MoveTemp(Now);
}
