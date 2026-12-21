// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Bestiary/Dnd5eCreatureTypes.h"

namespace Dnd5eJsonReader
{
	struct FCreatureMovementKey
	{
		const TCHAR* Key;
		EDnd5eCreatureMovementMode Mode;
	};

	inline constexpr FCreatureMovementKey CreatureMovementKeys[] = {
		{TEXT("walk"), EDnd5eCreatureMovementMode::Walk},
		{TEXT("burrow"), EDnd5eCreatureMovementMode::Burrow},
		{TEXT("climb"), EDnd5eCreatureMovementMode::Climb},
		{TEXT("fly"), EDnd5eCreatureMovementMode::Fly},
		{TEXT("swim"), EDnd5eCreatureMovementMode::Swim},
	};

	inline FDnd5eDistance MakeCreatureSpeedDistance(int32 Feet)
	{
		FDnd5eDistance Distance;
		Distance.Unit = EDnd5eDistanceUnit::Feet;
		Distance.Amount.Kind = EDnd5eNumberKind::Integer;
		Distance.Amount.Integer = Feet;
		return Distance;
	}

	inline bool ReadCreatureSpeed(const TSharedPtr<FJsonValue>& Value, const FString& Pointer,
		EDnd5eCreatureMovementMode Mode, FDnd5eCreatureSpeed& Out, FReadState& State)
	{
		int32 Feet = 0;
		if (Value.IsValid() && Value->Type == EJson::Number)
		{
			FString Literal;
			if (!Value->TryGetString(Literal) || !TryParseBoundedIntegerToken(Literal, 0, MAX_int32, Feet))
			{
				return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Expected a nonnegative integer speed."));
			}
		}
		else
		{
			TSharedPtr<FJsonObject> Object;
			FString Condition, Literal;
			if (!RequireObject(Value, Pointer, Object, State) ||
				!CheckAllowedKeys(*Object, {TEXT("number"), TEXT("condition")}, Pointer, State) ||
				!ReadRequiredInteger(*Object, TEXT("number"), Pointer, 0, MAX_int32, Feet, Literal, State))
			{
				return false;
			}
			if (FindExactField(*Object, TEXT("condition")).IsValid() &&
				(!ReadRequiredString(*Object, TEXT("condition"), Pointer, Condition, State) ||
				!ReadInlines(Condition, AppendPointer(Pointer, TEXT("condition")), Out.Condition, State)))
			{
				return false;
			}
		}
		Out.Mode = Mode;
		Out.Distance = MakeCreatureSpeedDistance(Feet);
		return true;
	}
}
