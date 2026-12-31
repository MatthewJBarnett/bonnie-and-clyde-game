#pragma once

#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "BCAISettings.generated.h"

class UBCModelAsset;
class UAnimBankData;
class UAnimInstance;
class UAnimSequence;
class UMaterialInterface;
class USkeletalMesh;
class UStateTree;
class UStaticMesh;

/** The order of the animations in every crowd animation bank. */
UENUM(BlueprintType)
enum class EBCCrowdClip : uint8 { Idle, Walk, Run, Talk, Look, Sit, Lean, Step, SitDown, Count UMETA(Hidden) };

/** Every crowd clip is in the bank this many times, each starting at another moment, so that a street does not march in step. */
constexpr int32 BCCrowdVariants = 4;

/** One set of clothes on one body. */
USTRUCT(BlueprintType)
struct FBCPersonDress
{
	GENERATED_BODY()

	/** Skinned pieces on the shared skeleton. The first one leads: body, then head, hair, coat, trousers, hat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") TArray<TSoftObjectPtr<USkeletalMesh>> Pieces;
	/** One per piece. Items: EBCCrowdClip times BCCrowdVariants. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") TArray<TSoftObjectPtr<UAnimBankData>> CrowdAnims;
	/** Material slots of skin that lies under these clothes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") TArray<FName> HiddenSlots;
	/** How many of EBCCrowdClip the banks have. Those made before people sat and leaned have five. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") int32 CrowdClips = 5;
	/** Years; decides how they stand and walk. 0: not known. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") float Age = 0.f;
	/** Which of the walks is theirs: walk, walk_young, walk_woman, walk_stout or walk_old, from Content/Data/walks.json. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") FName Walk = TEXT("walk");
};

/** One kind of person: bodies, clothes and movements. Filled by Content/Python/bc/ai.py. */
USTRUCT(BlueprintType)
struct FBCPersonLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") bool bFemale = false;
	/** One is picked by the person's seed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") TArray<FBCPersonDress> Dresses;
	/** Leave empty for the built-in blend of the clips below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") TSoftClassPtr<UAnimInstance> AnimClass;
	/** idle walk run crouch crouch_walk aim_pistol aim_rifle reload cower hands_up sit drive talk look write carry phone wave down death; near the camera also walk_b walk_l walk_r run_b run_l run_r idle_2 idle_3 guard sit_talk */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") TMap<FName, TSoftObjectPtr<UAnimSequence>> Clips;
	/** Share of the crowd in the city, small towns and countryside. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") FVector CrowdShare = FVector(1, 1, 1);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look") float MeshYaw = -90.f;
};

/** One vehicle as traffic uses it before it becomes a real one. */
USTRUCT(BlueprintType)
struct FBCTrafficModel
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") FName Id;
	/** The whole car but for the wheels in one mesh, made by bc/ai.py: cheap enough for a street full. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") TSoftObjectPtr<UStaticMesh> Body;
	/** Used in parts when there is no merged body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") TSoftObjectPtr<UBCModelAsset> Parts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") TSoftObjectPtr<UStaticMesh> Wheel;
	/** Lighter ones for 80, 160 and 300 m, from <car>_far1 to _far3. Empty: the near one everywhere. Loaded with this asset, so that nothing hitches. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") TArray<TObjectPtr<UStaticMesh>> FarBodies;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") TArray<TObjectPtr<UStaticMesh>> FarWheels;
	/** Wheel centres from the vehicle's origin on the ground: front left, front right, rear left, rear right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") TArray<FVector> Wheels;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") float WheelRadius = 36.f;
	/** Half the length, width and height in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") FVector HalfSize = FVector(200, 80, 85);
	/** Middle of the underside of that box, from the vehicle's origin. Traffic steers and measures by the middle; a bus has its origin far in front of it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") FVector Base = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") FVector DriverSeat = FVector(-20, -38, 62);
	/** Factory colours. The real vehicle gets the same one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") TArray<FColor> Paints;
	/** Times the driver's wish to go fast. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") float Pace = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") float TopSpeed = 2400.f;
	/** How common in the city, small towns and countryside. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic") FVector Share = FVector(1, 1, 1);
};

UCLASS(BlueprintType)
class BCAI_API UBCPopulationAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population") TArray<FBCPersonLook> Looks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population") TArray<FBCTrafficModel> Vehicles;
	/** Draws nothing: for HiddenSlots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population") TSoftObjectPtr<UMaterialInterface> Nothing;
	int32 FindLook(FName Id) const;
	int32 FindVehicle(FName Id) const;
};

/** Tuning. Project settings, Game, Bonnie and Clyde AI; saved in DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Bonnie and Clyde AI"))
class BCAI_API UBCAISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UBCAISettings();
	virtual FName GetCategoryName() const override { return TEXT("Game"); }
	static const UBCAISettings& Get() { return *GetDefault<UBCAISettings>(); }
	/** 1, or less while this computer is too slow: part of the usual traffic and passers-by. bc.AI.Share, set by BCFrameKeeper. */
	static float GetShare();
	/** RealCarsMost and RealCarRadius, less while this computer is too slow. */
	static int32 GetRealCarsMost();
	static double GetRealCarRadius();
	/** 1, or part of the distance within which passers-by are full characters: bc.AI.FullRadius. */
	static float GetFullRadius();
	/** Part of the distance within which townspeople look about, lean and blink, 0 to 1: bc.AI.Life. */
	static float GetLifeShare();

	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UBCPopulationAsset> Population = TSoftObjectPtr<UBCPopulationAsset>(FSoftObjectPath(TEXT("/Game/Generated/AI/DA_Population.DA_Population")));
	/** Folder of the trees ST_Civilian, ST_Clerk, ST_Guard, ST_Police, ST_Gunman and ST_Companion. Without them the same rules run in code. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets") FString StateTreeFolder = TEXT("/Game/Generated/AI");
	/** Horses stand at the rails: people go there, tie them up and stroke them. An actor that is a horse has the tag "Horse". Off until there are any. */
	UPROPERTY(Config, EditAnywhere, Category = "Population") bool bHorses = false;
	/** Shown when a look has no body yet. */
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> StandInMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	UPROPERTY(Config, EditAnywhere, Category = "Assets") TSoftObjectPtr<UStaticMesh> StandInCar = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube")));

	/** People per kilometre of pavement who live there; the hour decides how many are out. */
	UPROPERTY(Config, EditAnywhere, Category = "Crowd") float CityPeoplePerKm = 120.f;
	UPROPERTY(Config, EditAnywhere, Category = "Crowd") float TownPeoplePerKm = 80.f;
	/** Towns that are livelier or emptier than the others: people per kilometre of pavement. Counted with the plan of the crowd, see docs/unreal/ai.md. */
	UPROPERTY(Config, EditAnywhere, Category = "Crowd") TMap<FName, float> PeoplePerKm;
	UPROPERTY(Config, EditAnywhere, Category = "Crowd") float CountryPeoplePerKm = 1.5f;
	UPROPERTY(Config, EditAnywhere, Category = "Crowd") int32 MaxPeople = 4200;
	/** Passers-by within this distance of a player on foot become full characters. */
	UPROPERTY(Config, EditAnywhere, Category = "Crowd") float PromoteRadius = 1700.f;
	/** And go back to the crowd beyond this one. */
	UPROPERTY(Config, EditAnywhere, Category = "Crowd") float DemoteRadius = 2600.f;
	UPROPERTY(Config, EditAnywhere, Category = "Crowd") float DrawDistance = 22000.f;
	/** Full characters from the crowd: around one player, and in the whole world. */
	UPROPERTY(Config, EditAnywhere, Category = "Budget") int32 PromotedPerPlayer = 14;
	UPROPERTY(Config, EditAnywhere, Category = "Budget") int32 PromotedTotal = 66;
	/** Cars of the traffic and at the kerb are real ones this near to a player, cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Budget") float RealCarRadius = 6000.f;
	/** When there are this many of them, only those within 25 m become real as well: nobody may touch a picture. 15 is the number reckoned with for noon on Main Street, where an M5 Max needed 25 ms a frame. */
	UPROPERTY(Config, EditAnywhere, Category = "Budget") int32 RealCarsMost = 15;
	/** People before the car of a player notice it when it is here in so many seconds (and CarNoticeExtra cm more), but never further off than CarNoticeMost. tools/car-meeting.py counts who is hit. */
	UPROPERTY(Config, EditAnywhere, Category = "Cars") float CarNotice = 0.95f;
	UPROPERTY(Config, EditAnywhere, Category = "Cars") float CarNoticeExtra = 200.f;
	UPROPERTY(Config, EditAnywhere, Category = "Cars") float CarNoticeMost = 1600.f;
	/** Seconds until they move: who sees it, and who looks elsewhere. */
	UPROPERTY(Config, EditAnywhere, Category = "Cars") FVector2D CarStartSeen = FVector2D(0.3, 0.75);
	UPROPERTY(Config, EditAnywhere, Category = "Cars") FVector2D CarStartUnseen = FVector2D(0.6, 1.2);
	/** cm/s out of the way, and for how long. */
	UPROPERTY(Config, EditAnywhere, Category = "Cars") FVector2D CarEscape = FVector2D(300.0, 440.0);
	UPROPERTY(Config, EditAnywhere, Category = "Cars") float CarEscapeSeconds = 0.7f;
	/** Share of those who stand there and do nothing. */
	UPROPERTY(Config, EditAnywhere, Category = "Cars") float CarRooted = 0.15f;
	/** Characters of every kind the server will run before it refuses optional ones. */
	UPROPERTY(Config, EditAnywhere, Category = "Budget") int32 CharactersTotal = 110;
	/** The same limit for one player alone, who needs fewer in one place; every friend adds the second number. */
	UPROPERTY(Config, EditAnywhere, Category = "Budget") int32 CharactersAlone = 64;
	UPROPERTY(Config, EditAnywhere, Category = "Budget") int32 CharactersPerFriend = 14;
	UPROPERTY(Config, EditAnywhere, Category = "Budget") int32 SightTracesPerFrame = 48;
	UPROPERTY(Config, EditAnywhere, Category = "Budget") int32 CoverSearchesPerFrame = 2;
	/** Longest time the whole AI module may use for planning in a server frame. */
	UPROPERTY(Config, EditAnywhere, Category = "Budget") float PlanMilliseconds = 1.0f;

	UPROPERTY(Config, EditAnywhere, Category = "Traffic") int32 CarsPerPlayer = 24;
	UPROPERTY(Config, EditAnywhere, Category = "Traffic") int32 CarsTotal = 130;
	UPROPERTY(Config, EditAnywhere, Category = "Traffic") float CarSpawnMin = 14000.f;
	UPROPERTY(Config, EditAnywhere, Category = "Traffic") float CarSpawnMax = 32000.f;
	UPROPERTY(Config, EditAnywhere, Category = "Traffic") float CarForget = 42000.f;
	UPROPERTY(Config, EditAnywhere, Category = "Traffic") float ParkedDrawDistance = 26000.f;	// Main Street is 190 m long and straight: at 130 m cars appeared at its kerb before one's eyes
	/** Metres of kerb per parked car in the city; towns use twice this. */
	UPROPERTY(Config, EditAnywhere, Category = "Traffic") float ParkedSpacing = 26.f;
	/** Chance of trouble per car and minute of driving. 0: a car that stood in the road with its driver in it, whom nobody could help and who never drove on, looked like a fault. */
	UPROPERTY(Config, EditAnywhere, Category = "Traffic") float BreakdownPerMinute = 0.f;

	/** How many may shoot at one player at the same time. */
	UPROPERTY(Config, EditAnywhere, Category = "Combat") int32 ShootersPerTarget = 4;
};
