// Developed by Neko Creative Technologies
#pragma once
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Dnd5eTags.h"

namespace Dnd5eJsonReader
{
	inline const FGameplayTag* FindSimpleAlignmentTag(const FString& Code)
	{
		static const TMap<FString, FGameplayTag> Tags{
			{TEXT("L"), Dnd5e::Alignment::Lawful},
			{TEXT("C"), Dnd5e::Alignment::Chaotic},
			{TEXT("N"), Dnd5e::Alignment::Neutral},
			{TEXT("G"), Dnd5e::Alignment::Good},
			{TEXT("E"), Dnd5e::Alignment::Evil},
			{TEXT("U"), Dnd5e::Alignment::Unaligned},
		};
		return Tags.Find(Code);
	}

	inline bool ReadAlignmentCodes(const TArray<TSharedPtr<FJsonValue>>& Values, const FString& ArrayPointer,
		TArray<FString>& Out, FReadState& State)
	{
		for (int32 Index = 0; Index < Values.Num(); ++Index)
		{
			const auto& Value = Values[Index];
			const FString Pointer = AppendPointer(ArrayPointer, FString::FromInt(Index));
			FString Code;
			if (!Value.IsValid() || Value->Type != EJson::String || !Value->TryGetString(Code))
			{
				return Fail(State, Codes::InvalidFieldValue, Pointer, TEXT("Expected an alignment code string."));
			}
			if (!FindSimpleAlignmentTag(Code) && Code != TEXT("A") && Code != TEXT("NX") && Code != TEXT("NY"))
			{
				return Fail(State, Codes::UnsupportedRequiredValue, Pointer, TEXT("Unsupported alignment code."));
			}
			Out.Add(MoveTemp(Code));
		}
		return true;
	}

	inline void AddSimpleAlignmentTags(const TArray<FString>& Codes, FGameplayTagContainer& Tags)
	{
		if (Codes.Num() == 1 && (Codes[0] == TEXT("N") || Codes[0] == TEXT("U")))
		{
			Tags.AddTag(*FindSimpleAlignmentTag(Codes[0]));
			return;
		}
		if (Codes.Num() != 2) { return; }

		const auto IsLawAxis = [](const FString& Code)
		{
			return Code == TEXT("L") || Code == TEXT("C") || Code == TEXT("N");
		};
		const auto IsMoralAxis = [](const FString& Code)
		{
			return Code == TEXT("G") || Code == TEXT("E") || Code == TEXT("N");
		};
		if ((IsLawAxis(Codes[0]) && IsMoralAxis(Codes[1])) ||
			(IsLawAxis(Codes[1]) && IsMoralAxis(Codes[0])))
		{
			Tags.AddTag(*FindSimpleAlignmentTag(Codes[0]));
			Tags.AddTag(*FindSimpleAlignmentTag(Codes[1]));
		}
	}
}
