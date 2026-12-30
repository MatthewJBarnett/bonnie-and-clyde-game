// How word travels: who has it, how it gets to the next place, what goes wrong on the way, and what lies on the sheriff's desk. Numbers and texts: src/content/legend.

#include "BCWord.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLegend.h"
#include "BCLegendPlayerComponent.h"
#include "BCLegendStateComponent.h"
#include "BCLifeSubsystem.h"
#include "BCRecordComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"

namespace
{
	const TCHAR* const DeskPrefix = TEXT("word_desk_");
	const FName HamerNode(TEXT("hamer"));

	/** In the order of EBCWordChannel, as in the texts. */
	const TCHAR* ChannelText(EBCWordChannel Channel)
	{
		static const TCHAR* const Names[] = { TEXT("seen"), TEXT("call"), TEXT("phone"), TEXT("telegram"), TEXT("teletype"), TEXT("car"), TEXT("mail"), TEXT("paper"), TEXT("radio"), TEXT("talk"), TEXT("tip"), TEXT("hamer") };
		return Names[FMath::Clamp(static_cast<int32>(Channel), 0, 11)];
	}

	bool IsWire(EBCWordChannel Channel)
	{
		return Channel == EBCWordChannel::Phone || Channel == EBCWordChannel::Telegram || Channel == EBCWordChannel::Teletype;
	}

	bool IsMailOnly(const FBCWordNote& Note)
	{
		return Note.Kind == EBCWordKind::Photograph || Note.Kind == EBCWordKind::Prints;
	}

	/** The next time from which an exchange answers. */
	float Opens(float At, float From, float To)
	{
		const float Hour = FMath::Fmod(At, 24.f);
		return Hour < From ? At - Hour + From : Hour >= To ? At - Hour + 24.f + From : At;
	}

	double Round1(float Value) { return FMath::RoundToDouble(Value * 10.0) / 10.0; }
}

float FBCWord::Now() const { return Life.Now(); }

bool FBCWord::IsUp(FName Town) const
{
	const IBCLawInterface* Law = Life.Law();
	const FName Trunk(*(TEXT("trunk_") + Town.ToString()));
	return !Law || !Law->GetCutLines().ContainsByPredicate([Trunk](const FBCLawCutLine& Line) { return Line.Key == Trunk; });
}

const FBCWordNote* FBCWord::Find(int32 Id) const
{
	return Notes.FindByPredicate([Id](const FBCWordNote& Note) { return Note.Id == Id; });
}

FBCWordNote* FBCWord::Edit(int32 Id)
{
	return Notes.FindByPredicate([Id](const FBCWordNote& Note) { return Note.Id == Id; });
}

const FBCWordHolder* FBCWord::HolderOf(const FBCWordNote& Note, FName Node)
{
	return Note.Held.FindByPredicate([Node](const FBCWordHolder& Holder) { return Holder.Node == Node; });
}

bool FBCWord::HasRoot(FName Node, int32 Root) const
{
	return Notes.ContainsByPredicate([Node, Root](const FBCWordNote& Note) { return RootOf(Note) == Root && HolderOf(Note, Node); });
}

float FBCWord::StarsNow(const FBCWordNote& Note) const
{
	if (Note.bExposed || Note.Kind == EBCWordKind::Gap || Note.Kind == EBCWordKind::Question)
	{
		return 0.f;
	}
	return FMath::Max(0.f, Note.Stars * Note.Trust / 100.f - Book.Rule(TEXT("word.stale")) * (Now() - Note.Hours) / 24.f);
}

// ---------------------------------------------------------------- who knows what

FName FBCWord::OfficeAt(const FVector& Where) const
{
	FName Best;
	double BestDistance = TNumericLimits<double>::Max();
	for (const FNode& Node : Book.GetNodes())
	{
		const double Distance = FVector::DistSquared2D(Node.Position, Where);
		if (Node.Use == TEXT("office") && Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Node.Id;
		}
	}
	return Best;
}

FName FBCWord::TownAt(const FVector& Where) const
{
	FName Best;
	double BestDistance = TNumericLimits<double>::Max();
	for (const FNode& Node : Book.GetNodes())
	{
		const double Distance = FVector::DistSquared2D(Node.Position, Where);
		if (Node.Use == TEXT("town") && Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Node.Town;
		}
	}
	return Best;
}

float FBCWord::OfficeStars(FName Office, FName CastId) const
{
	float Best = 0.f;
	for (const FBCWordNote& Note : Notes)
	{
		if ((Note.Names.Contains(CastId) || Note.Truth.Contains(CastId)) && HolderOf(Note, Office))
		{
			Best = FMath::Max(Best, StarsNow(Note));
		}
	}
	return Best;
}

bool FBCWord::OfficeNames(FName Office, FName CastId) const
{
	return Notes.ContainsByPredicate([&](const FBCWordNote& Note) { return !Note.bExposed && Note.Names.Contains(CastId) && HolderOf(Note, Office); });
}

float FBCWord::FitOf(const FBCWordNote& Note, FName CastId, const FBCLawLook& Look) const
{
	const bool bNamed = Note.Names.Contains(CastId);
	const float Stars = StarsNow(Note);
	if ((!bNamed && !Note.Truth.Contains(CastId)) || Stars <= 0.f)
	{
		return 0.f;
	}
	float Fit = 0.f;
	if (Look.HasCar())
	{
		// What is written about the car, against the car that stands there. A copy with a wrong plate does not fit.
		Fit += !Note.Look.CarModel.IsNone() && Note.Look.CarModel == Look.CarModel ? 0.4f : 0.f;
		Fit += !Note.Look.CarColour.IsNone() && Note.Look.CarColour == Look.CarColour ? 0.25f : 0.f;
		Fit += !Note.Look.Plate.IsNone() && Note.Look.Plate == Look.Plate ? 0.5f : 0.f;
		Fit = FMath::Max(Fit, Note.bFace && !Look.bMasked ? 0.2f : 0.f);
	}
	else
	{
		Fit += !Note.Look.Outfit.IsNone() && Note.Look.Outfit == Look.Outfit ? 0.45f : 0.f;
		Fit += Look.bMasked ? 0.25f : Note.Kind == EBCWordKind::Photograph ? 0.85f : Note.bFace ? 0.4f : 0.f;
		if (bNamed && !Look.bMasked)
		{
			// A name helps only those who know the face that goes with it.
			Fit += 0.5f * Life.Legend().FaceOf(CastId) / 100.f;
		}
	}
	return FMath::Min(1.f, Fit) * FMath::Clamp(Stars / 2.f, 0.3f, 1.f);
}

float FBCWord::OfficeFit(FName Office, FName CastId, const FBCLawLook& Look) const
{
	float Best = 0.f;
	for (const FBCWordNote& Note : Notes)
	{
		if (HolderOf(Note, Office))
		{
			Best = FMath::Max(Best, FitOf(Note, CastId, Look));
		}
	}
	return Best;
}

bool FBCWord::TownKnows(FName Town, FName CastId) const
{
	const FName Node(*(TEXT("town_") + Town.ToString()));
	return Notes.ContainsByPredicate([&](const FBCWordNote& Note) { return Note.Names.Contains(CastId) && HolderOf(Note, Node); });
}

bool FBCWord::HasDeed(FName Node, int32 Deed, TArray<FName>* OutNames) const
{
	bool bFound = false;
	for (const FBCWordNote& Note : Notes)
	{
		if (Deed > 0 && Note.Deed == Deed && HolderOf(Note, Node))
		{
			bFound = true;
			if (OutNames)
			{
				for (const FName Name : Note.Names)
				{
					OutNames->AddUnique(Name);
				}
			}
		}
	}
	return bFound;
}

void FBCWord::GetFile(FName Node, TArray<FBCWordNote>& Out) const
{
	for (const FBCWordNote& Note : Notes)
	{
		if (HolderOf(Note, Node))
		{
			Out.Add(Note);
		}
	}
}

FString FBCWord::Explain(const FVector& Where, FName CastId) const
{
	const FName Office = OfficeAt(Where);
	// The paper that gave them away: the one that fits how they look now, not the thickest one.
	FBCLawLook Look;
	const FBCLifePlayer* Player = Life.FindPlayerByCast(CastId);
	if (const IBCLawSuspectInterface* Suspect = Player ? BCLaw::Find<IBCLawSuspectInterface>(Player->Pawn) : nullptr)
	{
		Look = Suspect->GetLawLook();
		if (const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Suspect->GetLawVehicle()))
		{
			Vehicle->GetVehicleLook(Look);
		}
	}
	const FBCWordNote* Best = nullptr;
	float BestFit = 0.f;
	for (const FBCWordNote& Note : Notes)
	{
		const float Fit = HolderOf(Note, Office) ? FitOf(Note, CastId, Look) + 0.01f * StarsNow(Note) : 0.f;
		if (Fit > BestFit)
		{
			BestFit = Fit;
			Best = &Note;
		}
	}
	if (!Best)
	{
		return FString();
	}
	// From the desk back to the eyes that saw it.
	const auto NameOf = [this](FName Id) { const FNode* Node = Book.FindNode(Id); return Node && !Node->Name.IsEmpty() ? Node->Name : Id == HamerNode ? FString(TEXT("Hamer")) : FString(TEXT("the next town")); };
	TArray<FString> Steps;
	FName At = Office;
	const int32 Root = RootOf(*Best);
	for (int32 Hop = 0; Hop < 6 && !At.IsNone(); ++Hop)
	{
		const FBCWordHolder* Holder = nullptr;
		for (const FBCWordNote& Note : Notes)
		{
			if (RootOf(Note) == Root && (Holder = HolderOf(Note, At)) != nullptr)
			{
				break;
			}
		}
		if (!Holder)
		{
			break;
		}
		FString Line = Book.Pick(FString(TEXT("why/")) + ChannelText(Holder->Channel), static_cast<uint32>(Root));
		BCLegend::Put(Line, TEXT("{who}"), Best->Who.IsEmpty() ? FString(TEXT("Somebody")) : Best->Who);
		BCLegend::Put(Line, TEXT("{from}"), NameOf(Holder->From));
		BCLegend::Put(Line, TEXT("{to}"), NameOf(At));
		BCLegend::Put(Line, TEXT("{time}"), BCLegend::TimeText(Holder->Hours));
		Steps.Insert(Line, 0);
		At = Holder->From;
	}
	const FString Place = BCLife::PlaceName(&Life, Best->Place);
	FString Text = (Place.IsEmpty() ? FString(TEXT("On the road")) : Place) + TEXT(", ") + BCLegend::TimeText(Best->Hours) + TEXT(". ");
	Text += FString::Join(Steps, TEXT(" "));
	if (!Best->Look.Plate.IsNone())
	{
		Text += TEXT(" They had the plate: ") + Best->Look.Plate.ToString() + TEXT(".");
	}
	else if (Best->Kind == EBCWordKind::Photograph)
	{
		Text += TEXT(" They had the picture.");
	}
	else if (Best->bFace)
	{
		Text += TEXT(" They had the face.");
	}
	return Text;
}

// ---------------------------------------------------------------- on the way

FBCWord::FSent FBCWord::Plan(const FBCWordNote& Note, const FNode& From, const FNode& To, float At, bool bUrgent) const
{
	FSent Best;
	Best.Note = Note.Id;
	Best.From = From.Id;
	Best.To = To.Id;
	Best.Left = At;
	// The mail always goes, once a day.
	const float Midnight = FMath::FloorToFloat(At / 24.f) * 24.f;
	const float Leaves = Book.Rule(TEXT("word.mailLeaves"));
	Best.Channel = EBCWordChannel::Mail;
	Best.Left = FMath::Fmod(At, 24.f) <= Leaves ? Midnight + Leaves : Midnight + 24.f + Leaves;
	Best.Due = Best.Left + Book.Rule(TEXT("word.mailTakes"));
	const auto Try = [&Best, At](EBCWordChannel Channel, float Due)
	{
		if (Due < Best.Due)
		{
			Best.Channel = Channel;
			Best.Left = At;
			Best.Due = Due;
		}
	};
	const IBCLawInterface* Law = Life.Law();
	const double Metres = FVector::Dist2D(From.Position, To.Position) / 100.0;
	const bool bSame = From.Town == To.Town && Metres < 900.0;
	if (IsMailOnly(Note))
	{
		if (bSame)
		{
			Try(EBCWordChannel::Call, At + Book.Rule(TEXT("word.reporter")));
		}
		return Best;
	}
	if (bSame)
	{
		if (!Law || (Law->IsPhoneWorking(From.At) && Law->IsPhoneWorking(To.At)))
		{
			Try(EBCWordChannel::Call, At + Book.Rule(TEXT("word.call")));
		}
	}
	else if (IsUp(From.Town) && IsUp(To.Town))
	{
		if (From.bTeletype && To.bTeletype)
		{
			Try(EBCWordChannel::Teletype, At + Book.Rule(TEXT("word.teletype")));
		}
		if (bUrgent && (!Law || Law->IsPhoneWorking(From.At)))
		{
			Try(EBCWordChannel::Phone, (From.bNight && To.bNight ? At : Opens(At, Book.Rule(TEXT("word.phoneFrom")), Book.Rule(TEXT("word.phoneTo")))) + Book.Rule(TEXT("word.phone")));
		}
		Try(EBCWordChannel::Telegram, Opens(At, Book.Rule(TEXT("word.telegramFrom")), Book.Rule(TEXT("word.telegramTo"))) + Book.Rule(TEXT("word.telegram")));
	}
	if (bUrgent)
	{
		// A minute is an hour: metres, by metres a second, by sixty.
		Try(EBCWordChannel::Car, At + Book.Rule(TEXT("word.carDelay")) + static_cast<float>(Metres) * Book.Rule(TEXT("word.road"), 1.25f) / FMath::Max(1.f, Book.Rule(TEXT("word.car"), 12.f)) / 60.f);
	}
	return Best;
}

void FBCWord::Send(int32 Id, FName From, FName To, bool bUrgent, float Delay)
{
	const FBCWordNote* Note = Find(Id);
	const FNode* Here = Book.FindNode(From);
	const FNode* There = Book.FindNode(To);
	if (Note && Here && There && From != To && !HasRoot(To, RootOf(*Note)) && !Under.ContainsByPredicate([&](const FSent& Sent) { return Sent.Note == Id && Sent.To == To; }))
	{
		Under.Add(Plan(*Note, *Here, *There, Now() + Delay, bUrgent));
	}
}

void FBCWord::SendBy(int32 Id, FName From, FName To, EBCWordChannel Channel, float Due)
{
	const FBCWordNote* Note = Find(Id);
	if (Note && !HasRoot(To, RootOf(*Note)) && !Under.ContainsByPredicate([&](const FSent& Sent) { return Sent.Note == Id && Sent.To == To && Sent.Due <= Due; }))
	{
		FSent& Sent = Under.AddDefaulted_GetRef();
		Sent.Note = Id;
		Sent.From = From;
		Sent.To = To;
		Sent.Channel = Channel;
		Sent.Left = Now();
		Sent.Due = Due;
	}
}

float FBCWord::NextRadio(float At) const
{
	const float Midnight = FMath::FloorToFloat(At / 24.f) * 24.f;
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const float Hour = Book.Rule(*FString::Printf(TEXT("word.radio.%d"), Index), -1.f);
		if (Hour >= 0.f && Midnight + Hour > At)
		{
			return Midnight + Hour;
		}
	}
	return Midnight + 24.f + Book.Rule(TEXT("word.radio.0"), 7.f);
}

int32 FBCWord::Garble(int32 Id, EBCWordChannel Channel)
{
	const FBCWordNote* Note = Find(Id);
	if (!Note || IsMailOnly(*Note) || FMath::FRand() >= Book.Rule(*FString::Printf(TEXT("word.error.%s"), ChannelText(Channel))))
	{
		return Id;
	}
	// An honest mistake: one letter, one colour, one car taken for its neighbour.
	FBCWordNote Copy = *Note;
	Copy.Parent = RootOf(*Note);
	Copy.Held.Reset();
	const int32 Which = FMath::RandHelper(3);
	if (Which == 0 && !Copy.Look.Plate.IsNone())
	{
		FString Plate = Copy.Look.Plate.ToString();
		for (int32 Index = Plate.Len() - 1; Index >= 0; --Index)
		{
			if (FChar::IsDigit(Plate[Index]))
			{
				Plate[Index] = static_cast<TCHAR>(TEXT('0') + (Plate[Index] - TEXT('0') + 1 + FMath::RandHelper(8)) % 10);
				break;
			}
		}
		Copy.Look.Plate = FName(*Plate);
	}
	else if (Which == 1 && !Copy.Look.CarModel.IsNone())
	{
		static const TCHAR* const Models[] = { TEXT("ford_v8_sedan"), TEXT("ford_v8_b400"), TEXT("chevrolet_confederate"), TEXT("plymouth"), TEXT("ford_model_a") };
		Copy.Look.CarModel = FName(Models[FMath::RandHelper(UE_ARRAY_COUNT(Models))]);
	}
	else if (!Copy.Look.CarColour.IsNone())
	{
		Copy.Look.CarColour = NAME_None;
	}
	else
	{
		Copy.Look.Outfit = NAME_None;
	}
	Copy.bWrong = true;
	Copy.Id = NextId++;
	Notes.Add(Copy);
	return Copy.Id;
}

void FBCWord::Hold(int32 Id, FName Node, FName From, EBCWordChannel Channel)
{
	FBCWordNote* Note = Edit(Id);
	if (Note && !HolderOf(*Note, Node))
	{
		FBCWordHolder& Holder = Note->Held.AddDefaulted_GetRef();
		Holder.Node = Node;
		Holder.From = From;
		Holder.Channel = Channel;
		Holder.Hours = Now();
	}
}

void FBCWord::Deliver(const FSent& Sent)
{
	const FBCWordNote* Note = Find(Sent.Note);
	if (!Note || HasRoot(Sent.To, RootOf(*Note)))
	{
		return;
	}
	Overheard(Sent);
	const int32 Id = Garble(Sent.Note, Sent.Channel);
	Hold(Id, Sent.To, Sent.From, Sent.Channel);
	PassOn(Id, Sent.To, Sent.From, Sent.Channel);
}

int32 FBCWord::Learn(const FBCWordNote& In, FName Node, EBCWordChannel Channel)
{
	if (!Book.IsReady() || !Book.FindNode(Node))
	{
		return 0;
	}
	FBCWordNote Note = In;
	Note.Id = NextId++;
	Note.Parent = 0;
	Note.Held.Reset();
	if (Note.Hours <= 0.f)
	{
		Note.Hours = Now();
	}
	if (Note.Deed == 0)
	{
		// Which deed is it about? The nearest one of the last hours by somebody who was there.
		if (const UBCRecordComponent* Record = Life.Record())
		{
			double Closest = FMath::Square(15000.0);
			for (const FBCDeedRecord& Deed : Record->GetDeeds())
			{
				const double Distance = FVector::DistSquared2D(Deed.Position, Note.Position);
				if (FMath::Abs(Note.Hours - Deed.Hours) < 3.f && Distance <= Closest && Deed.Doers.ContainsByPredicate([&Note](FName Doer) { return Note.Truth.Contains(Doer); }))
				{
					Closest = Distance;
					Note.Deed = Deed.Id;
				}
			}
		}
	}
	if (Note.Kind == EBCWordKind::Tip)
	{
		Note.Trust = static_cast<uint8>(FMath::Clamp(100.f * Book.Rule(TEXT("word.tip"), 0.75f) * FMath::Pow(Book.Rule(TEXT("word.caught"), 0.5f), static_cast<float>(Fooled.FindRef(Node))), 5.f, 100.f));
		// Below 0: the men are on their way already.
		Note.CheckAt = Note.CheckAt != 0.f ? Note.CheckAt : Now() + Book.Rule(TEXT("word.tipHours"), 6.f);
	}
	Notes.Add(Note);
	Hold(Note.Id, Node, NAME_None, Channel);
	Clean();
	const FNode* Here = Book.FindNode(Node);
	if (Here->Use == TEXT("office") && Note.Names.IsEmpty() && Note.Kind == EBCWordKind::Report)
	{
		Reason(Note.Id, Node);
	}
	PassOn(Note.Id, Node, NAME_None, Channel);
	return Note.Id;
}

void FBCWord::PassOn(int32 Id, FName Node, FName From, EBCWordChannel Channel)
{
	const FBCWordNote* Found = Find(Id);
	const FNode* Here = Book.FindNode(Node);
	if (!Found || !Here)
	{
		return;
	}
	// A copy: sending may move the list.
	const FBCWordNote Note = *Found;
	const float Time = Now();
	const bool bFirst = From.IsNone();
	const FNode* Paper = Book.GetNodes().FindByPredicate([Here](const FNode& Other) { return Other.Use == TEXT("paper") && Other.Town == Here->Town; });
	const FNode* Town = Book.GetNodes().FindByPredicate([Here](const FNode& Other) { return Other.Use == TEXT("town") && Other.Town == Here->Town; });
	const bool bNews = Note.Kind == EBCWordKind::Report && Note.Weight > 0.f;

	if (Here->Use == TEXT("office"))
	{
		if (!bFirst)
		{
			return;
		}
		if (bNews && Town)
		{
			// The switchboard, the deputy's wife, the barber.
			SendBy(Id, Node, Town->Id, EBCWordChannel::Talk, Time + Book.Rule(TEXT("word.gossip")));
		}
		if (Paper && ((bNews && Note.Weight >= 0.3f) || Note.Kind == EBCWordKind::Photograph))
		{
			// A picture is given out in the morning, when the mail goes. Until then it lies on the desk.
			const float Day = FMath::FloorToFloat(Time / 24.f) * 24.f + Book.Rule(TEXT("word.mailLeaves"));
			const float From8 = Day > Time ? Day : Day + 24.f;
			SendBy(Id, Node, Paper->Id, EBCWordChannel::Call, (IsMailOnly(Note) ? From8 : Time) + Book.Rule(TEXT("word.reporter")));
		}
		const bool bSerious = Note.Stars >= Book.Rule(TEXT("word.serious"));
		const bool bAll = bSerious || IsMailOnly(Note) || (Note.Kind == EBCWordKind::Statement && Note.Stars >= Book.Rule(TEXT("word.small")));
		if (bAll || (Note.Stars >= Book.Rule(TEXT("word.small")) && Note.Kind != EBCWordKind::Question && Note.Kind != EBCWordKind::Gap))
		{
			const FNode* Nearest = nullptr;
			for (const FNode& Other : Book.GetNodes())
			{
				if (Other.Use != TEXT("office") || Other.Id == Node)
				{
					continue;
				}
				if (bAll)
				{
					Send(Id, Node, Other.Id, bSerious, 0.f);
				}
				else if (!Nearest || FVector::DistSquared2D(Other.Position, Here->Position) < FVector::DistSquared2D(Nearest->Position, Here->Position))
				{
					Nearest = &Other;
				}
			}
			if (Nearest)
			{
				Send(Id, Node, Nearest->Id, false, 0.f);
			}
		}
	}
	else if (Here->Use == TEXT("paper"))
	{
		// On the street at six, if it came in before the presses.
		const float Midnight = FMath::FloorToFloat(Time / 24.f) * 24.f;
		const float Print = FMath::Fmod(Time, 24.f) < Book.Rule(TEXT("word.deadline")) ? Midnight + Book.Rule(TEXT("word.print")) : Midnight + 24.f + Book.Rule(TEXT("word.print"));
		for (const FNode& Other : Book.GetNodes())
		{
			if (Other.Town == Here->Town && (Other.Use == TEXT("town") || Other.Use == TEXT("office")))
			{
				SendBy(Id, Node, Other.Id, EBCWordChannel::Paper, Print);
			}
			else if (Channel == EBCWordChannel::Call && ((Other.Use == TEXT("paper") && Note.Weight >= 0.8f) || Other.Use == TEXT("radio")))
			{
				// The first paper that has it sells it to the others.
				Send(Id, Node, Other.Id, true, 0.f);
			}
		}
	}
	else if (Here->Use == TEXT("radio"))
	{
		const float Air = NextRadio(Time);
		for (const FNode& Other : Book.GetNodes())
		{
			if (Other.Use == TEXT("town") || Other.Use == TEXT("office"))
			{
				SendBy(Id, Node, Other.Id, EBCWordChannel::Radio, Air);
			}
		}
	}
	else if (Here->Use == TEXT("town"))
	{
		if (IBCLawInterface* Law = Life.Law())
		{
			for (const FName Name : Note.Names)
			{
				const bool bHome = Book.FindNode(OfficeAt(Note.Position)) && TownAt(Note.Position) == Here->Town;
				Law->HearRumour(Here->Town, Name, Note.Crime, Note.Sympathy, Note.Weight, bHome);
			}
		}
		Life.Legend().OnTownHears(Note, Here->Town, Channel);
		const FNode* Source = Book.FindNode(From);
		if (Channel != EBCWordChannel::Radio && (!Source || Source->Use != TEXT("town")))
		{
			// Whoever drives to the next town takes it along, at the speed of people who stop to talk.
			for (const FNode& Other : Book.GetNodes())
			{
				if (Other.Use == TEXT("town") && Other.Id != Node)
				{
					SendBy(Id, Node, Other.Id, EBCWordChannel::Talk, Time + static_cast<float>(FVector::Dist2D(Other.Position, Here->Position)) / 100000.f / FMath::Max(0.01f, Book.Rule(TEXT("word.talk"), 0.12f)));
				}
			}
			if (Channel == EBCWordChannel::Seen && Paper && Note.Weight >= 0.3f)
			{
				SendBy(Id, Node, Paper->Id, EBCWordChannel::Call, Time + 2.f * Book.Rule(TEXT("word.reporter")));
			}
		}
	}
}

void FBCWord::Reason(int32 Id, FName Office)
{
	FBCWordNote* Note = Edit(Id);
	if (!Note)
	{
		return;
	}
	// The same plate, or the same car, as somebody whose name is in the drawer.
	for (const FBCWordNote& Old : Notes)
	{
		const bool bPlate = !Note->Look.Plate.IsNone() && Old.Look.Plate == Note->Look.Plate;
		const bool bCar = !Note->Look.CarModel.IsNone() && Old.Look.CarModel == Note->Look.CarModel && Old.Look.CarColour == Note->Look.CarColour && !Note->Look.CarColour.IsNone();
		if (Old.Id != Id && Old.Names.Num() > 0 && !Old.bExposed && (bPlate || bCar) && HolderOf(Old, Office) && FMath::FRand() < Book.Rule(TEXT("word.link")) * (bPlate ? 1.f : 0.4f))
		{
			Note->Names = Old.Names;
			Note->bWrong = !Note->Names.ContainsByPredicate([Note](FName Name) { return Note->Truth.Contains(Name); });
			return;
		}
	}
	if (Note->Stars >= Book.Rule(TEXT("word.small")) && FMath::FRand() < Book.Rule(TEXT("word.wrongMan")) && Book.GetDead().Num() > 0)
	{
		// Somebody it was not. He has an alibi, and a bad week.
		const int32 Pick = static_cast<int32>(BCLife::Hash(static_cast<uint32>(Id), 1931) % static_cast<uint32>(Book.GetDead().Num()));
		Note->Suspect = Book.GetDead()[Pick].Name;
	}
}

void FBCWord::WriteUp(const FBCWordBooking& Booking)
{
	const FName Office = OfficeAt(Booking.Position);
	if (Booking.CastId.IsNone() || Office.IsNone() || !Book.IsReady())
	{
		return;
	}
	FBCWordNote Base;
	Base.Crime = TEXT("arrest");
	Base.Truth = { Booking.CastId };
	Base.Position = Booking.Position;
	Base.Place = Life.NearestPlaceTo(Booking.Position);
	Base.Hours = Now();
	Base.Who = Booking.Officer.IsEmpty() ? FString(TEXT("the desk sergeant")) : Booking.Officer;
	Base.Look = Booking.Look;
	Base.Look.bMasked = false;
	Base.bFace = true;
	Base.Stars = FMath::Clamp(Booking.Stars, 1.f, 5.f);
	if (Booking.bFalseName)
	{
		Base.Suspect = Book.GetDead().Num() > 0 ? Book.GetDead()[BCLife::HashName(Booking.CastId) % static_cast<uint32>(Book.GetDead().Num())].Name : FString();
	}
	else
	{
		Base.Names = { Booking.CastId };
	}
	if (Booking.bPhotograph)
	{
		FBCWordNote Picture = Base;
		Picture.Kind = EBCWordKind::Photograph;
		Learn(Picture, Office, EBCWordChannel::Seen);
	}
	if (Booking.bPrints)
	{
		FBCWordNote Card = Base;
		Card.Kind = EBCWordKind::Prints;
		// Fingers do not lie: any office that has the card already knows whose it is.
		const bool bKnown = Notes.ContainsByPredicate([&](const FBCWordNote& Old) { return Old.Kind == EBCWordKind::Prints && Old.Names.Contains(Booking.CastId) && HolderOf(Old, Office); });
		if (bKnown)
		{
			Card.Names = { Booking.CastId };
			Card.Suspect.Reset();
			for (FBCWordNote& Old : Notes)
			{
				if (Old.Truth.Contains(Booking.CastId) && Old.Names.IsEmpty() && HolderOf(Old, Office))
				{
					Old.Names = { Booking.CastId };
					Old.Suspect.Reset();
				}
			}
		}
		Learn(Card, Office, EBCWordChannel::Seen);
	}
	if (!Booking.FoundPlace.IsNone())
	{
		FBCWordNote Thing = Base;
		Thing.Kind = EBCWordKind::Question;
		Thing.Place = Booking.FoundPlace;
		Thing.Position = Life.DoorOf(Booking.FoundPlace);
		Learn(Thing, Office, EBCWordChannel::Seen);
	}
	if (Booking.Answer == EBCWordAnswer::Silence)
	{
		return;
	}
	FBCWordNote Said = Base;
	Said.Kind = EBCWordKind::Statement;
	Said.Place = Booking.SaidPlace;
	Said.Position = Booking.SaidPlace.IsNone() ? FVector(Booking.Position) : Life.DoorOf(Booking.SaidPlace);
	Said.bWrong = Booking.Answer == EBCWordAnswer::Lie;
	Said.Trust = 80;
	Said.CheckAt = Booking.SaidPlace.IsNone() ? 0.f : Now() + Book.Rule(TEXT("word.tipHours"), 6.f);
	if (Booking.Answer == EBCWordAnswer::Named && !Booking.SaidCast.IsNone())
	{
		// The paper is about the one who was named, and says who said it.
		Said.Names = { Booking.SaidCast };
		Said.Truth = { Booking.SaidCast };
		Said.Suspect.Reset();
		Said.Who = BCLife::CastName(&Life, Booking.CastId);
		Said.bFace = false;
		Said.Look = FBCLawLook();
	}
	Learn(Said, Office, EBCWordChannel::Seen);
}

void FBCWord::Check(int32 Id)
{
	const FBCWordNote* Found = Find(Id);
	if (!Found || Found->Held.IsEmpty())
	{
		return;
	}
	const FBCWordNote Note = *Found;
	// Two men drive out and look. Whoever is told of, and is there, meets them.
	IBCLawInterface* Law = Life.Law();
	bool bThere = false;
	for (const FBCLifePlayer& Player : Life.GetPlayers())
	{
		const double Distance = FVector::Dist2D(Player.Position, Note.Position);
		bThere |= (Note.Truth.Contains(Player.CastId) || Note.Names.Contains(Player.CastId)) && Distance < 25000.0;
		if (Law && Distance < 60000.0 && Note.Stars >= 1.f)
		{
			Law->SpawnPolice(TEXT("deputy"), Note.Position, 1);
			Law = nullptr;
		}
	}
	FBCWordNote* Mine = Edit(Id);
	Mine->CheckAt = 0.f;
	if (Note.bWrong && !bThere)
	{
		Mine->bExposed = true;
		Mine->Trust = 0;
		Fooled.FindOrAdd(Note.Held[0].Node) += 1;
	}
	else if (!Note.bWrong && Note.Kind == EBCWordKind::Statement)
	{
		Mine->Trust = 100;
		FBCWordNote House = Note;
		House.Kind = EBCWordKind::Question;
		House.CheckAt = 0.f;
		House.Who = TEXT("a deputy");
		Learn(House, Note.Held[0].Node, EBCWordChannel::Seen);
	}
}

void FBCWord::CopyFile(FName From, FName To)
{
	TArray<int32> Ids;
	for (const FBCWordNote& Note : Notes)
	{
		if (HolderOf(Note, From) && !HasRoot(To, RootOf(Note)))
		{
			Ids.Add(Note.Id);
		}
	}
	for (const int32 Id : Ids)
	{
		Hold(Id, To, From, EBCWordChannel::Hamer);
	}
}

void FBCWord::SetNotebook(const TArray<FBCWordLine>& NewLines, FName NewLodging)
{
	Lines = NewLines;
	if (Lodging != NewLodging)
	{
		// He has moved on, and taken the book with him.
		if (AActor* Old = Prompts.FindRef(HamerNode).Get())
		{
			Old->Destroy();
		}
		Prompts.Remove(HamerNode);
		Lodging = NewLodging;
	}
}

void FBCWord::Discover(int32 Deed, FName Crime, FName Place, const FVector& Position, float At, float Stars, float Sympathy, float Weight)
{
	if (Deed > 0 && !Unfound.ContainsByPredicate([Deed](const FLater& Later) { return Later.Deed == Deed; }))
	{
		Unfound.Add(FLater{ Deed, Crime, Place, Position, At, Stars, Sympathy, Weight });
	}
}

FName FBCWord::FarTown(const FVector& From) const
{
	const FNode* Best = nullptr;
	for (const FNode& Node : Book.GetNodes())
	{
		if (Node.Use == TEXT("town") && (!Best || FVector::DistSquared2D(Node.Position, From) > FVector::DistSquared2D(Best->Position, From)))
		{
			Best = &Node;
		}
	}
	return Best ? Best->Town : NAME_None;
}

void FBCWord::FalseCall(const FBCLifePlayer& Player)
{
	const FName Office = OfficeAt(Player.Position);
	const FNode* Town = Book.FindNode(FName(*(TEXT("town_") + FarTown(Player.Position).ToString())));
	if (Office.IsNone() || !Town)
	{
		return;
	}
	FBCWordNote Note;
	Note.Kind = EBCWordKind::Tip;
	Note.Crime = TEXT("suspicion");
	Note.Names = { Player.CastId };
	Note.Place = Town->Town;
	Note.Position = Town->Position;
	Note.Who = TEXT("a caller");
	Note.Stars = 1.f;
	Note.bWrong = true;
	const int32 Id = Learn(Note, Office, EBCWordChannel::Tip);
	const FBCWordNote* Made = Find(Id);
	IBCLawInterface* Law = Life.Law();
	if (Made && Law)
	{
		Law->Misdirect(Player.CastId, Town->Position, Made->Trust / 100.f);
	}
}

// ---------------------------------------------------------------- the wire

bool FBCWord::Listen(APawn* By, FName Town)
{
	if (!By)
	{
		return false;
	}
	Taps.RemoveAll([By](const FTap& Tap) { return Tap.By.Get() == By; });
	Taps.Add(FTap{ By, Town, By->GetActorLocation() });
	return true;
}

void FBCWord::Overheard(const FSent& Sent)
{
	const FNode* From = Book.FindNode(Sent.From);
	const FNode* To = Book.FindNode(Sent.To);
	const FBCWordNote* Note = Find(Sent.Note);
	if (!From || !To || !Note || !IsWire(Sent.Channel))
	{
		return;
	}
	for (const FTap& Tap : Taps)
	{
		const FBCLifePlayer* Player = Life.FindPlayer(Tap.By.Get());
		if (!Player || (Tap.Town != From->Town && Tap.Town != To->Town))
		{
			continue;
		}
		FString Text = FString::Printf(TEXT("%s to %s: "), *From->Name, *To->Name);
		if (Note->Names.IsEmpty())
		{
			Text += TEXT("no names. ");
		}
		for (const FName Name : Note->Names)
		{
			Text += BCLife::CastName(&Life, Name) + TEXT(". ");
		}
		const FString Place = BCLife::PlaceName(&Life, Note->Place);
		Text += Place.IsEmpty() ? FString() : Place + TEXT(". ");
		Text += Note->Look.Plate.IsNone() ? FString(TEXT("No plate.")) : TEXT("Plate ") + Note->Look.Plate.ToString() + TEXT(".");
		Life.TellPlayer(*Player, Text, Note->Truth.Contains(Player->CastId));
	}
}

void FBCWord::StepCouriers()
{
	IBCAIService* Minds = Life.AI();
	if (!Minds)
	{
		return;
	}
	const float Time = Now();
	for (int32 Index = Under.Num() - 1; Index >= 0; --Index)
	{
		FSent& Sent = Under[Index];
		if (Sent.Channel != EBCWordChannel::Car || Sent.Left > Time)
		{
			continue;
		}
		const FNode* From = Book.FindNode(Sent.From);
		const FNode* To = Book.FindNode(Sent.To);
		if (!From || !To)
		{
			continue;
		}
		if (Sent.bEmbodied)
		{
			APawn* Car = Sent.Car.Get();
			const IBCLawVehicleInterface* Vehicle = Car ? BCLaw::Find<IBCLawVehicleInterface>(Car) : nullptr;
			const APawn* Driver = Vehicle ? Vehicle->GetVehicleDriver() : nullptr;
			const IBCAIPerson* Man = Cast<IBCAIPerson>(Driver);
			const float Near = Car ? Life.NearestPlayer(Car->GetActorLocation()) : MAX_flt;
			if (Near < 45000.f && (!Vehicle || !Vehicle->IsVehicleDriveable() || !Man || !Man->IsAliveAndUp()))
			{
				// He will not get there. When nobody hears from him the office sends somebody else, tomorrow.
				Sent.bEmbodied = false;
				Sent.Channel = EBCWordChannel::Mail;
				Sent.Left = Time;
				Sent.Due = Time + 24.f;
				Life.Raise(TEXT("BC.Event.Life.MessengerStopped"), nullptr, Car, Car ? Car->GetActorLocation() : FVector::ZeroVector, Sent.To);
			}
			else if (Near >= 45000.f)
			{
				if (Car)
				{
					Car->Destroy();
				}
				Sent.bEmbodied = false;
			}
			else
			{
				// While he is in sight he arrives when he arrives.
				Sent.Due = FMath::Max(Sent.Due, Time + 0.1f);
			}
			continue;
		}
		const float Share = FMath::Clamp((Time - Sent.Left) / FMath::Max(0.1f, Sent.Due - Sent.Left), 0.f, 1.f);
		const FVector Rough = FMath::Lerp(From->Position, To->Position, static_cast<double>(Share));
		if (Life.NearestPlayer(Rough) > 60000.f)
		{
			continue;
		}
		TArray<FVector> Road;
		if (!Minds->FindRoadRoute(From->Position, To->Position, Road) || Road.Num() < 2)
		{
			continue;
		}
		double Length = 0.0;
		for (int32 Point = 1; Point < Road.Num(); ++Point)
		{
			Length += FVector::Dist2D(Road[Point - 1], Road[Point]);
		}
		double Left = Length * Share;
		FVector Where = Road.Last();
		for (int32 Point = 1; Point < Road.Num(); ++Point)
		{
			const double Piece = FVector::Dist2D(Road[Point - 1], Road[Point]);
			if (Left <= Piece)
			{
				Where = FMath::Lerp(Road[Point - 1], Road[Point], Piece > 1.0 ? Left / Piece : 0.0);
				break;
			}
			Left -= Piece;
		}
		const float Near = Life.NearestPlayer(Where);
		FTransform Lane;
		if (Near > 32000.f || Life.IsWatched(Where, 15000.f) || !Minds->FindRoadPoint(Where, 6000.f, Lane))
		{
			continue;
		}
		if (FVector::DotProduct(Lane.GetUnitAxis(EAxis::X), To->Position - Where) < 0.0)
		{
			Lane.SetRotation(FRotator(0.0, Lane.Rotator().Yaw + 180.0, 0.0).Quaternion());
		}
		FBCAISpawn Spawn;
		Spawn.Transform = Lane;
		Spawn.Role = EBCAIRole::Police;
		Spawn.Faction = EBCAIFaction::Police;
		Spawn.Look = TEXT("deputy");
		Spawn.Name = TEXT("Deputy with a pouch");
		Spawn.Weapon = TEXT("revolver");
		if (APawn* Car = Minds->SpawnDrivenVehicle(TEXT("ford_police"), Lane, Spawn))
		{
			Sent.Car = Car;
			Sent.bEmbodied = true;
			Minds->DriveTo(Car, To->Position, nullptr, 1500.f, false);
		}
	}
}

// ---------------------------------------------------------------- the desk

void FBCWord::StepDesks()
{
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(&Life);
	if (!Things)
	{
		return;
	}
	const auto Step = [&](FName Node, FName Place, const FText& Label)
	{
		TWeakObjectPtr<AActor>& Prompt = Prompts.FindOrAdd(Node);
		FTransform Spot;
		bool bInside = false;
		const bool bWanted = !Place.IsNone() && Life.NearestPlayer(Life.DoorOf(Place)) < 4000.f && Life.FindSpot(Place, TEXT("write"), BCLife::HashName(Node), Spot, bInside);
		if (bWanted && !Prompt.IsValid())
		{
			Prompt = Things->SpawnPrompt(FName(*(DeskPrefix + Node.ToString())), Label, Spot.GetLocation() + FVector(0.0, 0.0, 85.0), 2.5f, 190.f, nullptr);
		}
		else if (!bWanted && Prompt.IsValid())
		{
			Prompt->Destroy();
			Prompt.Reset();
		}
	};
	for (const FNode& Node : Book.GetNodes())
	{
		if (Node.Use == TEXT("office"))
		{
			Step(Node.Id, Node.At, NSLOCTEXT("BCLife", "ReadFile", "Read the file"));
		}
	}
	Step(HamerNode, Lodging, NSLOCTEXT("BCLife", "ReadNotebook", "Read the notebook on the bed"));
}

bool FBCWord::OnPrompt(const FBCLifePlayer& Player, const FString& Name)
{
	FString Text = Name;
	if (!Text.RemoveFromStart(DeskPrefix))
	{
		return false;
	}
	const FName Node(*Text);
	FBCWordDesk Desk;
	Desk.Node = Node;
	Desk.Hours = Now();
	GetFile(Node, Desk.Notes);
	Desk.Notes.RemoveAll([](const FBCWordNote& Note) { return Note.Kind != EBCWordKind::Gap && Note.Truth.IsEmpty() && Note.Names.IsEmpty(); });
	Desk.Notes.Sort([](const FBCWordNote& A, const FBCWordNote& B) { return A.Hours > B.Hours; });
	if (Desk.Notes.Num() > 12)
	{
		Desk.Notes.SetNum(12);
	}
	for (FBCWordNote& Note : Desk.Notes)
	{
		// Only what is written on the page: not who else has it.
		Note.Held.RemoveAll([Node](const FBCWordHolder& Holder) { return Holder.Node != Node; });
	}
	Desk.Lines = Node == HamerNode ? Lines : TArray<FBCWordLine>();
	if (UBCLegendStateComponent* State = Life.LegendState())
	{
		State->SetDesk(Desk);
	}
	if (IBCLawInterface* Law = Life.Law())
	{
		// Whoever sees it may shout.
		FBCCrimeReport Crime;
		Crime.Crime = TEXT("trespass");
		Crime.Offender = Player.Pawn;
		Crime.Location = Player.Position;
		Law->ReportCrime(Crime);
	}
	if (UBCLegendPlayerComponent* Mine = UBCLegendPlayerComponent::Get(Player.State))
	{
		TArray<FBCLifeOption> Options;
		DeskChoices(Node, Options);
		Mine->OpenDesk(Node, Options);
	}
	Life.Raise(TEXT("BC.Event.Life.FileRead"), Player.Pawn, nullptr, Player.Position, Node, static_cast<float>(Desk.Notes.Num()));
	return true;
}

void FBCWord::DeskChoices(FName Node, TArray<FBCLifeOption>& Out) const
{
	const auto Add = [&Out](const FString& Id, const FString& Label)
	{
		FBCLifeOption& Option = Out.AddDefaulted_GetRef();
		Option.Id = FName(*Id);
		Option.Label = Label;
	};
	Add(TEXT("back"), Book.Pick(TEXT("desk/back"), 0));
	if (Node == HamerNode)
	{
		return;
	}
	TArray<FBCWordNote> File;
	GetFile(Node, File);
	File.Sort([this](const FBCWordNote& A, const FBCWordNote& B) { return StarsNow(A) > StarsNow(B); });
	int32 Offered = 0;
	bool bCar = false;
	for (const FBCWordNote& Note : File)
	{
		if (Note.Kind == EBCWordKind::Gap || (Note.Names.IsEmpty() && Note.Truth.IsEmpty()))
		{
			continue;
		}
		bCar |= Note.Look.HasCar();
		if (Offered++ < 4)
		{
			const FString Place = BCLife::PlaceName(&Life, Note.Place);
			const TCHAR* What = Note.Kind == EBCWordKind::Photograph ? TEXT("the photograph") : Note.Kind == EBCWordKind::Prints ? TEXT("the fingerprints") : Note.Kind == EBCWordKind::Statement ? TEXT("the statement") : TEXT("the page");
			Add(FString::Printf(TEXT("take_%d"), Note.Id), FString::Printf(TEXT("%s: %s, %s"), *Book.Pick(TEXT("desk/take"), 0), What, Place.IsEmpty() ? *BCLegend::TimeText(Note.Hours) : *Place));
		}
	}
	if (bCar)
	{
		Add(TEXT("change"), Book.Pick(TEXT("desk/change"), 0));
	}
	FString Plant = Book.Pick(TEXT("desk/plant"), 0);
	const FNode* Here = Book.FindNode(Node);
	BCLegend::Put(Plant, TEXT("{town}"), BCLife::PlaceName(&Life, Here ? FarTown(Here->Position) : NAME_None));
	Add(TEXT("plant"), Plant);
}

void FBCWord::RemoveFrom(int32 Id, FName Node)
{
	if (FBCWordNote* Note = Edit(Id))
	{
		Note->Held.RemoveAll([Node](const FBCWordHolder& Holder) { return Holder.Node == Node; });
	}
	// What still lies in the tray for tomorrow's mail does not go out.
	const float Time = Now();
	Under.RemoveAll([&](const FSent& Sent) { return Sent.Note == Id && Sent.From == Node && (Sent.Left > Time || Sent.Channel == EBCWordChannel::Paper || Sent.Channel == EBCWordChannel::Call); });
}

void FBCWord::DeskChoose(const FBCLifePlayer& Player, FName Node, FName Choice)
{
	const FNode* Here = Book.FindNode(Node);
	if (!Here || Choice == TEXT("back"))
	{
		return;
	}
	FString Text = Choice.ToString();
	if (Text.RemoveFromStart(TEXT("take_")))
	{
		const int32 Id = FCString::Atoi(*Text);
		const FBCWordNote* Note = Find(Id);
		if (Note && HolderOf(*Note, Node))
		{
			RemoveFrom(Id, Node);
			// Somebody misses it, sooner or later, and asks those who had a copy.
			Gaps.Add(FGap{ Node, Id, Now() + Book.Rule(TEXT("word.missing"), 30.f) });
			Life.TellPlayer(Player, TEXT("The page is in your coat"), false);
		}
	}
	else if (Choice == TEXT("change"))
	{
		TArray<FBCWordNote> File;
		GetFile(Node, File);
		for (const FBCWordNote& Old : File)
		{
			if (!Old.Look.HasCar() || Old.Kind == EBCWordKind::Photograph)
			{
				continue;
			}
			FBCWordNote Copy = Old;
			Copy.Id = NextId++;
			Copy.Parent = RootOf(Old);
			Copy.Look.CarModel = Old.Look.CarModel == TEXT("plymouth") ? FName(TEXT("buick_roadster")) : FName(TEXT("plymouth"));
			Copy.Look.CarColour = NAME_None;
			Copy.Look.Plate = FName(*FString::Printf(TEXT("%d-%d"), 100 + FMath::RandHelper(800), 100 + FMath::RandHelper(800)));
			Copy.bWrong = true;
			Copy.Held.RemoveAll([Node](const FBCWordHolder& Holder) { return Holder.Node != Node; });
			if (FBCWordNote* Mine = Edit(Old.Id))
			{
				Mine->Held.RemoveAll([Node](const FBCWordHolder& Holder) { return Holder.Node == Node; });
			}
			for (FSent& Sent : Under)
			{
				Sent.Note = Sent.Note == Old.Id && Sent.From == Node && Sent.Left > Now() ? Copy.Id : Sent.Note;
			}
			Notes.Add(Copy);
		}
		Life.TellPlayer(Player, TEXT("They are looking for a different car now"), false);
	}
	else if (Choice == TEXT("plant"))
	{
		const FNode* Town = Book.FindNode(FName(*(TEXT("town_") + FarTown(Here->Position).ToString())));
		if (Town)
		{
			FBCWordNote Note;
			Note.Kind = EBCWordKind::Sighting;
			Note.Crime = TEXT("suspicion");
			Note.Names = { Player.CastId };
			Note.Place = Town->Town;
			Note.Position = Town->Position;
			Note.Who = TEXT("an officer");
			Note.Stars = 2.f;
			Note.bWrong = true;
			Note.CheckAt = Now() + 2.f * Book.Rule(TEXT("word.tipHours"), 6.f);
			Learn(Note, Node, EBCWordChannel::Tip);
			if (IBCLawInterface* Law = Life.Law())
			{
				Law->Misdirect(Player.CastId, Town->Position, 0.8f);
			}
			Life.TellPlayer(Player, TEXT("It looks as if it had always been there"), false);
		}
	}
}

// ---------------------------------------------------------------- the hours

void FBCWord::Tick()
{
	if (!Book.IsReady())
	{
		return;
	}
	const float Time = Now();
	for (int32 Index = Unfound.Num() - 1; Index >= 0; --Index)
	{
		if (Unfound[Index].At > Time)
		{
			continue;
		}
		const FLater Later = Unfound[Index];
		Unfound.RemoveAt(Index);
		if (Notes.ContainsByPredicate([&Later](const FBCWordNote& Note) { return Note.Deed == Later.Deed; }))
		{
			// Somebody has told already.
			continue;
		}
		FBCWordNote Note;
		Note.Deed = Later.Deed;
		Note.Crime = Later.Crime;
		Note.Place = Later.Place;
		Note.Position = Later.Position;
		Note.Hours = Later.At;
		Note.Who = TEXT("whoever opened up");
		Note.Stars = Later.Stars;
		Note.Sympathy = Later.Sympathy;
		Note.Weight = Later.Weight;
		if (const UBCRecordComponent* Record = Life.Record())
		{
			const FBCDeedRecord* Deed = Record->FindDeed(Later.Deed);
			Note.Truth = Deed ? Deed->Doers : TArray<FName>();
		}
		Learn(Note, OfficeAt(Later.Position), EBCWordChannel::Call);
	}
	// A line that is down stops what has not gone through; a line that is up again is quicker than the man on the road.
	for (FSent& Sent : Under)
	{
		const FNode* From = Book.FindNode(Sent.From);
		const FNode* To = Book.FindNode(Sent.To);
		const FBCWordNote* Note = From && To && From->Town != To->Town ? Find(Sent.Note) : nullptr;
		const bool bWire = IsWire(Sent.Channel);
		const bool bUp = Note && IsUp(From->Town) && IsUp(To->Town);
		if (Note && !Sent.bEmbodied && ((bWire && !bUp) || (!bWire && bUp && (Sent.Channel == EBCWordChannel::Car || Sent.Channel == EBCWordChannel::Mail) && !IsMailOnly(*Note))))
		{
			const FSent Other = Plan(*Note, *From, *To, Time, Note->Stars >= Book.Rule(TEXT("word.serious")));
			if (bWire || Other.Due < Sent.Due)
			{
				Sent = Other;
			}
		}
	}
	for (int32 Index = 0; Index < Under.Num();)
	{
		if (Under[Index].Due <= Time && !Under[Index].bEmbodied)
		{
			const FSent Sent = Under[Index];
			Under.RemoveAt(Index);
			Deliver(Sent);
		}
		else
		{
			++Index;
		}
	}
	TArray<int32> Checks;
	for (const FBCWordNote& Note : Notes)
	{
		if (Note.CheckAt > 0.f && Note.CheckAt <= Time)
		{
			Checks.Add(Note.Id);
		}
	}
	for (const int32 Id : Checks)
	{
		Check(Id);
	}
	for (int32 Index = Gaps.Num() - 1; Index >= 0; --Index)
	{
		if (Gaps[Index].At > Time)
		{
			continue;
		}
		const FGap Gap = Gaps[Index];
		Gaps.RemoveAt(Index);
		const FBCWordNote* Lost = Find(Gap.Note);
		FBCWordNote Slip;
		Slip.Kind = EBCWordKind::Gap;
		Slip.Who = TEXT("the clerk");
		Slip.Position = Lost ? Lost->Position : FVector_NetQuantize(FVector::ZeroVector);
		Learn(Slip, Gap.Node, EBCWordChannel::Seen);
		if (const FBCWordNote* Copy = Lost ? Notes.FindByPredicate([&](const FBCWordNote& Note) { return RootOf(Note) == RootOf(*Lost) && Note.Held.ContainsByPredicate([this](const FBCWordHolder& Holder) { const FNode* Node = Book.FindNode(Holder.Node); return Node && Node->Use == TEXT("office"); }); }) : nullptr)
		{
			const FName Other = Copy->Held[0].Node;
			Send(Copy->Id, Other, Gap.Node, false, 0.f);
		}
	}
	Taps.RemoveAll([](const FTap& Tap) { return !Tap.By.IsValid() || FVector::DistSquared(Tap.By->GetActorLocation(), Tap.Where) > FMath::Square(600.0); });
	StepCouriers();
	StepDesks();
}

void FBCWord::Burn(FName Place)
{
	for (const FNode& Node : Book.GetNodes())
	{
		if (Node.At != Place || Node.Use == TEXT("town"))
		{
			continue;
		}
		for (FBCWordNote& Note : Notes)
		{
			Note.Held.RemoveAll([&Node](const FBCWordHolder& Holder) { return Holder.Node == Node.Id; });
		}
		const FName Ashes = Node.Id;
		Under.RemoveAll([Ashes](const FSent& Sent) { return Sent.From == Ashes && !Sent.bEmbodied; });
		Gaps.RemoveAll([Ashes](const FGap& Gap) { return Gap.Node == Ashes; });
	}
}

float FBCWord::KeepFor(const FBCWordNote& Note) const
{
	// Photographs and prints stay in the drawer. A killing is remembered for a season, a till for a fortnight, a lamp at odd hours for a week.
	if (Note.Kind == EBCWordKind::Photograph || Note.Kind == EBCWordKind::Prints)
	{
		return 1.0e6f;
	}
	const float Days = Book.Rule(TEXT("word.gone"), 30.f);
	const float Share = Note.bExposed || Note.Kind == EBCWordKind::Gap || Note.Kind == EBCWordKind::Question ? 0.25f : Note.Stars >= 3.f ? 3.f : Note.Stars >= Book.Rule(TEXT("word.serious")) ? 1.f : Note.Stars >= 1.f ? 0.5f : 0.25f;
	return Days * 24.f * Share;
}

void FBCWord::Clean()
{
	const float Time = Now();
	const auto IsUnder = [this](int32 Id) { return Under.ContainsByPredicate([Id](const FSent& Sent) { return Sent.Note == Id; }); };
	Notes.RemoveAll([&](const FBCWordNote& Note)
	{
		return !IsUnder(Note.Id) && Time - Note.Hours > (Note.Held.IsEmpty() ? 72.f : KeepFor(Note));
	});
	const int32 Most = static_cast<int32>(Book.Rule(TEXT("word.notes"), 110.f));
	while (Notes.Num() > Most)
	{
		int32 Least = INDEX_NONE;
		float LeastValue = MAX_flt;
		for (int32 Index = 0; Index < Notes.Num() - 1; ++Index)
		{
			const float Value = Notes[Index].Stars * 200.f + Notes[Index].Hours + (IsMailOnly(Notes[Index]) ? 1.0e6f : 0.f);
			if (Value < LeastValue && !IsUnder(Notes[Index].Id))
			{
				LeastValue = Value;
				Least = Index;
			}
		}
		if (Least == INDEX_NONE)
		{
			return;
		}
		Notes.RemoveAt(Least);
	}
}

// ---------------------------------------------------------------- for the save and the console

namespace
{
	void WriteList(FJsonObject& Json, const TCHAR* Field, const TArray<FName>& Names)
	{
		if (Names.Num() > 0)
		{
			TArray<FString> Texts;
			for (const FName Name : Names)
			{
				Texts.Add(Name.ToString());
			}
			Json.SetStringField(Field, FString::Join(Texts, TEXT(" ")));
		}
	}

	void WriteOne(FJsonObject& Json, const TCHAR* Field, FName Name)
	{
		if (!Name.IsNone())
		{
			Json.SetStringField(Field, Name.ToString());
		}
	}

	FString TextOf(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Text;
		Json.TryGetStringField(Field, Text);
		return Text;
	}

	FName NameOf(const FJsonObject& Json, const TCHAR* Field)
	{
		const FString Text = TextOf(Json, Field);
		return Text.IsEmpty() ? NAME_None : FName(*Text);
	}

	void ListOf(const FJsonObject& Json, const TCHAR* Field, TArray<FName>& Out)
	{
		TArray<FString> Texts;
		TextOf(Json, Field).ParseIntoArray(Texts, TEXT(" "));
		for (const FString& Text : Texts)
		{
			Out.Add(FName(*Text));
		}
	}

	float FigureOf(const FJsonObject& Json, const TCHAR* Field)
	{
		double Number = 0.0;
		return Json.TryGetNumberField(Field, Number) ? static_cast<float>(Number) : 0.f;
	}

	template <class TCallback>
	void EachOf(const FJsonObject& Json, const TCHAR* Field, TCallback&& Callback)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Json.TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const TSharedPtr<FJsonObject>* Entry = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Entry))
				{
					Callback(**Entry);
				}
			}
		}
	}
}

void FBCWord::Save(FJsonObject& Root) const
{
	Root.SetNumberField(TEXT("next"), NextId);
	const auto IndexOf = [this](FName Id) { return Id == HamerNode ? 99 : Book.GetNodes().IndexOfByPredicate([Id](const FNode& Node) { return Node.Id == Id; }); };
	TArray<TSharedPtr<FJsonValue>> List;
	for (const FBCWordNote& Note : Notes)
	{
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetNumberField(TEXT("id"), Note.Id);
		// Only what is not as usual: a note is about 150 letters.
		const auto Put = [&Json](const TCHAR* Field, double Value)
		{
			if (Value != 0.0)
			{
				Json->SetNumberField(Field, Value);
			}
		};
		Put(TEXT("p"), Note.Parent);
		Put(TEXT("k"), static_cast<int32>(Note.Kind));
		WriteOne(*Json, TEXT("c"), Note.Crime);
		WriteList(*Json, TEXT("n"), Note.Names);
		WriteList(*Json, TEXT("t"), Note.Truth);
		if (!Note.Suspect.IsEmpty())
		{
			Json->SetStringField(TEXT("sus"), Note.Suspect);
		}
		WriteOne(*Json, TEXT("coat"), Note.Look.Outfit);
		WriteOne(*Json, TEXT("car"), Note.Look.CarModel);
		WriteOne(*Json, TEXT("col"), Note.Look.CarColour);
		WriteOne(*Json, TEXT("pl"), Note.Look.Plate);
		Put(TEXT("f"), (Note.Look.bMasked ? 1 : 0) + (Note.bFace ? 2 : 0) + (Note.bWrong ? 4 : 0) + (Note.bExposed ? 8 : 0));
		WriteOne(*Json, TEXT("at"), Note.Place);
		if (Note.Place.IsNone() || FVector::DistSquared2D(Note.Position, Life.DoorOf(Note.Place)) > FMath::Square(9000.0))
		{
			// Whole metres; a named place says where it is by itself.
			Put(TEXT("x"), FMath::RoundToDouble(Note.Position.X / 100.0));
			Put(TEXT("y"), FMath::RoundToDouble(Note.Position.Y / 100.0));
			Put(TEXT("z"), FMath::RoundToDouble(Note.Position.Z / 100.0));
		}
		Json->SetNumberField(TEXT("h"), Round1(Note.Hours));
		Json->SetStringField(TEXT("w"), Note.Who);
		Put(TEXT("s"), Round1(Note.Stars));
		Put(TEXT("sy"), FMath::RoundToDouble(Note.Sympathy * 100.0) / 100.0);
		Put(TEXT("we"), Round1(Note.Weight));
		Put(TEXT("mis"), 100 - Note.Trust);
		Put(TEXT("d"), Note.Deed);
		if (Note.CheckAt > 0.f)
		{
			Json->SetNumberField(TEXT("ch"), Round1(Note.CheckAt));
		}
		FString Held;
		for (const FBCWordHolder& Holder : Note.Held)
		{
			// Places by their number in word.js, -1 for none, hours since it happened.
			Held += FString::Printf(TEXT("%s%d %d %d %.1f"), Held.IsEmpty() ? TEXT("") : TEXT(";"), IndexOf(Holder.Node), IndexOf(Holder.From), static_cast<int32>(Holder.Channel), Holder.Hours - Note.Hours);
		}
		Json->SetStringField(TEXT("held"), Held);
		List.Add(MakeShared<FJsonValueObject>(Json));
	}
	Root.SetArrayField(TEXT("notes"), List);
	FString Way;
	for (const FSent& Sent : Under)
	{
		Way += FString::Printf(TEXT("%s%d %s %s %d %.1f %.1f"), Way.IsEmpty() ? TEXT("") : TEXT(";"), Sent.Note, *Sent.From.ToString(), *Sent.To.ToString(), static_cast<int32>(Sent.Channel), Sent.Left, Sent.Due);
	}
	Root.SetStringField(TEXT("under"), Way);
	TArray<TSharedPtr<FJsonValue>> Later;
	for (const FLater& One : Unfound)
	{
		const TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetNumberField(TEXT("d"), One.Deed);
		WriteOne(*Json, TEXT("c"), One.Crime);
		WriteOne(*Json, TEXT("at"), One.Place);
		Json->SetNumberField(TEXT("x"), FMath::RoundToDouble(One.Position.X));
		Json->SetNumberField(TEXT("y"), FMath::RoundToDouble(One.Position.Y));
		Json->SetNumberField(TEXT("h"), Round1(One.At));
		Json->SetNumberField(TEXT("s"), Round1(One.Stars));
		Json->SetNumberField(TEXT("sy"), FMath::RoundToDouble(One.Sympathy * 100.0) / 100.0);
		Json->SetNumberField(TEXT("we"), Round1(One.Weight));
		Later.Add(MakeShared<FJsonValueObject>(Json));
	}
	Root.SetArrayField(TEXT("later"), Later);
	FString Missing;
	for (const FGap& Gap : Gaps)
	{
		Missing += FString::Printf(TEXT("%s%s %d %.1f"), Missing.IsEmpty() ? TEXT("") : TEXT(";"), *Gap.Node.ToString(), Gap.Note, Gap.At);
	}
	Root.SetStringField(TEXT("gaps"), Missing);
	TArray<FName> Offices;
	Fooled.GetKeys(Offices);
	Offices.Sort(FNameLexicalLess());
	FString Tricked;
	for (const FName Office : Offices)
	{
		Tricked += FString::Printf(TEXT("%s%s %d"), Tricked.IsEmpty() ? TEXT("") : TEXT(";"), *Office.ToString(), Fooled[Office]);
	}
	Root.SetStringField(TEXT("fooled"), Tricked);
}

void FBCWord::Load(const FJsonObject& Root)
{
	Notes.Reset();
	Under.Reset();
	Unfound.Reset();
	Gaps.Reset();
	Fooled.Reset();
	Taps.Reset();
	NextId = FMath::Max(1, static_cast<int32>(FigureOf(Root, TEXT("next"))));
	EachOf(Root, TEXT("notes"), [this](const FJsonObject& Json)
	{
		const auto NodeAt = [this](int32 Index) { return Index == 99 ? HamerNode : Book.GetNodes().IsValidIndex(Index) ? Book.GetNodes()[Index].Id : FName(NAME_None); };
		FBCWordNote Note;
		Note.Id = static_cast<int32>(FigureOf(Json, TEXT("id")));
		Note.Parent = static_cast<int32>(FigureOf(Json, TEXT("p")));
		Note.Kind = static_cast<EBCWordKind>(FMath::Clamp(static_cast<int32>(FigureOf(Json, TEXT("k"))), 0, static_cast<int32>(EBCWordKind::Statement)));
		Note.Crime = NameOf(Json, TEXT("c"));
		ListOf(Json, TEXT("n"), Note.Names);
		ListOf(Json, TEXT("t"), Note.Truth);
		Note.Suspect = TextOf(Json, TEXT("sus"));
		Note.Look.Outfit = NameOf(Json, TEXT("coat"));
		Note.Look.CarModel = NameOf(Json, TEXT("car"));
		Note.Look.CarColour = NameOf(Json, TEXT("col"));
		Note.Look.Plate = NameOf(Json, TEXT("pl"));
		const int32 Bits = static_cast<int32>(FigureOf(Json, TEXT("f")));
		Note.Look.bMasked = (Bits & 1) != 0;
		Note.bFace = (Bits & 2) != 0;
		Note.bWrong = (Bits & 4) != 0;
		Note.bExposed = (Bits & 8) != 0;
		Note.Place = NameOf(Json, TEXT("at"));
		Note.Position = Json.HasField(TEXT("x")) || Note.Place.IsNone() ? FVector(FigureOf(Json, TEXT("x")), FigureOf(Json, TEXT("y")), FigureOf(Json, TEXT("z"))) * 100.0 : Life.DoorOf(Note.Place);
		Note.Hours = FigureOf(Json, TEXT("h"));
		Note.Who = TextOf(Json, TEXT("w"));
		Note.Stars = FigureOf(Json, TEXT("s"));
		Note.Sympathy = FigureOf(Json, TEXT("sy"));
		Note.Weight = FigureOf(Json, TEXT("we"));
		Note.Trust = static_cast<uint8>(FMath::Clamp(100 - static_cast<int32>(FigureOf(Json, TEXT("mis"))), 0, 100));
		Note.Deed = static_cast<int32>(FigureOf(Json, TEXT("d")));
		Note.CheckAt = FigureOf(Json, TEXT("ch"));
		TArray<FString> Rows;
		TextOf(Json, TEXT("held")).ParseIntoArray(Rows, TEXT(";"));
		for (const FString& Row : Rows)
		{
			TArray<FString> Parts;
			Row.ParseIntoArray(Parts, TEXT(" "));
			if (Parts.Num() == 4)
			{
				FBCWordHolder& Holder = Note.Held.AddDefaulted_GetRef();
				Holder.Node = NodeAt(FCString::Atoi(*Parts[0]));
				Holder.From = NodeAt(FCString::Atoi(*Parts[1]));
				Holder.Channel = static_cast<EBCWordChannel>(FMath::Clamp(FCString::Atoi(*Parts[2]), 0, 11));
				Holder.Hours = Note.Hours + FCString::Atof(*Parts[3]);
			}
		}
		if (Note.Id > 0)
		{
			NextId = FMath::Max(NextId, Note.Id + 1);
			Notes.Add(Note);
		}
	});
	TArray<FString> Rows;
	TextOf(Root, TEXT("under")).ParseIntoArray(Rows, TEXT(";"));
	for (const FString& Row : Rows)
	{
		TArray<FString> Parts;
		Row.ParseIntoArray(Parts, TEXT(" "));
		if (Parts.Num() == 6)
		{
			FSent& Sent = Under.AddDefaulted_GetRef();
			Sent.Note = FCString::Atoi(*Parts[0]);
			Sent.From = FName(*Parts[1]);
			Sent.To = FName(*Parts[2]);
			Sent.Channel = static_cast<EBCWordChannel>(FMath::Clamp(FCString::Atoi(*Parts[3]), 0, 11));
			Sent.Left = FCString::Atof(*Parts[4]);
			Sent.Due = FCString::Atof(*Parts[5]);
		}
	}
	EachOf(Root, TEXT("later"), [this](const FJsonObject& Json)
	{
		FLater& One = Unfound.AddDefaulted_GetRef();
		One.Deed = static_cast<int32>(FigureOf(Json, TEXT("d")));
		One.Crime = NameOf(Json, TEXT("c"));
		One.Place = NameOf(Json, TEXT("at"));
		One.Position = FVector(FigureOf(Json, TEXT("x")), FigureOf(Json, TEXT("y")), 0.0);
		One.At = FigureOf(Json, TEXT("h"));
		One.Stars = FigureOf(Json, TEXT("s"));
		One.Sympathy = FigureOf(Json, TEXT("sy"));
		One.Weight = FigureOf(Json, TEXT("we"));
	});
	Rows.Reset();
	TextOf(Root, TEXT("gaps")).ParseIntoArray(Rows, TEXT(";"));
	for (const FString& Row : Rows)
	{
		TArray<FString> Parts;
		Row.ParseIntoArray(Parts, TEXT(" "));
		if (Parts.Num() == 3)
		{
			Gaps.Add(FGap{ FName(*Parts[0]), FCString::Atoi(*Parts[1]), FCString::Atof(*Parts[2]) });
		}
	}
	Rows.Reset();
	TextOf(Root, TEXT("fooled")).ParseIntoArray(Rows, TEXT(";"));
	for (const FString& Row : Rows)
	{
		TArray<FString> Parts;
		Row.ParseIntoArray(Parts, TEXT(" "));
		if (Parts.Num() == 2)
		{
			Fooled.Add(FName(*Parts[0]), FCString::Atoi(*Parts[1]));
		}
	}
}

FString FBCWord::Describe() const
{
	FString Text = FString::Printf(TEXT("%d notes, %d under way, %d not found yet\n"), Notes.Num(), Under.Num(), Unfound.Num());
	for (const FBCWordNote& Note : Notes)
	{
		FString Held;
		for (const FBCWordHolder& Holder : Note.Held)
		{
			Held += TEXT(" ") + Holder.Node.ToString() + TEXT("(") + ChannelText(Holder.Channel) + TEXT(")");
		}
		FString Names;
		for (const FName Name : Note.Names)
		{
			Names += Name.ToString() + TEXT(" ");
		}
		Text += FString::Printf(TEXT("%d<%d deed %d %s at %s: names %s%s stars %.1f trust %d%s%s |%s\n"), Note.Id, Note.Parent, Note.Deed, *Note.Crime.ToString(), *Note.Place.ToString(), Names.IsEmpty() ? TEXT("nobody ") : *Names, *Note.Suspect, StarsNow(Note), static_cast<int32>(Note.Trust),
			Note.bWrong ? TEXT(" WRONG") : TEXT(""), Note.bExposed ? TEXT(" exposed") : TEXT(""), *Held);
	}
	for (const FSent& Sent : Under)
	{
		Text += FString::Printf(TEXT("  %d: %s to %s by %s in %.1f h\n"), Sent.Note, *Sent.From.ToString(), *Sent.To.ToString(), ChannelText(Sent.Channel), Sent.Due - Now());
	}
	return Text;
}

FString FBCWord::Table() const
{
	FString Text;
	for (const FNode& From : Book.GetNodes())
	{
		for (const FNode& To : Book.GetNodes())
		{
			if (From.Use == TEXT("office") && To.Use == TEXT("office") && From.Id != To.Id)
			{
				const FSent Sent = Plan(FBCWordNote(), From, To, Now(), true);
				Text += FString::Printf(TEXT("%s to %s: %s, %.1f h\n"), *From.Id.ToString(), *To.Id.ToString(), ChannelText(Sent.Channel), Sent.Due - Now());
			}
		}
	}
	return Text;
}
