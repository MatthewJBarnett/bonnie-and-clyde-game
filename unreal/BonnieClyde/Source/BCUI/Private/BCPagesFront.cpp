// Title, hosting, joining and choosing a character.

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCTestMap.h"
#include "BCUISettings.h"
#include "BCUISubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "SBCPage.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"

using namespace BCStyle;

namespace
{
	const TCHAR* const AccessNames[] = { TEXT("Only me"), TEXT("Those I invite"), TEXT("My friends"), TEXT("This house") };
	const TCHAR* const AccessHelp[] = {
		TEXT("Nobody can come in. You can open the door later, while you play."),
		TEXT("Up to five others, with the code or an invitation. Nobody else can see the game."),
		TEXT("Friends of yours find the game by themselves. Others need the code."),
		TEXT("Everybody on the same local network finds the game by itself.") };

	// ---------------------------------------------------------------- title

	class SBCTitlePage : public SBCPage
	{
	protected:
		virtual void Prepare() override
		{
			if (const UBCOnlineServiceBase* Online = UI()->GetOnline())
			{
				TArray<FBCSavedGame> Saves;
				Online->GetSavedGames(Saves);
				if (const FBCSavedGame* Newest = Saves.FindByPredicate([](const FBCSavedGame& Save) { return Save.bCanLoad && Save.bHasMap; }))
				{
					LastSave = *Newest;
					bSave = true;
				}
				bRejoin = Online->CanRejoin();
			}
		}

		virtual void Refresh(float DeltaTime) override
		{
			const UBCOnlineServiceBase* Online = UI()->GetOnline();
			const FString Error = Online ? Online->GetError() : FString();
			if (Error != ShownError)
			{
				ShownError = Error;
				RebuildLater();
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			UBCUISubsystem* System = UI();
			const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
			const auto Line = [this, &List](FName Key, const FString& Label, const FString& Sub, TFunction<void()> Press)
			{
				const TSharedRef<SVerticalBox> Words2 = SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Words(Label, EFace::Head, 25.f) ];
				if (!Sub.IsEmpty())
				{
					Words2->AddSlot().AutoHeight()[ Words(Sub, EFace::Text, 12.f, Faded) ];
				}
				List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
				[
					Button(Key, Words2, MoveTemp(Press))
				];
			};
			const TWeakObjectPtr<UBCUISubsystem> Weak = System;
			if (bRejoin)
			{
				Line(TEXT("rejoin"), TEXT("Back to your friends"), TEXT("The game you dropped out of is still going on."), [Weak]()
				{
					if (UBCOnlineServiceBase* Online = Weak->GetOnline())
					{
						Weak->EnterGame();
						Weak->CastDone();
						Online->Rejoin();
					}
				});
			}
			if (bSave)
			{
				const FString Id = LastSave.Id;
				Line(TEXT("continue"), TEXT("Continue"), LastSave.Title + (LastSave.Place.IsEmpty() ? TEXT("") : TEXT(". ")) + LastSave.Place, [Weak, Id]()
				{
					if (UBCOnlineServiceBase* Online = Weak->GetOnline())
					{
						const EBCJoinAccess Access = Online->GetAccess();
						Weak->EnterGame();
						Weak->CastDone();
						Weak->DrawCurtain();
						Online->StartGame(Id, Access);
					}
				});
			}
			Line(TEXT("new"), TEXT("Start a game"), TEXT("Alone or with up to five friends, new or saved."), [Weak]() { Weak->OpenPage(EBCUIPage::Host); });
			Line(TEXT("join"), TEXT("Join a friend"), TEXT("With a code, or a game found nearby."), [Weak]() { Weak->OpenPage(EBCUIPage::Join); });
			Line(TEXT("settings"), TEXT("Settings"), FString(), [Weak]() { Weak->OpenPage(EBCUIPage::Settings); });
			Line(TEXT("quit"), TEXT("Quit"), FString(), [Weak]() { UKismetSystemLibrary::QuitGame(Weak->GetPlayWorld(), Weak->GetController(), EQuitPreference::Quit, false); });
			SetFirst(bRejoin ? TEXT("rejoin") : bSave ? TEXT("continue") : TEXT("new"));

			const TSharedRef<SVerticalBox> Page = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(TEXT("Vol. I, No. 1"), EFace::Text, 11.f, Faded) ]
					+ SHorizontalBox::Slot().AutoWidth()[ Words(TEXT("Dallas, Texas"), EFace::Text, 11.f, Faded) ]
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(TEXT("Price two cents"), EFace::Text, 11.f, Faded, ETextJustify::Right) ]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)[ Rule(true) ]
				+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("BONNIE & CLYDE"), EFace::Head, 66.f, Ink, ETextJustify::Center) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)[ Rule(true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[ Picture(TEXT("p_clyde"), 192.f, 240.f) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(10.f, 0.f, 18.f, 0.f)[ Picture(TEXT("p_bonnie"), 192.f, 240.f) ]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("PAIR SOUGHT IN FIVE STATES"), EFace::Head, 24.f, Ink, ETextJustify::Left, true) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							Words(TEXT("Officers ask the public to watch for a fast Ford and a young couple of good manners. Do not approach them. Those who have met them say they were polite, tired and in a hurry."), EFace::Text, 13.f, Ink, ETextJustify::Left, true)
						]
					]
				];
			if (!ShownError.IsEmpty())
			{
				Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Words(ShownError, EFace::Bold, 14.f, Red, ETextJustify::Left, true) ];
			}
			Page->AddSlot().AutoHeight()[ Rule() ];
			Page->AddSlot().FillHeight(1.f).Padding(0.f, 8.f, 0.f, 0.f)[ List ];
			Page->AddSlot().AutoHeight()[ Words(TEXT("A story from the years 1930 to 1934. Officers and townspeople have invented names."), EFace::Text, 11.f, Faded) ];

			// The town goes on living beside the paper.
			return SNew(SOverlay)
				+ SOverlay::Slot().HAlign(HAlign_Left).Padding(70.f, 34.f)
				[
					SNew(SBox).WidthOverride(790.f)
					[
						SNew(SBorder).BorderImage(Brush(TEXT("sheet"))).Padding(FMargin(58.f, 46.f))
						[
							Page
						]
					]
				];
		}

	private:
		FBCSavedGame LastSave;
		FString ShownError;
		bool bSave = false;
		bool bRejoin = false;
	};

	// ---------------------------------------------------------------- hosting

	class SBCHostPage : public SBCPage
	{
	protected:
		virtual void Prepare() override
		{
			if (const UBCOnlineServiceBase* Online = UI()->GetOnline())
			{
				Online->GetSavedGames(Saves);
				Access = static_cast<int32>(Online->GetAccess());
			}
		}

		virtual void Step(int32 Direction) override
		{
			Access = (Access + 4 + Direction) % 4;
			if (Access == 2 && BCTestMap::IsTownGame(UI()->GetPlayWorld()))
			{
				Access = Direction < 0 ? 1 : 3;
			}
			RebuildLater();
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			const TSharedRef<SVerticalBox> Doors = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Words(TEXT("Who may come in?"), EFace::Bold, 17.f) ];
			for (int32 Index = 0; Index < 4; ++Index)
			{
				if (Index == 2 && BCTestMap::IsTownGame(Weak->GetPlayWorld()))
				{
					// A list of friends needs a service on the internet.
					continue;
				}
				Doors->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
				[
					Button(FName(TEXT("access"), Index + 1),
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Words((Index == Access ? TEXT("\u2605 ") : TEXT("")) + FString(AccessNames[Index]), EFace::Bold, 16.f) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words(AccessHelp[Index], EFace::Text, 12.f, Faded, ETextJustify::Left, true) ],
						[this, Index]() { Access = Index; RebuildLater(); }, true, EBCButton::Line, nullptr, Index == Access)
				];
			}

			const auto Start = [this, Weak](const FString& Id, bool bNew)
			{
				UBCOnlineServiceBase* Online = Weak->GetOnline();
				if (!Online)
				{
					// Built without the online module: the world behind this page is the game.
					Weak->EnterGame();
					return;
				}
				const EBCJoinAccess Wanted = static_cast<EBCJoinAccess>(Access);
				Weak->EnterGame();
				if (!bNew)
				{
					// A saved game knows who played whom.
					Weak->CastDone();
				}
				Weak->DrawCurtain();
				Online->StartGame(Id, Wanted);
			};

			const TSharedRef<SScrollBox> List = Scroll();
			List->AddSlot().Padding(0.f, 0.f, 0.f, 6.f)
			[
				TextButton(TEXT("new"), TEXT("Begin a new story"), [Start]() { Start(FString(), true); }, true, EBCButton::Block, 18.f)
			];
			for (int32 Index = 0; Index < Saves.Num(); ++Index)
			{
				const FBCSavedGame& Save = Saves[Index];
				const FString Id = Save.Id;
				FString Detail = FString::Printf(TEXT("%s%s%.1f hours"), *Save.Place, Save.Place.IsEmpty() ? TEXT("") : TEXT(", "), Save.HoursPlayed);
				if (Save.Players.Num() > 1)
				{
					Detail += TEXT(", with ") + FString::Join(Save.Players, TEXT(", "));
				}
				if (Save.bFromAnotherHost)
				{
					Detail += TEXT(". Copy of a friend's game");
				}
				if (Save.bCanLoad && !Save.bHasMap)
				{
					Detail += TEXT(". This copy of the game does not have that map");
				}
				if (!Save.bCanLoad)
				{
					Detail += TEXT(". Needs a newer version of the game");
				}
				List->AddSlot().Padding(0.f, 0.f, 12.f, 2.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						Button(FName(TEXT("save"), Index + 1),
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Words(Save.Title, EFace::Bold, 16.f) ]
							+ SVerticalBox::Slot().AutoHeight()[ Words(Detail, EFace::Text, 12.f, Faded, ETextJustify::Left, true) ],
							[Start, Id]() { Start(Id, false); }, Save.bCanLoad && Save.bHasMap)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						TextButton(FName(TEXT("delete"), Index + 1), Deleting == Id ? TEXT("Really burn it?") : TEXT("Burn"), [this, Id]() { Delete(Id); }, true, EBCButton::Line, 12.f)
					]
				];
			}
			SetFirst(TEXT("new"));

			return Sheet(1120.f, 760.f, TEXT("START A GAME"), TEXT("The same world for everybody. Friends can come and go at any time, and you keep the saved game."),
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.46f).Padding(0.f, 0.f, 34.f, 0.f)[ Doors ]
				+ SHorizontalBox::Slot().FillWidth(0.54f)[ List ],
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuAccept"), TEXT("Choose")) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuBack"), TEXT("Back")) ]);
		}

	private:
		void Delete(const FString& Id)
		{
			if (Deleting != Id)
			{
				Deleting = Id;
			}
			else if (UBCOnlineServiceBase* Online = UI()->GetOnline())
			{
				Online->DeleteSavedGame(Id);
				Deleting.Reset();
				Saves.Reset();
				Online->GetSavedGames(Saves);
			}
			RebuildLater();
		}

		TArray<FBCSavedGame> Saves;
		FString Deleting;
		int32 Access = 1;
	};

	// ---------------------------------------------------------------- joining

	class SBCJoinPage : public SBCPage
	{
	protected:
		virtual void Prepare() override
		{
			Code = UBCUISettings::Get()->LastCode;
			if (const UBCOnlineServiceBase* Online = UI()->GetOnline())
			{
				Name = Online->GetPlayerName();
			}
			UI()->RunAction(TEXT("online.find"));
		}

		virtual void Refresh(float DeltaTime) override
		{
			Wait -= DeltaTime;
			if (Wait > 0.f)
			{
				return;
			}
			Wait = 0.5f;
			TArray<FBCUIGameEntry> Now;
			UI()->VisitProviders([&Now](IBCUIProvider& Provider) { Provider.GetUIGames(Now); return false; });
			Now.RemoveAll([](const FBCUIGameEntry& Game) { return Game.bSave; });
			const UBCOnlineServiceBase* Online = UI()->GetOnline();
			const EBCOnlineState State = Online ? Online->GetState() : EBCOnlineState::Offline;
			const FString Error = Online ? Online->GetError() : FString(TEXT("This build has no online module."));
			bool bChanged = Now.Num() != Games.Num() || State != ShownState || Error != ShownError;
			for (int32 Index = 0; !bChanged && Index < Now.Num(); ++Index)
			{
				bChanged = Now[Index].Id != Games[Index].Id || Now[Index].Players != Games[Index].Players;
			}
			Games = MoveTemp(Now);
			ShownState = State;
			ShownError = Error;
			if (bChanged)
			{
				RebuildLater();
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const bool bBusy = ShownState == EBCOnlineState::Connecting || ShownState == EBCOnlineState::Reconnecting;
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			const TSharedRef<SVerticalBox> Left = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("Your name"), EFace::Bold, 14.f) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 18.f)
				[
					SNew(SBox).HeightOverride(44.f)
					[
						SNew(SEditableTextBox).Text(FText::FromString(Name)).Font(Font(EFace::Text, 17.f))
						.OnTextChanged_Lambda([this](const FText& Text) { Name = Text.ToString().Left(24); })
						.OnTextCommitted_Lambda([this, Weak](const FText& Text, ETextCommit::Type)
						{
							UBCOnlineServiceBase* Online = Weak.IsValid() ? Weak->GetOnline() : nullptr;
							const FString Clean = Text.ToString().TrimStartAndEnd().Left(24);
							if (Online && !Clean.IsEmpty())
							{
								Online->SetPlayerName(Clean);
							}
						})
					]
				]
				+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("Code from your friend"), EFace::Bold, 14.f) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 12.f)
				[
					SNew(SBox).HeightOverride(64.f)
					[
						SNew(SEditableTextBox).Text(FText::FromString(Code)).Font(Font(EFace::Head, 32.f)).HintText(FText::FromString(TEXT("KDRMP")))
						.OnTextChanged_Lambda([this](const FText& Text) { Code = Text.ToString().TrimStartAndEnd().Left(64); })
						.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type How)
						{
							Code = Text.ToString().TrimStartAndEnd().Left(64);
							if (How == ETextCommit::OnEnter)
							{
								Join(Code);
							}
						})
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					TextButton(TEXT("join"), bBusy ? TEXT("Knocking...") : TEXT("Join"), [this]() { Join(Code); }, !bBusy, EBCButton::Block, 18.f)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[ Words(ShownError, EFace::Bold, 13.f, Red, ETextJustify::Left, true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
				[
					Words(TEXT("Your friend finds the code on the page for the crew. An address such as 192.168.1.20 works as well."), EFace::Text, 12.f, Faded, ETextJustify::Left, true)
				];

			const TSharedRef<SScrollBox> List = Scroll();
			List->AddSlot()[ Words(TEXT("Games found nearby"), EFace::Bold, 14.f) ];
			if (Games.IsEmpty())
			{
				List->AddSlot().Padding(0.f, 10.f)[ Words(TEXT("None so far. The list looks again by itself."), EFace::Text, 13.f, Faded, ETextJustify::Left, true) ];
			}
			for (int32 Index = 0; Index < Games.Num(); ++Index)
			{
				const FBCUIGameEntry& Game = Games[Index];
				const FString Id = Game.Id.ToString();
				const FString Detail = FString::Printf(TEXT("%d of 6 players%s  %s"), Game.Players, Game.Ping >= 0 ? *FString::Printf(TEXT(", %d ms"), Game.Ping) : TEXT(""), *Game.Detail);
				List->AddSlot().Padding(0.f, 4.f, 12.f, 0.f)
				[
					Button(FName(TEXT("game"), Index + 1),
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Words(Game.Name, EFace::Bold, 16.f) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words(Detail, EFace::Text, 12.f, Faded) ],
						[this, Id]() { Join(Id); }, !bBusy && Game.Players < 6)
				];
			}
			SetFirst(TEXT("join"));

			return Sheet(1040.f, 660.f, TEXT("JOIN A FRIEND"), TEXT("You arrive beside them, wherever they are, without a lobby."),
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(0.f, 0.f, 34.f, 0.f)[ Left ]
				+ SHorizontalBox::Slot().FillWidth(0.5f)[ List ],
				KeyHint(TEXT("MenuBack"), TEXT("Back")));
		}

	private:
		void Join(const FString& Where)
		{
			UBCUISubsystem* System = UI();
			UBCOnlineServiceBase* Online = System ? System->GetOnline() : nullptr;
			if (!Online || Where.IsEmpty())
			{
				if (System)
				{
					System->PlaySound(TEXT("ui_error"));
				}
				return;
			}
			if (Where == Code)
			{
				UBCUISettings* Settings = UBCUISettings::Get();
				Settings->LastCode = Code;
				Settings->SaveConfig();
			}
			// The page stays until the new world is there: a refusal is shown on it.
			const FString Clean = Name.TrimStartAndEnd();
			if (!Clean.IsEmpty() && Clean != Online->GetPlayerName())
			{
				Online->SetPlayerName(Clean);
			}
			Online->Join(Where);
			Wait = 0.f;
		}

		TArray<FBCUIGameEntry> Games;
		FString Code;
		FString Name;
		FString ShownError;
		EBCOnlineState ShownState = EBCOnlineState::Offline;
		float Wait = 0.f;
	};

	// ---------------------------------------------------------------- characters

	struct FCast
	{
		FName Id;
		FString Name;
		FString Role;
		FString Bio;
		FString Style;
		FString Special;
		int32 Skills[5] = { 0, 0, 0, 0, 0 };
	};

	class SBCCastPage : public SBCPage
	{
	protected:
		virtual void Prepare() override
		{
			UBCDataSubsystem* Data = UBCDataSubsystem::Get(UI()->GetPlayWorld());
			if (!Data)
			{
				return;
			}
			static const TCHAR* Keys[] = { TEXT("driving"), TEXT("shooting"), TEXT("stealth"), TEXT("charm"), TEXT("stamina") };
			for (const FName Id : Data->GetCastIds())
			{
				const TSharedPtr<FJsonObject> Entry = Data->FindEntry(TEXT("cast"), Id);
				if (!Entry.IsValid())
				{
					continue;
				}
				FCast& One = People.AddDefaulted_GetRef();
				One.Id = Id;
				Entry->TryGetStringField(TEXT("name"), One.Name);
				Entry->TryGetStringField(TEXT("role"), One.Role);
				Entry->TryGetStringField(TEXT("bio"), One.Bio);
				Entry->TryGetStringField(TEXT("style"), One.Style);
				const TSharedPtr<FJsonObject>* Skills = nullptr;
				if (Entry->TryGetObjectField(TEXT("skills"), Skills))
				{
					for (int32 Index = 0; Index < 5; ++Index)
					{
						double Value = 0.0;
						(*Skills)->TryGetNumberField(Keys[Index], Value);
						One.Skills[Index] = FMath::RoundToInt32(Value);
					}
				}
				const TSharedPtr<FJsonObject>* Special = nullptr;
				if (Entry->TryGetObjectField(TEXT("special"), Special))
				{
					FString Name, Text;
					(*Special)->TryGetStringField(TEXT("name"), Name);
					(*Special)->TryGetStringField(TEXT("text"), Text);
					One.Special = Name + TEXT(": ") + Text + TEXT(".");
				}
			}
			if (const ABCPlayerState* Player = Cast<ABCPlayerState>(UI()->GetLocalState()))
			{
				Mine = Player->CastId;
				Shown = Mine;
			}
			if (Shown.IsNone() && People.Num() > 0)
			{
				Shown = People[0].Id;
			}
			Taken = FindTaken();
		}

		/** Who plays whom, from replicated state: also somebody who chose a moment ago, and places kept for people who dropped out. */
		TMap<FName, FString> FindTaken() const
		{
			TMap<FName, FString> Result;
			for (const FBCCrewView& Member : UI()->GetHud().Crew)
			{
				if (!Member.bLocal && !Member.CastId.IsNone())
				{
					Result.Add(Member.CastId, Member.Name);
				}
			}
			if (const UBCOnlineServiceBase* Online = UI()->GetOnline())
			{
				for (const FCast& One : People)
				{
					if (One.Id != Mine && !Result.Contains(One.Id) && Online->IsCastTaken(One.Id))
					{
						Result.Add(One.Id, FString());
					}
				}
			}
			return Result;
		}

		virtual void Refresh(float DeltaTime) override
		{
			const ABCPlayerState* Player = Cast<ABCPlayerState>(UI()->GetLocalState());
			const FName Now = Player ? Player->CastId : NAME_None;
			if (Now != Mine)
			{
				Mine = Now;
				RebuildLater();
			}
			if (!Asked.IsNone())
			{
				AskedFor += DeltaTime;
				if (Mine == Asked)
				{
					UI()->PlaySound(TEXT("ui_stamp"));
					Asked = NAME_None;
					Close();
					return;
				}
				// The server gives a character to one player only and answers by changing the player state. No change means no.
				if (AskedFor > 3.f)
				{
					Asked = NAME_None;
					Message = TEXT("Somebody was quicker. Choose another.");
					UI()->PlaySound(TEXT("ui_error"));
					RebuildLater();
				}
			}
			Wait -= DeltaTime;
			if (Wait <= 0.f)
			{
				Wait = 0.3f;
				TMap<FName, FString> New = FindTaken();
				if (!New.OrderIndependentCompareEqual(Taken))
				{
					Taken = MoveTemp(New);
					RebuildLater();
				}
			}
		}

		virtual void Back() override
		{
			Close();
		}

		void Close()
		{
			UI()->CastDone();
			UI()->ClosePage(EBCUIPage::Cast);
		}

		void Choose(FName Id)
		{
			Message.Reset();
			if (Id == Mine)
			{
				UI()->PlaySound(TEXT("ui_stamp"));
				Close();
				return;
			}
			if (Taken.Contains(Id) || !Asked.IsNone())
			{
				UI()->PlaySound(TEXT("ui_error"));
				return;
			}
			Asked = Id;
			AskedFor = 0.f;
			if (UBCOnlineServiceBase* Online = UI()->GetOnline())
			{
				Online->ChooseCast(Id);
			}
			else if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(UI()->GetController()))
			{
				Player->RequestCast(Id);
			}
			RebuildLater();
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(5.f));
			for (int32 Index = 0; Index < People.Num(); ++Index)
			{
				const FCast& One = People[Index];
				const FName Id = One.Id;
				const FString* By = Taken.Find(Id);
				const TSharedRef<SOverlay> Poster = SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SBorder).BorderImage(Brush(TEXT("paper"))).Padding(8.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("WANTED"), EFace::Head, 19.f, Ink, ETextJustify::Center) ]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Picture(FName(*(TEXT("p_") + Id.ToString())), 138.f, 172.f, By ? FLinearColor(0.55f, 0.53f, 0.50f) : FLinearColor::White) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)[ Words(One.Name, EFace::Bold, 12.f, Ink, ETextJustify::Center) ]
						]
					];
				if (By || Id == Mine || Id == Asked)
				{
					const FString Stamp = By ? (By->IsEmpty() ? FString(TEXT("TAKEN")) : TEXT("TAKEN BY ") + By->ToUpper()) : Id == Mine ? FString(TEXT("YOU")) : FString(TEXT("ASKING..."));
					Poster->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SBorder).BorderImage(Brush(TEXT("stamp"))).BorderBackgroundColor(By ? Red : Green).Padding(FMargin(14.f, 10.f))
						.RenderTransform(FSlateRenderTransform(FQuat2f(FMath::DegreesToRadians(-11.f)))).RenderTransformPivot(FVector2D(0.5, 0.5))
						[
							SNew(SBox).MaxDesiredWidth(118.f)[ Words(Stamp, EFace::Head, 15.f, By ? Red : Green, ETextJustify::Center, true) ]
						]
					];
				}
				Grid->AddSlot(Index % 5, Index / 5)
				[
					Button(Id, Poster, [this, Id]() { Choose(Id); }, true, EBCButton::Line, [this, Id]()
					{
						if (Shown != Id)
						{
							Shown = Id;
							RebuildLater();
						}
					}, Id == Shown)
				];
			}
			SetFirst(Shown);

			const TSharedRef<SVerticalBox> About = SNew(SVerticalBox);
			if (const FCast* One = People.FindByPredicate([this](const FCast& Item) { return Item.Id == Shown; }))
			{
				static const TCHAR* Names[] = { TEXT("Driving"), TEXT("Shooting"), TEXT("Quiet"), TEXT("Charm"), TEXT("Wind") };
				About->AddSlot().AutoHeight()[ Words(One->Name, EFace::Head, 30.f, Ink, ETextJustify::Left, true) ];
				About->AddSlot().AutoHeight()[ Words(One->Role, EFace::Bold, 14.f, Red) ];
				About->AddSlot().AutoHeight().Padding(0.f, 10.f)[ Words(One->Bio, EFace::Text, 14.f, Ink, ETextJustify::Left, true) ];
				About->AddSlot().AutoHeight()[ Words(One->Style, EFace::Text, 14.f, Faded, ETextJustify::Left, true) ];
				About->AddSlot().AutoHeight().Padding(0.f, 12.f)[ Rule() ];
				for (int32 Index = 0; Index < 5; ++Index)
				{
					FString Stars;
					for (int32 Star = 0; Star < 5; ++Star)
					{
						Stars += Star < One->Skills[Index] ? TEXT("\u2605") : TEXT(" \u00b7 ");
					}
					About->AddSlot().AutoHeight().Padding(0.f, 1.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)[ Words(Names[Index], EFace::Text, 14.f) ]
						+ SHorizontalBox::Slot().AutoWidth()[ Words(Stars, EFace::Text, 14.f, Red) ]
					];
				}
				About->AddSlot().AutoHeight().Padding(0.f, 12.f)[ Rule() ];
				About->AddSlot().AutoHeight()[ Words(One->Special, EFace::Bold, 14.f, Ink, ETextJustify::Left, true) ];
			}
			About->AddSlot().FillHeight(1.f)[ SNullWidget::NullWidget ];
			if (!Message.IsEmpty())
			{
				About->AddSlot().AutoHeight()[ Words(Message, EFace::Bold, 14.f, Red, ETextJustify::Left, true) ];
			}
			const UBCOnlineServiceBase* Online = UI()->GetOnline();
			const FString Code = Online ? Online->GetCode() : FString();
			if (!Code.IsEmpty())
			{
				About->AddSlot().AutoHeight()[ Words(TEXT("Code for friends: ") + Code, EFace::Bold, 14.f) ];
			}

			return Sheet(1400.f, 860.f, TEXT("WHO ARE YOU?"), TEXT("One of each. Ten outlaws, up to six of them in the game. You can change later in a hideout or on the page for the crew.\nYou can play anyone at any time. The main story follows Bonnie and Clyde."),
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ Grid ]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(26.f, 4.f, 0.f, 0.f)[ About ],
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuAccept"), TEXT("Be this one")) ]
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuBack"), TEXT("Keep who you are")) ]);
		}

	private:
		TArray<FCast> People;
		TMap<FName, FString> Taken;
		FName Mine;
		FName Shown;
		FName Asked;
		float AskedFor = 0.f;
		float Wait = 0.f;
		FString Message;
	};
}

TSharedPtr<SBCPage> BCPages::MakeFront(EBCUIPage Page, UBCUISubsystem& Owner)
{
	switch (Page)
	{
	case EBCUIPage::Title: return SNew(SBCTitlePage, Owner, Page);
	case EBCUIPage::Host: return SNew(SBCHostPage, Owner, Page);
	case EBCUIPage::Join: return SNew(SBCJoinPage, Owner, Page);
	case EBCUIPage::Cast: return SNew(SBCCastPage, Owner, Page);
	default: return nullptr;
	}
}
