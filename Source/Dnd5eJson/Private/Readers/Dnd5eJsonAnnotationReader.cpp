// Developed by Neko Creative Technologies

#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Dnd5eTags.h"
#include "Values/Dnd5eD20Roll.h"
#include "Values/Dnd5eRechargeRoll.h"
#include "Values/Dnd5eScaledRoll.h"

namespace Dnd5eJsonReader
{
	namespace
	{
		bool ParseSignedInt32(const FString& Text, int32& Out)
		{
			if (Text.IsEmpty()) { return false; }
			int32 Index = 0;
			const bool Negative = Text[0] == TEXT('-');
			if (Negative || Text[0] == TEXT('+')) { ++Index; }
			if (Index == Text.Len()) { return false; }
			const int64 Limit = Negative ? 2147483648LL : 2147483647LL;
			int64 Amount = 0;
			for (; Index < Text.Len(); ++Index)
			{
				if (Text[Index] < TEXT('0') || Text[Index] > TEXT('9')) { return false; }
				const int32 Digit = Text[Index] - TEXT('0');
				if (Amount > (Limit - Digit) / 10) { return false; }
				Amount = Amount * 10 + Digit;
			}
			Out = static_cast<int32>(Negative ? -Amount : Amount);
			return true;
		}

		FDnd5eNumber IntegerValue(int32 Amount, const FString& Literal)
		{
			FDnd5eNumber Number;
			Number.Kind = EDnd5eNumberKind::Integer;
			Number.Integer = Amount; Number.SourceLiteral = Literal;
			return Number;
		}

		void AppendAnnotation(FDnd5eAnnotationContent&& Annotation, const FString& Pointer, TArray<FDnd5eInlineContent>& Inlines, FReadState& State)
		{
			FDnd5eInlineContent Inline;
			Inline.Kind = Dnd5e::Content::Inline::Annotation;
			Inline.Payload = FInstancedStruct::Make<FDnd5eAnnotationContent>(MoveTemp(Annotation));
			Inline.Metadata = MakeContentMetadata(Pointer, State);
			Inlines.Add(MoveTemp(Inline));
		}

		bool TryParseScaleInputs(const FString& Text, TArray<int32>& Inputs)
		{
			Inputs.Reset();
			if (Text.TrimStartAndEnd().IsEmpty()) { return false; }
			TArray<FString> Pieces;
			Text.ParseIntoArray(Pieces, TEXT(","), false);
			TArray<int32> Candidate;
			for (const FString& Piece : Pieces)
			{
				TArray<FString> Bounds;
				Piece.TrimStartAndEnd().ParseIntoArray(Bounds, TEXT("-"), false);
				if (Bounds.IsEmpty() || Bounds.Num() > 2) { return false; }
				int32 Minimum = 0;
				int32 Maximum = 0;
				if (!TryParseBoundedIntegerToken(Bounds[0].TrimStartAndEnd(), 1, 9, Minimum)) { return false; }
				if (Bounds.Num() == 1) { Maximum = Minimum; }
				else if (!TryParseBoundedIntegerToken(Bounds[1].TrimStartAndEnd(), 1, 9, Maximum) || Maximum < Minimum) { return false; }
				for (int32 Number = Minimum; Number <= Maximum; ++Number) { Candidate.AddUnique(Number); }
			}
			if (Candidate.IsEmpty()) { return false; }
			Candidate.Sort();
			Inputs = MoveTemp(Candidate);
			return true;
		}

		bool TryParseScaledRoll(const TArray<FString>& Parts, FDnd5eScaledRoll& Value)
		{
			Value = {};
			if (Parts.Num() < 3 || Parts.Num() > 5 || Parts[0].TrimStartAndEnd().IsEmpty() ||
				Parts[1].TrimStartAndEnd().IsEmpty() || Parts[2].TrimStartAndEnd().IsEmpty()) { return false; }
			FDnd5eScaledRoll Candidate;
			TArray<FString> Bases;
			Parts[0].ParseIntoArray(Bases, TEXT(";"), false);
			if (Bases.IsEmpty()) { return false; }
			for (const FString& Base : Bases)
			{
				if (Base.TrimStartAndEnd().IsEmpty()) { return false; }
				FDnd5eDiceExpression Expression;
				Expression.Expression = Base;
				Expression.Syntax = TEXT("5etools");
				Candidate.BaseExpressions.Add(MoveTemp(Expression));
			}
			if (!TryParseScaleInputs(Parts[1], Candidate.InputValues)) { return false; }
			Candidate.SourceProgression = Parts[1];
			Candidate.Increment.Expression = Parts[2];
			Candidate.Increment.Syntax = TEXT("5etools");
			Candidate.SourceRenderMode = Parts.Num() > 3 ? Parts[3] : FString{};
			if (Candidate.SourceRenderMode.IsEmpty()) { Candidate.InputKind = Dnd5e::Scaling::Input::SpellSlotLevel; }
			else if (Candidate.SourceRenderMode.Equals(TEXT("psi"), ESearchCase::CaseSensitive)) { Candidate.InputKind = Dnd5e::Scaling::Input::PsiPoints; }
			else { return false; }
			Value = MoveTemp(Candidate);
			return true;
		}
	}

	bool ReadAdditionalAnnotation(const FString& Tag, const TArray<FString>& Parts, const FString& Token, const FString& Pointer,
		TArray<FDnd5eInlineContent>& Inlines, FReadState& State, int32 Depth, bool& bHandled)
	{
		const bool bAbilityScore = Tag == TEXT("ability");
		if (bAbilityScore || Tag == TEXT("savingThrow"))
		{
			bHandled = true;
			TArray<FString> Terms;
			if (!Parts.IsEmpty()) { Parts[0].ParseIntoArrayWS(Terms); }
			using namespace Dnd5e::Ability;
			static const TMap<FString, FGameplayTag> Abilities = {
				{TEXT("str"), Strength}, {TEXT("dex"), Dexterity}, {TEXT("con"), Constitution},
				{TEXT("int"), Intelligence}, {TEXT("wis"), Wisdom}, {TEXT("cha"), Charisma}
			};
			const FGameplayTag* Ability = Terms.IsEmpty() ? nullptr : Abilities.Find(Terms[0]);
			FDnd5eAbilityAnnotationValue Value;
			if (Parts.Num() > 3 || Terms.Num() != 2 || !Ability || !ParseSignedInt32(Terms[1], Value.Amount) ||
				(bAbilityScore && (Value.Amount < 0 || Value.Amount > 30)))
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			Value.Ability = *Ability;
			FDnd5eAnnotationContent Annotation;
			Annotation.Kind = bAbilityScore ? Dnd5e::Content::Annotation::AbilityScore : Dnd5e::Content::Annotation::SavingThrow;
			Annotation.Value = FInstancedStruct::Make<FDnd5eAbilityAnnotationValue>(Value);
			Annotation.SourceFormat = TEXT("5etools");
			Annotation.SourceAnnotation = Token;
			FString Display = Parts[0];
			if (Parts.Num() > 1 && !Parts[1].IsEmpty()) { Display = Parts[1]; }
			else if (bAbilityScore)
			{
				const int32 Modifier = FMath::FloorToInt((Value.Amount - 10) / 2.0);
				Display = FString::Printf(TEXT("%d (%+d)"), Value.Amount, Modifier);
			}
			if (!ReadInlines(Display, Pointer, Annotation.Display, State, Depth + 1)) { return false; }
			AppendAnnotation(MoveTemp(Annotation), Pointer, Inlines, State);
			return true;
		}
		if (Tag.Equals(TEXT("recharge"), ESearchCase::CaseSensitive))
		{
			bHandled = true;
			int32 Minimum = 6;
			if (Parts.Num() > 2 || (!Parts[0].IsEmpty() && !TryParseBoundedIntegerToken(Parts[0], 1, 6, Minimum)) ||
				(Parts.Num() == 2 && !Parts[1].IsEmpty() && !Parts[1].Equals(TEXT("m"), ESearchCase::CaseSensitive)))
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			FDnd5eRechargeRoll Roll;
			Roll.Minimum = Minimum;
			FDnd5eAnnotationContent Annotation;
			Annotation.Kind = Dnd5e::Content::Annotation::RechargeRoll;
			Annotation.SourceFormat = TEXT("5etools");
			Annotation.SourceAnnotation = Token;
			Annotation.Value = FInstancedStruct::Make<FDnd5eRechargeRoll>(Roll);
			const bool bMinimal = Parts.Num() == 2 && Parts[1].Equals(TEXT("m"), ESearchCase::CaseSensitive);
			const FString Range = Minimum == 6 ? TEXT("6") : FString::Printf(TEXT("%d–6"), Minimum);
			const FString Display = (bMinimal ? FString() : FString(TEXT("("))) + TEXT("Recharge ") + Range +
				(bMinimal ? FString() : FString(TEXT(")")));
			if (!ReadInlines(Display, Pointer, Annotation.Display, State, Depth + 1)) { return false; }
			AppendAnnotation(MoveTemp(Annotation), Pointer, Inlines, State);
			return true;
		}
		if (Tag.Equals(TEXT("hitYourSpellAttack"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("dcYourSpellSave"), ESearchCase::CaseSensitive))
		{
			bHandled = true;
			if (Parts.Num() != 1) { UnsupportedInline(Token, Pointer, Inlines, State); return true; }
			const bool bAttack = Tag.Equals(TEXT("hitYourSpellAttack"), ESearchCase::CaseSensitive);
			FDnd5eNumber Number;
			Number.Kind = EDnd5eNumberKind::Literal;
			Number.SourceLiteral = bAttack ? TEXT("your spell attack modifier") : TEXT("your spell save DC");
			FDnd5eAnnotationContent Annotation;
			Annotation.Kind = bAttack ? Dnd5e::Content::Annotation::AttackRoll : Dnd5e::Content::Annotation::DifficultyClass;
			Annotation.SourceFormat = TEXT("5etools");
			Annotation.SourceAnnotation = Token;
			if (bAttack)
			{
				FDnd5eD20Roll Roll;
				Roll.Modifier = Number;
				Annotation.Value = FInstancedStruct::Make<FDnd5eD20Roll>(Roll);
			}
			else { Annotation.Value = FInstancedStruct::Make<FDnd5eNumber>(Number); }
			if (!ReadInlines(Parts[0].IsEmpty() ? Number.SourceLiteral : Parts[0], Pointer, Annotation.Display, State, Depth + 1)) { return false; }
			AppendAnnotation(MoveTemp(Annotation), Pointer, Inlines, State);
			return true;
		}
		if (Tag.Equals(TEXT("skillCheck"), ESearchCase::CaseSensitive))
		{
			bHandled = true;
			FString Skill;
			FString Modifier;
			int32 Bonus = 0;
			if (Parts.Num() > 3 || !Parts[0].Split(TEXT(" "), &Skill, &Modifier) ||
				!IsValidIdentityText(Skill) || !ParseSignedInt32(Modifier, Bonus))
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			FDnd5eD20Roll Roll;
			Roll.Skill = Skill.Replace(TEXT("_"), TEXT(" "));
			Roll.Modifier = IntegerValue(Bonus, Modifier);
			if (Parts.Num() == 3) { Roll.RollName = Parts[2]; }
			FDnd5eAnnotationContent Annotation;
			Annotation.Kind = Dnd5e::Content::Annotation::SkillCheck;
			Annotation.SourceFormat = TEXT("5etools");
			Annotation.SourceAnnotation = Token;
			Annotation.Value = FInstancedStruct::Make<FDnd5eD20Roll>(Roll);
			const FString Display = Parts.Num() > 1 && !Parts[1].IsEmpty() ? Parts[1] :
				FString::Printf(TEXT("%+d"), Bonus);
			if (!ReadInlines(Display, Pointer, Annotation.Display, State, Depth + 1)) { return false; }
			AppendAnnotation(MoveTemp(Annotation), Pointer, Inlines, State);
			return true;
		}
		const bool ScaledDice = Tag.Equals(TEXT("scaledice"), ESearchCase::CaseSensitive);
		const bool ScaledDamage = Tag.Equals(TEXT("scaledamage"), ESearchCase::CaseSensitive);
		if (ScaledDice || ScaledDamage)
		{
			bHandled = true;
			FDnd5eScaledRoll Value;
			if (!TryParseScaledRoll(Parts, Value))
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			FDnd5eAnnotationContent Annotation;
			Annotation.Kind = ScaledDamage ? Dnd5e::Content::Annotation::ScaledDamageRoll : Dnd5e::Content::Annotation::ScaledDiceRoll;
			Annotation.SourceFormat = TEXT("5etools");
			Annotation.SourceAnnotation = Token;
			Annotation.Value = FInstancedStruct::Make<FDnd5eScaledRoll>(MoveTemp(Value));
			const FString Display = Parts.Num() > 4 && !Parts[4].IsEmpty() ? Parts[4] : Parts[2];
			if (!ReadInlines(Display, Pointer, Annotation.Display, State, Depth + 1)) { return false; }
			AppendAnnotation(MoveTemp(Annotation), Pointer, Inlines, State);
			return true;
		}
		if ((Tag.Equals(TEXT("dc"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("hit"), ESearchCase::CaseSensitive)) && !Parts.IsEmpty())
		{
			const FString Prefix = Tag.Equals(TEXT("dc"), ESearchCase::CaseSensitive) ? TEXT("<$spell_dc__") : TEXT("<$to_hit__");
			if (Parts[0].StartsWith(Prefix, ESearchCase::CaseSensitive) && Parts[0].EndsWith(TEXT("$>")) &&
				Parts.Num() <= (Tag.Equals(TEXT("dc"), ESearchCase::CaseSensitive) ? 2 : 3))
			{
				const FString Ability = Parts[0].Mid(Prefix.Len(), Parts[0].Len() - Prefix.Len() - 2);
				static const TMap<FString, FString> Abilities = {
					{TEXT("str"), TEXT("Strength")}, {TEXT("dex"), TEXT("Dexterity")}, {TEXT("con"), TEXT("Constitution")},
					{TEXT("int"), TEXT("Intelligence")}, {TEXT("wis"), TEXT("Wisdom")}, {TEXT("cha"), TEXT("Charisma")}
				};
				if (const FString* Name = Abilities.Find(Ability))
				{
					bHandled = true;
					FDnd5eNumber Value;
					Value.Kind = EDnd5eNumberKind::Literal;
					Value.SourceLiteral = Parts[0];
					FDnd5eAnnotationContent Annotation;
					Annotation.Kind = Tag.Equals(TEXT("dc"), ESearchCase::CaseSensitive) ? Dnd5e::Content::Annotation::DifficultyClass : Dnd5e::Content::Annotation::AttackRoll;
					Annotation.SourceFormat = TEXT("5etools");
					Annotation.SourceAnnotation = Token;
					if (Tag.Equals(TEXT("dc"), ESearchCase::CaseSensitive)) { Annotation.Value = FInstancedStruct::Make<FDnd5eNumber>(Value); }
					else
					{
						FDnd5eD20Roll Roll;
						Roll.Modifier = Value;
						if (Parts.Num() > 2) { Roll.RollName = Parts[2]; }
						Annotation.Value = FInstancedStruct::Make<FDnd5eD20Roll>(Roll);
					}
					const FString Formula = (Tag.Equals(TEXT("dc"), ESearchCase::CaseSensitive) ? FString(TEXT("8 + ")) : FString()) +
						TEXT("Proficiency Bonus + ") + *Name + TEXT(" modifier");
					const FString Label = Parts.Num() > 1 && !Parts[1].IsEmpty() ? Parts[1] : Formula;
					if (!ReadInlines((Tag.Equals(TEXT("dc"), ESearchCase::CaseSensitive) ? TEXT("DC ") : TEXT("")) + Label,
						Pointer, Annotation.Display, State, Depth + 1)) { return false; }
					AppendAnnotation(MoveTemp(Annotation), Pointer, Inlines, State);
					return true;
				}
			}
		}
		const bool DC = Tag.Equals(TEXT("dc"), ESearchCase::CaseSensitive);
		const bool Hit = Tag.Equals(TEXT("hit"), ESearchCase::CaseSensitive);
		const bool D20 = Tag.Equals(TEXT("d20"), ESearchCase::CaseSensitive);
		if (Tag == TEXT("coinflip"))
		{
			bHandled = true;
			if (Parts.Num() > 4)
			{
				UnsupportedInline(Token, Pointer, Inlines, State);
				return true;
			}
			TArray<FString> Flip = Parts;
			if (Flip.IsEmpty() || Flip[0].IsEmpty())
			{
				if (Flip.IsEmpty()) { Flip.AddDefaulted(); }
				Flip[0] = TEXT("flip a coin");
			}
			Flip.Insert(TEXT("50"), 0);
			return ReadAdditionalAnnotation(TEXT("chance"), Flip, Token, Pointer, Inlines, State, Depth, bHandled);
		}
		const bool Chance = Tag.Equals(TEXT("chance"), ESearchCase::CaseSensitive);
		bHandled = DC || Hit || D20 || Chance;
		if (!bHandled) { return true; }
		const int32 MaximumParts = Chance ? 5 : (DC ? 2 : 3);
		int32 Amount = 0;
		if (Parts.IsEmpty() || Parts.Num() > MaximumParts || !ParseSignedInt32(Parts[0], Amount) ||
			(DC && Amount < 0) || (Chance && (Amount < 0 || Amount > 100)))
		{
			UnsupportedInline(Token, Pointer, Inlines, State);
			return true;
		}
		FDnd5eAnnotationContent Annotation;
		Annotation.SourceFormat = TEXT("5etools"); Annotation.SourceAnnotation = Token;
		FString Display;
		if (DC)
		{
			Annotation.Kind = Dnd5e::Content::Annotation::DifficultyClass;
			Annotation.Value = FInstancedStruct::Make<FDnd5eNumber>(IntegerValue(Amount, Parts[0]));
			Display = TEXT("DC ") + (Parts.Num() > 1 && !Parts[1].IsEmpty() ? Parts[1] : Parts[0]);
		}
		else if (Hit || D20)
		{
			FDnd5eD20Roll Roll; Roll.Modifier = IntegerValue(Amount, Parts[0]);
			if (Parts.Num() > 2) { Roll.RollName = Parts[2]; }
			Annotation.Kind = Hit ? Dnd5e::Content::Annotation::AttackRoll : Dnd5e::Content::Annotation::D20Roll;
			Annotation.Value = FInstancedStruct::Make<FDnd5eD20Roll>(Roll);
			Display = Parts.Num() > 1 && !Parts[1].IsEmpty() ? Parts[1] : (Amount >= 0 ? TEXT("+") + FString::FromInt(Amount) : FString::FromInt(Amount));
		}
		else
		{
			FDnd5eChanceContentValue Value; Value.Percent = Amount;
			if (Parts.Num() > 2) { Value.RollName = Parts[2]; }
			if (Parts.Num() > 3 && !ReadInlines(Parts[3], Pointer, Value.Success, State, Depth + 1)) { return false; }
			if (Parts.Num() > 4 && !ReadInlines(Parts[4], Pointer, Value.Failure, State, Depth + 1)) { return false; }
			Annotation.Kind = Dnd5e::Content::Annotation::PercentChance;
			Annotation.Value = FInstancedStruct::Make<FDnd5eChanceContentValue>(Value);
			Display = Parts.Num() > 1 && !Parts[1].IsEmpty() ? Parts[1] : Parts[0];
		}
		if (!ReadInlines(Display, Pointer, Annotation.Display, State, Depth + 1)) { return false; }
		AppendAnnotation(MoveTemp(Annotation), Pointer, Inlines, State);
		return true;
	}
}
