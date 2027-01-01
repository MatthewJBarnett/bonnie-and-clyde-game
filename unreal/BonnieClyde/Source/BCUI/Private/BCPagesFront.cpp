// Title, hosting, joining and choosing a character.

#include "BCComplete.h"
#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCInputSubsystem.h"
#include "BCTestMap.h"
#include "BCUISettings.h"
#include "BCUISubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "SBCPage.h"
#include "Widgets/Images/SImage.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"

using namespace BCStyle;

namespace
{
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
				if (const FBCSavedGame* Newest = Saves.FindByPredicate([](const FBCSavedGame& Save) { return Save.bCanLoad && Save.bHasMap && !Save.bOlderGame; }))
				{
					LastSave = *Newest;
					bSave = true;
				}
				// Those of the game before stand in the list, but New game comes first.
				bAnySave = Saves.ContainsByPredicate([](const FBCSavedGame& Save) { return Save.bCanLoad && Save.bHasMap; });
				bRejoin = Online->CanRejoin();
			}
		}

		virtual void Refresh(float DeltaTime) override
		{
			const UBCOnlineServiceBase* Online = UI()->GetOnline();
			const FString Trouble = Online ? Online->GetError() : FString();
			const FString Error = Trouble.IsEmpty() ? UI()->GetFarewell() : Trouble;
			if (Error != ShownError)
			{
				ShownError = Error;
				RebuildLater();
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			UBCUISubsystem* System = UI();
			const TSharedRef<SScrollBox> List = Scroll(TEXT("lines"));
			const auto Line = [this, &List](FName Key, const FString& Label, const FString& Sub, TFunction<void()> Press)
			{
				const TSharedRef<SVerticalBox> Words2 = SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Words(Label, EFace::Head, 25.f) ];
				if (!Sub.IsEmpty())
				{
					Words2->AddSlot().AutoHeight()[ Words(Sub, EFace::Text, 14.f, Faded) ];
				}
				List->AddSlot().Padding(0.f, 0.f, 12.f, 2.f)
				[
					Button(Key, Words2, MoveTemp(Press))
				];
			};
			const TWeakObjectPtr<UBCUISubsystem> Weak = System;
			const FString& Lacking = BCComplete::Missing();
			// Until the program ends: whoever chose to play anyway is not asked again.
			static bool bPlayAnyway = false;
			if (!Lacking.IsEmpty() && !bPlayAnyway && !FApp::IsUnattended())
			{
				// Half a game looks like a broken one, so it is said first. The list may be wrong, so nobody is kept out.
				List->AddSlot().Padding(8.f, 0.f, 12.f, 8.f)[ Words(TEXT("THIS COPY IS NOT COMPLETE"), EFace::Head, 25.f, Red) ];
				List->AddSlot().Padding(8.f, 0.f, 12.f, 8.f)[ Words(TEXT("Missing: ") + Lacking + TEXT("."), EFace::Bold, 16.f, Ink, ETextJustify::Left, true) ];
				List->AddSlot().Padding(8.f, 0.f, 12.f, 12.f)[ Words(TEXT("Quit the game, then double-click Update and Play in the folder of the game. It makes what is missing and starts the game again."), EFace::Text, 14.f, Ink, ETextJustify::Left, true) ];
				Line(TEXT("anyway"), TEXT("Play anyway"), TEXT("Some of these things may not be there, or may look or sound wrong."), [this]()
				{
					bPlayAnyway = true;
					// The first line of the next page, and not the button that quits.
					FocusLater(NAME_None);
					RebuildLater();
				});
				Line(TEXT("quit"), TEXT("Quit the game"), FString(), [Weak]() { UKismetSystemLibrary::QuitGame(Weak->GetPlayWorld(), Weak->GetController(), EQuitPreference::Quit, false); });
				SetFirst(TEXT("quit"));
			}
			else
			{
			if (bRejoin)
			{
				Line(TEXT("rejoin"), TEXT("Back to your friends"), FString(), [Weak]()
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
				const EBCJoinAccess Access = LastSave.Access;
				Line(TEXT("continue"), TEXT("Continue"), FString(), [Weak, Id, Access]()
				{
					if (UBCOnlineServiceBase* Online = Weak->GetOnline())
					{
						// The same door as last time: whoever played with friends finds it open.
						Weak->EnterGame();
						Weak->CastDone();
						Weak->DrawCurtain();
						Online->StartGame(Id, Access);
					}
				});
			}
			Line(TEXT("new"), TEXT("New game"), FString(), [Weak]()
			{
				// With a code from the beginning: a friend can come in at any time, and the world need not be opened again for it.
				Weak->EnterGame();
				if (UBCOnlineServiceBase* Online = Weak->GetOnline())
				{
					Weak->DrawCurtain();
					Online->StartGame(FString(), EBCJoinAccess::Invited);
				}
			});
			if (bAnySave)
			{
				Line(TEXT("load"), TEXT("Load game"), FString(), [Weak]() { Weak->OpenPage(EBCUIPage::Host); });
			}
			Line(TEXT("join"), TEXT("Join a friend"), FString(), [Weak]() { Weak->OpenPage(EBCUIPage::Join); });
			Line(TEXT("settings"), TEXT("Settings"), FString(), [Weak]() { Weak->OpenPage(EBCUIPage::Settings); });
			Line(TEXT("quit"), TEXT("Quit"), FString(), [Weak]() { UKismetSystemLibrary::QuitGame(Weak->GetPlayWorld(), Weak->GetController(), EQuitPreference::Quit, false); });
			SetFirst(bRejoin ? TEXT("rejoin") : bSave ? TEXT("continue") : TEXT("new"));
			}

			const TSharedRef<SVerticalBox> Page = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)[ Rule(true) ]
				+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("BONNIE & CLYDE"), EFace::Head, 66.f, Ink, ETextJustify::Center) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)[ Rule(true) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right)[ Picture(TEXT("p_clyde"), 192.f, 240.f) ]
					+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Left).Padding(12.f, 0.f, 0.f, 0.f)[ Picture(TEXT("p_bonnie"), 192.f, 240.f) ]
				];
			if (!ShownError.IsEmpty())
			{
				Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Words(ShownError, EFace::Bold, 14.f, Red, ETextJustify::Left, true) ];
			}
			Page->AddSlot().AutoHeight()[ Rule() ];
			Page->AddSlot().FillHeight(1.f).Padding(0.f, 8.f, 0.f, 0.f)[ List ];
			const UBCOnlineServiceBase* Service = System->GetOnline();
			const FString Version = Service ? Service->GetVersionText() : FString();
			if (!Version.IsEmpty())
			{
				// Friends compare it before they play together.
				Page->AddSlot().AutoHeight()[ Words(TEXT("Version of ") + Version, EFace::Text, 13.f, Ink) ];
			}
			Page->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(-8.f, 0.f, 0.f, 0.f)[ TextButton(TEXT("about"), TEXT("About this game"), [Weak]() { Weak->OpenPage(EBCUIPage::About); }, true, EBCButton::Line, 13.f) ];

			// The town goes on living beside the paper. Larger letters get a larger sheet, as in SBCPage::Sheet.
			const float Grow = FMath::Max(1.f, GetTextScale());
			return SNew(SOverlay)
				+ SOverlay::Slot().HAlign(HAlign_Left).Padding(70.f, 24.f)
				[
					SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left).VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(790.f * Grow).HeightOverride(990.f * Grow)
						[
							SNew(SBorder).BorderImage(Brush(TEXT("sheet"))).Padding(FMargin(58.f, 46.f))
							[
								Page
							]
						]
					]
				];
		}

	private:
		FBCSavedGame LastSave;
		FString ShownError;
		bool bSave = false;
		bool bAnySave = false;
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
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			const auto Start = [Weak](const FString& Id, EBCJoinAccess Wanted)
			{
				if (UBCOnlineServiceBase* Online = Weak->GetOnline())
				{
					Weak->EnterGame();
					// A saved game knows who played whom.
					Weak->CastDone();
					Weak->DrawCurtain();
					Online->StartGame(Id, Wanted);
				}
			};
			const TSharedRef<SScrollBox> List = Scroll(TEXT("saves"));
			for (int32 Index = 0; Index < Saves.Num(); ++Index)
			{
				const FBCSavedGame& Save = Saves[Index];
				const FString Id = Save.Id;
				FString Detail = FString::Printf(TEXT("%s%s%.1f hours played"), *Save.Place, Save.Place.IsEmpty() ? TEXT("") : TEXT(", "), Save.HoursPlayed);
				if (Save.Players.Num() > 1)
				{
					Detail += TEXT(", with ") + FString::Join(Save.Players, TEXT(", "));
				}
				if (Save.bFromAnotherHost)
				{
					Detail += TEXT(". This is a copy of a friend's game");
				}
				if (Save.bCanLoad && !Save.bHasMap)
				{
					Detail += TEXT(". The large map is closed for now. The game is kept");
				}
				if (!Save.bCanLoad)
				{
					Detail += TEXT(". It can't be opened because it was saved with a newer version of the game");
				}
				List->AddSlot().Padding(0.f, 0.f, 12.f, 2.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						Button(FName(TEXT("save"), Index + 1),
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Words(Save.Title, EFace::Bold, 16.f) ]
							+ SVerticalBox::Slot().AutoHeight()[ Words(Detail, EFace::Text, 13.f, Faded, ETextJustify::Left, true) ],
							[Start, Id, Access = Save.Access]() { Start(Id, Access); }, Save.bCanLoad && Save.bHasMap)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						TextButton(FName(TEXT("delete"), Index + 1), Deleting == Id ? TEXT("Sure?") : TEXT("Delete"), [this, Id]() { Delete(Id); }, true, EBCButton::Line, 14.f)
					]
				];
			}
			SetFirst(FName(TEXT("save"), 1));

			return Sheet(860.f, 760.f, TEXT("Load game"), FString(), List,
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("MenuAccept"), TEXT("Load")) ]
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
			const UBCOnlineServiceBase* Online = UI()->GetOnline();
			const EBCOnlineState State = Online ? Online->GetState() : EBCOnlineState::Offline;
			if (State == EBCOnlineState::Offline)
			{
				// The list keeps looking for as long as it is open: the friend may start later, and macOS may only now have been told that the game may look.
				UI()->RunAction(TEXT("online.find"));
			}
			TArray<FBCUIGameEntry> Now;
			UI()->VisitProviders([&Now](IBCUIProvider& Provider) { Provider.GetUIGames(Now); return false; });
			Now.RemoveAll([](const FBCUIGameEntry& Game) { return Game.bSave; });
			const FString Error = Online ? Online->GetError() : FString(TEXT("You can only play this version of the game alone."));
			const FString Doing = Online && State == EBCOnlineState::Connecting ? Online->GetStatusText() : FString();
			const bool bPage = State != ShownState || Error != ShownError || Doing != ShownDoing;
			bool bChanged = Now.Num() != Games.Num();
			ShownDoing = Doing;
			for (int32 Index = 0; !bChanged && Index < Now.Num(); ++Index)
			{
				bChanged = Now[Index].Id != Games[Index].Id || Now[Index].Players != Games[Index].Players;
			}
			Games = MoveTemp(Now);
			ShownState = State;
			ShownError = Error;
			if (bPage)
			{
				RebuildLater();
			}
			else if (bChanged && ListBox.IsValid())
			{
				// Only the list: somebody may be typing the code beside it.
				const bool bHadFocus = ListBox->HasFocusedDescendants();
				ListBox->SetContent(BuildList());
				if (bHadFocus)
				{
					FocusLater(FName(TEXT("game"), 1));
				}
			}
		}

		virtual TSharedRef<SWidget> Build() override
		{
			const bool bBusy = ShownState == EBCOnlineState::Connecting || ShownState == EBCOnlineState::Reconnecting;
			const TWeakObjectPtr<UBCUISubsystem> Weak = UI();
			const TSharedRef<SVerticalBox> Left = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ LiveWords([this, WeakPage = AsWeak()]() { return !WeakPage.IsValid() || Wanted.IsEmpty() ? FString(TEXT("From another house")) : TEXT("Code of ") + Wanted; }, EFace::Bold, 16.f) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 12.f)
				[
					SNew(SBox).HeightOverride(56.f)
					[
						SAssignNew(CodeBox, SEditableTextBox).Style(&TypeBox()).Text(FText::FromString(Code)).Font(Font(EFace::Head, 27.f)).HintText(FText::FromString(TEXT("Code")))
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
					TextButton(TEXT("join"), bBusy ? TEXT("Joining...") : TEXT("Join"), [this]() { Join(Code); }, !bBusy, EBCButton::Block, 18.f)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[ Words(!ShownDoing.IsEmpty() ? ShownDoing : Missing.IsEmpty() ? ShownError : Missing, EFace::Bold, 14.f, ShownDoing.IsEmpty() ? Red : Ink, ETextJustify::Left, true) ];
			const TSharedRef<SVerticalBox> Who = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words(TEXT("Your name"), EFace::Bold, 15.f) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
				[
					SNew(SBox).HeightOverride(44.f)
					[
						SNew(SEditableTextBox).Style(&TypeBox()).Text(FText::FromString(Name)).Font(Font(EFace::Text, 17.f))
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
				];

			// The likely way first: a game that is there already takes one press.
			SetFirst(Games.IsEmpty() ? FName(TEXT("join")) : FName(TEXT("game"), 1));

			return Sheet(1000.f, 720.f, TEXT("Join a friend"), FString(),
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1.f)[ SAssignNew(ListBox, SBox)[ BuildList() ] ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 16.f)[ Rule() ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.56f).Padding(0.f, 0.f, 40.f, 0.f)[ Left ]
					+ SHorizontalBox::Slot().FillWidth(0.44f)[ Who ]
				],
				KeyHint(TEXT("MenuBack"), TEXT("Back")));
		}

	private:
		TSharedRef<SWidget> BuildList()
		{
			const bool bBusy = ShownState == EBCOnlineState::Connecting || ShownState == EBCOnlineState::Reconnecting;
			const TSharedRef<SScrollBox> List = Scroll();
			List->AddSlot()[ Words(TEXT("On your home network"), EFace::Bold, 16.f) ];
			if (Games.IsEmpty())
			{
				List->AddSlot().Padding(0.f, 10.f)[ Words(TEXT("Looking for games..."), EFace::Text, 20.f, Faded, ETextJustify::Left, true) ];
			}
			for (int32 Index = 0; Index < Games.Num(); ++Index)
			{
				const FBCUIGameEntry& Game = Games[Index];
				const FString Id = Game.Id.ToString();
				const FString Detail = FString::Printf(TEXT("%d of 6 players"), Game.Players);
				const FString Whose = Game.bNeedsCode ? Game.Name : FString();
				List->AddSlot().Padding(0.f, 4.f, 12.f, 0.f)
				[
					Button(FName(TEXT("game"), Index + 1),
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Words(Game.Name, EFace::Head, 27.f) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words(Detail, EFace::Text, 13.f, Faded) ],
						[this, Id, Whose]()
						{
							if (Whose.IsEmpty())
							{
								Join(Id);
								return;
							}
							// The first time in this game: its code, and then never again.
							Wanted = Whose;
							if (CodeBox.IsValid())
							{
								FSlateApplication::Get().SetKeyboardFocus(CodeBox, EFocusCause::SetDirectly);
							}
						}, !bBusy && Game.Players < 6)
				];
			}
			return List;
		}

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
				if (Online)
				{
					Missing = TEXT("Type in the code first.");
				}
				RebuildLater();
				return;
			}
			Missing.Reset();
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
		/** What is happening while joining. */
		FString ShownDoing;
		TSharedPtr<SBox> ListBox;
		TSharedPtr<SEditableTextBox> CodeBox;
		/** The game from the list whose code is asked for. */
		FString Wanted;
		/** What is not filled in yet. */
		FString Missing;
		EBCOnlineState ShownState = EBCOnlineState::Offline;
		float Wait = 0.f;
	};

	// ---------------------------------------------------------------- characters

	struct FCast
	{
		FName Id;
		FString Name;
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
					Message = TEXT("Somebody else plays this one");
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

		virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override
		{
			if (InKeyEvent.GetKey() == EKeys::E && !Shown.IsNone())
			{
				// The key that takes everything in the game takes a face as well.
				if (!InKeyEvent.IsRepeat())
				{
					Choose(Shown);
				}
				return FReply::Handled();
			}
			return SBCPage::OnKeyDown(MyGeometry, InKeyEvent);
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
			// Two rows of five faces. Bonnie and Clyde stand in the middle, larger than the others.
			const auto Face = [this](const FCast& One, bool bLarge) -> TSharedRef<SWidget>
			{
				const FName Id = One.Id;
				const FString* By = Taken.Find(Id);
				const float Wide = bLarge ? 228.f : 184.f;
				const TSharedRef<SOverlay> Poster = SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Picture(FName(*(TEXT("p_") + Id.ToString())), Wide, Wide * 1.25f, By ? FLinearColor(0.55f, 0.53f, 0.50f) : FLinearColor::White) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f).HAlign(HAlign_Center)
						[
							// The longest names a little smaller instead of cut off.
							SNew(SBox).MaxDesiredWidth(Wide)[ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[ Words(One.Name, EFace::Bold, bLarge ? 21.f : 16.f, Ink, ETextJustify::Center) ] ]
						]
					];
				if (By)
				{
					// Across the chest, in light letters: the face stays free, and it can be read.
					Poster->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 40.f)
					[
						SNew(SBorder).BorderImage(Brush(TEXT("block"))).BorderBackgroundColor(Red).Padding(FMargin(16.f, 6.f))
						[
							SNew(SBox).MaxDesiredWidth(Wide - 40.f)[ Words(By->IsEmpty() ? FString(TEXT("Taken")) : *By, EFace::Bold, 16.f, Cream, ETextJustify::Center, true) ]
						]
					];
				}
				return Button(Id, Poster, [this, Id]() { Choose(Id); }, true, EBCButton::Line, [this, Id]()
				{
					if (Shown != Id)
					{
						Shown = Id;
						RebuildLater();
					}
				}, Id == Shown);
			};
			TArray<const FCast*> Others;
			const FCast* Middle[2] = { nullptr, nullptr };
			for (const FCast& One : People)
			{
				const int32 Star = One.Id == TEXT("clyde") ? 0 : One.Id == TEXT("bonnie") ? 1 : INDEX_NONE;
				if (Star != INDEX_NONE)
				{
					Middle[Star] = &One;
				}
				else
				{
					Others.Add(&One);
				}
			}
			const TSharedRef<SHorizontalBox> Faces = SNew(SHorizontalBox);
			for (int32 Column = 0; Column < 5; ++Column)
			{
				const TSharedRef<SVerticalBox> Pair = SNew(SVerticalBox);
				for (int32 Line = 0; Line < 2; ++Line)
				{
					const int32 Place = Line * 4 + (Column > 2 ? Column - 1 : Column);
					const FCast* One = Column == 2 ? Middle[Line] : Others.IsValidIndex(Place) ? Others[Place] : nullptr;
					if (One)
					{
						Pair->AddSlot().AutoHeight().Padding(0.f, Column == 2 ? 0.f : 14.f)[ Face(*One, Column == 2) ];
					}
				}
				Faces->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f)[ Pair ];
			}
			SetFirst(Shown);

			const TSharedRef<SVerticalBox> Page = SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Faces ];
			if (!Message.IsEmpty())
			{
				Page->AddSlot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)[ Words(Message, EFace::Bold, 16.f, Red, ETextJustify::Center, true) ];
			}
			return Sheet(1290.f, 890.f, TEXT("Choose your character"), FString(), Page, SNullWidget::NullWidget);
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
