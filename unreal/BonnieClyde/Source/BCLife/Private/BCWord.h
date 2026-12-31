#pragma once

#include "BCLegendBook.h"
#include "Interfaces/BCWordInterface.h"

class APawn;
class AActor;
class ABCLegendPoster;
class FJsonObject;
class UBCLifeSubsystem;
struct FBCLifePlayer;

/**
 * Word on its way. Every piece of information is one small note with a list of who has it; what is under way is one line with a time of arrival. Nothing is simulated in between,
 * except a courier's car when a player is near the road he takes. Server only. The rules are those of tools/legend-sim.mjs.
 */
class FBCWord
{
public:
	FBCWord(UBCLifeSubsystem& InLife, const FBCLegendBook& InBook) : Life(InLife), Book(InBook) {}

	/** Once a second. */
	void Tick();
	int32 Learn(const FBCWordNote& Note, FName Node, EBCWordChannel Channel);
	void WriteUp(const FBCWordBooking& Booking);
	void CopyFile(FName From, FName To);
	bool Listen(APawn* By, FName Town);

	FName OfficeAt(const FVector& Where) const;
	FName TownAt(const FVector& Where) const;
	float OfficeStars(FName Office, FName CastId) const;
	float OfficeFit(FName Office, FName CastId, const FBCLawLook& Look) const;
	bool OfficeNames(FName Office, FName CastId) const;
	bool TownKnows(FName Town, FName CastId) const;
	/** Whether this node has anything about a deed of the record. OutNames: whom it names there. */
	bool HasDeed(FName Node, int32 Deed, TArray<FName>* OutNames = nullptr) const;
	void GetFile(FName Node, TArray<FBCWordNote>& Out) const;
	FString Explain(const FVector& Where, FName CastId) const;

	/** A deed nobody has told of yet: whoever comes in the morning finds the safe open. */
	void Discover(int32 Deed, FName Crime, FName Place, const FVector& Position, float At, float Stars, float Sympathy, float Weight);
	/** Rings the nearest office with a story that is not true. */
	void FalseCall(const FBCLifePlayer& Player);
	/** A prompt of ours was used. Returns true when it was. */
	bool OnPrompt(const FBCLifePlayer& Player, const FString& Name);
	/** What can be done with the file that lies open: "back", "take_<note>", "change", "plant". */
	void DeskChoices(FName Node, TArray<FBCLifeOption>& Out) const;
	bool GetDeskPlace(FName Office, FVector& Out) const;
	void DeskChoose(const FBCLifePlayer& Player, FName Node, FName Choice);

	int32 CountNotes() const { return Notes.Num(); }
	void SetNotebook(const TArray<FBCWordLine>& NewLines, FName NewLodging);
	FName GetLodging() const { return Lodging; }
	/** Whatever lay in this building is ashes, and so is what was waiting there for the mail. */
	void Burn(FName Place);

	void Save(FJsonObject& Root) const;
	void Load(const FJsonObject& Root);
	FString Describe() const;
	/** For the console: hours until word gets from one office to another, now. */
	FString Table() const;
	/** For the console: every bill that is due hangs at once. */
	void HangAll() { bHangNow = true; }
	/** For the console: a man with a pouch leaves the office here for the farthest one, by road, now. */
	FString ForceCourier(const FVector& Where);

private:
	struct FSent
	{
		int32 Note = 0;
		FName From;
		FName To;
		EBCWordChannel Channel = EBCWordChannel::Mail;
		float Left = 0.f;
		float Due = 0.f;
		// Live: the courier on the road
		TWeakObjectPtr<APawn> Car;
		bool bEmbodied = false;
		/** He has stopped and has his hands up. */
		bool bHeld = false;
		/** Seconds somebody has had a gun on him. */
		int32 Aimed = 0;
	};
	/** One place where an office hangs its bills. */
	struct FWall
	{
		FName Key;
		FName Office;
		int32 Slot = 0;
		FTransform Where;
		bool bFound = false;
		int32 Tries = 0;
		TWeakObjectPtr<ABCLegendPoster> Poster;
		TWeakObjectPtr<AActor> Prompt;
	};
	struct FTorn
	{
		int32 Note = 0;
		float Until = 0.f;
	};
	struct FLater
	{
		int32 Deed = 0;
		FName Crime;
		FName Place;
		FVector Position = FVector::ZeroVector;
		float At = 0.f;
		float Stars = 0.f;
		float Sympathy = 0.f;
		float Weight = 0.f;
	};
	struct FGap
	{
		FName Node;
		int32 Note = 0;
		float At = 0.f;
	};
	struct FTap
	{
		TWeakObjectPtr<APawn> By;
		FName Town;
		FVector Where = FVector::ZeroVector;
	};

	using FNode = FBCLegendBook::FNode;
	float Now() const;
	bool IsUp(FName Town) const;
	const FBCWordNote* Find(int32 Id) const;
	FBCWordNote* Edit(int32 Id);
	static int32 RootOf(const FBCWordNote& Note) { return Note.Parent > 0 ? Note.Parent : Note.Id; }
	static const FBCWordHolder* HolderOf(const FBCWordNote& Note, FName Node);
	bool HasRoot(FName Node, int32 Root) const;
	float StarsNow(const FBCWordNote& Note) const;
	/** How well somebody who looks like this fits one paper. */
	float FitOf(const FBCWordNote& Note, FName CastId, const FBCLawLook& Look) const;
	/** The quickest way that is open now. */
	FSent Plan(const FBCWordNote& Note, const FNode& From, const FNode& To, float At, bool bUrgent) const;
	void Send(int32 Note, FName From, FName To, bool bUrgent, float Delay);
	void SendBy(int32 Note, FName From, FName To, EBCWordChannel Channel, float Due);
	void Deliver(const FSent& Sent);
	/** Returns the id of the copy with the mistake, or the same id. */
	int32 Garble(int32 Note, EBCWordChannel Channel);
	void Hold(int32 Note, FName Node, FName From, EBCWordChannel Channel);
	/** What an office, a paper, the radio or a town does with news. */
	void PassOn(int32 Note, FName Node, FName From, EBCWordChannel Channel);
	void Reason(int32 Note, FName Office);
	void Check(int32 Note);
	void RemoveFrom(int32 Note, FName Node);
	void Overheard(const FSent& Sent);
	void StepCouriers();
	/** Those with the same car as the courier this player stands beside, or none. */
	APawn* PouchNear(const FBCLifePlayer& Player) const;
	void OpenPouch(const FBCLifePlayer& Player);
	void PouchChoose(const FBCLifePlayer& Player, FName Choice);
	/** What was in the car does not arrive today. */
	void Lose(APawn* Car);
	void LetGo(APawn* Car);
	/** A copy that speaks of another car. Held by nobody yet. */
	FBCWordNote Falsify(const FBCWordNote& Old);
	/** One note in a sentence or two. */
	FString Gist(const FBCWordNote& Note) const;
	/** The notes this office has had printed, the gravest first, one for each person, and since when each can hang. */
	void BillsOf(FName Office, TArray<TPair<int32, float>>& Out) const;
	void StepPosters();
	void FindWalls();
	bool FindSheet(FWall& Wall) const;
	void TearDown(const FBCLifePlayer& Player, FName Key);
	void StepDesks();
	void Clean();
	/** Small things are forgotten first: how long this note is worth keeping, in hours. */
	float KeepFor(const FBCWordNote& Note) const;
	float NextRadio(float At) const;
	FName FarTown(const FVector& From) const;

	UBCLifeSubsystem& Life;
	const FBCLegendBook& Book;
	TArray<FBCWordNote> Notes;
	TArray<FSent> Under;
	TArray<FLater> Unfound;
	TArray<FGap> Gaps;
	TArray<FTap> Taps;
	/** Office to the number of stories it was told that were not so. */
	TMap<FName, int32> Fooled;
	int32 NextId = 1;
	TArray<FBCWordLine> Lines;
	FName Lodging;
	TMap<FName, TWeakObjectPtr<AActor>> Prompts;
	TArray<FWall> Walls;
	TMap<FName, FTorn> Torn;
	/** The prompt on each stopped car. */
	TMap<TWeakObjectPtr<APawn>, TWeakObjectPtr<AActor>> Pouches;
	bool bHangNow = false;
};
