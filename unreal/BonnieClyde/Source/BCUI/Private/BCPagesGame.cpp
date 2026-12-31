// Pages opened while playing: pause, map, journal, newspaper, shop, crew, mission offers and results, questions.

#include "BCDates.h"
#include "BCGameFramework.h"
#include "BCTestMap.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/BCRippleInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCInputSubsystem.h"
#include "BCNotes.h"
#include "BCUISubsystem.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCFilmInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCSignInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "SBCMap.h"
#include "SBCPage.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"

using namespace BCStyle;

namespace
{
	/** Two columns side by side. */
	TSharedRef<SWidget> Columns(const TSharedRef<SWidget>& Left, const TSharedRef<SWidget>& Right, float Share)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(Share).Padding(0.f, 0.f, 22.f, 0.f)[ Left ]
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(1.f)[ SNew(SImage).Image(Solid()).ColorAndOpacity(FSlateColor(Faded)) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.f - Share).Padding(26.f, 0.f, 0.f, 0.f)[ Right ];
	}

	// ---------------------------------------------------------------- pause

	class SBCPausePage : public SBCPage
	{
	protected:
		virtual void Back() override
		{
			if (bMore)
			{
				Turn(false);
				return;
			}
			SBCPage::Back();
		}

		void Turn(bool bToMore)
		{
			bMore = bToMore;
			bSure = bSureJob = false;
			Saved = 0;
			FocusLater(bMore ? TEXT("back") : TEXT("more"));
			RebuildLater();
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			const TSharedRef<SScrollBox> List = Scroll(bMore ? TEXT("rest") : TEXT("lines"));
			const auto Line = [this, &List](FName Key, const TCHAR* Label, TFunction<void()> Press)
			{
				List->AddSlot().Padding(0.f, 0.f, 12.f, 1.f)[ Button(Key, Words(Label, EFace::Head, 19.f), MoveTemp(Press)) ];
			};
			const auto Open = [Weak](EBCUIPage Page) { return [Weak, Page]() { Weak->OpenPage(Page); }; };
			const UBCOnlineServiceBase* Online = UI()->GetOnline();
			const bool bHost = Online && (Online->GetState() == EBCOnlineState::Hosting || Online->GetState() == EBCOnlineState::Offline);
			if (!bMore)
			{
				// What somebody expects who presses Esc for the first time, and nothing else.
				Line(TEXT("resume"), TEXT("Continue"), [Weak]() { Weak->ClosePage(EBCUIPage::None); });
				if (UI()->HasChoice())
				{
					Line(TEXT("answer"), UI()->GetChoice().bOnlyAsked ? TEXT("Ways out of jail") : TEXT("Answer the question"), Open(EBCUIPage::Choice));
				}
				if (UI()->HasOffer())
				{
					Line(TEXT("offer"), TEXT("Look at the new job"), Open(EBCUIPage::Briefing));
				}
				Line(TEXT("journal"), TEXT("Jobs"), Open(EBCUIPage::Journal));
				Line(TEXT("map"), TEXT("Map"), Open(EBCUIPage::Map));
				Line(TEXT("settings"), TEXT("Settings"), Open(EBCUIPage::Settings));
				Line(TEXT("keys"), TEXT("Keys"), Open(EBCUIPage::Keys));
				Line(TEXT("more"), TEXT("More"), [this]() { Turn(true); });
				Line(TEXT("leave"), !bSure ? (bHost ? TEXT("Save and leave") : TEXT("Leave the game")) : Saved < 0 ? TEXT("Couldn't save. Leave anyway?") : TEXT("Press again to leave"), [this, Weak, bHost]()
				{
					if (!bSure)
					{
						bSure = true;
						RebuildLater();
						return;
					}
					UBCOnlineServiceBase* Service = Weak->GetOnline();
					if (bHost && Saved >= 0 && !(Service && Service->SaveGame()))
					{
						// Nobody loses an evening because the disk is full: said once, and the next press leaves.
						Saved = -1;
						Weak->PlaySound(TEXT("ui_error"));
						RebuildLater();
						return;
					}
					Weak->LeaveGame();
				});
			}
			else
			{
				Line(TEXT("back"), TEXT("Back"), [this]() { Turn(false); });
				Line(TEXT("crew"), TEXT("Friends and game code"), Open(EBCUIPage::Crew));
				Line(TEXT("pockets"), TEXT("What you carry"), Open(EBCUIPage::Pockets));
				const IBCWalletInterface* Pockets = IBCWalletInterface::Get(UI()->GetLocalState());
				if (!BCTestMap::IsTownGame(UI()->GetPlayWorld()) || (Pockets && Pockets->CountItem(TEXT("newspaper")) > 0))
				{
					// In the small game one has to buy it first.
					Line(TEXT("news"), TEXT("Read your newspaper"), Open(EBCUIPage::Newspaper));
				}
				const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(UI()->GetPlayWorld());
				if (Economy && !Economy->GetPlan().Place.IsNone())
				{
					Line(TEXT("plan"), TEXT("Plan of the robbery"), [Weak]()
					{
						Weak->ClosePage(EBCUIPage::None);
						if (IBCWalletInterface* Wallet = IBCWalletInterface::Get(Weak->GetLocalState()))
						{
							Wallet->RequestOpenPlan();
						}
					});
				}
				const IBCMissionsInterface* Work = IBCMissionsInterface::Get(UI()->GetPlayWorld());
				FBCMissionView Job;
				if (Work && Work->GetMissionView(UI()->GetLocalState(), Job) && !Job.Id.IsNone() && !Job.bEncounter)
				{
					const FName JobId = Job.Id;
					Line(TEXT("stopjob"), bSureJob ? TEXT("Press again to stop") : UI()->IsAlone() ? TEXT("Stop this job") : TEXT("Leave this job"), [this, Weak, JobId]()
					{
						if (!bSureJob)
						{
							bSureJob = true;
							RebuildLater();
							return;
						}
						Weak->ClosePage(EBCUIPage::None);
						Weak->RunAction(TEXT("mission.quit"), JobId);
					});
				}
				const IBCLawInterface* Law = IBCLawInterface::Get(UI()->GetPlayWorld());
				const IBCCombatantInterface* Body = IBCCombatantInterface::Get(UI()->GetPerson());
				if (Law && Body && Law->GetHeat(UI()->GetLocalState()) >= 1.f && Body->GetCondition() == EBCCondition::Able)
				{
					Line(TEXT("surrender"), TEXT("Put your hands up for the police"), [Weak]()
					{
						Weak->ClosePage(EBCUIPage::None);
						if (IBCCombatantInterface* Hands = IBCCombatantInterface::Get(Weak->GetPerson()))
						{
							Hands->RequestSurrender(true);
						}
					});
				}
				Line(TEXT("photo"), TEXT("Photo mode"), [Weak]()
				{
					Weak->ClosePage(EBCUIPage::None);
					Weak->OpenPage(EBCUIPage::Photo);
				});
				if (bHost)
				{
					Line(TEXT("save"), Saved == 0 ? TEXT("Save the game now") : Saved > 0 ? TEXT("The game is saved") : TEXT("The game couldn't be saved"), [this, Weak]()
					{
						UBCOnlineServiceBase* Service = Weak->GetOnline();
						Saved = Service && Service->SaveGame() ? 1 : -1;
						Weak->PlaySound(Saved > 0 ? TEXT("ui_stamp") : TEXT("ui_error"));
						RebuildLater();
					});
				}
				Line(TEXT("morekeys"), TEXT("More keys"), Open(EBCUIPage::MoreKeys));
				Line(TEXT("note"), TEXT("Tell us what's wrong here"), [Weak]()
				{
					const TSharedPtr<FBCNotes> Notes = Weak->GetNotes();
					// The picture is of the game, not of this page.
					Weak->ClosePage(EBCUIPage::None);
					if (Notes.IsValid())
					{
						Notes->Begin();
					}
				});
			}
			SetFirst(TEXT("resume"));

			const UWorld* Here = UI()->GetPlayWorld();
			const FString Note = Here && Here->GetNetMode() == NM_Client ? FString(TEXT("If you leave, your money and your things stay in your friend's game. Join that game again on this computer, and you get them back.")) : UI()->IsAlone() ? (UI()->GetSetting(TEXT("game.pause_alone"), 1.f) > 0.5f ? FString(TEXT("The game is paused until you go back.")) : FString(TEXT("The game keeps going while you read this page.")))
				: FString(TEXT("Your friends are still playing. The game keeps going while you read this page, so stand somewhere safe."));
			const FBCHudData& Hud = UI()->GetHud();
			const TSharedRef<SVerticalBox> Facts = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words(Hud.ClockText, EFace::Bold, 16.f) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)[ Words(Hud.Street.IsEmpty() ? Hud.PlaceName : Hud.Street, EFace::Text, 14.f) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)[ Words(TEXT("Money: ") + Money(Hud.Money), EFace::Text, 14.f) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f)[ Rule() ];
			if (const IBCMissionsInterface* Missions = BCTestMap::IsLeftOut(UI()->GetPlayWorld(), TEXT("fame")) ? nullptr : IBCMissionsInterface::Get(UI()->GetPlayWorld()))
			{
				Facts->AddSlot().AutoHeight()[ Words(FString::Printf(TEXT("Fame: %d of 100. This is how well known you are.\nSympathy: %d of 100. This is how much ordinary people like you."), FMath::RoundToInt32(Missions->GetFame()), FMath::RoundToInt32(Missions->GetSympathy())), EFace::Text, 14.f, Ink, ETextJustify::Left, true) ];
			}
			if (Hud.bObjective)
			{
				Facts->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[ Words(TEXT("What to do next"), EFace::Text, 13.f, Faded) ];
				Facts->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)[ Words(Hud.Objective.Title, EFace::Head, 18.f, Red, ETextJustify::Left, true) ];
				Facts->AddSlot().AutoHeight()[ Words(Hud.Objective.Text, EFace::Text, 14.f, Ink, ETextJustify::Left, true) ];
			}
			const FString Code = Online ? Online->GetCode() : FString();
			if (!Code.IsEmpty())
			{
				Facts->AddSlot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)[ Words(TEXT("Friends type this code to join you"), EFace::Text, 13.f, Faded) ];
				Facts->AddSlot().AutoHeight()[ Words(Code, EFace::Head, 34.f) ];
			}
			const bool bStopped = UI()->IsAlone() && UI()->GetSetting(TEXT("game.pause_alone"), 1.f) > 0.5f;
			const TSharedRef<SScrollBox> Side = Scroll(TEXT("facts"));
			Side->AddSlot()[ Facts ];
			return Sheet(1020.f, 720.f, bMore ? TEXT("MORE") : bStopped ? TEXT("PAUSED") : TEXT("MENU"), Note, Columns(List, Side, 0.52f), KeyHint(TEXT("MenuBack"), bMore ? TEXT("Back") : TEXT("Back to the game")));
		}

	private:
		int32 Saved = 0;
		bool bSureJob = false;
		bool bMore = false;
		bool bSure = false;
	};

	// ---------------------------------------------------------------- map

	class SBCMapPage : public SBCPage
	{
	protected:
		virtual void Prepare() override
		{
			Map = SNew(SBCMap, *UI()).Small(false);
		}

		virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override
		{
			return FReply::Handled().SetUserFocus(Map.ToSharedRef(), InFocusEvent.GetCause());
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TSharedRef<SVerticalBox> Side = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("MAP"), EFace::Head, 26.f) ]
				+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("You're pointing at"), EFace::Text, 13.f, Faded) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
				[
					SNew(SBox).MinDesiredHeight(48.f)[ LiveWords([Weak = TWeakPtr<SBCMap>(Map)]() { const TSharedPtr<SBCMap> Pinned = Weak.Pin(); return Pinned.IsValid() ? Pinned->GetUnderPointer() : FString(); }, EFace::Bold, 15.f, Ink, ETextJustify::Left, true) ]
				]
				+ SVerticalBox::Slot().AutoHeight()[ Rule() ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 6.f)[ Words(TEXT("Jobs you can do now"), EFace::Bold, 15.f) ];
			const TWeakPtr<SBCMap> WeakMap = Map;
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			int32 Jobs = 0;
			for (const bool bStoryFirst : { true, false })
			{
				for (const FBCUIMarker& Marker : UI()->GetHud().Markers)
				{
					if (Marker.Card.Title.IsEmpty() || Marker.Card.bStory != bStoryFirst)
					{
						continue;
					}
					++Jobs;
					const FVector Place = Marker.Position;
					const FName Id = Marker.Id;
					Side->AddSlot().AutoHeight()
					[
						Button(FName(*(TEXT("job_") + Id.ToString())),
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)[ Picture(JobIcon(Marker.Card.bStory), 24.f, 24.f) ]
							+ SHorizontalBox::Slot().FillWidth(1.f)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()[ Words((Marker.Card.bStory ? TEXT("STORY: ") : TEXT("SIDE JOB: ")) + Marker.Card.Title, EFace::Bold, 14.f, Ink, ETextJustify::Left, true) ]
								+ SVerticalBox::Slot().AutoHeight()[ Words(Marker.Card.Giver + TEXT(", ") + Distance(FVector::Dist2D(Place, UI()->GetHud().Place)), EFace::Text, 13.f, Ink, ETextJustify::Left, true) ]
							],
							[WeakMap, Weak, Place, Id]()
							{
								// The same button twice must not take the mark away again.
								if (Weak.IsValid() && Weak->GetHud().Markers.ContainsByPredicate([Id](const FBCUIMarker& One) { return One.Id == Id && !One.bEdge; }))
								{
									Weak->RunAction(TEXT("journal.track"), Id);
								}
								if (const TSharedPtr<SBCMap> Pinned = WeakMap.Pin())
								{
									Pinned->CentreOn(Place);
								}
							}, true)
					];
				}
			}
			if (Jobs == 0)
			{
				Side->AddSlot().AutoHeight()[ Words(UI()->GetHud().bObjective ? TEXT("You are in the middle of a job. Follow the red line to the yellow mark.") : TEXT("None at the moment."), EFace::Text, 14.f, Ink, ETextJustify::Left, true) ];
			}
			Side->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 6.f)[ Words(TEXT("You and your friends"), EFace::Bold, 15.f) ];
			for (const FBCCrewView& Member : UI()->GetHud().Crew)
			{
				const FVector Place = Member.Place;
				const FString Label = FString::Printf(TEXT("%d  %s%s"), Member.Slot + 1, *Member.Name, Member.bLocal ? TEXT(" (you)") : TEXT(""));
				Side->AddSlot().AutoHeight()
				[
					Button(FName(TEXT("crew"), Member.PlayerId + 1),
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[ Picture(TEXT("i_player"), 18.f, 18.f, CrewColour(Member.Slot)) ]
						+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(Label, EFace::Text, 14.f) ],
						[WeakMap, Place]() { if (const TSharedPtr<SBCMap> Pinned = WeakMap.Pin()) { Pinned->CentreOn(Place); } }, Member.bHasPlace)
				];
			}
			Side->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 6.f)[ Rule() ];
			Side->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ Words(TEXT("What the marks mean"), EFace::Bold, 15.f) ];
			struct FJobSign { FName Icon; const TCHAR* Text; };
			const FJobSign JobSigns[] = { { JobIcon(true), TEXT("STORY: the main story") }, { JobIcon(false), TEXT("SIDE JOB: extra work for money") }, { FName(TEXT("i_goal")), TEXT("Where your job goes on") } };
			for (const FJobSign& Sign : JobSigns)
			{
				Side->AddSlot().AutoHeight().Padding(0.f, 2.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)[ Picture(Sign.Icon, 24.f, 24.f) ]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Words(Sign.Text, EFace::Bold, 14.f, Ink, ETextJustify::Left, true) ]
				];
			}
			struct FSign { const TCHAR* Icon; const TCHAR* Text; };
			static const FSign Signs[] = {
				{ TEXT("i_safehouse"), TEXT("Hideout or place to sleep") }, { TEXT("i_bank"), TEXT("Bank") },
				{ TEXT("i_shop"), TEXT("Shop") }, { TEXT("i_garage"), TEXT("Garage") }, { TEXT("i_money"), TEXT("Buys stolen goods") }, { TEXT("i_doctor"), TEXT("Doctor") }, { TEXT("i_police"), TEXT("Police") }, { TEXT("i_station"), TEXT("Railroad station") } };
			for (const FSign& Sign : Signs)
			{
				Side->AddSlot().AutoHeight().Padding(0.f, 2.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f, 10.f, 0.f)[ Picture(Sign.Icon, 18.f, 18.f, Ink) ]
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(Sign.Text, EFace::Text, 14.f) ]
				];
			}
			const bool bPad = UI()->IsGamepad();
			Side->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 12.f)
			[
				Words(bPad ? TEXT("Left stick: move the map.\nRight stick: zoom.\nA: put a flag where you want to go. Your friends can see it too.\nX: remove the flag.")
					: TEXT("Drag: move the map.\nMouse wheel, + or -: zoom.\nClick: put a flag where you want to go. Your friends can see it too. Click the flag to remove it.\nH: show where you are."), EFace::Text, 13.f, Ink, ETextJustify::Left, true)
			];
			Side->AddSlot().AutoHeight()[ KeyHint(TEXT("MenuBack"), TEXT("Back")) ];
			const TSharedRef<SScrollBox> Legend = Scroll();
			Legend->AddSlot()[ Side ];

			return SNew(SOverlay)
				+ SOverlay::Slot()[ SNew(SImage).Image(Brush(TEXT("ink"))) ]
				+ SOverlay::Slot().Padding(30.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Map.ToSharedRef() ]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBox).WidthOverride(320.f * FMath::Max(1.f, GetTextScale()))
						[
							SNew(SBorder).BorderImage(Brush(TEXT("paper"))).Padding(FMargin(22.f, 20.f))[ Legend ]
						]
					]
				];
		}

	private:
		TSharedPtr<SBCMap> Map;
	};

	// ---------------------------------------------------------------- journal

	class SBCJournalPage : public SBCPage
	{
	protected:
		virtual void Prepare() override
		{
			Read();
		}

		virtual void Refresh(float DeltaTime) override
		{
			Wait -= DeltaTime;
			if (Wait <= 0.f)
			{
				Wait = 1.f;
				const uint32 Before = Sum;
				Read();
				if (Sum != Before)
				{
					RebuildLater();
				}
			}
		}

		virtual void Step(int32 Direction) override
		{
			// Story and side jobs are one page with two headings.
			Tab = 1 + (Tab - 1 + 4 + Direction) % 4;
			Shown = NAME_None;
			FocusLater(NAME_None);
			RebuildLater();
		}

		void Read()
		{
			Entries.Reset();
			const APlayerController* Controller = UI()->GetController();
			UI()->VisitProviders([this, Controller](IBCUIProvider& Provider) { Provider.GetUIJournal(Controller, Entries); return false; });
			// What is going on first, what is over last
			Entries.StableSort([](const FBCUIJournalEntry& A, const FBCUIJournalEntry& B)
			{
				const auto Rank = [](EBCUIJournalState State) { return State == EBCUIJournalState::Active ? 0 : State == EBCUIJournalState::Open ? 1 : State == EBCUIJournalState::Failed ? 2 : 3; };
				const int32 Main = (A.Kind == EBCUIJournalKind::Story ? 0 : 1) - (B.Kind == EBCUIJournalKind::Story ? 0 : 1);
				return Main != 0 ? Main < 0 : Rank(A.State) < Rank(B.State);
			});
			Sum = Entries.Num();
			for (const FBCUIJournalEntry& Entry : Entries)
			{
				Sum = HashCombine(Sum, HashCombine(GetTypeHash(Entry.Id), HashCombine(GetTypeHash(Entry.Body + Entry.Card.WhyNot), static_cast<uint32>(Entry.State) * 2 + (Entry.bTracked ? 1 : 0))));
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			static const TArray<FString> Names = { TEXT("Story"), TEXT("Story and side jobs"), TEXT("People"), TEXT("Things found"), TEXT("Numbers") };
			const TSharedRef<SScrollBox> List = Scroll(FName(TEXT("journal"), Tab + 1));
			const FBCUIJournalEntry* Open = nullptr;
			int32 Count = 0;
			const bool bJobs = Tab == 1;
			int32 Heading = 0;
			for (const FBCUIJournalEntry& Entry : Entries)
			{
				const bool bMain = Entry.Kind == EBCUIJournalKind::Story;
				if (static_cast<int32>(Entry.Kind) != Tab && !(bJobs && bMain))
				{
					continue;
				}
				if (bJobs && Heading != (bMain ? 1 : 2))
				{
					Heading = bMain ? 1 : 2;
					List->AddSlot().Padding(0.f, Count > 0 ? 16.f : 0.f, 12.f, 4.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)[ Picture(JobIcon(bMain), 28.f, 28.f) ]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Words(bMain ? TEXT("STORY") : TEXT("SIDE JOBS"), EFace::Head, 19.f) ]
					];
				}
				++Count;
				if (Shown.IsNone())
				{
					Shown = Entry.Id;
				}
				const FName Id = Entry.Id;
				Open = Id == Shown ? &Entry : Open;
				const TCHAR* Mark = Entry.State == EBCUIJournalState::Done ? TEXT("\u2713 ") : Entry.State == EBCUIJournalState::Failed ? TEXT("\u00d7 ") : Entry.State == EBCUIJournalState::Active ? TEXT("\u2605 ") : TEXT("");
				List->AddSlot().Padding(0.f, 0.f, 12.f, 1.f)
				[
					Button(Id,
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Words(Mark + Entry.Title, EFace::Bold, 15.f, Entry.State == EBCUIJournalState::Done ? Faded : Ink, ETextJustify::Left, true) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words(Entry.State == EBCUIJournalState::Done || Entry.Card.Title.IsEmpty() ? Entry.Date : !Entry.Card.WhyNot.IsEmpty() ? Entry.Card.WhyNot : Entry.bTracked ? FString(TEXT("The red line on the map leads there")) : Entry.Card.Giver, EFace::Text, 13.f, Faded, ETextJustify::Left, true) ],
						[this, Id]() { Track(Id); }, true, EBCButton::Line, [this, Id]()
						{
							if (Shown != Id)
							{
								Shown = Id;
								ReplayAsked = NAME_None;
								RebuildLater();
							}
						}, Id == Shown)
				];
			}
			if (Count == 0)
			{
				static const TCHAR* Empty[] = { TEXT("The story hasn't started yet."), TEXT("Nobody has offered you a job yet. Talk to people in cafes, barber shops and garages."), TEXT("You haven't met anybody important yet."), TEXT("You haven't found anything worth keeping yet."), TEXT("There's nothing to count yet.") };
				List->AddSlot()[ Words(Empty[Tab], EFace::Text, 14.f, Faded, ETextJustify::Left, true) ];
			}
			SetFirst(Shown);

			const TSharedRef<SScrollBox> Right = Scroll(FName(*(TEXT("entry_") + Shown.ToString())));
			if (Open)
			{
				const FName Id = Open->Id;
				Right->AddSlot()[ Words(Open->Title, EFace::Head, 27.f, Ink, ETextJustify::Left, true) ];
				Right->AddSlot().Padding(0.f, 2.f, 0.f, 10.f)[ Words(!Open->Card.Title.IsEmpty() ? FString(Open->Card.bStory ? TEXT("STORY") : TEXT("SIDE JOB")) : Open->Date, EFace::Bold, 14.f, Faded) ];
				if (!Open->Card.Title.IsEmpty())
				{
					const FBCUIJobCard& Card = Open->Card;
					const FVector Giver = FindPlace(Open->LocationId);
					const auto Fact = [&Right](const TCHAR* Name, const FString& Value, const FLinearColor& Colour = Ink)
					{
						if (!Value.IsEmpty())
						{
							Right->AddSlot().Padding(0.f, 0.f, 0.f, 4.f)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(92.f)[ Words(Name, EFace::Bold, 15.f, Faded) ] ]
								+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(Value, EFace::Text, 15.f, Colour, ETextJustify::Left, true) ]
							];
						}
					};
					Fact(TEXT("From"), Card.Giver);
					Fact(TEXT("Where"), Giver.IsZero() ? Card.Where : Card.Where + TEXT(", ") + Distance(FVector::Dist2D(Giver, UI()->GetHud().Place)) + TEXT(" away"));
					Fact(TEXT("Takes"), Card.Length);
					Fact(TEXT("Pays"), Card.Pay);
					Fact(TEXT("How"), UI()->FillKeys(Card.How));
					Fact(TEXT("Not now"), Card.WhyNot, Red);
					Right->AddSlot().Padding(0.f, 6.f, 0.f, 10.f)[ Rule() ];
				}
				if (HasPicture(FName(*(TEXT("p_") + Id.ToString()))))
				{
					Right->AddSlot().Padding(0.f, 0.f, 0.f, 10.f).HAlign(HAlign_Left)[ Picture(FName(*(TEXT("p_") + Id.ToString())), 160.f, 200.f) ];
				}
				Right->AddSlot()[ Words(Open->Body, EFace::Text, 15.f, Ink, ETextJustify::Left, true) ];
				if (Open->Medals.Num() > 0)
				{
					Right->AddSlot().Padding(0.f, 12.f)[ Rule() ];
					for (const FString& Medal : Open->Medals)
					{
						Right->AddSlot()[ Words(TEXT("\u2605 ") + Medal, EFace::Text, 13.f, Ink, ETextJustify::Left, true) ];
					}
				}
				if (!Open->History.IsEmpty())
				{
					Right->AddSlot().Padding(0.f, 14.f, 0.f, 0.f)[ Rule() ];
					Right->AddSlot().Padding(0.f, 8.f, 0.f, 2.f)[ Words(TEXT("What really happened"), EFace::Bold, 13.f, Faded) ];
					Right->AddSlot()[ Words(Open->History, EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
				}
				const FVector Place = FindPlace(Open->LocationId);
				if (!Open->LocationId.IsNone() && !Place.IsZero() && Tab != 1)
				{
					const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
					Right->AddSlot().Padding(0.f, 16.f, 0.f, 0.f).HAlign(HAlign_Left)
					[
						TextButton(TEXT("mark"), TEXT("Show me the way there"), [Weak, Place]() { Weak->SetWaypoint(Place); })
					];
				}
				if (Open->bCanReplay && Tab < 2)
				{
					const bool bAsked = ReplayAsked == Id;
					const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
					Right->AddSlot().Padding(0.f, 16.f, 0.f, 0.f).HAlign(HAlign_Left)
					[
						TextButton(TEXT("replay"), bAsked ? TEXT("Yes, play it again") : TEXT("Play this again"), [this, Weak, Id, bAsked]()
						{
							if (!bAsked)
							{
								ReplayAsked = Id;
								RebuildLater();
								return;
							}
							ReplayAsked = NAME_None;
							// The page goes first: the world it belongs to may be gone right after.
							Weak->ClosePage(EBCUIPage::None);
							Weak->RunAction(TEXT("journal.replay"), Id);
						})
					];
					Right->AddSlot()[ Words(bAsked ? TEXT("Play this again? The game will save first and then reload.") : TEXT("Nothing you do in it will change your story. You only keep new medals."), EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
				}
				if (Open->State == EBCUIJournalState::Active && Id != TEXT("legend_look"))
				{
					Right->AddSlot().Padding(0.f, 8.f, 0.f, 0.f)[ Words(TEXT("You are doing this now. The yellow mark shows where it goes on. To stop it, press \"Stop this job\" in the menu."), EFace::Bold, 14.f, Ink, ETextJustify::Left, true) ];
				}
				else if (Open->State != EBCUIJournalState::Done && Tab < 2 && Id != TEXT("legend_look") && Open->bTracked)
				{
					Right->AddSlot().Padding(0.f, 8.f, 0.f, 0.f)[ Words(TEXT("You have chosen this one. The red line on the map leads there."), EFace::Bold, 14.f, Ink, ETextJustify::Left, true) ];
				}
				else if (Open->State != EBCUIJournalState::Done && Tab < 2 && !(Open->Card.WhyNot == TEXT("Finish the bank job first.")))
				{
					Right->AddSlot().Padding(0.f, 8.f, 0.f, 0.f).HAlign(HAlign_Left)
					[
						TextButton(TEXT("track"), Id == TEXT("legend_look") ? TEXT("Look again") : TEXT("Show me the way there"), [this, Id]() { Track(Id); })
					];
				}
			}
			return Sheet(1240.f, 820.f, Tab == 1 ? TEXT("JOBS") : TEXT("JOURNAL"), FString(),
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[ Tabs(TArray<FString>(Names.GetData() + 1, Names.Num() - 1), Tab - 1, [this](int32 Index) { Step(Index + 1 - Tab); }) ]
				+ SVerticalBox::Slot().FillHeight(1.f)[ Columns(List, Right, 0.38f) ],
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuPrevious"), TEXT("Previous page")) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuNext"), TEXT("Next page")) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuBack"), TEXT("Back")) ]);
		}

	private:
		/** The mission whose button was pressed once. */
		FName ReplayAsked;

		void Track(FName Id)
		{
			// A second press on the chosen one must not take its mark away.
			const FBCUIJournalEntry* Entry = Entries.FindByPredicate([Id](const FBCUIJournalEntry& One) { return One.Id == Id; });
			if (Tab < 2 && Entry && !Entry->bTracked && Entry->State != EBCUIJournalState::Done)
			{
				UI()->RunAction(TEXT("journal.track"), Id);
				Wait = 0.15f;
			}
		}

		FVector FindPlace(FName Location) const
		{
			const TSharedPtr<FBCMapData>& Map = UI()->GetMap();
			const FBCMapPlace* Place = Map.IsValid() && !Location.IsNone() ? Map->FindPlace(Location) : nullptr;
			return Place ? FBCMapData::ToWorld(Place->Position) : FVector::ZeroVector;
		}

		TArray<FBCUIJournalEntry> Entries;
		uint32 Sum = 0;
		FName Shown;
		int32 Tab = 1;
		float Wait = 0.f;
	};

	// ---------------------------------------------------------------- newspaper

	class SBCNewsPage : public SBCPage
	{
	protected:
		virtual void Prepare() override
		{
			TArray<FBCUIArticle> All;
			const APlayerController* Controller = UI()->GetController();
			// The residents' news is asked for directly, because only there every story has the name of its paper.
			if (const IBCLifeInterface* Life = IBCLifeInterface::Get(UI()->GetPlayWorld()))
			{
				TArray<FBCNewsStory> Stories;
				Life->GetNews(NAME_None, 60, Stories);
				TSet<FString> Led;
				for (const FBCNewsStory& Printed : Stories)
				{
					FBCUIArticle& Article = All.AddDefaulted_GetRef();
					Article.Headline = Printed.Headline;
					Article.Body = Printed.Body;
					Article.Paper = Printed.Paper;
					Article.Day = Printed.Day;
					// They come most important first
					const FString Front = FString::Printf(TEXT("%s %d"), *Printed.Paper, Printed.Day);
					Article.bLead = !Led.Contains(Front);
					Led.Add(Front);
				}
			}
			UI()->VisitProviders([&All, Controller](IBCUIProvider& Provider)
			{
				if (!Cast<IBCLifeInterface>(Cast<UObject>(&Provider)))
				{
					Provider.GetUIArticles(Controller, All);
				}
				return false;
			});
			for (FBCUIArticle& Article : All)
			{
				if (Article.Paper.IsEmpty())
				{
					Article.Paper = TEXT("The Dallas Dispatch");
				}
				Papers.AddUnique(Article.Paper);
			}
			Articles = MoveTemp(All);
			FindDays();
		}

		void FindDays()
		{
			Days.Reset();
			for (const FBCUIArticle& Article : Articles)
			{
				if (Papers.IsValidIndex(Paper) && Article.Paper == Papers[Paper])
				{
					Days.AddUnique(Article.Day);
				}
			}
			Days.Sort([](int32 A, int32 B) { return A > B; });
			Issue = 0;
		}

		virtual void Step(int32 Direction) override
		{
			const int32 New = FMath::Clamp(Issue - Direction, 0, FMath::Max(0, Days.Num() - 1));
			if (New != Issue)
			{
				Issue = New;
				UI()->PlaySound(TEXT("paper"));
				RebuildLater();
			}
		}

		/** What pays for the paper: advertisements where a column is short, a strip along the foot. */
		void PrintAdvertisements(int32 Day, TSharedPtr<SVerticalBox> (&Column)[3], int32 (&Filled)[3], SScrollBox& Foot)
		{
			TArray<FBCSignPicture> Pictures;
			if (const UBCSignServiceBase* Signs = UBCSignServiceBase::Get(UI()->GetPlayWorld()))
			{
				Signs->GetPress(Papers[Paper], Day, 3, Pictures);
			}
			Plates.Reset();
			PlatePages.Reset();
			for (const FBCSignPicture& Print : Pictures)
			{
				UTexture2D* Leaf = Cast<UTexture2D>(Print.Texture.TryLoad());
				const FVector2D Part = Print.UV.GetSize();
				if (!Leaf || Part.X <= 0.0 || Part.Y <= 0.0)
				{
					continue;
				}
				const float Shape = static_cast<float>(Part.Y * Leaf->GetSizeY() / (Part.X * Leaf->GetSizeX()));
				const float Wide = Print.bStrip ? FMath::Min(1080.f, 300.f / FMath::Max(Shape, 0.05f)) : FMath::Min(320.f, 420.f / FMath::Max(Shape, 0.05f));
				const TSharedRef<FSlateBrush> Plate = MakeShared<FSlateBrush>();
				Plate->SetResourceObject(Leaf);
				Plate->ImageSize = FVector2f(Wide, Wide * Shape);
				Plate->DrawAs = ESlateBrushDrawType::Image;
				Plate->SetUVRegion(FBox2f(FVector2f(static_cast<float>(Print.UV.Min.X), static_cast<float>(Print.UV.Min.Y)), FVector2f(static_cast<float>(Print.UV.Max.X), static_cast<float>(Print.UV.Max.Y))));
				Plates.Add(Plate);
				PlatePages.Emplace(Leaf);
				const TSharedRef<SWidget> Image = SNew(SBox).WidthOverride(Wide).HeightOverride(Wide * Shape)[ SNew(SImage).Image(&Plate.Get()) ];
				if (Print.bStrip)
				{
					Foot.AddSlot().HAlign(HAlign_Center).Padding(0.f, 16.f, 0.f, 4.f)[ Image ];
					continue;
				}
				const int32 Best = Filled[2] <= Filled[1] && Filled[2] <= Filled[0] ? 2 : Filled[1] <= Filled[0] ? 1 : 0;
				Column[Best]->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)[ Image ];
				Filled[Best] += FMath::RoundToInt32(Wide * Shape * 2.6f);
			}
		}

		/** Papers are kept by the day they were lived on; the calendar may have waited since. */
		int32 DateOf(int32 Day) const
		{
			const UWorld* World = UI()->GetPlayWorld();
			const ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
			return State ? State->GetDateOfDay(Day) : Day;
		}

		TSharedRef<SWidget> Story(const FBCUIArticle& Article, float Size, float BodySize)
		{
			const TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words(Article.Headline.ToUpper(), Article.bNotice ? EFace::Bold : EFace::Head, Size, Ink, Article.bNotice ? ETextJustify::Center : ETextJustify::Left, true) ];
			const FName Portrait(*(TEXT("p_") + Article.Picture.ToString()));
			if (!Article.Picture.IsNone() && HasPicture(Portrait))
			{
				Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f)[ Picture(Portrait, 144.f, 180.f) ];
			}
			Box->AddSlot().AutoHeight().Padding(0.f, 5.f, 0.f, 0.f)[ Words(Article.Body, EFace::Text, BodySize, Ink, Article.bNotice ? ETextJustify::Center : ETextJustify::Left, true) ];
			if (Article.bNotice)
			{
				return SNew(SBorder).BorderImage(Brush(TEXT("frame"))).BorderBackgroundColor(Ink).Padding(FMargin(18.f, 14.f))[ Box ];
			}
			return Box;
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const int32 Day = Days.IsValidIndex(Issue) ? Days[Issue] : 0;
			TArray<const FBCUIArticle*> Today;
			const FBCUIArticle* Lead = nullptr;
			for (const FBCUIArticle& Article : Articles)
			{
				if (Article.Day == Day && Papers.IsValidIndex(Paper) && Article.Paper == Papers[Paper])
				{
					if (!Lead && Article.bLead)
					{
						Lead = &Article;
					}
					else
					{
						Today.Add(&Article);
					}
				}
			}
			if (!Lead && Today.Num() > 0)
			{
				Lead = Today[0];
				Today.RemoveAt(0);
			}

			const TSharedRef<SVerticalBox> Page = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words(Papers.IsValidIndex(Paper) ? Papers[Paper].ToUpper() : FString(TEXT("THE DALLAS DISPATCH")), EFace::Head, 50.f, Ink, ETextJustify::Center) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f)[ Rule() ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(Days.Num() > 0 ? BCDates::LongText(BCDates::OfDay(DateOf(Day))) : UI()->GetHud().ClockText, EFace::Text, 13.f) ]
					+ SHorizontalBox::Slot().AutoWidth()[ Words(TEXT("City Edition"), EFace::Bold, 13.f) ]
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(TEXT("Two cents"), EFace::Text, 13.f, Ink, ETextJustify::Right) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 10.f)[ Rule(true) ];
			if (Lead)
			{
				Page->AddSlot().AutoHeight()[ Words(Lead->Headline.ToUpper(), EFace::Head, 38.f, Ink, ETextJustify::Center, true) ];
				Page->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 10.f)[ Rule() ];
			}
			// Three columns. The lead story takes the first, the others go where there is most room.
			TSharedPtr<SVerticalBox> Column[3];
			int32 Filled[3] = { 0, 0, 0 };
			const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Row->AddSlot().FillWidth(1.f).Padding(Index ? 14.f : 0.f, 0.f, Index < 2 ? 14.f : 0.f, 0.f)[ SAssignNew(Column[Index], SVerticalBox) ];
				if (Index < 2)
				{
					Row->AddSlot().AutoWidth()[ SNew(SBox).WidthOverride(1.f)[ SNew(SImage).Image(Solid()).ColorAndOpacity(FSlateColor(Ink)) ] ];
				}
			}
			// A day with little news is set in larger letters, so that the page is not mostly empty paper.
			int32 Letters = Lead ? Lead->Body.Len() : 0;
			for (const FBCUIArticle* Article : Today)
			{
				Letters += Article->Body.Len();
			}
			const float Type = Letters < 1500 ? 1.25f : 1.f;
			if (Lead)
			{
				const FName Portrait(*(TEXT("p_") + Lead->Picture.ToString()));
				if (!Lead->Picture.IsNone() && HasPicture(Portrait))
				{
					Column[0]->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 6.f)[ Picture(Portrait, 192.f, 240.f) ];
					Filled[0] += 500;
				}
				Column[0]->AddSlot().AutoHeight()[ Words(Lead->Body, EFace::Text, 14.f * Type, Ink, ETextJustify::Left, true) ];
				Filled[0] += Lead->Body.Len() + 100;
			}
			for (const FBCUIArticle* Article : Today)
			{
				const int32 Best = Filled[1] <= Filled[2] ? (Filled[0] < Filled[1] ? 0 : 1) : (Filled[0] < Filled[2] ? 0 : 2);
				Column[Best]->AddSlot().AutoHeight().Padding(0.f, Filled[Best] > 0 ? 14.f : 0.f, 0.f, 0.f)[ Story(*Article, (Article->bNotice ? 14.f : 19.f) * Type, 13.f * Type) ];
				Filled[Best] += Article->Body.Len() + Article->Headline.Len() * 3 + 120;
			}
			if (!Lead)
			{
				Column[1]->AddSlot().AutoHeight()[ Words(TEXT("No newspaper has come out yet. The next one is printed in the morning."), EFace::Text, 14.f, Faded, ETextJustify::Center, true) ];
			}
			const TSharedRef<SScrollBox> Whole = Scroll(FName(*FString::Printf(TEXT("issue_%d_%d"), Paper, Issue)));
			Whole->AddSlot()[ Row ];
			if (Lead)
			{
				PrintAdvertisements(Day, Column, Filled, *Whole);
			}
			Page->AddSlot().FillHeight(1.f)[ Whole ];
			const TSharedRef<SHorizontalBox> Foot = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ TextButton(TEXT("older"), TEXT("The day before"), [this]() { Step(-1); }, Issue + 1 < Days.Num(), EBCButton::Line, 14.f) ]
				+ SHorizontalBox::Slot().AutoWidth()[ TextButton(TEXT("newer"), TEXT("The day after"), [this]() { Step(1); }, Issue > 0, EBCButton::Line, 14.f) ]
				+ SHorizontalBox::Slot().AutoWidth()[ TextButton(TEXT("other"), TEXT("Another newspaper"), [this]()
				{
					Paper = (Paper + 1) % FMath::Max(1, Papers.Num());
					FindDays();
					UI()->PlaySound(TEXT("paper"));
					RebuildLater();
				}, Papers.Num() > 1, EBCButton::Line, 14.f) ]
				+ SHorizontalBox::Slot().FillWidth(1.f)[ SNullWidget::NullWidget ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuBack"), TEXT("Close the newspaper")) ];
			return Sheet(1180.f, 940.f, FString(), FString(), Page, Foot, TEXT("newsprint"));
		}

	private:
		TArray<FBCUIArticle> Articles;
		TArray<int32> Days;
		TArray<FString> Papers;
		/** What the page shows now, kept as long as it does. */
		TArray<TSharedPtr<FSlateBrush>> Plates;
		TArray<TStrongObjectPtr<UTexture2D>> PlatePages;
		int32 Paper = 0;
		/** 0 is the newest. */
		int32 Issue = 0;
	};

	// ---------------------------------------------------------------- shop

	/** A picture for a thing on sale, by its own name or by what it sounds like. */
	FName IconFor(const FBCUIShopRow& Row)
	{
		const FString Id = (Row.Icon.IsNone() ? Row.Id : Row.Icon).ToString().ToLower();
		for (const TCHAR* Prefix : { TEXT("w_"), TEXT("i_") })
		{
			const FName Direct(*(Prefix + Id));
			if (HasPicture(Direct))
			{
				return Direct;
			}
		}
		struct FWord { const TCHAR* Part; const TCHAR* Icon; };
		static const FWord Table[] = {
			{ TEXT("ammo"), TEXT("i_gun") }, { TEXT("round"), TEXT("i_gun") }, { TEXT("shell"), TEXT("i_gun") }, { TEXT("gun"), TEXT("i_gun") }, { TEXT("sandwich"), TEXT("i_food") }, { TEXT("beans"), TEXT("i_food") },
			{ TEXT("apple"), TEXT("i_food") }, { TEXT("jerky"), TEXT("i_food") }, { TEXT("pie"), TEXT("i_food") }, { TEXT("plate"), TEXT("i_food") }, { TEXT("groceries"), TEXT("i_food") }, { TEXT("coffee"), TEXT("i_drink") },
			{ TEXT("cola"), TEXT("i_drink") }, { TEXT("milk"), TEXT("i_drink") }, { TEXT("whiskey"), TEXT("i_drink") }, { TEXT("moonshine"), TEXT("i_drink") }, { TEXT("bandage"), TEXT("i_doctor") }, { TEXT("laudanum"), TEXT("i_doctor") },
			{ TEXT("doctor"), TEXT("i_doctor") }, { TEXT("salve"), TEXT("i_doctor") }, { TEXT("heal"), TEXT("i_doctor") }, { TEXT("fuel"), TEXT("i_fuel") }, { TEXT("jerrycan"), TEXT("i_fuel") }, { TEXT("tyre"), TEXT("i_part") },
			{ TEXT("spare"), TEXT("i_part") }, { TEXT("repair"), TEXT("i_garage") }, { TEXT("paint"), TEXT("i_car") }, { TEXT("car"), TEXT("i_car") }, { TEXT("ford"), TEXT("i_car") }, { TEXT("watch"), TEXT("i_valuable") },
			{ TEXT("ring"), TEXT("i_valuable") }, { TEXT("diamond"), TEXT("i_valuable") }, { TEXT("necklace"), TEXT("i_valuable") }, { TEXT("brooch"), TEXT("i_valuable") }, { TEXT("silver"), TEXT("i_valuable") }, { TEXT("bond"), TEXT("i_money") },
			{ TEXT("coin"), TEXT("i_money") }, { TEXT("cash"), TEXT("i_money") }, { TEXT("flower"), TEXT("i_gift") }, { TEXT("chocolate"), TEXT("i_gift") }, { TEXT("cloth"), TEXT("i_wear") }, { TEXT("suit"), TEXT("i_wear") },
			{ TEXT("dress"), TEXT("i_wear") }, { TEXT("hat"), TEXT("i_wear") }, { TEXT("coat"), TEXT("i_wear") }, { TEXT("vest"), TEXT("i_wear") }, { TEXT("bandana"), TEXT("i_wear") }, { TEXT("satchel"), TEXT("i_loot") },
			{ TEXT("sack"), TEXT("i_loot") }, { TEXT("bed"), TEXT("i_bed") }, { TEXT("room"), TEXT("i_bed") }, { TEXT("sleep"), TEXT("i_bed") }, { TEXT("map"), TEXT("i_news") }, { TEXT("paper"), TEXT("i_news") } };
		for (const FWord& Word : Table)
		{
			if (Id.Contains(Word.Part))
			{
				return Word.Icon;
			}
		}
		return TEXT("i_tool");
	}

	class SBCShopPage : public SBCPage
	{
	protected:
		virtual void Refresh(float DeltaTime) override
		{
			const FBCUIShop& Shop = UI()->GetShop();
			if (Shop.Revision != Revision || Shop.Id != ShopId || UI()->GetHud().Money != Purse)
			{
				RebuildLater();
			}
		}

		virtual void Step(int32 Direction) override
		{
			const int32 Num = FMath::Max(1, UI()->GetShop().Tabs.Num());
			Tab = (Tab + Num + Direction % Num) % Num;
			Row = 0;
			FocusLater(TEXT("row_0"));
			RebuildLater();
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const FBCUIShop& Shop = UI()->GetShop();
			Revision = Shop.Revision;
			ShopId = Shop.Id;
			Purse = UI()->GetHud().Money;
			Tab = FMath::Clamp(Tab, 0, FMath::Max(0, Shop.Tabs.Num() - 1));
			TArray<FString> Names;
			for (const FBCUIShopTab& One : Shop.Tabs)
			{
				Names.Add(One.Name);
			}
			static const TArray<FBCUIShopRow> None;
			const TArray<FBCUIShopRow>& Rows = Shop.Tabs.IsValidIndex(Tab) ? Shop.Tabs[Tab].Rows : None;
			Row = FMath::Clamp(Row, 0, FMath::Max(0, Rows.Num() - 1));

			const TSharedRef<SScrollBox> List = Scroll(FName(TEXT("shop"), Tab + 1));
			for (int32 Index = 0; Index < Rows.Num(); ++Index)
			{
				const FBCUIShopRow& One = Rows[Index];
				const FName Id = One.Id;
				const bool bCan = One.bEnabled && (One.Price <= 0 || One.Price <= Purse);
				const FLinearColor Colour = bCan ? Ink : Faded;
				List->AddSlot().Padding(0.f, 0.f, 12.f, 1.f)
				[
					Button(FName(*FString::Printf(TEXT("row_%d"), Index)),
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)[ IconBox(One, 34.f, Colour) ]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Words(One.Name, EFace::Bold, 15.f, Colour) ]
							+ SVerticalBox::Slot().AutoHeight()[ One.Owned > 0 || !One.Sub.IsEmpty() ? Words(One.Owned > 0 ? FString::Printf(TEXT("%s%sYou have %d"), *One.Sub, One.Sub.IsEmpty() ? TEXT("") : TEXT(".  "), One.Owned) : One.Sub, EFace::Text, 13.f, Faded) : SNullWidget::NullWidget ]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Words(One.Price != 0 ? (One.Price < 0 ? TEXT("+") : TEXT("")) + Money(FMath::Abs(One.Price)) : One.PriceText, EFace::Bold, 16.f, One.Price < 0 ? Green : Colour) ],
						[this, Id, bCan]() { Use(Id, bCan); }, true, EBCButton::Line, [this, Index]()
						{
							if (Row != Index)
							{
								Row = Index;
								RebuildLater();
							}
						}, Index == Row)
				];
			}
			if (Rows.IsEmpty())
			{
				List->AddSlot()[ Words(Shop.Tabs.IsValidIndex(Tab) && !Shop.Tabs[Tab].EmptyText.IsEmpty() ? Shop.Tabs[Tab].EmptyText : FString(TEXT("There's nothing here today.")), EFace::Text, 14.f, Faded, ETextJustify::Left, true) ];
			}
			SetFirst(TEXT("row_0"));

			const TSharedRef<SVerticalBox> Right = SNew(SVerticalBox);
			if (Rows.IsValidIndex(Row))
			{
				const FBCUIShopRow& One = Rows[Row];
				const FName Id = One.Id;
				const bool bMoney = One.Price <= 0 || One.Price <= Purse;
				const bool bCan = One.bEnabled && bMoney;
				Right->AddSlot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SBorder).BorderImage(Brush(TEXT("frame"))).BorderBackgroundColor(Ink).Padding(34.f)[ IconBox(One, 128.f, Ink) ]
				];
				Right->AddSlot().AutoHeight().Padding(0.f, 12.f, 0.f, 4.f)[ Words(One.Name, EFace::Head, 24.f, Ink, ETextJustify::Center, true) ];
				Right->AddSlot().AutoHeight()[ Words(One.Description, EFace::Text, 14.f, Ink, ETextJustify::Center, true) ];
				Right->AddSlot().FillHeight(1.f)[ SNullWidget::NullWidget ];
				if (!bCan)
				{
					Right->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Words(!One.bEnabled ? One.Why : FString(TEXT("You don't have enough money for this.")), EFace::Bold, 13.f, Red, ETextJustify::Center, true) ];
				}
				Right->AddSlot().AutoHeight().HAlign(HAlign_Center)[ TextButton(TEXT("use"), One.Verb.IsEmpty() ? FString(One.Price < 0 ? TEXT("Sell") : TEXT("Buy")) : One.Verb, [this, Id, bCan]() { Use(Id, bCan); }, bCan, EBCButton::Block, 18.f) ];
			}

			return Sheet(1200.f, 830.f, Shop.Title.ToUpper(), Shop.Greeting,
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Names.Num() > 1 ? Tabs(Names, Tab, [this](int32 Index) { Step(Index - Tab); }) : SNullWidget::NullWidget ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Words(TEXT("Your money  "), EFace::Text, 14.f, Faded) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Words(Money(Purse), EFace::Head, 24.f) ]
				]
				+ SVerticalBox::Slot().FillHeight(1.f)[ Columns(List, Right, 0.62f) ],
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(Shop.Footer, EFace::Text, 13.f, Faded, ETextJustify::Left, true) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuAccept"), TEXT("Buy or sell the selected item")) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuBack"), TEXT("Leave the shop")) ]);
		}

	private:
		TSharedRef<SWidget> IconBox(const FBCUIShopRow& One, float Size, const FLinearColor& Colour) const
		{
			const FName Icon = IconFor(One);
			// Weapons are drawn lying down.
			const bool bLying = Icon.ToString().StartsWith(TEXT("w_"));
			// The same room for both, so that the names stand below each other.
			return SNew(SBox).WidthOverride(Size * 1.5f).HeightOverride(Size).HAlign(HAlign_Center).VAlign(VAlign_Center)[ Picture(Icon, bLying ? Size * 1.5f : Size, bLying ? Size * 0.5625f : Size, Colour) ];
		}

		void Use(FName Id, bool bCan)
		{
			// The owner of the shop asks the server, which looks at money and stock again.
			if (!bCan || !UI()->RunAction(TEXT("shop.use"), Id, 1))
			{
				UI()->PlaySound(TEXT("ui_error"));
			}
		}

		int32 Revision = 0;
		FName ShopId;
		int64 Purse = 0;
		int32 Tab = 0;
		int32 Row = 0;
	};

	// ---------------------------------------------------------------- pockets

	class SBCPocketsPage : public SBCPage
	{
	protected:
		virtual void Refresh(float DeltaTime) override
		{
			const IBCWalletInterface* Wallet = IBCWalletInterface::Get(UI()->GetLocalState());
			uint32 Now = GetTypeHash(UI()->GetHud().Money);
			if (Wallet)
			{
				for (const FBCItemStack& Stack : Wallet->GetItems())
				{
					Now = HashCombine(Now, HashCombine(GetTypeHash(Stack.Item), GetTypeHash(Stack.Count)));
				}
			}
			const FBCCrewView* Friend = FindFriend();
			Now = HashCombine(Now, GetTypeHash(Friend ? Friend->PlayerId : -1));
			if (Now != Sum)
			{
				Sum = Now;
				RebuildLater();
			}
		}

		/** Somebody within reach. The server measures again. */
		const FBCCrewView* FindFriend() const
		{
			const FBCHudData& Hud = UI()->GetHud();
			const FBCCrewView* Best = nullptr;
			double Nearest = 350.0;
			for (const FBCCrewView& Member : Hud.Crew)
			{
				const double Away = FVector::Dist(Member.Place, Hud.Place);
				if (!Member.bLocal && Member.bHasPlace && Member.Player.IsValid() && Away < Nearest)
				{
					Nearest = Away;
					Best = &Member;
				}
			}
			return Best;
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			const IBCWalletInterface* Wallet = IBCWalletInterface::Get(UI()->GetLocalState());
			const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(UI()->GetPlayWorld());
			const IBCFilmInterface* Films = IBCFilmInterface::Get(UI()->GetPlayWorld());
			const FBCCrewView* Friend = FindFriend();
			const TWeakObjectPtr<APlayerState> To = Friend ? Friend->Player : nullptr;

			const TSharedRef<SScrollBox> List = Scroll(TEXT("pockets"));
			FBCItemInfo Shown;
			bool bShown = false;
			if (Wallet)
			{
				for (const FBCItemStack& Stack : Wallet->GetItems())
				{
					FBCItemInfo Info;
					if (Economy)
					{
						Economy->GetItemInfo(Stack.Item, Info);
					}
					if (Info.Name.IsEmpty())
					{
						Info.Name = FName::NameToDisplayString(Stack.Item.ToString(), false);
					}
					if (const FString Seen = Films && Films->IsFilm(Stack.Item) ? Films->Describe(Stack.Item) : FString(); !Seen.IsEmpty())
					{
						// Several photographs in one pocket: which is which. The whole of it stands beside the list.
						Info.Name += TEXT(": ") + (Seen.Len() > 34 ? Seen.Left(32).TrimEnd() + TEXT("...") : Seen);
						Info.Text = Seen;
					}
					const FName Id = Stack.Item;
					if (Chosen.IsNone())
					{
						Chosen = Id;
					}
					if (Id == Chosen)
					{
						Shown = Info;
						Shown.Id = Id;
						bShown = true;
					}
					FBCUIShopRow Row;
					Row.Id = Id;
					List->AddSlot().Padding(0.f, 0.f, 12.f, 1.f)
					[
						Button(Id,
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 12.f, 0.f)[ Picture(IconFor(Row), 30.f, 30.f, Ink) ]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Words(Info.Name, EFace::Bold, 15.f) ]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Words(FString::FromInt(Stack.Count), EFace::Bold, 16.f) ],
							[Weak, Id]() { if (IBCWalletInterface* Mine = IBCWalletInterface::Get(Weak->GetLocalState())) { Mine->RequestUseItem(Id); } }, true, EBCButton::Line, [this, Id]()
							{
								if (Chosen != Id)
								{
									Chosen = Id;
									RebuildLater();
								}
							}, Id == Chosen)
					];
				}
			}
			if (!bShown)
			{
				Chosen = NAME_None;
				List->AddSlot()[ Words(TEXT("Your pockets are empty. Weapons are on the weapon wheel."), EFace::Text, 14.f, Faded, ETextJustify::Left, true) ];
			}
			SetFirst(Chosen);

			const TSharedRef<SVerticalBox> Right = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words(Money(UI()->GetHud().Money), EFace::Head, 34.f) ];
			if (Wallet && Wallet->GetOwed() > 0)
			{
				Right->AddSlot().AutoHeight()[ Words(TEXT("Your share still to come: ") + Money(Wallet->GetOwed()), EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
			}
			Right->AddSlot().AutoHeight().Padding(0.f, 10.f)[ Rule() ];
			if (bShown)
			{
				const FName Id = Shown.Id;
				Right->AddSlot().AutoHeight()[ Words(Shown.Name, EFace::Head, 24.f, Ink, ETextJustify::Left, true) ];
				Right->AddSlot().AutoHeight().Padding(0.f, 6.f)[ Words(Shown.Text, EFace::Text, 14.f, Ink, ETextJustify::Left, true) ];
				Right->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 8.f, 0.f, 0.f)
				[
					TextButton(TEXT("use"), Shown.Kind == EBCItemKind::Food ? TEXT("Eat") : Shown.Kind == EBCItemKind::Drink ? TEXT("Drink") : Shown.Kind == EBCItemKind::Wear ? TEXT("Put on") : TEXT("Use"),
						[Weak, Id]() { if (IBCWalletInterface* Mine = IBCWalletInterface::Get(Weak->GetLocalState())) { Mine->RequestUseItem(Id); } })
				];
				if (Friend)
				{
					Right->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 8.f, 0.f, 0.f)
					[
						TextButton(TEXT("give"), TEXT("Give one to ") + Friend->Name, [Weak, Id, To]()
						{
							if (IBCWalletInterface* Mine = To.IsValid() ? IBCWalletInterface::Get(Weak->GetLocalState()) : nullptr)
							{
								Mine->RequestHandOver(To.Get(), Id, 1);
							}
						})
					];
				}
			}
			Right->AddSlot().FillHeight(1.f)[ SNullWidget::NullWidget ];
			if (Friend)
			{
				Right->AddSlot().AutoHeight()[ Words(TEXT("Give money to ") + Friend->Name, EFace::Text, 13.f, Faded) ];
				const TSharedRef<SHorizontalBox> Sums = SNew(SHorizontalBox);
				for (const int64 Cents : { static_cast<int64>(100), static_cast<int64>(1000), static_cast<int64>(10000) })
				{
					Sums->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
					[
						TextButton(FName(*FString::Printf(TEXT("money%d"), static_cast<int32>(Cents))), Money(Cents), [Weak, To, Cents]()
						{
							if (IBCWalletInterface* Mine = To.IsValid() ? IBCWalletInterface::Get(Weak->GetLocalState()) : nullptr)
							{
								Mine->RequestHandMoney(To.Get(), Cents);
							}
						}, UI()->GetHud().Money >= Cents, EBCButton::Block, 14.f)
					];
				}
				Right->AddSlot().AutoHeight()[ Sums ];
			}
			else
			{
				Right->AddSlot().AutoHeight()[ Words(TEXT("Stand next to a friend to give them items or money."), EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
			}
			return Sheet(1000.f, 740.f, TEXT("POCKETS"), TEXT("What you're carrying. Click an item to use it."), Columns(List, Right, 0.55f), KeyHint(TEXT("MenuBack"), TEXT("Back")));
		}

	private:
		FName Chosen;
		uint32 Sum = 0;
	};

	// ---------------------------------------------------------------- crew

	class SBCCrewPage : public SBCPage
	{
	protected:
		virtual void Refresh(float DeltaTime) override
		{
			Wait -= DeltaTime;
			if (Wait <= 0.f)
			{
				Wait = 1.f;
				// Only when something on it has changed: names, state, money, stars, health in steps of ten, how far away in steps of a hundred metres.
				uint32 Now = GetTypeHash(UI()->GetHud().Crew.Num());
				const FVector Here = UI()->GetHud().Place;
				for (const FBCCrewView& Member : UI()->GetHud().Crew)
				{
					const int32 Far = Member.bLocal || !Member.bHasPlace ? 0 : FMath::RoundToInt32(FVector::Dist(Member.Place, Here) / 10000.0);
					const FString Sign = FString::Printf(TEXT("%s|%s|%d|%d|%d|%d|%lld|%d|%d|%d|%d"), *Member.Name, *Member.CastId.ToString(), Member.PlayerId, Member.bAway ? 1 + FMath::RoundToInt32(Member.AwayLeft / 5.f) : 0,
						static_cast<int32>(Member.Condition), static_cast<int32>(Member.Custody), Member.Money, FMath::CeilToInt32(Member.Heat), FMath::RoundToInt32(Member.Health * 10.f), Far, Member.bHost ? 1 : 0);
					Now = HashCombine(Now, GetTypeHash(Sign));
				}
				if (const UBCOnlineServiceBase* Service = UI()->GetOnline())
				{
					Now = HashCombine(Now, HashCombine(GetTypeHash(Service->GetCode()), GetTypeHash(static_cast<uint8>(Service->GetAccess()))));
				}
				if (Now != Seen)
				{
					Seen = Now;
					RebuildLater();
				}
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			UBCOnlineServiceBase* Online = UI()->GetOnline();
			const FBCHudData& Hud = UI()->GetHud();
			const bool bHost = Online && Online->GetState() == EBCOnlineState::Hosting;

			// The page is built anew every second and must not jump back to the top.
			const TSharedPtr<SScrollBox> Before = People.Pin();
			const TSharedRef<SScrollBox> List = Scroll();
			if (Before.IsValid())
			{
				List->SetScrollOffset(Before->GetScrollOffset());
			}
			People = List;
			for (const FBCCrewView& Member : Hud.Crew)
			{
				const int32 PlayerId = Member.PlayerId;
				const FString Condition = Member.bAway ? FString::Printf(TEXT("Connection lost. Their spot is saved for %s."), *Clock(Member.AwayLeft)) : Member.Condition == EBCCondition::Down ? FString(TEXT("Badly hurt and needs help"))
					: Member.Custody == EBCCustody::Jailed ? FString(TEXT("In jail")) : Member.Custody == EBCCustody::Held ? FString(TEXT("In handcuffs")) : FString::Printf(TEXT("Health %d%%"), FMath::RoundToInt32(Member.Health * 100.f));
				const FString Where = Member.bLocal || Member.bAway ? FString() : Member.bHasPlace ? TEXT(",  ") + Distance(FVector::Dist(Member.Place, Hud.Place)) + TEXT(" away") : FString();
				const FString Line = Member.bLocal || Member.bAway || Member.Ping <= 0 ? FString() : FString::Printf(TEXT(",  %d ms"), Member.Ping);
				TSharedPtr<SVerticalBox> About;
				const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[ Picture(HasPicture(FName(*(TEXT("p_") + Member.CastId.ToString()))) ? FName(*(TEXT("p_") + Member.CastId.ToString())) : FName(TEXT("i_person")), 64.f, 80.f, Member.bAway ? FLinearColor(0.5f, 0.5f, 0.5f) : FLinearColor::White) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(10.f, 4.f, 10.f, 0.f).VAlign(VAlign_Top)
					[
						SNew(SBorder).BorderImage(Brush(TEXT("i_partner"))).BorderBackgroundColor(CrewColour(Member.Slot)).Padding(FMargin(11.f, 7.f))[ Words(FString::FromInt(Member.Slot + 1), EFace::Bold, 13.f, Cream) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SAssignNew(About, SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Words(Member.Name + (Member.bLocal ? TEXT(" (you)") : TEXT("")) + (Member.bHost ? TEXT(", host") : TEXT("")), EFace::Bold, 17.f) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words(UI()->GetCastName(Member.CastId) + TEXT(".  ") + Condition + Where + Line, EFace::Text, 13.f, Faded, ETextJustify::Left, true) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words(Money(Member.Money) + (Member.Heat > 0.1f ? FString::Printf(TEXT(",  wanted by the police: %d of 5"), FMath::CeilToInt32(Member.Heat)) : FString()), EFace::Text, 13.f) ]
					];
				if (!Member.bLocal && Online)
				{
					// Under the words: beside them there is no room for three buttons.
					const TSharedRef<SHorizontalBox> Deeds = SNew(SHorizontalBox);
					if (!Member.bAway && Member.bHasPlace && FVector::Dist(Member.Place, Hud.Place) > 15000.0)
					{
						Deeds->AddSlot().AutoWidth().VAlign(VAlign_Center)
						[
							TextButton(FName(TEXT("goto"), PlayerId + 1), TEXT("Go to this friend"), [Weak, PlayerId]()
							{
								if (UBCOnlineServiceBase* Service = Weak->GetOnline())
								{
									Service->GoToFriend(PlayerId);
								}
								Weak->ClosePage(EBCUIPage::None);
							}, true, EBCButton::Line, 13.f)
						];
					}
					if (!Member.bAway)
					{
						const bool bMuted = Online->IsMuted(PlayerId);
						Deeds->AddSlot().AutoWidth().VAlign(VAlign_Center)
						[
							TextButton(FName(TEXT("mute"), PlayerId + 1), bMuted ? TEXT("Turn voice on") : TEXT("Turn voice off"), [this, Weak, PlayerId, bMuted]()
							{
								if (UBCOnlineServiceBase* Service = Weak->GetOnline())
								{
									Service->SetMuted(PlayerId, !bMuted);
								}
								RebuildLater();
							}, true, EBCButton::Line, 13.f)
						];
					}
					if (bHost)
					{
						Deeds->AddSlot().AutoWidth().VAlign(VAlign_Center)
						[
							TextButton(FName(TEXT("kick"), PlayerId + 1), Sending == PlayerId ? TEXT("Press again to remove") : TEXT("Remove from the game"), [this, Weak, PlayerId]()
							{
								UBCOnlineServiceBase* Service = Weak->GetOnline();
								if (Sending == PlayerId && Service)
								{
									Service->Kick(PlayerId, false);
									Sending = -1;
								}
								else
								{
									Sending = PlayerId;
								}
								RebuildLater();
							}, true, EBCButton::Line, 13.f)
						];
					}
					About->AddSlot().AutoHeight().Padding(-8.f, 0.f, 0.f, 0.f)[ Deeds ];
				}
				List->AddSlot().Padding(0.f, 0.f, 12.f, 12.f)[ Row ];
			}
			if (const int32 Free = 6 - Hud.Crew.Num(); Free > 0)
			{
				List->AddSlot().Padding(0.f, 4.f, 0.f, 0.f)[ Words(Free == 1 ? FString(TEXT("One more friend can join.")) : FString::Printf(TEXT("%d more friends can join."), Free), EFace::Text, 13.f, Faded) ];
			}

			const TSharedRef<SVerticalBox> Side = SNew(SVerticalBox);
			if (Online)
			{
				const FString Code = Online->GetCode();
				Side->AddSlot().AutoHeight()[ Words(Code.IsEmpty() ? TEXT("Nobody can join this game now.") : Online->GetAccess() == EBCJoinAccess::Local ? TEXT("At home, your friends choose Join a friend and pick your game from the list. They can also type this code:") : TEXT("Your friends choose Join a friend and type this code:"), EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
				if (!Code.IsEmpty())
				{
					Side->AddSlot().AutoHeight()[ Words(Code, EFace::Head, 44.f) ];
					Side->AddSlot().AutoHeight().Padding(0.f, 6.f)
					[
						TextButton(TEXT("copy"), bCopied ? TEXT("Copied. Now paste it into a message") : TEXT("Copy an invitation to send"), [this, Weak]()
						{
							if (UBCOnlineServiceBase* Service = Weak->GetOnline())
							{
								Service->CopyInvite();
								bCopied = true;
								RebuildLater();
							}
						})
					];
					const FString AtHome = Online->GetJoinLine(false);
					const FString Between = Online->GetJoinLine(true);
					const auto AddLine = [this, &Side, Weak](FName Key, const FString& Line, bool bPrivate)
					{
						Side->AddSlot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Words(Line, EFace::Bold, 16.f) ]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								TextButton(Key, CopiedLine == Line ? TEXT("Copied") : TEXT("Copy"), [this, Weak, Line, bPrivate]()
								{
									if (UBCOnlineServiceBase* Service = Weak->GetOnline())
									{
										Service->CopyJoinLine(bPrivate);
										CopiedLine = Line;
										RebuildLater();
									}
								}, true, EBCButton::Line, 14.f)
							]
						];
					};
					if (!AtHome.IsEmpty())
					{
						Side->AddSlot().AutoHeight()[ Words(TEXT("If their computer can't find your game, they type this instead of the code:"), EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
						AddLine(TEXT("line"), AtHome, false);
					}
					if (!Between.IsEmpty())
					{
						Side->AddSlot().AutoHeight()[ Words(TEXT("From another house, over a private network that you both use:"), EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
						AddLine(TEXT("line_private"), Between, true);
					}
					// The list of friends belongs to a game over the internet, and these lines to one without.
					if (AtHome.IsEmpty() && Between.IsEmpty())
					{
						Side->AddSlot().AutoHeight()
						[
							TextButton(TEXT("invite"), TEXT("Invite from the friends list"), [Weak]()
							{
								UBCOnlineServiceBase* Service = Weak->GetOnline();
								if (!Service || !Service->OpenInviteWindow())
								{
									Weak->PlaySound(TEXT("ui_error"));
									Weak->ShowToast(TEXT("There's no friends list on this computer. Give your friend the code instead."), EBCUITone::Plain, TEXT("phone"), TEXT("invite"));
								}
							})
						];
					}
				}
				if (bHost || Online->GetState() == EBCOnlineState::Offline)
				{
					static const TCHAR* Doors[] = { TEXT("Nobody"), TEXT("People with the code"), TEXT("My friends"), TEXT("Everybody on this home network") };
					const int32 Access = FMath::Clamp(static_cast<int32>(Online->GetAccess()), 0, 3);
					Side->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[ Words(TEXT("Who can join (click to change)"), EFace::Text, 13.f, Faded) ];
					Side->AddSlot().AutoHeight()
					[
						TextButton(TEXT("door"), Doors[Access], [this, Weak, Access]()
						{
							if (UBCOnlineServiceBase* Service = Weak->GetOnline())
							{
								Service->SetAccess(static_cast<EBCJoinAccess>(Access == 1 && BCTestMap::IsTownGame(Weak->GetPlayWorld()) ? 3 : (Access + 1) % 4));
								RebuildLater();
							}
						}, true, EBCButton::Line, 16.f)
					];
					if (const IBCCombatWorldInterface* Rules = IBCCombatWorldInterface::Get(Weak->GetWorld()))
					{
						const bool bHurts = Rules->GetFriendlyFire();
						Side->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[ Words(TEXT("Friendly fire (click to change)"), EFace::Text, 13.f, Faded) ];
						Side->AddSlot().AutoHeight()
						[
							TextButton(TEXT("friendlyfire"), bHurts ? TEXT("Friends can hurt each other") : TEXT("Friends can't hurt each other"), [this, Weak, bHurts]()
							{
								if (IBCCombatWorldInterface* Now = IBCCombatWorldInterface::Get(Weak->GetWorld()))
								{
									Now->SetFriendlyFire(!bHurts);
									RebuildLater();
								}
							}, true, EBCButton::Line, 16.f)
						];
					}
				}
			}
			Side->AddSlot().AutoHeight().Padding(0.f, 12.f)[ Rule() ];
			Side->AddSlot().AutoHeight()[ TextButton(TEXT("cast"), TEXT("Play as another character"), [Weak]() { Weak->OpenPage(EBCUIPage::Cast); }, true, EBCButton::Line, 16.f) ];
			const TSharedRef<SUniformGridPanel> Lines = SNew(SUniformGridPanel);
			for (int32 Index = 0; Index < 10; ++Index)
			{
				// The others are for the car, on the wheel.
				Lines->AddSlot(Index % 3, Index / 3)
				[
					TextButton(FName(TEXT("say"), Index + 1), UBCCrewComponent::Lines()[Index], [Weak, Index]()
					{
						Weak->Shout(static_cast<uint8>(Index));
						Weak->ClosePage(EBCUIPage::None);
					}, true, EBCButton::Line, 13.f)
				];
			}
			// Below the friends it is for. The other column is full when it shows the lines to type.
			const TSharedRef<SVerticalBox> Left = SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.f)[ List ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 4.f)[ Words(TEXT("Say something to all your friends"), EFace::Text, 13.f, Faded) ]
				+ SVerticalBox::Slot().AutoHeight()[ Lines ];
			SetFirst(TEXT("copy"));
			return Sheet(1240.f, 890.f, TEXT("FRIENDS IN THIS GAME"), TEXT("Up to six people can play together. A new friend starts next to one of you."), Columns(Left, Side, 0.60f), KeyHint(TEXT("MenuBack"), TEXT("Back")));
		}

	private:
		uint32 Seen = 0;
		float Wait = 1.f;
		int32 Sending = -1;
		bool bCopied = false;
		FString CopiedLine;
		TWeakPtr<SScrollBox> People;
	};

	// ---------------------------------------------------------------- missions

	class SBCMissionPage : public SBCPage
	{
	protected:
		virtual void Refresh(float DeltaTime) override
		{
			const FBCUIMission& Now = UI()->GetMission();
			if (!Now.Id.IsNone() && (Now.Id != Mission.Id || Now.Revision != Mission.Revision || Now.Ready.Num() != Mission.Ready.Num() || Now.bCanAnswer != Mission.bCanAnswer))
			{
				RebuildLater();
			}
			if (bStopShown != UI()->IsStopAsked())
			{
				bStopShown = !bStopShown;
				RebuildLater();
				FocusLater(bStopShown ? TEXT("no") : TEXT("yes"));
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			if (!UI()->GetMission().Id.IsNone())
			{
				Mission = UI()->GetMission();
			}
			const bool bOffer = !Mission.bFinished && !Mission.bFailed;
			const TSharedRef<SVerticalBox> Page = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words(bOffer ? TEXT("A JOB FOR YOU") : Mission.bFailed ? TEXT("THE JOB FAILED") : TEXT("JOB DONE"), EFace::Bold, 15.f, Red, ETextJustify::Center) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)[ Words(Mission.Title.ToUpper(), EFace::Head, 42.f, Ink, ETextJustify::Center, true) ]
				+ SVerticalBox::Slot().AutoHeight()[ Words(Mission.Giver.IsEmpty() ? Mission.Date : Mission.Date + TEXT(".  ") + Mission.Giver, EFace::Text, 13.f, Faded, ETextJustify::Center) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f)[ Rule(true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(24.f, 0.f)[ Words(Mission.Text, EFace::Text, 17.f, Ink, ETextJustify::Center, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f)[ Rule() ];
			for (int32 Index = 0; Index < Mission.LineNames.Num() && Index < Mission.LineValues.Num(); ++Index)
			{
				Page->AddSlot().AutoHeight().Padding(60.f, 1.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(Mission.LineNames[Index], EFace::Text, 15.f) ]
					+ SHorizontalBox::Slot().AutoWidth()[ Words(Mission.LineValues[Index], EFace::Bold, 15.f) ]
				];
			}
			if (Mission.LineNames.Num() > 0 && Mission.Medals.Num() > 0)
			{
				Page->AddSlot().AutoHeight().Padding(0.f, 6.f)[ SNullWidget::NullWidget ];
			}
			for (const FBCUIMedal& Medal : Mission.Medals)
			{
				Page->AddSlot().AutoHeight().Padding(60.f, 4.f, 60.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[ Picture(TEXT("i_medal"), 24.f, 24.f, Medal.bWon ? Gold : FLinearColor(0.f, 0.f, 0.f, 0.22f)) ]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Words(Medal.Text, Medal.bWon ? EFace::Bold : EFace::Text, 14.f, Medal.bWon || bOffer ? Ink : Faded, ETextJustify::Left, true) ]
				];
			}
			Page->AddSlot().FillHeight(1.f)[ SNullWidget::NullWidget ];

			const TArray<FBCCrewView>& Crew = UI()->GetHud().Crew;
			bool bIAmReady = false;
			if (Crew.Num() > 1)
			{
				FString Waiting;
				for (const FBCCrewView& Member : Crew)
				{
					if (Mission.Ready.Contains(Member.PlayerId))
					{
						Waiting += TEXT("\u2713 ") + Member.Name + TEXT(" is ready   ");
						bIAmReady |= Member.bLocal;
					}
				}
				if (!Waiting.IsEmpty())
				{
					Page->AddSlot().AutoHeight().Padding(0.f, 8.f)[ Words(Waiting, EFace::Bold, 14.f, Green, ETextJustify::Center, true) ];
				}
			}
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			const FName Id = Mission.Id;
			const auto Act = [Weak, Id](const TCHAR* Action, const TCHAR* Sound)
			{
				return [Weak, Id, Action, Sound]()
				{
					Weak->PlaySound(Sound);
					Weak->RunAction(Action, Id);
				};
			};
			const TSharedRef<SHorizontalBox> Answers = SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1.f)[ SNullWidget::NullWidget ];
			const auto Answer = [this, &Answers](FName Key, const FString& Label, TFunction<void()> Press, bool bEnabled)
			{
				Answers->AddSlot().AutoWidth().Padding(8.f, 0.f)[ TextButton(Key, Label, MoveTemp(Press), bEnabled, EBCButton::Block, 18.f) ];
			};
			const bool bOpen = Mission.bCanAnswer && !bIAmReady;
			if (bOffer)
			{
				Answer(TEXT("yes"), bIAmReady ? TEXT("Waiting for your friends") : TEXT("Accept the job"), Act(TEXT("mission.accept"), TEXT("ui_stamp")), bOpen);
				Answer(TEXT("no"), TEXT("Not now"), [Weak]() { Weak->PageClosed(EBCUIPage::Briefing); }, true);
			}
			else if (Mission.bFailed)
			{
				Answer(TEXT("yes"), bIAmReady ? TEXT("Waiting for your friends") : TEXT("Try again"), Act(TEXT("mission.retry"), TEXT("ui_click")), bOpen);
				if (Mission.bCanPass)
				{
					Answer(TEXT("pass"), TEXT("Skip this part"), Act(TEXT("mission.pass"), TEXT("ui_click")), bOpen);
				}
				Answer(TEXT("no"), bStopShown ? TEXT("Press again to stop") : TEXT("Stop this job"), Act(TEXT("mission.quit"), TEXT("ui_back")), Mission.bCanAnswer);
			}
			else
			{
				Answer(TEXT("yes"), TEXT("Continue"), [Weak]() { Weak->PageClosed(EBCUIPage::Result); }, true);
			}
			Answers->AddSlot().FillWidth(1.f)[ SNullWidget::NullWidget ];
			SetFirst(TEXT("yes"));
			// As high as what stands on it: half a page of empty paper looks like something is missing.
			const float Rows = 24.f * static_cast<float>(Mission.LineNames.Num()) + 32.f * static_cast<float>(Mission.Medals.Num()) + 28.f * static_cast<float>(FMath::DivideAndRoundUp(Mission.Text.Len(), 70));
			return Sheet(860.f, FMath::Clamp(410.f + Rows * GetTextScale(), 520.f, 860.f), FString(), FString(), Page, Answers, bOffer ? TEXT("sheet") : TEXT("newsprint"));
		}

	private:
		FBCUIMission Mission;
		bool bStopShown = false;
	};

	// ---------------------------------------------------------------- questions

	/** Low on the screen, so that the person who asks can be seen. */
	class SBCChoicePage : public SBCPage
	{
	protected:
		virtual void Refresh(float DeltaTime) override
		{
			const FBCUIChoice& Now = UI()->GetChoice();
			DeafFor = FMath::Max(0.f, DeafFor - DeltaTime);
			OpenFor += DeltaTime;
			// A click beside the page, or another window, takes the keys away from it. Without them nobody can answer.
			const bool bDeaf = UI()->GetPage() == Kind && FSlateApplication::Get().IsActive() && !HasAnyUserFocus().IsSet() && !HasFocusedDescendants();
			LostFor = bDeaf ? LostFor + DeltaTime : 0.f;
			if (LostFor > 0.3f)
			{
				LostFor = 0.f;
				FocusLater(TEXT("answer1"));
			}
			if (UI()->HasChoice() && Now.Id != Choice.Id && !Choice.Id.IsNone())
			{
				// Another question in the same place: a key that was meant for the last one does not answer it.
				DeafFor = 0.6f;
			}
			if (!UI()->HasChoice())
			{
				return;
			}
			if (Now.Id != Choice.Id || Now.Speaker != Choice.Speaker || Now.Options != Choice.Options || Now.Votes != Choice.Votes || Now.bCanAnswer != Choice.bCanAnswer || Now.bOnlyAsked != Choice.bOnlyAsked)
			{
				if (Now.Id != Choice.Id)
				{
					// Only for another question. In a cell the words change with every pin and every step of the jailer, and the marked line jumped back to the first answer each time.
					FocusLater(TEXT("answer1"));
				}
				RebuildLater();
			}
			else
			{
				// Other words above the same answers: they read themselves.
				Choice = Now;
			}
		}

		virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
		{
			static const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight };
			static const FKey Pad[] = { EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight };
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Numbers); ++Index)
			{
				if ((InKeyEvent.GetKey() == Numbers[Index] || InKeyEvent.GetKey() == Pad[Index]) && !InKeyEvent.IsRepeat())
				{
					Pick(Index);
					return FReply::Handled();
				}
			}
			if (IsSmallTalk() && OpenFor > 0.5f && !InKeyEvent.IsRepeat() && (InKeyEvent.GetKey() == EKeys::W || InKeyEvent.GetKey() == EKeys::A || InKeyEvent.GetKey() == EKeys::S || InKeyEvent.GetKey() == EKeys::D))
			{
				// Walking away is an answer too.
				Back();
				return FReply::Handled();
			}
			return SBCPage::OnKeyDown(MyGeometry, InKeyEvent);
		}

		/** With somebody in the street, not a question of the job or of an officer. */
		bool IsSmallTalk() const { return Choice.Id == TEXT("life_talk") || Choice.Id == TEXT("mind_talk"); }

		virtual TSharedRef<SWidget> Build() override
		{
			if (UI()->HasChoice())
			{
				Choice = UI()->GetChoice();
			}
			const TSharedRef<SVerticalBox> Page = SNew(SVerticalBox);
			if (Choice.Id != SaidFor)
			{
				// What was said just before this question. Kept as long as the question stands, however long somebody thinks.
				SaidFor = Choice.Id;
				const FBCSubtitleLine* Last = Choice.bOnlyAsked || Choice.Id == TEXT("interact") ? nullptr : UI()->GetLastWords();
				Said = Last && !Choice.Question.Contains(Last->Text) ? *Last : FBCSubtitleLine();
			}
			if (!Said.Text.IsEmpty())
			{
				if (!Said.Speaker.IsEmpty())
				{
					Page->AddSlot().AutoHeight()[ Words(Said.Speaker, EFace::Head, 20.f, FLinearColor(0.88f, 0.66f, 0.30f)) ];
				}
				Page->AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 14.f)[ Words(Said.Text, EFace::Text, 18.f, Cream, ETextJustify::Left, true) ];
			}
			if (!Choice.Speaker.IsEmpty() && Choice.Speaker != Said.Speaker)
			{
				Page->AddSlot().AutoHeight()[ Words(Choice.Speaker, EFace::Head, 20.f, FLinearColor(0.88f, 0.66f, 0.30f)) ];
			}
			Page->AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 12.f)[ LiveWords([this, WeakPage = AsWeak()]() { return WeakPage.IsValid() ? Choice.Question : FString(); }, EFace::Text, 18.f, Cream, ETextJustify::Left, true) ];
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			for (int32 Index = 0; Index < Choice.Options.Num(); ++Index)
			{
				const int32 Votes = Choice.Votes.IsValidIndex(Index) ? Choice.Votes[Index] : 0;
				const FString Label = FString::Printf(TEXT("%d.  %s%s"), Index + 1, *Choice.Options[Index], Votes > 0 ? *FString::Printf(TEXT("   (%d)"), Votes) : TEXT(""));
				Page->AddSlot().AutoHeight().Padding(0.f, 1.f)
				[
					Button(FName(*FString::Printf(TEXT("answer%d"), Index + 1)), Words(Label, EFace::Bold, 16.f, Cream, ETextJustify::Left, true), [this, Index]() { Pick(Index); }, Choice.bCanAnswer, EBCButton::Dark)
				];
			}
			if (Choice.bOnlyAsked)
			{
				Page->AddSlot().AutoHeight().Padding(0.f, 1.f)
				[
					Button(TEXT("leave"), Words(FString::Printf(TEXT("%d.  Close this page and walk about"), Choice.Options.Num() + 1), EFace::Bold, 16.f, Cream, ETextJustify::Left, true), [this]() { WalkAbout(); }, true, EBCButton::Dark)
				];
			}
			Page->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
			[
				LiveWords([Weak]()
				{
					const FBCUIChoice* Now = Weak.IsValid() ? &Weak->GetChoice() : nullptr;
					return !Now ? FString() : Now->TimeLeft >= 0.f ? TEXT("Time left: ") + Clock(Now->TimeLeft) : Now->bCanAnswer ? FString() : FString(TEXT("One of your friends has to answer this question."));
				}, EFace::Text, 13.f, Cream)
			];
			if (Choice.bCanAnswer)
			{
				Page->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
				[
					Words(IsSmallTalk() ? FString::Printf(TEXT("Click an answer, or press its number. %s or walking away says goodbye."), *UBCUISubsystem::GetKeyLabel(EKeys::Escape)) : FString(TEXT("Click an answer, or press its number.")), EFace::Text, 14.f, FLinearColor(0.72f, 0.68f, 0.60f), ETextJustify::Left, true)
				];
			}
			SetFirst(TEXT("answer1"));
			return SNew(SOverlay)
				+ SOverlay::Slot().Padding(14.f, 24.f, 14.f, 60.f)
				[
					// Made smaller where many answers in large letters are higher than the screen.
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Center).VAlign(VAlign_Bottom)
					[
						SNew(SBox).WidthOverride(860.f)
						[
							SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor(FLinearColor(0.012f, 0.010f, 0.008f, 0.90f)).Padding(FMargin(28.f, 22.f))[ Page ]
						]
					]
				];
		}

	private:
		void Pick(int32 Index)
		{
			if (DeafFor <= 0.f && Choice.bCanAnswer && Choice.Options.IsValidIndex(Index))
			{
				UI()->RunAction(TEXT("choice.pick"), Choice.Id, Index);
			}
			else if (Choice.bOnlyAsked && Index == Choice.Options.Num())
			{
				WalkAbout();
			}
		}

		void WalkAbout()
		{
			// It was opened from the menu, which would be left behind it.
			const TWeakObjectPtr<UBCUISubsystem> Whole = UI();
			Back();
			if (Whole.IsValid())
			{
				Whole->ClosePage(EBCUIPage::None);
			}
		}

		FBCUIChoice Choice;
		FBCSubtitleLine Said;
		FName SaidFor;
		float DeafFor = 0.f;
		float OpenFor = 0.f;
		float LostFor = 0.f;
	};

	/** What came of it: one line after another, on black. */
	class SBCEpiloguePage : public SBCPage
	{
	protected:
		virtual void Prepare() override
		{
			Lines.Reset();
			if (const IBCRippleInterface* Ripples = IBCRippleInterface::Get(UI()->GetPlayWorld()))
			{
				Ripples->GetEpilogue(Lines);
			}
			const ABCGameState* State = UI()->GetPlayWorld()->GetGameState<ABCGameState>();
			DateText = BCDates::Text(BCDates::OfDay(State ? State->GetDateDay() : 0));
		}

		virtual void Refresh(float DeltaTime) override
		{
			if (bTruth)
			{
				return;
			}
			Age += DeltaTime;
			if (Shown < Lines.Num() && Age > 0.6f + 3.4f * static_cast<float>(Shown))
			{
				++Shown;
				RebuildLater();
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const FLinearColor Pale(0.80f, 0.74f, 0.62f);
			const TSharedRef<SVerticalBox> Page = SNew(SVerticalBox);
			if (bTruth)
			{
				return BuildTruth(Page, Pale);
			}
			Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 26.f)[ Words(DateText, EFace::Text, 16.f, Pale, ETextJustify::Center) ];
			const TSharedRef<SScrollBox> List = Scroll();
			for (int32 Index = 0; Index < Shown && Index < Lines.Num(); ++Index)
			{
				List->AddSlot().Padding(0.f, 0.f, 0.f, 16.f)[ Words(Lines[Index], EFace::Text, 20.f, Pale, ETextJustify::Center, true) ];
			}
			Page->AddSlot().FillHeight(1.f)[ List ];
			Page->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 20.f, 0.f, 0.f)
			[
				Button(TEXT("on"), Words(TEXT("Continue"), EFace::Bold, 16.f, Pale), [this]() { Back(); }, true, EBCButton::Dark)
			];
			SetFirst(TEXT("on"));
			return SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor(FLinearColor(0.004f, 0.004f, 0.004f, 0.97f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(820.f).HeightOverride(620.f)[ Page ]
			];
		}

		/** First what became of the people in this game, then what became of the real ones. */
		virtual void Back() override
		{
			if (!bTruth)
			{
				bTruth = true;
				FocusLater(TEXT("on"));
				RebuildLater();
				return;
			}
			SBCPage::Back();
		}

	private:
		TSharedRef<SWidget> BuildTruth(const TSharedRef<SVerticalBox>& Page, const FLinearColor& Pale)
		{
			// The words are those of docs/HISTORY.md, section 3.
			static const TCHAR* const Truth[] = {
				TEXT("Bonnie Parker and Clyde Barrow were real. So were Buck and Blanche Barrow, W.D. Jones, Raymond Hamilton, Henry Methvin, Frank Hamer and the families."),
				TEXT("Many events in this game are real too: the prison farm, the crash, the escape from Joplin, the raid on Eastham and the ambush of May 23, 1934, in which both of them died."),
				TEXT("We changed a lot. Towns are closer together. Events that took weeks happen in a day. The conversations, the poems and most of the townspeople are invented. In some scenes one person takes the place of another. Nobody knows for certain who fired every shot, and the game sometimes chooses one version. Raymond Hamilton was convicted of the killing in the store, but some writers believe that he was not there."),
				TEXT("Bonnie did not smoke cigars. The photograph was a joke. They did not rob the rich to help the poor. They robbed small family stores and gas stations far more often than banks."),
				TEXT("The FBI believed that they had killed thirteen people. Nine were officers of the law. We gave the victims other names out of respect for their families. These are the nine:"),
				TEXT("Eugene Moore, Malcolm Davis, Wes Harryman, Harry McGinnis, Henry Humphrey, Major Crowson, E.B. Wheeler, H.D. Murphy and Cal Campbell."),
				TEXT("John Bucher kept a store. Doyle Johnson was trying to save his car."),
				TEXT("In 1935 both mothers went to jail for thirty days, because they had helped their children.") };
			const TSharedRef<SScrollBox> List = Scroll();
			for (const TCHAR* const Paragraph : Truth)
			{
				List->AddSlot().Padding(0.f, 0.f, 12.f, 12.f)[ Words(Paragraph, EFace::Text, 17.f, Pale, ETextJustify::Left, true) ];
			}
			Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 20.f)[ Words(TEXT("What really happened"), EFace::Head, 30.f, Pale, ETextJustify::Center) ];
			Page->AddSlot().FillHeight(1.f)[ List ];
			Page->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 20.f, 0.f, 0.f)
			[
				Button(TEXT("on"), Words(TEXT("Back to the game"), EFace::Bold, 16.f, Pale), [this]() { Back(); }, true, EBCButton::Dark)
			];
			SetFirst(TEXT("on"));
			return SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor(FLinearColor(0.004f, 0.004f, 0.004f, 0.97f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(940.f).HeightOverride(840.f)[ Page ]
			];
		}

		bool bTruth = false;
		TArray<FString> Lines;
		FString DateText;
		float Age = 0.f;
		int32 Shown = 0;
	};
}

TSharedPtr<SBCPage> BCPages::MakeGame(EBCUIPage Page, UBCUISubsystem& Owner)
{
	switch (Page)
	{
	case EBCUIPage::Pause: return SNew(SBCPausePage, Owner, Page);
	case EBCUIPage::Map: return SNew(SBCMapPage, Owner, Page);
	case EBCUIPage::Journal: return SNew(SBCJournalPage, Owner, Page);
	case EBCUIPage::Newspaper: return SNew(SBCNewsPage, Owner, Page);
	case EBCUIPage::Shop: return SNew(SBCShopPage, Owner, Page);
	case EBCUIPage::Pockets: return SNew(SBCPocketsPage, Owner, Page);
	case EBCUIPage::Crew: return SNew(SBCCrewPage, Owner, Page);
	case EBCUIPage::Briefing:
	case EBCUIPage::Result: return SNew(SBCMissionPage, Owner, Page);
	case EBCUIPage::Choice: return SNew(SBCChoicePage, Owner, Page);
	case EBCUIPage::Epilogue: return SNew(SBCEpiloguePage, Owner, Page);
	default: return nullptr;
	}
}
