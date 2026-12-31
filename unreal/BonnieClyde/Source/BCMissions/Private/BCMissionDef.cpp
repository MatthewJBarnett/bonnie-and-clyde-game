#include "BCMissionDef.h"

#include "BCCoordinates.h"
#include "BCDates.h"
#include "BCLog.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

namespace
{
	const TCHAR* const StageNames[] =
	{
		TEXT("goto"), TEXT("cutscene"), TEXT("dialogue"), TEXT("choice"), TEXT("enter"), TEXT("steal"), TEXT("deliver"), TEXT("collect"), TEXT("eliminate"),
		TEXT("defend"), TEXT("escape"), TEXT("lose"), TEXT("chase"), TEXT("follow"), TEXT("escort"), TEXT("destroy"), TEXT("rob"), TEXT("race"), TEXT("minigame"),
		TEXT("survive"), TEXT("wait"), TEXT("interact"), TEXT("photograph"), TEXT("sneak"), TEXT("hold_up"), TEXT("rescue"), TEXT("buy"), TEXT("plant"),
		TEXT("switch"), TEXT("label"), TEXT("jump"), TEXT("ending")
	};
	static_assert(UE_ARRAY_COUNT(StageNames) == static_cast<int32>(EBCStageType::Count), "One name per stage type");

	/** Reads one object and complains about fields nobody asked for: a misspelt field must not pass in silence. */
	class FReader
	{
	public:
		FReader(const TSharedPtr<FJsonObject>& InObject, const FString& InWhere, TArray<FString>& InProblems)
			: Object(InObject), Where(InWhere), Problems(InProblems)
		{
		}

		~FReader()
		{
			if (!Object.IsValid())
			{
				return;
			}
			for (const auto& Pair : Object->Values)
			{
				const FString Field(*Pair.Key);
				if (!Seen.Contains(Field))
				{
					Problems.Add(FString::Printf(TEXT("%s: unknown field \"%s\""), *Where, *Field));
				}
			}
		}

		TSharedPtr<FJsonValue> Get(const TCHAR* Field)
		{
			Seen.Add(Field);
			const TSharedPtr<FJsonValue> Value = Object.IsValid() ? Object->TryGetField(Field) : nullptr;
			return Value.IsValid() && !Value->IsNull() ? Value : nullptr;
		}

		bool Has(const TCHAR* Field) { return Get(Field).IsValid(); }

		FString String(const TCHAR* Field)
		{
			const TSharedPtr<FJsonValue> Value = Get(Field);
			FString Text;
			return Value.IsValid() && Value->TryGetString(Text) ? Text : FString();
		}

		FName Name(const TCHAR* Field)
		{
			const FString Text = String(Field);
			return Text.IsEmpty() ? NAME_None : FName(*Text);
		}

		double Number(const TCHAR* Field, double Default)
		{
			const TSharedPtr<FJsonValue> Value = Get(Field);
			double Result = Default;
			return Value.IsValid() && Value->Type == EJson::Number && Value->TryGetNumber(Result) ? Result : Default;
		}

		float Float(const TCHAR* Field, float Default) { return static_cast<float>(Number(Field, Default)); }
		int32 Int(const TCHAR* Field, int32 Default) { return FMath::RoundToInt32(Number(Field, Default)); }

		bool Bool(const TCHAR* Field)
		{
			const TSharedPtr<FJsonValue> Value = Get(Field);
			bool bResult = false;
			return Value.IsValid() && Value->TryGetBool(bResult) && bResult;
		}

		TSharedPtr<FJsonObject> Child(const TCHAR* Field)
		{
			const TSharedPtr<FJsonValue> Value = Get(Field);
			const TSharedPtr<FJsonObject>* Found = nullptr;
			return Value.IsValid() && Value->TryGetObject(Found) ? *Found : nullptr;
		}

		TArray<TSharedPtr<FJsonValue>> Array(const TCHAR* Field)
		{
			const TSharedPtr<FJsonValue> Value = Get(Field);
			const TArray<TSharedPtr<FJsonValue>>* Found = nullptr;
			return Value.IsValid() && Value->TryGetArray(Found) ? *Found : TArray<TSharedPtr<FJsonValue>>();
		}

		TArray<FName> Names(const TCHAR* Field)
		{
			TArray<FName> Result;
			for (const TSharedPtr<FJsonValue>& Value : Array(Field))
			{
				FString Text;
				if (Value.IsValid() && Value->TryGetString(Text) && !Text.IsEmpty())
				{
					Result.Add(FName(*Text));
				}
			}
			return Result;
		}

		void Ignore(const TCHAR* Field) { Seen.Add(Field); }
		void Problem(const FString& Text) { Problems.Add(Where + TEXT(": ") + Text); }

		TSharedPtr<FJsonObject> Object;
		FString Where;
		TArray<FString>& Problems;

	private:
		TSet<FString> Seen;
	};

	TSharedPtr<FJsonObject> AsObject(const TSharedPtr<FJsonValue>& Value)
	{
		const TSharedPtr<FJsonObject>* Found = nullptr;
		return Value.IsValid() && Value->TryGetObject(Found) ? *Found : nullptr;
	}

	/** Data axes (metres: x east, y up, z south) to a world vector in centimetres. */
	FVector AxesToWorld(double X, double Up, double Z)
	{
		return BCCoordinates::FromData(X, Z, Up);
	}

	FVector ReadAxes(FReader& Reader, const TCHAR* Field)
	{
		const TArray<TSharedPtr<FJsonValue>> Values = Reader.Array(Field);
		double N[3] = { 0.0, 0.0, 0.0 };
		for (int32 Index = 0; Index < 3 && Index < Values.Num(); ++Index)
		{
			Values[Index]->TryGetNumber(N[Index]);
		}
		return AxesToWorld(N[0], N[1], N[2]);
	}

	EBCPlaceSlot SlotFromWord(const FString& Word, EBCPlaceSlot Default)
	{
		if (Word == TEXT("road")) { return EBCPlaceSlot::Road; }
		if (Word == TEXT("in") || Word == TEXT("inside")) { return EBCPlaceSlot::Inside; }
		if (Word == TEXT("top")) { return EBCPlaceSlot::Top; }
		if (Word == TEXT("roof")) { return EBCPlaceSlot::Roof; }
		if (Word == TEXT("cellar") || Word == TEXT("tunnel") || Word == TEXT("drain") || Word == TEXT("mine")) { return EBCPlaceSlot::Below; }
		return Default;
	}

	FBCPlaceDef ReadPlace(const TSharedPtr<FJsonValue>& Value, const FString& Where, TArray<FString>& Problems)
	{
		FBCPlaceDef Place;
		if (!Value.IsValid() || Value->IsNull())
		{
			return Place;
		}
		FString Text;
		if (Value->Type == EJson::String && Value->TryGetString(Text))
		{
			Place.Kind = FBCPlaceDef::EKind::Location;
			Place.Id = FName(*Text);
			return Place;
		}
		const TSharedPtr<FJsonObject> Object = AsObject(Value);
		if (!Object.IsValid())
		{
			Problems.Add(Where + TEXT(": a place must be a location id or an object"));
			return Place;
		}

		FReader Reader(Object, Where + TEXT(".at"), Problems);
		const FName Location = Reader.Name(TEXT("loc"));
		const FName Actor = Reader.Name(TEXT("spawn"));
		const FVector Offset = AxesToWorld(Reader.Number(TEXT("dx"), 0.0), Reader.Number(TEXT("dy"), 0.0), Reader.Number(TEXT("dz"), 0.0));
		if (!Actor.IsNone())
		{
			Place.Kind = FBCPlaceDef::EKind::Actor;
			Place.Id = Actor;
			Place.Offset = Offset;
		}
		else if (!Location.IsNone())
		{
			Place.Kind = FBCPlaceDef::EKind::Location;
			Place.Id = Location;
			Place.Offset = Offset;
		}
		else if (Reader.Has(TEXT("x")) && Reader.Has(TEXT("z")))
		{
			Place.Kind = FBCPlaceDef::EKind::Point;
			Place.Offset = BCCoordinates::FromData(Reader.Number(TEXT("x"), 0.0), Reader.Number(TEXT("z"), 0.0)) + Offset;
		}
		else
		{
			// Encounters: relative to where it happens.
			Place.Kind = FBCPlaceDef::EKind::Anchor;
			Place.Offset = Offset;
		}

		Place.Slot = Reader.Bool(TEXT("indoor")) ? EBCPlaceSlot::Inside : EBCPlaceSlot::Open;
		Place.Slot = SlotFromWord(Reader.String(TEXT("side")), Place.Slot);
		Place.Slot = SlotFromWord(Reader.String(TEXT("snap")), Place.Slot);
		Place.Slot = SlotFromWord(Reader.String(TEXT("level")), Place.Slot);
		Place.Slot = SlotFromWord(Reader.String(TEXT("layer")), Place.Slot);

		const TArray<TSharedPtr<FJsonValue>> Ref = Reader.Array(TEXT("ref"));
		FString Kind;
		FString From;
		if (Ref.Num() == 4 && Ref[0]->TryGetString(Kind) && Ref[1]->TryGetString(From))
		{
			double Last = 0.0;
			Ref[3]->TryGetNumber(Last);
			Place.Ref = FName(*From);
			if (Kind == TEXT("way"))
			{
				FString To;
				Ref[2]->TryGetString(To);
				Place.RefKind = FBCPlaceDef::ERef::Way;
				Place.RefTo = FName(*To);
				Place.Right = static_cast<float>(Last);
			}
			else
			{
				double First = 0.0;
				Ref[2]->TryGetNumber(First);
				Place.RefKind = Kind == TEXT("front") ? FBCPlaceDef::ERef::Front : (Kind == TEXT("back") ? FBCPlaceDef::ERef::Back : FBCPlaceDef::ERef::In);
				Place.Right = static_cast<float>(First);
				Place.Out = static_cast<float>(Last);
			}
		}
		const FString Mark = Reader.String(TEXT("mark"));
		if (!Mark.IsEmpty())
		{
			FString Type = Mark;
			FString Role;
			if (Mark.Contains(TEXT(":")))
			{
				Mark.Split(TEXT(":"), &Type, &Role);
			}
			Place.Mark = FName(*Type);
			Place.MarkRole = Role.IsEmpty() ? NAME_None : FName(*Role);
		}
		Place.Door = Reader.Name(TEXT("door"));
		if (!Place.Mark.IsNone() || !Place.Door.IsNone())
		{
			Place.Slot = EBCPlaceSlot::Mark;
		}
		return Place;
	}

	FBCPlaceDef ReadPlace(FReader& Reader, const TCHAR* Field)
	{
		return ReadPlace(Reader.Get(Field), Reader.Where + TEXT(".") + Field, Reader.Problems);
	}

	TArray<FBCLineDef> ReadLines(FReader& Reader, const TCHAR* Field)
	{
		TArray<FBCLineDef> Lines;
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(Field))
		{
			const TArray<TSharedPtr<FJsonValue>>* Pair = nullptr;
			FBCLineDef Line;
			FString Speaker;
			if (Value.IsValid() && Value->TryGetArray(Pair) && Pair->Num() >= 2 && (*Pair)[0]->TryGetString(Speaker) && (*Pair)[1]->TryGetString(Line.Text))
			{
				Line.Speaker = FName(*Speaker);
				const TSharedPtr<FJsonObject>* Crew = nullptr;
				if (Pair->Num() > 2 && (*Pair)[2].IsValid() && (*Pair)[2]->TryGetObject(Crew))
				{
					for (const auto& Entry : (*Crew)->Values)
					{
						const FString Key(*Entry.Key);
						if (!Entry.Value.IsValid())
						{
							continue;
						}
						if (Key == TEXT("any"))
						{
							Line.bAny = true;
							if (Entry.Value->Type == EJson::String)
							{
								Line.Any = Entry.Value->AsString();
							}
						}
						else if (Key == TEXT("as"))
						{
							Line.As = FName(*Entry.Value->AsString());
						}
						else if (Key == TEXT("if"))
						{
							const TSharedPtr<FJsonObject>* Condition = nullptr;
							if (Entry.Value->TryGetObject(Condition))
							{
								FString Cast;
								(*Condition)->TryGetNumberField(TEXT("party"), Line.IfParty);
								(*Condition)->TryGetStringField(TEXT("cast"), Cast);
								Line.IfCast = FName(*Cast);
								FString Absent;
								(*Condition)->TryGetStringField(TEXT("not"), Absent);
								Line.UnlessCast = FName(*Absent);
							}
						}
						else
						{
							Line.Own.Add(FName(*Key), Entry.Value->Type == EJson::String ? Entry.Value->AsString() : Line.Text);
						}
					}
				}
				Lines.Add(Line);
			}
			else
			{
				Reader.Problem(FString::Printf(TEXT("a line in \"%s\" is not [speaker, text]"), Field));
			}
		}
		return Lines;
	}

	template <class TValue, class TConvert>
	TMap<FName, TValue> ReadMap(FReader& Reader, const TCHAR* Field, TConvert Convert)
	{
		TMap<FName, TValue> Result;
		const TSharedPtr<FJsonObject> Object = Reader.Child(Field);
		if (Object.IsValid())
		{
			for (const auto& Pair : Object->Values)
			{
				TValue Value;
				if (Pair.Value.IsValid() && Convert(Pair.Value, Value))
				{
					Result.Add(FName(*FString(*Pair.Key)), Value);
				}
				else
				{
					Reader.Problem(FString::Printf(TEXT("bad value in \"%s\""), Field));
				}
			}
		}
		return Result;
	}

	bool ToFloat(const TSharedPtr<FJsonValue>& Value, float& Out)
	{
		double Number = 0.0;
		bool bFlag = false;
		if (Value->Type == EJson::Number && Value->TryGetNumber(Number))
		{
			Out = static_cast<float>(Number);
			return true;
		}
		if (Value->TryGetBool(bFlag))
		{
			Out = bFlag ? 1.f : 0.f;
			return true;
		}
		return false;
	}

	bool ToInt(const TSharedPtr<FJsonValue>& Value, int32& Out)
	{
		double Number = 0.0;
		const bool bOk = Value->TryGetNumber(Number);
		Out = FMath::RoundToInt32(Number);
		return bOk;
	}

	bool ToText(const TSharedPtr<FJsonValue>& Value, FString& Out)
	{
		bool bFlag = false;
		if (Value->Type == EJson::Boolean && Value->TryGetBool(bFlag))
		{
			Out = bFlag ? TEXT("true") : TEXT("false");
			return true;
		}
		return Value->TryGetString(Out);
	}

	bool ToName(const TSharedPtr<FJsonValue>& Value, FName& Out)
	{
		FString Text;
		const bool bOk = Value->TryGetString(Text);
		Out = FName(*Text);
		return bOk;
	}

	bool ToPlaceChange(const TSharedPtr<FJsonValue>& Value, TMap<FName, float>& Out)
	{
		const TSharedPtr<FJsonObject> Object = AsObject(Value);
		if (!Object.IsValid())
		{
			return false;
		}
		for (const auto& Pair : Object->Values)
		{
			float Number = 0.f;
			if (Pair.Value.IsValid() && ToFloat(Pair.Value, Number))
			{
				Out.Add(FName(*FString(*Pair.Key)), Number);
			}
		}
		return true;
	}

	FBCEffectsDef ReadEffects(const TSharedPtr<FJsonObject>& Object, const FString& Where, TArray<FString>& Problems)
	{
		FBCEffectsDef Effects;
		if (!Object.IsValid())
		{
			return Effects;
		}
		FReader Reader(Object, Where, Problems);
		Effects.Flags = ReadMap<FString>(Reader, TEXT("flags"), &ToText);
		Effects.Money = Reader.Number(TEXT("money"), 0.0);
		Effects.Sympathy = Reader.Float(TEXT("sympathy"), 0.f);
		Effects.Fame = Reader.Float(TEXT("fame"), 0.f);
		Effects.Heat = Reader.Float(TEXT("heat"), 0.f);
		Effects.Opinions = ReadMap<float>(Reader, TEXT("opinions"), &ToFloat);
		// Both spellings are in use.
		for (const TPair<FName, float>& Pair : ReadMap<float>(Reader, TEXT("opinion"), &ToFloat))
		{
			Effects.Opinions.FindOrAdd(Pair.Key) += Pair.Value;
		}
		Effects.Places = ReadMap<TMap<FName, float>>(Reader, TEXT("places"), &ToPlaceChange);
		Effects.Items = ReadMap<int32>(Reader, TEXT("items"), &ToInt);
		const TSharedPtr<FJsonObject> Unlock = Reader.Child(TEXT("unlock"));
		if (Unlock.IsValid())
		{
			FReader Inner(Unlock, Where + TEXT(".unlock"), Problems);
			Effects.Safehouses = Inner.Names(TEXT("safehouses"));
			Effects.Weapons = Inner.Names(TEXT("weapons"));
			Effects.Vehicles = Inner.Names(TEXT("vehicles"));
			Effects.Flags.Append(ReadMap<FString>(Inner, TEXT("flags"), &ToText));
		}
		return Effects;
	}

	TArray<FBCSpawnDef> ReadSpawns(const TArray<TSharedPtr<FJsonValue>>& Values, const FString& Where, TArray<FString>& Problems)
	{
		TArray<FBCSpawnDef> Result;
		for (const TSharedPtr<FJsonValue>& Value : Values)
		{
			const TSharedPtr<FJsonObject> Object = AsObject(Value);
			if (!Object.IsValid())
			{
				Problems.Add(Where + TEXT(": a spawn is not an object"));
				continue;
			}
			FReader Reader(Object, Where + TEXT(".spawn"), Problems);
			FBCSpawnDef Spawn;
			Spawn.Key = Reader.Name(TEXT("key"));
			Reader.Where = Where + TEXT(".") + Spawn.Key.ToString();
			const FString Type = Reader.String(TEXT("type"));
			if (Type == TEXT("ped"))
			{
				Spawn.Type = EBCSpawnType::Person;
				Spawn.What = Reader.Name(TEXT("preset"));
			}
			else if (Type == TEXT("vehicle"))
			{
				Spawn.Type = EBCSpawnType::Vehicle;
				Spawn.What = Reader.Name(TEXT("model"));
			}
			else if (Type == TEXT("prop"))
			{
				Spawn.Type = EBCSpawnType::Prop;
				Spawn.What = Reader.Name(TEXT("prop"));
			}
			else if (Type == TEXT("pickup"))
			{
				Spawn.Type = EBCSpawnType::Pickup;
				Spawn.What = Reader.Name(TEXT("item"));
			}
			else
			{
				Reader.Problem(TEXT("unknown spawn type ") + Type);
			}
			Spawn.At = Reader.Has(TEXT("at")) ? ReadPlace(Reader, TEXT("at")) : FBCPlaceDef();
			if (!Spawn.At.IsSet())
			{
				Spawn.At.Kind = FBCPlaceDef::EKind::Anchor;
			}
			Spawn.At.Slot = SlotFromWord(Reader.String(TEXT("snap")), Spawn.At.Slot);
			Spawn.bHasYaw = Reader.Has(TEXT("heading"));
			Spawn.Yaw = static_cast<float>(BCCoordinates::YawFromData(Reader.Number(TEXT("heading"), 0.0)));
			Spawn.Count = Reader.Int(TEXT("count"), 0);
			Spawn.Spread = Reader.Float(TEXT("spread"), 4.f);
			Spawn.Name = Spawn.Type == EBCSpawnType::Pickup ? BCDates::American(Reader.String(TEXT("label"))) : Reader.String(TEXT("name"));
			Spawn.Behavior = Reader.Name(TEXT("behavior"));
			Spawn.Weapon = Reader.Name(TEXT("weapon"));
			Spawn.Faction = Reader.Name(TEXT("faction"));
			Spawn.Resident = Reader.Name(TEXT("resident"));
			Spawn.Outfit = Reader.Name(TEXT("outfit"));
			Spawn.Role = Reader.Name(TEXT("role"));
			Spawn.Driver = Reader.Name(TEXT("driver"));
			Spawn.Health = Reader.Float(TEXT("health"), 0.f);
			Spawn.bEssential = Reader.Bool(TEXT("essential"));
			Spawn.bFemale = Reader.String(TEXT("gender")) == TEXT("f");
			Spawn.bLocked = Reader.Bool(TEXT("locked"));
			Spawn.bQuest = Reader.Bool(TEXT("quest"));
			if (Reader.Has(TEXT("color")))
			{
				// A number, or "#5a2a22".
				FString HexText = Reader.String(TEXT("color"));
				const uint32 Hex = HexText.RemoveFromStart(TEXT("#")) ? FParse::HexNumber(*HexText) : static_cast<uint32>(Reader.Number(TEXT("color"), 0.0));
				Spawn.bHasColor = true;
				Spawn.Color = FColor((Hex >> 16) & 0xFF, (Hex >> 8) & 0xFF, Hex & 0xFF, 255);
			}
			if (Spawn.Key.IsNone())
			{
				Reader.Problem(TEXT("a spawn without a key"));
				continue;
			}
			Result.Add(MoveTemp(Spawn));
		}
		return Result;
	}

	EBCStageType ReadStageType(const FString& Name)
	{
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(StageNames); ++Index)
		{
			if (Name == StageNames[Index])
			{
				return static_cast<EBCStageType>(Index);
			}
		}
		return EBCStageType::Count;
	}

	void ReadFails(FReader& Reader, TArray<FBCFailDef>& Out)
	{
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(TEXT("failIf")))
		{
			const TSharedPtr<FJsonObject> Object = AsObject(Value);
			if (!Object.IsValid())
			{
				continue;
			}
			FReader Fail(Object, Reader.Where + TEXT(".failIf"), Reader.Problems);
			FBCFailDef Def;
			if (Fail.Has(TEXT("dead")))
			{
				Def.Kind = EBCFailKind::Dead;
				Def.Key = Fail.Name(TEXT("dead"));
			}
			else if (Fail.Has(TEXT("vehicleDestroyed")))
			{
				Def.Kind = EBCFailKind::VehicleDestroyed;
				Def.Key = Fail.Name(TEXT("vehicleDestroyed"));
			}
			else if (Fail.Has(TEXT("heatAbove")))
			{
				Def.Kind = EBCFailKind::HeatAbove;
				Def.Value = Fail.Float(TEXT("heatAbove"), 5.f);
			}
			else if (const TSharedPtr<FJsonObject> Far = Fail.Child(TEXT("distance")))
			{
				FReader Inner(Far, Fail.Where + TEXT(".distance"), Reader.Problems);
				Def.Kind = EBCFailKind::Distance;
				Def.Key = Inner.Name(TEXT("key"));
				Def.Value = Inner.Float(TEXT("m"), 200.f);
			}
			else if (Fail.Has(TEXT("detected")))
			{
				Def.Kind = EBCFailKind::Detected;
			}
			else if (Fail.Has(TEXT("kills")))
			{
				Def.Kind = EBCFailKind::Kills;
				Def.Value = Fail.Float(TEXT("kills"), 1.f);
			}
			else if (Fail.Has(TEXT("fragile")))
			{
				Def.Kind = EBCFailKind::Fragile;
				Def.Key = Fail.Name(TEXT("fragile"));
				Def.Label = Fail.String(TEXT("label"));
				Def.Message = Fail.String(TEXT("message"));
			}
			else if (Fail.Has(TEXT("character")))
			{
				Def.Kind = EBCFailKind::Everybody;
			}
			else
			{
				continue;
			}
			Out.Add(Def);
		}
	}

	bool ReadStage(const TSharedPtr<FJsonObject>& Object, const FString& Where, TArray<FString>& Problems, FBCStageDef& Stage)
	{
		FReader Reader(Object, Where, Problems);
		const FString TypeText = Reader.String(TEXT("type"));
		Stage.Type = ReadStageType(TypeText);
		if (Stage.Type == EBCStageType::Count)
		{
			Reader.Problem(TEXT("unknown stage type ") + TypeText);
			return false;
		}
		Reader.Where = Where + TEXT(":") + TypeText;

		Stage.Objective = Reader.String(TEXT("objective"));
		Stage.Gun = Reader.Name(TEXT("gun"));
		Reader.Ignore(TEXT("town"));
		Stage.Say = ReadLines(Reader, TEXT("say"));
		ReadFails(Reader, Stage.FailIf);
		Stage.Spawns = ReadSpawns(Reader.Array(TEXT("spawn")), Reader.Where, Problems);
		Stage.Remove = Reader.Names(TEXT("remove"));
		Stage.OnDone = ReadEffects(Reader.Child(TEXT("onDone")), Reader.Where + TEXT(".onDone"), Problems);
		Stage.OnFail = ReadEffects(Reader.Child(TEXT("onFail")), Reader.Where + TEXT(".onFail"), Problems);
		Stage.FailGoto = Reader.Name(TEXT("failGoto"));
		Stage.bGoesOnWhenLost = !Stage.FailGoto.IsNone() || Reader.Object->HasField(TEXT("onFail"));
		Stage.bArriveLate = Reader.Bool(TEXT("arriveLate"));
		if (const TSharedPtr<FJsonObject> Noise = Reader.Child(TEXT("noise")))
		{
			FReader Inner(Noise, Reader.Where + TEXT(".noise"), Problems);
			Stage.NoiseLoud = Inner.Float(TEXT("loud"), 6.f);
			Stage.NoiseQuiet = Inner.Float(TEXT("quiet"), 5.f);
		}
		Stage.FailMessage = Reader.String(TEXT("failMessage"));
		Stage.bFriends = Reader.Has(TEXT("friends"));
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(TEXT("friends")))
		{
			FReader Inner(AsObject(Value), Reader.Where + TEXT(".friends"), Problems);
			FBCFriendDef& Friend = Stage.Friends.AddDefaulted_GetRef();
			Friend.Task = Inner.String(TEXT("task"));
			Friend.Who = Inner.Name(TEXT("who"));
			Friend.Not = Inner.Name(TEXT("not"));
			Friend.Party = FMath::Max(2, Inner.Int(TEXT("party"), 2));
			Friend.bWatch = Inner.Bool(TEXT("watch"));
			Friend.Radius = Inner.Float(TEXT("radius"), 4.f);
			Friend.Time = Inner.Float(TEXT("time"), 0.f);
			Friend.Distract = Inner.Float(TEXT("distract"), 0.f);
			Friend.OnDone = ReadEffects(Inner.Child(TEXT("onDone")), Inner.Where + TEXT(".onDone"), Problems);
			for (const TSharedPtr<FJsonValue>& Part : Inner.Array(TEXT("steps")))
			{
				FReader Deep(AsObject(Part), Inner.Where + TEXT(".steps"), Problems);
				FBCFriendStepDef& Step = Friend.Steps.AddDefaulted_GetRef();
				Step.At = ReadPlace(Deep, TEXT("at"));
				Step.Prompt = Deep.String(TEXT("prompt"));
				Step.Hold = Deep.Float(TEXT("hold"), 1.5f);
			}
			if (Friend.Steps.IsEmpty())
			{
				Inner.Problem(TEXT("a second task needs a place"));
				Stage.Friends.Pop();
			}
		}
		Stage.Teleport = ReadPlace(Reader, TEXT("teleport"));
		Stage.bMusic = Reader.Object->HasField(TEXT("music"));
		Stage.Music = Reader.Name(TEXT("music"));
		Stage.Weather = Reader.Name(TEXT("weather"));
		Stage.Grade = Reader.Name(TEXT("grade"));
		Stage.Weapons = ReadMap<int32>(Reader, TEXT("weapons"), &ToInt);
		Stage.Outfits = ReadMap<FName>(Reader, TEXT("outfit"), &ToName);
		Stage.TimeLimit = Reader.Float(TEXT("timeLimit"), 0.f);
		Stage.Heat = Reader.Float(TEXT("heat"), -1.f);
		Stage.Hour = Reader.Float(TEXT("hour"), -1.f);
		Stage.bCheckpoint = Reader.Bool(TEXT("checkpoint"));
		Stage.bOptional = Reader.Bool(TEXT("optional"));
		Stage.bOnFoot = Reader.Bool(TEXT("onFoot"));
		Stage.bInVehicle = Reader.Bool(TEXT("inVehicle"));
		Stage.bAmongPeople = Reader.Bool(TEXT("amongPeople"));
		Stage.bLimp = Reader.Bool(TEXT("limp"));
		Stage.bDisarm = Reader.Bool(TEXT("disarm"));
		Stage.Doors = ReadMap<FName>(Reader, TEXT("doors"), &ToName);
		if (const TSharedPtr<FJsonObject> Moves = Reader.Child(TEXT("move")))
		{
			for (const auto& Pair : Moves->Values)
			{
				Stage.Moves.Add(FName(*FString(*Pair.Key)), ReadPlace(Pair.Value, Reader.Where + TEXT(".move"), Problems));
			}
		}
		Stage.CutLine = Reader.Name(TEXT("cuts"));
		Stage.Across = Reader.Name(TEXT("across"));
		Stage.Till = Reader.String(TEXT("till"));

		Stage.At = ReadPlace(Reader, TEXT("at"));
		Stage.Radius = Reader.Float(TEXT("radius"), 0.f);
		Stage.bStealth = Reader.Bool(TEXT("stealth"));
		Stage.Title = BCDates::American(Reader.String(TEXT("title")));
		Stage.Swap = Reader.Name(TEXT("swap"));
		Stage.Flash = Reader.Name(TEXT("flash"));
		Stage.Ambient = Reader.Name(TEXT("ambient"));
		Stage.Fade = Reader.Name(TEXT("fade"));
		Stage.bSilence = Reader.Bool(TEXT("silence"));
		Stage.bHush = Reader.Bool(TEXT("hush"));
		Stage.With = Reader.Name(TEXT("with"));
		Stage.Lines = ReadLines(Reader, TEXT("lines"));
		Stage.Prompt = Reader.String(TEXT("prompt"));
		Stage.Vehicle = Reader.Name(TEXT("vehicle"));
		Stage.Deliver = ReadPlace(Reader, TEXT("deliver"));
		Stage.Seat = Reader.Int(TEXT("seat"), INDEX_NONE);
		Stage.Item = Reader.Name(TEXT("item"));
		Stage.Count = FMath::Max(1, Reader.Int(TEXT("count"), 1));
		Stage.Ped = Reader.Name(TEXT("ped"));
		Stage.Key = Reader.Name(TEXT("key"));
		Stage.Keys = Reader.Names(TEXT("keys"));
		Stage.Detectors = Reader.Names(TEXT("detectors"));
		Stage.Seconds = Reader.Float(TEXT("seconds"), 0.f);
		Stage.HeatBelow = Reader.Float(TEXT("heatBelow"), 1.f);
		Stage.Distance = Reader.Float(TEXT("distance"), 0.f);
		Stage.MinDistance = Reader.Float(TEXT("min"), 0.f);
		Stage.MinMoney = Stage.MinDistance;
		Stage.MaxDistance = Reader.Float(TEXT("max"), 0.f);
		Stage.Laps = FMath::Max(1, Reader.Int(TEXT("laps"), 1));
		Stage.Rivals = Reader.Names(TEXT("rivals"));
		Stage.Game = Reader.Name(TEXT("game"));
		Stage.Hold = Reader.Float(TEXT("hold"), 1.5f);
		Stage.Desk = Reader.Name(TEXT("desk"));
		Stage.Fuse = Reader.Float(TEXT("fuse"), 0.f);
		Stage.To = Stage.Type == EBCStageType::Label ? Reader.Name(TEXT("name")) : Reader.Name(TEXT("to"));
		Stage.EndingId = Reader.Name(TEXT("id"));
		Stage.EndingText = Reader.String(TEXT("text"));

		for (const TCHAR* Field : { TEXT("path"), TEXT("checkpoints") })
		{
			for (const TSharedPtr<FJsonValue>& Value : Reader.Array(Field))
			{
				Stage.Path.Add(ReadPlace(Value, Reader.Where + TEXT(".") + Field, Problems));
			}
		}
		Stage.GameOptions = Reader.Child(TEXT("opts"));
		for (const TCHAR* Field : { TEXT("at"), TEXT("location") })
		{
			FString Spot;
			if (Stage.GameOptions.IsValid() && !Stage.At.IsSet() && Stage.GameOptions->TryGetStringField(Field, Spot))
			{
				// "Fishing, at the bayou camp": somewhere there, not on the doorstep.
				Stage.At.Kind = FBCPlaceDef::EKind::Location;
				Stage.At.Id = FName(*Spot);
				Stage.Radius = 25.f;
			}
		}
		if (const TSharedPtr<FJsonObject> Condition = Reader.Child(TEXT("if")))
		{
			FReader Inner(Condition, Reader.Where + TEXT(".if"), Problems);
			Stage.IfFlag = Inner.Name(TEXT("flag"));
		}
		if (const TSharedPtr<FJsonObject> Train = Reader.Child(TEXT("train")))
		{
			FReader Inner(Train, Reader.Where + TEXT(".train"), Problems);
			Stage.TrainStop = Inner.Name(TEXT("stop"));
			const TArray<FName> Roll = Inner.Names(TEXT("roll"));
			if (Roll.Num() == 2)
			{
				Stage.TrainStop = Roll[0];
				Stage.TrainTo = Roll[1];
			}
		}
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(TEXT("shots")))
		{
			const TSharedPtr<FJsonObject> ShotObject = AsObject(Value);
			if (!ShotObject.IsValid())
			{
				continue;
			}
			FReader ShotReader(ShotObject, Reader.Where + TEXT(".shot"), Problems);
			FBCShotDef Shot;
			Shot.Duration = FMath::Max(0.5f, ShotReader.Float(TEXT("dur"), 4.f));
			Shot.Lines = ReadLines(ShotReader, TEXT("lines"));
			if (const TSharedPtr<FJsonObject> CameraObject = ShotReader.Child(TEXT("cam")))
			{
				FReader Camera(CameraObject, ShotReader.Where + TEXT(".cam"), Problems);
				Shot.At = ReadPlace(Camera, TEXT("at"));
				Shot.Look = ReadPlace(Camera, TEXT("look"));
				Shot.From = ReadAxes(Camera, TEXT("from"));
				Shot.Move = ReadAxes(Camera, TEXT("move"));
				Shot.Fov = FMath::Clamp(Camera.Float(TEXT("fov"), 40.f), 5.f, 90.f);
			}
			if (const TSharedPtr<FJsonObject> ActObject = ShotReader.Child(TEXT("act")))
			{
				FReader Act(ActObject, ShotReader.Where + TEXT(".act"), Problems);
				Shot.ActKey = Act.Name(TEXT("key"));
				Shot.ActClip = Act.Name(TEXT("clip"));
			}
			if (!Shot.Look.IsSet())
			{
				Shot.Look = Shot.At;
			}
			if (!Shot.At.IsSet())
			{
				ShotReader.Problem(TEXT("a shot without a camera"));
			}
			Stage.Shots.Add(MoveTemp(Shot));
		}
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(TEXT("place")))
		{
			if (const TSharedPtr<FJsonObject> MarkObject = AsObject(Value))
			{
				FReader Inner(MarkObject, Reader.Where + TEXT(".place"), Problems);
				FBCMarkDef Mark;
				Mark.Key = Inner.Name(TEXT("key"));
				Mark.At = ReadPlace(Inner, TEXT("at"));
				Mark.Face = ReadPlace(Inner, TEXT("face"));
				Mark.Clip = Inner.Name(TEXT("clip"));
				Stage.Marks.Add(Mark);
			}
		}
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(TEXT("options")))
		{
			if (const TSharedPtr<FJsonObject> OptionObject = AsObject(Value))
			{
				FReader Inner(OptionObject, Reader.Where + TEXT(".option"), Problems);
				FBCOptionDef Option;
				Option.Id = Inner.Name(TEXT("id"));
				Option.Text = Inner.String(TEXT("text"));
				Option.Goto = Inner.Name(TEXT("goto"));
				Option.Effects = ReadEffects(Inner.Child(TEXT("effects")), Inner.Where + TEXT(".effects"), Problems);
				Stage.Options.Add(MoveTemp(Option));
			}
		}
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(TEXT("waves")))
		{
			if (const TSharedPtr<FJsonObject> WaveObject = AsObject(Value))
			{
				FReader Inner(WaveObject, Reader.Where + TEXT(".wave"), Problems);
				FBCWaveDef Wave;
				Wave.Delay = Inner.Float(TEXT("delay"), 0.f);
				Wave.Spawns = ReadSpawns(Inner.Array(TEXT("spawn")), Inner.Where, Problems);
				Stage.Waves.Add(MoveTemp(Wave));
			}
		}
		return true;
	}

	void ReadMedals(FReader& Reader, TArray<FBCMedalDef>& Out)
	{
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(TEXT("medals")))
		{
			const TSharedPtr<FJsonObject> Object = AsObject(Value);
			if (!Object.IsValid())
			{
				continue;
			}
			FReader Inner(Object, Reader.Where + TEXT(".medal"), Reader.Problems);
			FBCMedalDef Medal;
			Medal.Id = Inner.Name(TEXT("id"));
			Medal.Text = Inner.String(TEXT("text"));
			const FString Test = Inner.String(TEXT("test"));
			FString Left, Right;
			if (Test == TEXT("noKills"))
			{
				Medal.Kind = EBCMedalKind::NoKills;
			}
			else if (Test == TEXT("noDamage"))
			{
				Medal.Kind = EBCMedalKind::NoDamage;
			}
			else if (Test == TEXT("stealth"))
			{
				Medal.Kind = EBCMedalKind::Stealth;
			}
			else if (Test.Split(TEXT("<"), &Left, &Right) && Left == TEXT("time"))
			{
				Medal.Kind = EBCMedalKind::Time;
				Medal.Value = FCString::Atof(*Right);
			}
			else if (Test.Split(TEXT(">"), &Left, &Right) && Left == TEXT("accuracy"))
			{
				Medal.Kind = EBCMedalKind::Accuracy;
				Medal.Value = FCString::Atof(*Right);
			}
			else if (Test.Split(TEXT(">"), &Left, &Right) && Left == TEXT("vehicleHealth"))
			{
				Medal.Kind = EBCMedalKind::VehicleHealth;
				Medal.Value = FCString::Atof(*Right);
			}
			else
			{
				Inner.Problem(TEXT("unknown medal test ") + Test);
				continue;
			}
			Out.Add(Medal);
		}
	}

	TSharedPtr<FBCMissionDef> ReadMission(const TSharedPtr<FJsonObject>& Object, bool bEncounter, int32 Order, TArray<FString>& Problems)
	{
		const TSharedPtr<FBCMissionDef> Def = MakeShared<FBCMissionDef>();
		FReader Reader(Object, TEXT("?"), Problems);
		Def->Id = Reader.Name(TEXT("id"));
		if (Def->Id.IsNone())
		{
			Reader.Problem(TEXT("a mission without an id"));
			return nullptr;
		}
		Reader.Where = Def->Id.ToString();
		Def->Title = Reader.String(TEXT("title"));
		Def->Date = BCDates::American(Reader.String(TEXT("date")));
		Def->Chapter = Reader.String(TEXT("chapter"));
		Def->Theme = Reader.Name(TEXT("theme"));
		Def->Blurb = Reader.String(TEXT("blurb"));
		if (const TSharedPtr<FJsonObject> Info = Reader.Child(TEXT("info")))
		{
			FReader Inner(Info, Reader.Where + TEXT(".info"), Problems);
			Def->Minutes = Inner.Int(TEXT("minutes"), 0);
			Def->Pays = Inner.String(TEXT("pays"));
		}
		Def->Alike = Reader.Names(TEXT("alike"));
		Def->Turn = Reader.Int(TEXT("turn"), 0);
		Def->Epilogue = Reader.String(TEXT("epilogue"));
		Def->History = BCDates::American(Reader.String(TEXT("history")));
		Def->bStory = Reader.String(TEXT("kind")) == TEXT("story");
		Def->bAuto = Reader.Bool(TEXT("auto"));
		Def->bEncounter = bEncounter;
		Def->bQuiet = Reader.Bool(TEXT("quiet"));
		Def->Order = Order;
		// Printed by the residents module when it hears that the mission is done.
		Reader.Ignore(TEXT("news"));
		Reader.Ignore(TEXT("town"));

		if (const TSharedPtr<FJsonObject> Giver = Reader.Child(TEXT("giver")))
		{
			FReader Inner(Giver, Reader.Where + TEXT(".giver"), Problems);
			Def->bHasGiver = true;
			Def->GiverName = Inner.String(TEXT("name"));
			Def->GiverPreset = Inner.Name(TEXT("preset"));
			Def->GiverResident = Inner.Name(TEXT("resident"));
			Def->GiverAt = ReadPlace(Inner, TEXT("location"));
			Def->bGiverYaw = Inner.Has(TEXT("heading"));
			Def->GiverYaw = static_cast<float>(BCCoordinates::YawFromData(Inner.Number(TEXT("heading"), 0.0)));
		}
		if (const TSharedPtr<FJsonObject> Requires = Reader.Child(TEXT("requires")))
		{
			FReader Inner(Requires, Reader.Where + TEXT(".requires"), Problems);
			Def->NeedMissions = Inner.Names(TEXT("missions"));
			Def->NeedFlags = ReadMap<FString>(Inner, TEXT("flags"), &ToText);
			Def->HeatMax = Inner.Float(TEXT("heatMax"), -1.f);
			Def->AfterDay = Inner.Int(TEXT("afterDay"), -1);
			Def->BeforeDay = Inner.Int(TEXT("beforeDay"), -1);
			Def->RememberedDay = FMath::Min(0, Inner.Int(TEXT("rememberedDay"), 0));
			Def->NeedCharacter = Inner.Name(TEXT("active"));
			Def->NeedCast = Inner.Names(TEXT("cast"));
		}
		if (const TSharedPtr<FJsonObject> Setup = Reader.Child(TEXT("setup")))
		{
			FReader Inner(Setup, Reader.Where + TEXT(".setup"), Problems);
			Def->Setup.Hour = Inner.Float(TEXT("hour"), -1.f);
			Def->Setup.Weather = Inner.Name(TEXT("weather"));
			Def->Setup.Heat = Inner.Float(TEXT("heat"), -1.f);
			Def->Setup.Character = Inner.Name(TEXT("character"));
			Def->Setup.Weapons = ReadMap<int32>(Inner, TEXT("weapons"), &ToInt);
			Def->Setup.Teleport = ReadPlace(Inner, TEXT("teleport"));
			Def->Setup.Companions = Inner.Names(TEXT("companions"));
			Def->Setup.bSolo = Inner.Bool(TEXT("solo"));
			Def->Setup.bDisarm = Inner.Bool(TEXT("disarm"));
			Def->Setup.Limp = Inner.Names(TEXT("limp"));
			Def->Setup.Holds = Inner.Names(TEXT("holds"));
		}
		if (const TSharedPtr<FJsonObject> Crew = Reader.Child(TEXT("crew")))
		{
			FReader Inner(Crew, Reader.Where + TEXT(".crew"), Problems);
			if (const TSharedPtr<FJsonObject> Texts = Inner.Child(TEXT("text")))
			{
				for (const auto& Entry : Texts->Values)
				{
					FString Other;
					if (Entry.Value.IsValid() && Entry.Value->TryGetString(Other))
					{
						Def->CrewText.Add(FString(*Entry.Key), Other);
					}
				}
			}
		}
		if (const TSharedPtr<FJsonObject> Where = Reader.Child(TEXT("where")))
		{
			FReader Inner(Where, Reader.Where + TEXT(".where"), Problems);
			Def->Where.Kind = Inner.Name(TEXT("kind"));
			Def->Where.Surface = Inner.Name(TEXT("surface"));
			Def->Where.Regions = Inner.Names(TEXT("regions"));
			Def->Where.Near = Inner.Names(TEXT("near"));
			Def->Where.Weather = Inner.Names(TEXT("weather"));
			for (const TSharedPtr<FJsonValue>& Value : Inner.Array(TEXT("months")))
			{
				double Month = 0.0;
				if (Value.IsValid() && Value->TryGetNumber(Month))
				{
					Def->Where.Months.Add(FMath::RoundToInt32(Month));
				}
			}
			const TArray<TSharedPtr<FJsonValue>> Hours = Inner.Array(TEXT("hours"));
			double From = 0.0;
			double To = 0.0;
			if (Hours.Num() == 2 && Hours[0]->TryGetNumber(From) && Hours[1]->TryGetNumber(To))
			{
				Def->Where.FromHour = static_cast<float>(From);
				Def->Where.ToHour = static_cast<float>(To);
			}
			Def->Where.Night = Inner.Has(TEXT("night")) ? (Inner.Bool(TEXT("night")) ? 1 : 0) : -1;
		}
		Def->Weight = FMath::Max(0.f, Reader.Float(TEXT("weight"), 1.f));
		Def->CooldownHours = Reader.Float(TEXT("cooldownHours"), 24.f);
		Def->bOnce = Reader.Bool(TEXT("once"));
		if (bEncounter)
		{
			Def->AfterDay = Reader.Int(TEXT("minDay"), Def->AfterDay);
		}

		Def->Spawns = ReadSpawns(Reader.Array(TEXT("spawn")), Reader.Where, Problems);
		int32 Index = 0;
		for (const TSharedPtr<FJsonValue>& Value : Reader.Array(TEXT("stages")))
		{
			FBCStageDef Stage;
			const TSharedPtr<FJsonObject> StageObject = AsObject(Value);
			if (StageObject.IsValid() && ReadStage(StageObject, FString::Printf(TEXT("%s[%d]"), *Reader.Where, Index), Problems, Stage))
			{
				Def->Stages.Add(MoveTemp(Stage));
			}
			++Index;
		}
		Def->Rewards = ReadEffects(Reader.Child(TEXT("rewards")), Reader.Where + TEXT(".rewards"), Problems);
		ReadMedals(Reader, Def->Medals);
		return Def;
	}
}

bool FBCEffectsDef::IsEmpty() const
{
	return Flags.IsEmpty() && Money == 0.0 && Sympathy == 0.f && Fame == 0.f && Heat == 0.f && Opinions.IsEmpty() && Places.IsEmpty() && Items.IsEmpty()
		&& Safehouses.IsEmpty() && Weapons.IsEmpty() && Vehicles.IsEmpty();
}

void FBCEffectsDef::Append(const FBCEffectsDef& Other)
{
	Flags.Append(Other.Flags);
	Money += Other.Money;
	Sympathy += Other.Sympathy;
	Fame += Other.Fame;
	Heat += Other.Heat;
	for (const TPair<FName, float>& Pair : Other.Opinions)
	{
		Opinions.FindOrAdd(Pair.Key) += Pair.Value;
	}
	for (const TPair<FName, TMap<FName, float>>& Pair : Other.Places)
	{
		Places.FindOrAdd(Pair.Key).Append(Pair.Value);
	}
	for (const TPair<FName, int32>& Pair : Other.Items)
	{
		Items.FindOrAdd(Pair.Key) += Pair.Value;
	}
	Safehouses.Append(Other.Safehouses);
	Weapons.Append(Other.Weapons);
	Vehicles.Append(Other.Vehicles);
}

TSharedRef<FJsonObject> FBCEffectsDef::ToJson() const
{
	const TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
	auto Sorted = [](const auto& Map)
	{
		TArray<FName> Keys;
		Map.GetKeys(Keys);
		Keys.Sort(FNameLexicalLess());
		return Keys;
	};
	auto Names = [](const TArray<FName>& List)
	{
		TArray<TSharedPtr<FJsonValue>> Values;
		for (const FName Name : List)
		{
			Values.Add(MakeShared<FJsonValueString>(Name.ToString()));
		}
		return Values;
	};

	const TSharedRef<FJsonObject> FlagsObject = MakeShared<FJsonObject>();
	for (const FName Key : Sorted(Flags))
	{
		FlagsObject->SetStringField(Key.ToString(), Flags[Key]);
	}
	const TSharedRef<FJsonObject> OpinionsObject = MakeShared<FJsonObject>();
	for (const FName Key : Sorted(Opinions))
	{
		OpinionsObject->SetNumberField(Key.ToString(), Opinions[Key]);
	}
	const TSharedRef<FJsonObject> ItemsObject = MakeShared<FJsonObject>();
	for (const FName Key : Sorted(Items))
	{
		ItemsObject->SetNumberField(Key.ToString(), Items[Key]);
	}
	const TSharedRef<FJsonObject> PlacesObject = MakeShared<FJsonObject>();
	for (const FName Key : Sorted(Places))
	{
		const TSharedRef<FJsonObject> Change = MakeShared<FJsonObject>();
		for (const FName Field : Sorted(Places[Key]))
		{
			Change->SetNumberField(Field.ToString(), Places[Key][Field]);
		}
		PlacesObject->SetObjectField(Key.ToString(), Change);
	}
	const TSharedRef<FJsonObject> Unlock = MakeShared<FJsonObject>();
	Unlock->SetArrayField(TEXT("safehouses"), Names(Safehouses));
	Unlock->SetArrayField(TEXT("weapons"), Names(Weapons));
	Unlock->SetArrayField(TEXT("vehicles"), Names(Vehicles));

	Object->SetObjectField(TEXT("flags"), FlagsObject);
	Object->SetNumberField(TEXT("money"), Money);
	Object->SetNumberField(TEXT("sympathy"), Sympathy);
	Object->SetNumberField(TEXT("fame"), Fame);
	Object->SetObjectField(TEXT("opinions"), OpinionsObject);
	Object->SetObjectField(TEXT("items"), ItemsObject);
	Object->SetObjectField(TEXT("places"), PlacesObject);
	Object->SetObjectField(TEXT("unlock"), Unlock);
	return Object;
}

FBCEffectsDef FBCEffectsDef::FromJson(const TSharedPtr<FJsonObject>& Object)
{
	TArray<FString> Ignored;
	return ReadEffects(Object, TEXT("save"), Ignored);
}

bool FBCStageDef::SpeaksAfterwards() const
{
	return Type == EBCStageType::Interact || Type == EBCStageType::HoldUp || Type == EBCStageType::Photograph || Type == EBCStageType::Plant || Type == EBCStageType::Buy;
}

FName FBCStageDef::TypeName(EBCStageType Of)
{
	return Of < EBCStageType::Count ? FName(StageNames[static_cast<int32>(Of)]) : NAME_None;
}

int32 FBCMissionDef::FindLabel(FName Label) const
{
	return Stages.IndexOfByPredicate([Label](const FBCStageDef& Stage) { return Stage.Type == EBCStageType::Label && Stage.To == Label; });
}

const FBCStageDef* FBCMissionDef::FindRobberyAhead(int32 Stage) const
{
	for (int32 Index = Stage; Stages.IsValidIndex(Index); ++Index)
	{
		switch (Stages[Index].Type)
		{
		case EBCStageType::Rob:
			return &Stages[Index];
		case EBCStageType::Choice:
		case EBCStageType::Jump:
		case EBCStageType::Ending:
			return nullptr;
		default:
			break;
		}
	}
	return nullptr;
}

const FBCSpawnDef* FBCMissionDef::FindSpawn(FName Key) const
{
	const FString Text = Key.ToString();
	const FBCSpawnDef* Result = nullptr;
	auto Look = [&](const TArray<FBCSpawnDef>& List)
	{
		for (const FBCSpawnDef& Spawn : List)
		{
			if (Spawn.Key == Key || (Spawn.Count > 0 && Text.StartsWith(Spawn.Key.ToString() + TEXT("_"))))
			{
				Result = Result ? Result : &Spawn;
			}
		}
	};
	Look(Spawns);
	for (const FBCStageDef& Stage : Stages)
	{
		Look(Stage.Spawns);
		for (const FBCWaveDef& Wave : Stage.Waves)
		{
			Look(Wave.Spawns);
		}
	}
	return Result;
}

void FBCMissionDef::MarkQuestItem(FName Key)
{
	// This object is not const here; only the shared search is.
	if (const FBCSpawnDef* Spawn = FindSpawn(Key))
	{
		const_cast<FBCSpawnDef*>(Spawn)->bQuest = true;
	}
}

void FBCMissionDef::Understand(const TSet<FName>& Banks)
{
	if (Theme != TEXT("bank"))
	{
		return;
	}
	const auto IsInBank = [&Banks](const FBCPlaceDef& Place)
	{
		return Place.RefKind == FBCPlaceDef::ERef::In && Place.Slot == EBCPlaceSlot::Inside && Banks.Contains(Place.Ref);
	};
	const auto Point = [](FBCPlaceDef& Place, const TCHAR* Mark, const TCHAR* Role)
	{
		Place.Mark = Mark;
		Place.MarkRole = Role ? FName(Role) : NAME_None;
		Place.Slot = EBCPlaceSlot::Mark;
	};

	for (FBCStageDef& Stage : Stages)
	{
		const FName Bank = Stage.Type == EBCStageType::Rob && Banks.Contains(Stage.At.Id) ? Stage.At.Id : (IsInBank(Stage.At) ? Stage.At.Ref : NAME_None);
		if (!Bank.IsNone())
		{
			Setup.Holds.AddUnique(Bank);
		}
		for (FBCSpawnDef& Spawn : Stage.Spawns)
		{
			if (Spawn.Type != EBCSpawnType::Person || !IsInBank(Spawn.At))
			{
				continue;
			}
			Setup.Holds.AddUnique(Spawn.At.Ref);
			// Everybody else stands about in the hall, which is where the point leads anyway.
			if (Spawn.Behavior == TEXT("work"))
			{
				Point(Spawn.At, TEXT("work"), TEXT("teller"));
			}
			else if (Spawn.Faction == TEXT("guard"))
			{
				if (Spawn.Behavior == TEXT("sit"))
				{
					Point(Spawn.At, TEXT("seat"), TEXT("customer"));
				}
				else if (Spawn.Behavior == TEXT("guard"))
				{
					Point(Spawn.At, TEXT("guard"), nullptr);
				}
			}
		}
	}

	const FBCStageDef* Before = nullptr;
	for (FBCStageDef& Stage : Stages)
	{
		if (Stage.IsControl())
		{
			continue;
		}
		if (Stage.Type == EBCStageType::Minigame && !Stage.At.IsSet() && Before)
		{
			// The lock of the back door they have just reached, or the safe of the bank they are in.
			if (Stage.Game == TEXT("lockpick") && Before->At.RefKind == FBCPlaceDef::ERef::Back && Setup.Holds.Contains(Before->At.Ref))
			{
				Stage.At = Before->At;
				Stage.At.Door = TEXT("back");
				Stage.At.Slot = EBCPlaceSlot::Mark;
			}
			else if (Stage.Game == TEXT("safecrack") && Setup.Holds.Num() == 1)
			{
				Stage.At.Kind = FBCPlaceDef::EKind::Location;
				Stage.At.Id = Setup.Holds[0];
				Stage.At.Ref = Setup.Holds[0];
				Point(Stage.At, TEXT("safe"), nullptr);
			}
		}
		else if (IsInBank(Stage.At) && Stage.At.Out <= -3.f)
		{
			// Three metres behind the middle is the clerk's side of the counter; five is where the safe stands.
			if (Stage.At.Out <= -5.f)
			{
				Point(Stage.At, TEXT("safe"), nullptr);
			}
			else
			{
				Point(Stage.At, TEXT("work"), TEXT("teller"));
			}
		}
		if (Stage.At.Mark == TEXT("safe"))
		{
			// The room round it is open in business hours, and at night the lock that counts is the one of the safe.
			Stage.Doors.FindOrAdd(FName(*(Stage.At.Ref.ToString() + TEXT("/vault"))), TEXT("open"));
		}
		if (Stage.Type == EBCStageType::Interact)
		{
			if (Stage.CutLine.IsNone() && Stage.At.RefKind == FBCPlaceDef::ERef::Back && Banks.Contains(Stage.At.Ref) && Stage.Prompt.StartsWith(TEXT("Cut the")) && Stage.Prompt.Contains(TEXT("wire")))
			{
				Stage.CutLine = Stage.At.Ref;
			}
			if (Stage.Across.IsNone() && Stage.bOnFoot && Stage.At.RefKind == FBCPlaceDef::ERef::Way)
			{
				// The car they left at this very place is what they pull across.
				const FBCStageDef* Left = Stages.FindByPredicate([&Stage](const FBCStageDef& Other)
				{
					return Other.Type == EBCStageType::Steal && Other.Deliver.RefKind == FBCPlaceDef::ERef::Way && Other.Deliver.Ref == Stage.At.Ref && Other.Deliver.RefTo == Stage.At.RefTo
						&& FMath::IsNearlyEqual(Other.Deliver.Right, Stage.At.Right, 0.001f);
				});
				Stage.Across = Left ? Left->Vehicle : NAME_None;
			}
		}
		if (Stage.At.IsSet())
		{
			Before = &Stage;
		}
	}
}

void FBCMissionDef::Check(const TSet<FName>& Locations, const TSet<FName>& Cast, TArray<FString>& OutProblems) const
{
	auto Problem = [&](int32 Index, const FString& Text)
	{
		OutProblems.Add(FString::Printf(TEXT("%s[%d]: %s"), *Id.ToString(), Index, *Text));
	};

	auto IsKey = [&](FName Key)
	{
		return Key.IsNone() || Key == TEXT("player") || Key == TEXT("partner") || Key.ToString().StartsWith(TEXT("giver_")) || Setup.Companions.Contains(Key) || FindSpawn(Key) != nullptr || Cast.Contains(Key);
	};
	auto CheckPlace = [&](int32 Index, const FBCPlaceDef& Place)
	{
		if (Place.Kind == FBCPlaceDef::EKind::Location && !Locations.Contains(Place.Id))
		{
			Problem(Index, TEXT("unknown location ") + Place.Id.ToString());
		}
		if (Place.Kind == FBCPlaceDef::EKind::Actor && !IsKey(Place.Id))
		{
			Problem(Index, TEXT("nothing makes the actor ") + Place.Id.ToString());
		}
		if (Place.Kind == FBCPlaceDef::EKind::Anchor && !bEncounter)
		{
			Problem(Index, TEXT("only encounters may leave a place out"));
		}
	};

	if (Stages.IsEmpty())
	{
		Problem(0, TEXT("no stages"));
		return;
	}
	for (const FBCSpawnDef& Spawn : Spawns)
	{
		CheckPlace(-1, Spawn.At);
	}

	// Forwards: which stages can be reached, following every choice and both sides of every condition.
	const int32 End = Stages.Num();
	TArray<TArray<int32>> Next;
	Next.SetNum(End);
	for (int32 Index = 0; Index < End; ++Index)
	{
		const FBCStageDef& Stage = Stages[Index];
		auto JumpTo = [&](FName Label)
		{
			const int32 Target = FindLabel(Label);
			if (Target == INDEX_NONE)
			{
				Problem(Index, TEXT("no label ") + Label.ToString());
				Next[Index].AddUnique(Index + 1);
				return;
			}
			Next[Index].AddUnique(Target);
		};
		if (Stage.Type == EBCStageType::Jump)
		{
			JumpTo(Stage.To);
			if (!Stage.IfFlag.IsNone())
			{
				Next[Index].AddUnique(Index + 1);
			}
		}
		else if (Stage.Type == EBCStageType::Choice)
		{
			if (Stage.Options.Num() < 2)
			{
				Problem(Index, TEXT("a choice needs two options"));
			}
			for (const FBCOptionDef& Option : Stage.Options)
			{
				if (Option.Goto.IsNone())
				{
					Next[Index].AddUnique(Index + 1);
				}
				else
				{
					JumpTo(Option.Goto);
				}
			}
			if (Next[Index].IsEmpty())
			{
				Next[Index].Add(Index + 1);
			}
		}
		else
		{
			Next[Index].Add(Index + 1);
		}
		if (!Stage.FailGoto.IsNone())
		{
			JumpTo(Stage.FailGoto);
		}
		else if (Stage.bGoesOnWhenLost)
		{
			Next[Index].AddUnique(Index + 1);
		}

		CheckPlace(Index, Stage.At);
		CheckPlace(Index, Stage.Deliver);
		CheckPlace(Index, Stage.Teleport);
		for (const TPair<FName, FBCPlaceDef>& Move : Stage.Moves)
		{
			CheckPlace(Index, Move.Value);
			if (!IsKey(Move.Key))
			{
				Problem(Index, TEXT("nothing makes the actor ") + Move.Key.ToString());
			}
		}
		for (const FBCPlaceDef& Place : Stage.Path)
		{
			CheckPlace(Index, Place);
		}
		for (const FBCSpawnDef& Spawn : Stage.Spawns)
		{
			CheckPlace(Index, Spawn.At);
			if (!Spawn.Driver.IsNone() && !IsKey(Spawn.Driver))
			{
				Problem(Index, TEXT("nothing makes the driver ") + Spawn.Driver.ToString());
			}
		}
		for (const FBCShotDef& Shot : Stage.Shots)
		{
			CheckPlace(Index, Shot.At);
			CheckPlace(Index, Shot.Look);
		}
		for (const FBCMarkDef& Mark : Stage.Marks)
		{
			CheckPlace(Index, Mark.At);
			if (!IsKey(Mark.Key))
			{
				Problem(Index, TEXT("nothing makes the actor ") + Mark.Key.ToString());
			}
		}
		TArray<FName> Keys = Stage.Keys;
		Keys.Append(Stage.Detectors);
		Keys.Add(Stage.Key);
		Keys.Add(Stage.Ped);
		for (const FBCFailDef& Fail : Stage.FailIf)
		{
			Keys.Add(Fail.Key);
		}
		for (const FName Key : Keys)
		{
			if (!IsKey(Key))
			{
				Problem(Index, TEXT("nothing makes the actor ") + Key.ToString());
			}
		}
	}

	TArray<bool> Reached;
	Reached.Init(false, End + 1);
	TArray<int32> Open = { 0 };
	while (Open.Num() > 0)
	{
		const int32 Index = Open.Pop();
		if (Reached[Index])
		{
			continue;
		}
		Reached[Index] = true;
		if (Index < End)
		{
			Open.Append(Next[Index]);
		}
	}

	// Backwards: from where the end can be reached.
	TArray<bool> CanEnd;
	CanEnd.Init(false, End + 1);
	CanEnd[End] = true;
	for (bool bChanged = true; bChanged;)
	{
		bChanged = false;
		for (int32 Index = End - 1; Index >= 0; --Index)
		{
			if (!CanEnd[Index] && Next[Index].ContainsByPredicate([&](int32 Target) { return CanEnd[Target]; }))
			{
				CanEnd[Index] = true;
				bChanged = true;
			}
		}
	}
	for (int32 Index = 0; Index < End; ++Index)
	{
		if (Reached[Index] && !CanEnd[Index])
		{
			Problem(Index, TEXT("the mission can never end from here"));
		}
		if (!Reached[Index] && !Stages[Index].IsControl())
		{
			Problem(Index, TEXT("no path leads to this stage"));
		}
	}
}

void FBCMissionLibrary::Load(TFunctionRef<TArray<TSharedPtr<FJsonValue>>(FName)> Entries)
{
	Missions.Reset();
	Encounters.Reset();
	Collectibles.Reset();
	ById.Reset();
	Problems.Reset();

	auto LoadBucket = [&](FName Bucket, bool bEncounter, TArray<TSharedPtr<FBCMissionDef>>& Out)
	{
		int32 Order = 0;
		for (const TSharedPtr<FJsonValue>& Value : Entries(Bucket))
		{
			const TSharedPtr<FJsonObject> Object = AsObject(Value);
			const TSharedPtr<FBCMissionDef> Def = Object.IsValid() ? ReadMission(Object, bEncounter, Order++, Problems) : nullptr;
			if (Def.IsValid() && Def->Stages.Num() > 0)
			{
				if (ById.Contains(Def->Id))
				{
					Problems.Add(Def->Id.ToString() + TEXT(": used twice"));
					continue;
				}
				ById.Add(Def->Id, Def);
				Out.Add(Def);
			}
		}
	};
	LoadBucket(TEXT("missions"), false, Missions);
	LoadBucket(TEXT("encounters"), true, Encounters);

	TSet<FName> Banks;
	for (const TSharedPtr<FJsonValue>& Value : Entries(TEXT("locations")))
	{
		const TSharedPtr<FJsonObject> Location = AsObject(Value);
		FString LocationId;
		FString Type;
		if (Location.IsValid() && Location->TryGetStringField(TEXT("id"), LocationId) && Location->TryGetStringField(TEXT("type"), Type) && Type == TEXT("bank"))
		{
			Banks.Add(FName(*LocationId));
		}
	}
	for (const TSharedPtr<FBCMissionDef>& Def : Missions)
	{
		Def->Understand(Banks);
	}

	// Things of the story that borrow the name of an everyday item: items.json lists them as mission and key.
	for (const TSharedPtr<FJsonValue>& Value : Entries(TEXT("items")))
	{
		const TSharedPtr<FJsonObject> Item = AsObject(Value);
		const TArray<TSharedPtr<FJsonValue>>* Pickups = nullptr;
		if (!Item.IsValid() || !Item->TryGetArrayField(TEXT("pickups"), Pickups))
		{
			continue;
		}
		for (const TSharedPtr<FJsonValue>& Entry : *Pickups)
		{
			const TSharedPtr<FJsonObject> Pickup = AsObject(Entry);
			FString Mission;
			FString Key;
			if (!Pickup.IsValid() || !Pickup->TryGetStringField(TEXT("mission"), Mission) || !Pickup->TryGetStringField(TEXT("key"), Key))
			{
				continue;
			}
			if (const TSharedPtr<FBCMissionDef>* Def = ById.Find(FName(*Mission)))
			{
				(*Def)->MarkQuestItem(FName(*Key));
			}
		}
	}

	for (const TSharedPtr<FJsonValue>& Value : Entries(TEXT("collectibles")))
	{
		const TSharedPtr<FJsonObject> Object = AsObject(Value);
		if (!Object.IsValid())
		{
			continue;
		}
		FReader Reader(Object, TEXT("collectible"), Problems);
		FBCCollectibleDef Def;
		Def.Id = Reader.Name(TEXT("id"));
		Reader.Where = Def.Id.ToString();
		Def.Set = Reader.Name(TEXT("set"));
		Def.Title = Reader.String(TEXT("title"));
		Def.Text = BCDates::American(Reader.String(TEXT("text")));
		Def.At = ReadPlace(Reader, TEXT("at"));
		Def.Reward = ReadEffects(Reader.Child(TEXT("reward")), Reader.Where + TEXT(".reward"), Problems);
		if (!Def.Id.IsNone() && Def.At.IsSet())
		{
			Collectibles.Add(MoveTemp(Def));
		}
	}
	// By id, so that the bits everyone receives mean the same thing whatever order the files were exported in.
	Collectibles.Sort([](const FBCCollectibleDef& A, const FBCCollectibleDef& B) { return A.Id.LexicalLess(B.Id); });

	for (const FString& Text : Problems)
	{
		UE_LOG(LogBC, Warning, TEXT("Mission data: %s"), *Text);
	}
	UE_LOG(LogBC, Log, TEXT("Mission data: %d missions, %d encounters, %d collectibles."), Missions.Num(), Encounters.Num(), Collectibles.Num());
}

const FBCMissionDef* FBCMissionLibrary::Find(FName Id) const
{
	const TSharedPtr<FBCMissionDef>* Found = ById.Find(Id);
	return Found ? Found->Get() : nullptr;
}
