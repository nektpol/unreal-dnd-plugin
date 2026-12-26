// Developed by Neko Creative Technologies

#include "Readers/Items/Dnd5eJsonItemSourceDetails.h"
#include "Items/Dnd5eItem.h"
#include "Dnd5eTags.h"

namespace
{
	using namespace Dnd5eJsonReader;

	bool ReadNumberField(const FJsonObject& Object, const TCHAR* Field, const FString& Pointer,
		FDnd5eNumber& Out, FReadState& State)
	{
		const auto Value = FindExactField(Object, Field);
		return !Value || ReadNonnegativeNumber(Value, AppendPointer(Pointer, Field), Out, State);
	}

	bool ReadStrings(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, TArray<FString>& Out, FReadState& State)
	{
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (!RequireArray(Value, Pointer, Rows, State)) { return false; }
		for (int32 Index = 0; Index < Rows->Num(); ++Index)
		{
			const auto& Row = (*Rows)[Index];
			if (Row->Type != EJson::String)
			{
				return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, FString::FromInt(Index)), TEXT("Expected a string."));
			}
			Out.Add(Row->AsString());
		}
		return true;
	}

	bool ReadSelector(const FString& Uid, FGameplayTag Category, const FString& Pointer,
		FDnd5eRecordSelector& Out, FReadState& State)
	{
		Out.Category = Category;
		Out.bHasSource = Uid.Split(TEXT("|"), &Out.Name, &Out.SourceId, ESearchCase::CaseSensitive);
		if (!Out.bHasSource) { Out.Name = Uid; }
		return ValidateIdentityText(Out.Name, Pointer, State) &&
			(!Out.bHasSource || ValidateIdentityText(Out.SourceId, Pointer, State));
	}

	bool ReadSelectors(const TSharedPtr<FJsonValue>& Value, FGameplayTag Category, const FString& Pointer,
		TArray<FDnd5eRecordSelector>& Out, FReadState& State)
	{
		TArray<FString> Uids;
		if (!ReadStrings(Value, Pointer, Uids, State)) { return false; }
		for (int32 Index = 0; Index < Uids.Num(); ++Index)
		{
			if (!ReadSelector(Uids[Index], Category, AppendPointer(Pointer, FString::FromInt(Index)),
				Out.AddDefaulted_GetRef(), State)) { return false; }
		}
		return true;
	}

	bool ReadCapacity(const FJsonObject& Object, const FString& Pointer, FDnd5eItemCapacity& Out, FReadState& State)
	{
		if (!ReadOptionalBool(Object, TEXT("weightless"), Pointer, Out.bWeightless, State)) { return false; }
		const struct { const TCHAR* Field; TArray<FDnd5eNumber>& Target; } Limits[] =
		{
			{TEXT("weight"), Out.Weight}, {TEXT("volume"), Out.Volume}
		};
		for (const auto& Limit : Limits)
		{
			const auto Value = FindExactField(Object, Limit.Field);
			if (!Value) { continue; }
			const FString At = AppendPointer(Pointer, Limit.Field);
			const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
			if (!RequireArray(Value, At, Rows, State)) { return false; }
			for (int32 Index = 0; Index < Rows->Num(); ++Index)
			{
				if (!ReadNonnegativeNumber((*Rows)[Index], AppendPointer(At, FString::FromInt(Index)),
					Limit.Target.AddDefaulted_GetRef(), State)) { return false; }
			}
		}
		if (const auto Items = FindExactField(Object, TEXT("item")))
		{
			const FString At = AppendPointer(Pointer, TEXT("item"));
			const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
			if (!RequireArray(Items, At, Rows, State)) { return false; }
			for (int32 Index = 0; Index < Rows->Num(); ++Index)
			{
				const FString RowAt = AppendPointer(At, FString::FromInt(Index));
				TSharedPtr<FJsonObject> Row;
				if (!RequireObject((*Rows)[Index], RowAt, Row, State)) { return false; }
				FDnd5eItemCapacityEntry& Entry = Out.Items.AddDefaulted_GetRef();
				for (const auto& Pair : Row->Values)
				{
					const FString Uid(Pair.Key.Len(), *Pair.Key);
					const FString FieldAt = AppendPointer(RowAt, Uid);
					FDnd5eItemCapacityLimit& Limit = Entry.Limits.AddDefaulted_GetRef();
					if (!ReadSelector(Uid, Dnd5e::Category::Item, FieldAt, Limit.Item, State) ||
						!ReadNonnegativeNumber(Pair.Value, FieldAt, Limit.Count, State)) { return false; }
				}
			}
		}
		return true;
	}

	bool ReadLight(const TSharedPtr<FJsonValue>& Value, const FString& Pointer, TArray<FDnd5eItemLight>& Out, FReadState& State)
	{
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (!RequireArray(Value, Pointer, Rows, State)) { return false; }
		for (int32 Index = 0; Index < Rows->Num(); ++Index)
		{
			const FString At = AppendPointer(Pointer, FString::FromInt(Index));
			TSharedPtr<FJsonObject> Row;
			if (!RequireObject((*Rows)[Index], At, Row, State)) { return false; }
			FDnd5eItemLight& Light = Out.AddDefaulted_GetRef();
			if (!ReadNumberField(*Row, TEXT("bright"), At, Light.Bright, State) ||
				!ReadNumberField(*Row, TEXT("dim"), At, Light.Dim, State) ||
				(FindExactField(*Row, TEXT("shape")) && !ReadRequiredString(*Row, TEXT("shape"), At, Light.Shape, State))) { return false; }
		}
		return true;
	}

	bool ReadSpeedModifiers(const FJsonObject& Object, const FString& Pointer,
		TArray<FDnd5eItemSpeedModifier>& Out, FReadState& State)
	{
		for (const auto& Pair : Object.Values)
		{
			const FString Operation(Pair.Key.Len(), *Pair.Key);
			const FString At = AppendPointer(Pointer, Operation);
			TSharedPtr<FJsonObject> Modes;
			if (!RequireObject(Pair.Value, At, Modes, State)) { return false; }
			for (const auto& Mode : Modes->Values)
			{
				FDnd5eItemSpeedModifier& Entry = Out.AddDefaulted_GetRef();
				Entry.Operation = Operation;
				Entry.Movement = FString(Mode.Key.Len(), *Mode.Key);
				const FString ModeAt = AppendPointer(At, Entry.Movement);
				if (Operation == TEXT("equal"))
				{
					if (Mode.Value->Type != EJson::String)
					{
						return Fail(State, Codes::InvalidFieldValue, ModeAt, TEXT("Expected a movement mode."));
					}
					Entry.EqualToMovement = Mode.Value->AsString();
				}
				else if (!ReadNumberValue(Mode.Value, ModeAt, Entry.Amount, State)) { return false; }
			}
		}
		return true;
	}
}

bool Dnd5eJsonReader::ReadItemSourceDetails(const FJsonObject& Object, const FString& Pointer,
	FDnd5eItem& Item, TSet<FString>& Consumed, FReadState& State)
{
	auto& Details = Item.SourceDetails;
	auto Find = [&](const TCHAR* Key)
	{
		const auto Value = FindExactField(Object, Key);
		if (Value && Value->Type != EJson::Null)
		{
			Consumed.Add(Key);
			return Value;
		}
		return TSharedPtr<FJsonValue>{};
	};

	const struct { const TCHAR* Key; FString& Target; } Texts[] =
	{
		{TEXT("age"), Details.Age}, {TEXT("scfType"), Details.FocusType},
		{TEXT("valueRarity"), Details.ValueRarity}, {TEXT("detail1"), Details.Detail}, {TEXT("detail2"), Details.SecondaryDetail}
	};
	for (const auto& Entry : Texts)
	{
		if (Find(Entry.Key) && !ReadRequiredString(Object, Entry.Key, Pointer, Entry.Target, State)) { return false; }
	}

	const struct { const TCHAR* Key; TArray<FString>& Target; } Lists[] =
	{
		{TEXT("alias"), Item.Header.Aliases}, {TEXT("group"), Details.Groups}, {TEXT("miscTags"), Details.MiscellaneousTags},
		{TEXT("classFeatures"), Details.ClassFeatures}, {TEXT("optionalfeatures"), Details.OptionalFeatures},
		{TEXT("poisonTypes"), Details.PoisonTypes}
	};
	for (const auto& Entry : Lists)
	{
		if (const auto Value = Find(Entry.Key); Value && !ReadStrings(Value, AppendPointer(Pointer, Entry.Key), Entry.Target, State)) { return false; }
	}

	const struct { const TCHAR* Key; bool& Target; } Flags[] =
	{
		{TEXT("atomicPackContents"), Details.bAtomicPackContents}, {TEXT("ammo"), Details.bAmmunitionVariant},
		{TEXT("curse"), Details.bCursed}, {TEXT("firearm"), Details.bFirearm}, {TEXT("grantsLanguage"), Details.bGrantsLanguage},
		{TEXT("grantsProficiency"), Details.bGrantsProficiency}, {TEXT("hasRefs"), Details.bHasReferencesHint},
		{TEXT("sentient"), Details.bSentient},
		{TEXT("staff"), Details.bStaff}, {TEXT("tattoo"), Details.bTattoo}, {TEXT("wondrous"), Details.bWondrous}
	};
	for (const auto& Flag : Flags)
	{
		if (Find(Flag.Key) && !ReadOptionalBool(Object, Flag.Key, Pointer, Flag.Target, State)) { return false; }
	}

	for (const TCHAR* Key : {TEXT("weapon"), TEXT("arrow"), TEXT("axe"), TEXT("bolt"), TEXT("bow"), TEXT("bulletFirearm"),
		TEXT("bulletSling"), TEXT("cellEnergy"), TEXT("club"), TEXT("crossbow"), TEXT("dagger"), TEXT("hammer"),
		TEXT("lance"), TEXT("mace"), TEXT("needleBlowgun"), TEXT("net"), TEXT("polearm"), TEXT("rapier"),
		TEXT("spear"), TEXT("sword")})
	{
		bool bIncluded = false;
		if (Find(Key) && !ReadOptionalBool(Object, Key, Pointer, bIncluded, State)) { return false; }
		if (bIncluded) { Details.WeaponAndAmmunitionKinds.Add(Key); }
	}

	auto& Transport = Details.Transport;
	const struct { const TCHAR* Key; FDnd5eNumber& Target; } Numbers[] =
	{
		{TEXT("capCargo"), Transport.CargoCapacity}, {TEXT("capPassenger"), Transport.PassengerCapacity},
		{TEXT("crew"), Transport.Crew}, {TEXT("crewMin"), Transport.MinimumCrew}, {TEXT("crewMax"), Transport.MaximumCrew},
		{TEXT("shippingCost"), Transport.ShippingCost}, {TEXT("travelCost"), Transport.TravelCost}, {TEXT("vehAc"), Transport.ArmorClass},
		{TEXT("vehDmgThresh"), Transport.DamageThreshold}, {TEXT("vehHp"), Transport.HitPoints}, {TEXT("vehSpeed"), Transport.Speed},
		{TEXT("carryingCapacity"), Details.CarryingCapacity}, {TEXT("critThreshold"), Details.CriticalThreshold},
		{TEXT("spellScrollLevel"), Details.SpellScrollLevel}
	};
	for (const auto& Entry : Numbers)
	{
		if (Find(Entry.Key) && !ReadNumberField(Object, Entry.Key, Pointer, Entry.Target, State)) { return false; }
	}

	if (const auto Value = Find(TEXT("focus")))
	{
		if (Value->Type == EJson::Boolean) { Details.bFocusForAllClasses = Value->AsBool(); }
		else if (!ReadStrings(Value, AppendPointer(Pointer, TEXT("focus")), Details.FocusClasses, State)) { return false; }
	}

	const struct { const TCHAR* Key; FGameplayTag Category; TArray<FDnd5eRecordSelector>& Target; } Links[] =
	{
		{TEXT("seeAlsoDeck"), Dnd5e::Category::Deck, Details.Decks}, {TEXT("seeAlsoVehicle"), Dnd5e::Category::Vehicle, Details.Vehicles}
	};
	for (const auto& Link : Links)
	{
		if (const auto Value = Find(Link.Key); Value &&
			!ReadSelectors(Value, Link.Category, AppendPointer(Pointer, Link.Key), Link.Target, State)) { return false; }
	}

	FString Uid;
	if (Find(TEXT("ammoType")) && (!ReadRequiredString(Object, TEXT("ammoType"), Pointer, Uid, State) ||
		!ReadSelector(Uid, Dnd5e::Category::Item, AppendPointer(Pointer, TEXT("ammoType")), Details.Ammunition, State))) { return false; }
	if (Find(TEXT("typeAlt")))
	{
		FDnd5eRecordSelector Type;
		if (!ReadRequiredString(Object, TEXT("typeAlt"), Pointer, Uid, State) ||
			!ReadSelector(Uid, Dnd5e::Category::ItemType, AppendPointer(Pointer, TEXT("typeAlt")), Type, State)) { return false; }
		Details.AlternativeType.Category = Type.Category;
		Details.AlternativeType.Abbreviation = MoveTemp(Type.Name);
		Details.AlternativeType.bHasSource = Type.bHasSource;
		Details.AlternativeType.SourceId = MoveTemp(Type.SourceId);
	}

	if (const auto Value = Find(TEXT("barDimensions")))
	{
		const FString At = AppendPointer(Pointer, TEXT("barDimensions"));
		TSharedPtr<FJsonObject> Row;
		if (!RequireObject(Value, At, Row, State) ||
			!ReadNumberField(*Row, TEXT("l"), At, Details.BarLength, State) ||
			!ReadNumberField(*Row, TEXT("w"), At, Details.BarWidth, State) ||
			!ReadNumberField(*Row, TEXT("h"), At, Details.BarHeight, State)) { return false; }
	}
	if (const auto Value = Find(TEXT("containerCapacity")))
	{
		const FString At = AppendPointer(Pointer, TEXT("containerCapacity"));
		TSharedPtr<FJsonObject> Row;
		if (!RequireObject(Value, At, Row, State) || !ReadCapacity(*Row, At, Details.Container, State)) { return false; }
	}
	if (const auto Value = Find(TEXT("modifySpeed")))
	{
		const FString At = AppendPointer(Pointer, TEXT("modifySpeed"));
		TSharedPtr<FJsonObject> Row;
		if (!RequireObject(Value, At, Row, State) || !ReadSpeedModifiers(*Row, At, Details.SpeedModifiers, State)) { return false; }
	}
	if (const auto Value = Find(TEXT("light")); Value && !ReadLight(Value, AppendPointer(Pointer, TEXT("light")), Details.Light, State)) { return false; }
	if (const auto Value = Find(TEXT("additionalEntries")); Value &&
		!ReadBlocks(Value, AppendPointer(Pointer, TEXT("additionalEntries")), Details.AdditionalEntries, State)) { return false; }
	if (Find(TEXT("additionalSources")) &&
		!ReadSourceCitations(Object, TEXT("additionalSources"), Pointer, Details.AdditionalSources, State)) { return false; }

	FString Note;
	return !Find(TEXT("weightNote")) || (ReadRequiredString(Object, TEXT("weightNote"), Pointer, Note, State) &&
		ReadInlines(Note, AppendPointer(Pointer, TEXT("weightNote")), Item.WeightNote, State));
}
