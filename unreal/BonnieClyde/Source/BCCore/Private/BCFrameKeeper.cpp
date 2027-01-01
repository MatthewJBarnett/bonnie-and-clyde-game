#include "BCFrameKeeper.h"

#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "BCQuietGarbage.h"
#include "BCReady.h"
#include "Camera/PlayerCameraManager.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "RHI.h"

namespace BCFrameKeeper
{
	TAutoConsoleVariable<int32> CVarOn(TEXT("bc.FrameKeeper"), 1, TEXT("1: settings go down in small steps while a place stays below 60 (the first, hardly seen ones) or 30 pictures a second (all), and come back. 0: always what the graphics level says. Measurements turn it off."), ECVF_Default);

	/** One setting of one step. A step never makes a setting better than the level has it. */
	struct FRule
	{
		int32 Step;
		const TCHAR* Name;
		float Value;
		/** True: the cheaper value is the smaller one. */
		bool bSmaller;
	};

	/** When the graphics chip is the slow part. */
	const FRule Picture[] = {
		{ 1, TEXT("r.RayTracing.Culling.Radius"), 8000.f, true },
		{ 1, TEXT("r.RayTracing.Culling.Angle"), 3.f, false },
		{ 1, TEXT("r.LumenScene.DirectLighting.UpdateFactor"), 64.f, false },
		{ 1, TEXT("r.LumenScene.Radiosity.UpdateFactor"), 128.f, false },
		{ 1, TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"), 4.f, true },
		{ 1, TEXT("r.VolumetricFog.GridPixelSize"), 16.f, false },
		{ 2, TEXT("r.Lumen.Reflections.DownsampleFactor"), 2.f, false },
		{ 2, TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), -0.5f, false },
		{ 2, TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"), -0.5f, false },
		{ 3, TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), 32.f, false },
		{ 3, TEXT("r.Nanite.MaxPixelsPerEdge"), 1.5f, false },
		{ 3, TEXT("bc.GroundCover.Distance"), 90.f, true },
		{ 3, TEXT("r.ScreenPercentage"), 50.f, true },
		{ 4, TEXT("r.RayTracing.Culling.Radius"), 6000.f, true },
		{ 4, TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), 0.f, false },
		{ 4, TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"), 0.f, false },
		{ 4, TEXT("r.ScreenPercentage"), 45.f, true },
	};
	constexpr int32 PictureSteps = 4;
	/** For 60 pictures a second: rays, fog, shadows and reflections a little coarser. What is behind that is seen and only helps against 30. The sharpness is not touched for it: 56 percent is usual, and whoever chose more in the menu wants more. */
	constexpr int32 WishPictureSteps = 2;

	/** When the processor is. bc.AI.Share: part of the usual cars, passers-by and distance to the last of them. */
	const FRule Processor[] = {
		{ 1, TEXT("bc.AI.Share"), 0.75f, true },
		{ 1, TEXT("r.RayTracing.Culling.Radius"), 8000.f, true },
		{ 1, TEXT("bc.Trees.WindDistance"), 100.f, true },
		{ 2, TEXT("bc.AI.Share"), 0.5f, true },
		{ 2, TEXT("r.RayTracing.Culling.Radius"), 6000.f, true },
		{ 2, TEXT("r.RayTracing.Culling.Angle"), 4.f, false },
		{ 3, TEXT("bc.AI.Share"), 0.35f, true },
		{ 3, TEXT("bc.GroundCover.Distance"), 70.f, true },
	};
	constexpr int32 ProcessorSteps = 3;
	constexpr int32 WishProcessorSteps = 1;

	constexpr double WindowSeconds = 2.0;
	/** Slow windows one after the other before a step down: a hitch must not cost quality. */
	constexpr int32 SlowWindows = 3;
	/** Ten seconds below the limit before something goes that is seen, and before the player is told. */
	constexpr int32 BadWindows = 5;
	/** A new map or a jump loads for a while. */
	constexpr double QuietSeconds = 20.0;
	constexpr double ShortestWait = 40.0;
	constexpr double LongestWait = 600.0;
	/** Room that has to be there before a step comes back. A step is worth up to a sixth of a frame. */
	constexpr float RoomShare = 0.72f;
	/** A step that turned out to be too early is not tried again for so long. */
	constexpr double WrongWait = 180.0;
	/** What is given up below the limit comes back when the frame would, by calculation, stay below this share of it. */
	constexpr float BackShare = 0.9f;
	/** Part of the chip's time that goes with the number of pixels, rather too much: 0.3 to 0.5 at 45 to 68 percent drawn (docs/unreal/speed_app4). */
	constexpr float PixelShare = 0.6f;
	/** What the other settings of a step cost together, in milliseconds. */
	constexpr float StepMs = 1.5f;

	struct FState
	{
		FTSTicker::FDelegateHandle Ticker;
		TMap<FString, float> Base;
		TWeakObjectPtr<const UWorld> World;
		TArray<float> Frames;
		TArray<float> Gpu;
		double LastFrame = 0.0;
		double WindowStart = 0.0;
		double QuietUntil = 0.0;
		double LastChange = 0.0;
		/** Seconds with room before a step comes back. Doubles when that turned out to be too early. */
		double Wait = ShortestWait;
		double RoomSince = 0.0;
		float Limit = 0.f;
		float Wish = 0.f;
		int32 PictureStep = 0;
		int32 ProcessorStep = 0;
		int32 Slow = 0;
		/** Windows below the limit one after the other, whatever has been done meanwhile. */
		int32 Bad = 0;
		bool bLastWasUp = false;
		/** Steps that have been decided and wait for a moment in which nobody sees them. */
		bool bPending = false;
		double PendingSince = 0.0;
		/** How long they may wait: not long where the game is really slow. */
		double PendingMost = 30.0;
		FRotator Sight = FRotator::ZeroRotator;
		/** A page is open or a scene is played, and when that was asked last. */
		bool bElsewhere = false;
		double AskedAt = 0.0;
	};
	FState State;

	/** Keeps the priority that the variable has, so that a graphics level can still change it afterwards. Not over the console. */
	bool Put(const FString& Name, float Value)
	{
		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name);
		if (!Variable)
		{
			BCReady::Silent(FName(*Name), TEXT("This engine has no such setting: when the game is slow, this step does not make it faster."));
			return false;
		}
		const uint32 Priority = static_cast<uint32>(Variable->GetFlags()) & static_cast<uint32>(ECVF_SetByMask);
		if (Priority == static_cast<uint32>(ECVF_SetByConsole))
		{
			return false;
		}
		Variable->Set(Value, static_cast<EConsoleVariableFlags>(Priority));
		return true;
	}

	void Gather(TConstArrayView<FRule> Rules, int32 Step, TMap<FString, float>& Out)
	{
		for (const FRule& Rule : Rules)
		{
			const FString Name(Rule.Name);
			const float* Usual = State.Base.Find(Name);
			if (Rule.Step > Step || !Usual)
			{
				continue;
			}
			float& Value = Out.FindOrAdd(Name, *Usual);
			Value = Rule.bSmaller ? FMath::Min(Value, Rule.Value) : FMath::Max(Value, Rule.Value);
		}
	}

	void Apply()
	{
		TMap<FString, float> Wanted = State.Base;
		Gather(Picture, State.PictureStep, Wanted);
		Gather(Processor, State.ProcessorStep, Wanted);
		for (const TPair<FString, float>& Pair : Wanted)
		{
			const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Pair.Key);
			if (Variable && !FMath::IsNearlyEqual(Variable->GetFloat(), Pair.Value, 0.001f))
			{
				Put(Pair.Key, Pair.Value);
			}
		}
	}

	void Remember(TConstArrayView<FRule> Rules)
	{
		const UBCGameUserSettings* Chosen = UBCGameUserSettings::Get();
		const bool bMaySharpness = !Chosen || Chosen->IsDynamicResolutionEnabled();
		for (const FRule& Rule : Rules)
		{
			if (!bMaySharpness && FCString::Strcmp(Rule.Name, TEXT("r.ScreenPercentage")) == 0)
			{
				// "Adjust sharpness automatically" is off in the menu.
				continue;
			}
			if (const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Rule.Name))
			{
				State.Base.Add(FString(Rule.Name), Variable->GetFloat());
			}
		}
	}

	float Middle(TArray<float>& Values)
	{
		Values.Sort();
		return Values.Num() ? Values[Values.Num() / 2] : 0.f;
	}

	void Forget(double Now)
	{
		State.Frames.Reset();
		State.Gpu.Reset();
		State.WindowStart = Now;
	}

	/** Warnings of the engine belong into the log and not over the picture. With -BCWarnings they stay on the screen as well. */
	void ClearScreen(UWorld* World)
	{
#if !UE_BUILD_SHIPPING
		if (!FParse::Param(FCommandLine::Get(), TEXT("BCWarnings")))
		{
			GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
		}
#endif
	}

	void LogWarnings()
	{
		FCoreDelegates::FSeverityMessageMap Messages;
		FCoreDelegates::OnGetOnScreenMessages.Broadcast(Messages);
		for (const auto& Message : Messages)
		{
			UE_LOG(LogBC, Warning, TEXT("Engine: %s"), *Message.Value.ToString());
		}
	}

	UWorld* FindWorld()
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.WorldType == EWorldType::Game && Context.World())
				{
					return Context.World();
				}
			}
		}
		return nullptr;
	}

	/** Coarser shadows, reflections or fewer points are a jump for whoever stands and looks. While the picture sweeps past, is black, or stands still under a page nobody notices. */
	bool IsUnseen(const UWorld* World, double Seconds)
	{
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		const APlayerCameraManager* Lens = Player ? Player->PlayerCameraManager.Get() : nullptr;
		if (!Lens)
		{
			return true;
		}
		const FRotator Now = Lens->GetCameraRotation();
		const double Turned = FMath::Abs(FRotator::NormalizeAxis(Now.Yaw - State.Sight.Yaw)) + FMath::Abs(FRotator::NormalizeAxis(Now.Pitch - State.Sight.Pitch));
		State.Sight = Now;
		return Turned > 90.0 * FMath::Max(Seconds, 0.001) || World->IsPaused() || (Lens->bEnableFading && Lens->FadeAmount > 0.9f);
	}

	/** How long a frame would take with one step of the picture less, by calculation. */
	float FrameAbove(float Frame, float Gpu)
	{
		const FString Drawn(TEXT("r.ScreenPercentage"));
		TMap<FString, float> Here = State.Base;
		TMap<FString, float> Above = State.Base;
		Gather(Picture, State.PictureStep, Here);
		Gather(Picture, State.PictureStep - 1, Above);
		const float* Less = Here.Find(Drawn);
		const float* More = Above.Find(Drawn);
		const float Pixels = Less && More && *Less > 1.f ? FMath::Square(*More / *Less) : 1.f;
		return Frame + (Gpu > 0.1f ? Gpu : Frame) * PixelShare * (Pixels - 1.f) + StepMs;
	}

	/** Neither the pages nor the scenes say how fast the game is that one plays. */
	bool IsElsewhere(const UWorld* World)
	{
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player);
		if (Screen && (Screen->IsInTitle() || Screen->IsPreparing() || Screen->GetPage() != EBCUIPage::None))
		{
			return true;
		}
		const IBCMissionsInterface* Story = Player && Player->PlayerState ? IBCMissionsInterface::Get(World) : nullptr;
		FBCMissionView View;
		return Story && Story->GetMissionView(Player->PlayerState, View) && View.bInCutscene;
	}

	void Judge(double Now)
	{
		const float Frame = Middle(State.Frames);
		const float Gpu = Middle(State.Gpu);
		// Without a number from the chip the picture is suspected first: there the steps are the least visible.
		const bool bPicture = Gpu <= 0.1f || Gpu > Frame * 0.82f;
		int32& Step = bPicture ? State.PictureStep : State.ProcessorStep;
		const bool bBad = Frame > State.Limit;
		const int32 LastPicture = bBad ? PictureSteps : WishPictureSteps;
		const int32 LastProcessor = bBad ? ProcessorSteps : WishProcessorSteps;
		const int32 Last = bPicture ? LastPicture : LastProcessor;
		State.Bad = bBad ? State.Bad + 1 : 0;
		static bool bTold = false;
		if (State.Bad >= BadWindows && !bTold && State.PictureStep + State.ProcessorStep > 0)
		{
			bTold = true;
			if (const UBCGameUserSettings* Settings = UBCGameUserSettings::Get())
			{
				Settings->OnPictureLowered.Broadcast();
			}
		}
		const bool bWished = State.Wish > 0.f && Frame > State.Wish;
		// Steps that only the limit may ask for come back by calculation: at 56 percent the chip never has the room that the wish asks for, and the picture would stay soft for the rest of the game.
		const bool bPictureDeep = State.PictureStep > (State.Wish > 0.f ? WishPictureSteps : 0);
		const bool bProcessorDeep = State.ProcessorStep > (State.Wish > 0.f ? WishProcessorSteps : 0);
		const float Above = bPictureDeep ? FrameAbove(Frame, Gpu) : Frame * 1.15f;
		// At a fixed 30 pictures a second only the chip can tell whether there is room.
		const bool bUsual = !bWished && (State.Wish > 0.f ? Gpu > 0.1f && Gpu < State.Wish * RoomShare : Frame < State.Limit * RoomShare || (State.Limit > 34.f && Frame < 34.5f && Gpu > 0.1f && Gpu < State.Limit * RoomShare));
		const bool bRoom = !bBad && State.PictureStep + State.ProcessorStep > 0 && (bUsual || ((bPictureDeep || bProcessorDeep) && Above < State.Limit * BackShare));
		State.RoomSince = !bRoom ? 0.0 : State.RoomSince > 0.0 ? State.RoomSince : Now;
		State.Slow = bBad || bWished ? State.Slow + 1 : 0;
		int32& Other = bPicture ? State.ProcessorStep : State.PictureStep;
		const int32 OtherLast = bPicture ? LastProcessor : LastPicture;
		// For the wish only the slow side gives something up: the other one would lose for nothing.
		int32* Down = !bBad && !bWished ? nullptr : Step < Last ? &Step : bBad && Other < OtherLast ? &Other : nullptr;
		const bool bSeen = State.Wish > 0.f && (Step >= (bPicture ? WishPictureSteps : WishProcessorSteps) || Down != &Step);
		// Below the limit only what was below it counts: an hour at 20 ms is no reason to jump at the first slow moment.
		const int32 Windows = bBad ? FMath::Min(State.Slow, State.Bad) : State.Slow;
		if (Down && Windows >= (bSeen ? BadWindows : SlowWindows))
		{
			State.Wait = State.bLastWasUp && Now - State.LastChange < 60.0 ? FMath::Clamp(State.Wait * 2.0, WrongWait, LongestWait) : State.Wait;
			if (State.PictureStep + State.ProcessorStep == 0)
			{
				// Only now: other modules register their settings after the first level was applied.
				State.Base.Reset();
				Remember(Picture);
				Remember(Processor);
			}
			++*Down;
			State.bLastWasUp = false;
		}
		else if (bRoom && Now - State.RoomSince >= State.Wait)
		{
			// What costs the most to look at comes back first.
			--(bPictureDeep ? State.PictureStep : bProcessorDeep ? State.ProcessorStep : State.PictureStep > 0 ? State.PictureStep : State.ProcessorStep);
			State.bLastWasUp = true;
		}
		else
		{
			return;
		}
		State.Slow = 0;
		State.RoomSince = 0.0;
		State.LastChange = Now;
		State.PendingSince = Now;
		// Below the limit somebody plays in slow pictures: seven steps of half a minute would be minutes of that.
		State.PendingMost = bBad ? 3.0 : 30.0;
		State.bPending = true;
		UE_LOG(LogBC, Log, TEXT("Graphics: frame %.1f ms, GPU %.1f: %s"), Frame, Gpu, *Describe());
	}

	bool Tick(float)
	{
		const double Now = FPlatformTime::Seconds();
		const double Ms = (Now - State.LastFrame) * 1000.0;
		State.LastFrame = Now;
		UWorld* World = FindWorld();
		static TWeakObjectPtr<UWorld> Cleared;
		static bool bLogged = false;
		if (World && Cleared.Get() != World)
		{
			Cleared = World;
			ClearScreen(World);
		}
		BCQuietGarbage::Tick(World, Now);
		if (CVarOn.GetValueOnGameThread() == 0)
		{
			if (State.PictureStep + State.ProcessorStep > 0)
			{
				State.PictureStep = 0;
				State.ProcessorStep = 0;
				Apply();
			}
			State.bPending = false;
			Forget(Now);
			return true;
		}
		if (World != State.World.Get())
		{
			State.World = World;
			bLogged = false;
			State.QuietUntil = Now + QuietSeconds;
		}
		// In the background the system slows a game down on purpose.
		if (!World || !FApp::HasFocus())
		{
			State.QuietUntil = FMath::Max(State.QuietUntil, Now + 3.0);
		}
		if (Now < State.QuietUntil)
		{
			State.Slow = 0;
			State.Bad = 0;
			State.RoomSince = 0.0;
			Forget(Now);
			return true;
		}
		if (!bLogged)
		{
			// The first quiet moment: by now everything near is loaded.
			bLogged = true;
			LogWarnings();
		}
		// Never longer than half a minute, and three seconds below the limit: a place that is too slow is worse than one jump.
		if (const bool bUnseen = IsUnseen(World, Ms * 0.001); State.bPending && (bUnseen || Now - State.PendingSince > State.PendingMost))
		{
			State.bPending = false;
			// From here on it is judged whether the step was right.
			State.LastChange = Now;
			UE_LOG(LogBC, Log, TEXT("Graphics: changed now, %s: %s"), bUnseen ? TEXT("unseen") : TEXT("waited long enough"), *Describe());
			Apply();
			Forget(Now);
			return true;
		}
		if (Now - State.AskedAt > 0.25)
		{
			State.AskedAt = Now;
			State.bElsewhere = IsElsewhere(World);
		}
		if (State.bElsewhere)
		{
			State.Slow = 0;
			State.Bad = 0;
			Forget(Now);
			return true;
		}
		State.Frames.Add(static_cast<float>(Ms));
		State.Gpu.Add(static_cast<float>(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())));
		if (Now - State.WindowStart > WindowSeconds)
		{
			if (!State.bPending)
			{
				Judge(Now);
			}
			Forget(Now);
		}
		return true;
	}

	void Release()
	{
		if (State.Ticker.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(State.Ticker);
			State.Ticker.Reset();
		}
		if (State.PictureStep + State.ProcessorStep > 0)
		{
			State.PictureStep = 0;
			State.ProcessorStep = 0;
			Apply();
		}
		State = FState();
	}

	void Start(float LimitMs, float WishMs)
	{
		Release();
		State.Limit = LimitMs;
		State.Wish = WishMs;
		State.LastFrame = FPlatformTime::Seconds();
		State.Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.f);
	}

	FString Describe()
	{
		return FString::Printf(TEXT("picture step %d of %d, processor step %d of %d"), State.PictureStep, PictureSteps, State.ProcessorStep, ProcessorSteps);
	}
}
