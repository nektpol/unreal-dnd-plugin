// Developed by Neko Creative Technologies

#include "Readers/Bestiary/Dnd5eJsonCreatureMetadataReader.h"
#include "Bestiary/Dnd5eCreature.h"

namespace
{
	using namespace Dnd5eJsonReader;

	bool ReadCitations(const FJsonObject& Object, const TCHAR* Key, const FString& Pointer,
		TArray<FDnd5eRecordProvenance>& Out, FReadState& State)
	{
		const auto Value = FindExactField(Object, Key);
		if (!Value || Value->Type == EJson::Null) { return true; }
		const FString Path = AppendPointer(Pointer, Key);
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (!RequireArray(Value, Path, Rows, State)) { return false; }
		for (int32 Index = 0; Index < Rows->Num(); ++Index)
		{
			FDnd5eRecordProvenance Origin;
			Origin.RelativeFilePath = State.Context.RelativeFilePath;
			Origin.JsonPointer = AppendPointer(Path, FString::FromInt(Index));
			TSharedPtr<FJsonObject> Row;
			if (!RequireObject((*Rows)[Index], Origin.JsonPointer, Row, State) ||
				!ReadRequiredString(*Row, TEXT("source"), Origin.JsonPointer, Origin.SourceId, State) ||
				!ValidateIdentityText(Origin.SourceId, AppendPointer(Origin.JsonPointer, TEXT("source")), State)) { return false; }
			if (const auto Page = FindExactField(*Row, TEXT("page")); Page && Page->Type != EJson::Null)
			{
				FString Literal;
				const bool bZero = Page->Type == EJson::Number && Page->TryGetString(Literal) && Literal == TEXT("0");
				if (!bZero && !ReadPage(Page, AppendPointer(Origin.JsonPointer, TEXT("page")), Origin.Page, State)) { return false; }
			}
			Out.Add(MoveTemp(Origin));
		}
		return true;
	}

	bool ReadInitiativeBonus(const FJsonObject& Object, const FString& Pointer, int32& Out, FReadState& State)
	{
		TSharedPtr<FJsonValue> Value;
		FDnd5eNumber Number;
		if (!ReadRequiredValue(Object, TEXT("initiative"), EJson::Number, Pointer, Value, State) ||
			!ReadNumberValue(Value, AppendPointer(Pointer, TEXT("initiative")), Number, State)) { return false; }
		if (Number.Kind != EDnd5eNumberKind::Integer)
		{
			return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, TEXT("initiative")), TEXT("Expected an integer initiative bonus."));
		}
		Out = Number.Integer;
		return true;
	}

	bool ReadInitiative(const FJsonObject& Object, const FString& Pointer,
		FDnd5eCreatureInitiative& Out, FReadState& State)
	{
		const auto Value = FindExactField(Object, TEXT("initiative"));
		if (!Value) { return true; }
		Out.Presence = Value->Type == EJson::Null ? EDnd5eValuePresence::ExplicitNull : EDnd5eValuePresence::Present;
		if (Value->Type == EJson::Null) { return true; }
		const FString Path = AppendPointer(Pointer, TEXT("initiative"));
		FString Literal;
		if (Value->Type == EJson::Number)
		{
			Out.bHasBonus = true;
			return ReadInitiativeBonus(Object, Pointer, Out.Bonus, State);
		}
		TSharedPtr<FJsonObject> Row;
		if (!RequireObject(Value, Path, Row, State) ||
			!CheckAllowedKeys(*Row, {TEXT("initiative"), TEXT("proficiency"), TEXT("advantageMode")}, Path, State)) { return false; }
		if (FindExactField(*Row, TEXT("initiative")))
		{
			if (!ReadInitiativeBonus(*Row, Path, Out.Bonus, State)) { return false; }
			Out.bHasBonus = true;
		}
		if (FindExactField(*Row, TEXT("proficiency")) &&
			!ReadRequiredInteger(*Row, TEXT("proficiency"), Path, 0, MAX_int32, Out.ProficiencyMultiplier, Literal, State)) { return false; }
		if (FindExactField(*Row, TEXT("advantageMode")))
		{
			FString Mode;
			if (!ReadRequiredString(*Row, TEXT("advantageMode"), Path, Mode, State)) { return false; }
			if (Mode == TEXT("adv")) { Out.Advantage = EDnd5eCreatureInitiativeAdvantage::Advantage; }
			else if (Mode == TEXT("dis")) { Out.Advantage = EDnd5eCreatureInitiativeAdvantage::Disadvantage; }
			else { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Path, TEXT("advantageMode")), TEXT("Expected adv or dis.")); }
		}
		return true;
	}

	bool ReadMemberships(const FJsonObject& Object, const FString& Pointer,
		TArray<FDnd5eSourceMembership>& Out, FReadState& State)
	{
		for (const TCHAR* Key : {TEXT("srd"), TEXT("srd52"), TEXT("basicRules"), TEXT("basicRules2024")})
		{
			const auto Value = FindExactField(Object, Key);
			if (!Value || Value->Type == EJson::Null) { continue; }
			FDnd5eSourceMembership Membership;
			Membership.MembershipId = Key;
			if (Value->Type == EJson::Boolean)
			{
				Membership.Inclusion = Value->AsBool() ? EDnd5eSourceInclusion::Included : EDnd5eSourceInclusion::Excluded;
			}
			else if (Value->Type == EJson::String && (FCString::Strcmp(Key, TEXT("srd")) == 0 || FCString::Strcmp(Key, TEXT("srd52")) == 0))
			{
				if (!ReadRequiredString(Object, Key, Pointer, Membership.AlternateName, State)) { return false; }
				Membership.Inclusion = EDnd5eSourceInclusion::IncludedWithAlternateName;
			}
			else { return Fail(State, Codes::InvalidFieldValue, AppendPointer(Pointer, Key), TEXT("Invalid source membership.")); }
			Out.Add(MoveTemp(Membership));
		}
		return true;
	}
}

bool Dnd5eJsonCreatureMetadataReader::Read(const FJsonObject& Object, const FString& Pointer,
	FDnd5eCreature& Creature, Dnd5eJsonReader::FReadState& State)
{
	using namespace Dnd5eJsonReader;
	const auto ReadText = [&](const TCHAR* Key, FString& Out)
	{
		const auto Value = FindExactField(Object, Key);
		return !Value || Value->Type == EJson::Null || ReadRequiredString(Object, Key, Pointer, Out, State);
	};
	const auto ReadTexts = [&](const TCHAR* Key, TArray<FString>& Out)
	{
		const auto Value = FindExactField(Object, Key);
		if (!Value || Value->Type == EJson::Null) { return true; }
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		const FString Path = AppendPointer(Pointer, Key);
		if (!RequireArray(Value, Path, Rows, State)) { return false; }
		for (int32 Index = 0; Index < Rows->Num(); ++Index)
		{
			if (!(*Rows)[Index] || (*Rows)[Index]->Type != EJson::String)
			{
				return Fail(State, Codes::InvalidFieldValue, AppendPointer(Path, FString::FromInt(Index)), TEXT("Expected a string."));
			}
			Out.Add((*Rows)[Index]->AsString());
		}
		return true;
	};
	const auto ReadOptionalLevel = [&](const TCHAR* Key, bool& bPresent, int32& Out)
	{
		const auto Value = FindExactField(Object, Key);
		if (!Value || Value->Type == EJson::Null) { return true; }
		FString Literal;
		bPresent = true;
		return ReadRequiredInteger(Object, Key, Pointer, 0, MAX_int32, Out, Literal, State);
	};
	auto& Index = Creature.SourceIndex;
	const struct { const TCHAR* Key; TArray<FString>& Target; } SourceLists[] =
	{
		{TEXT("actionTags"), Index.ActionTags},
		{TEXT("conditionInflict"), Index.ConditionsInflicted},
		{TEXT("conditionInflictLegendary"), Index.ConditionsInflictedByLegendaryActions},
		{TEXT("conditionInflictSpell"), Index.ConditionsInflictedBySpells},
		{TEXT("damageTags"), Index.DamageTags},
		{TEXT("damageTagsLegendary"), Index.LegendaryDamageTags},
		{TEXT("damageTagsSpell"), Index.SpellDamageTags},
		{TEXT("languageTags"), Index.LanguageTags},
		{TEXT("savingThrowForced"), Index.ForcedSavingThrows},
		{TEXT("savingThrowForcedLegendary"), Index.LegendaryForcedSavingThrows},
		{TEXT("savingThrowForcedSpell"), Index.SpellForcedSavingThrows},
		{TEXT("senseTags"), Index.SenseTags},
		{TEXT("spellcastingTags"), Index.SpellcastingTags},
		{TEXT("traitTags"), Index.TraitTags},
	};
	for (const auto& Entry : SourceLists)
	{
		if (!ReadTexts(Entry.Key, Entry.Target)) { return false; }
	}
	if (!ReadText(TEXT("dragonAge"), Index.DragonAge) ||
		!ReadOptionalBool(Object, TEXT("isNamedCreature"), Pointer, Index.bNamedCreature, State) ||
		!ReadOptionalBool(Object, TEXT("isReprinted"), Pointer, Index.bReprinted, State)) { return false; }
	if (const auto ShortName = FindExactField(Object, TEXT("shortName")))
	{
		if (ShortName->Type == EJson::Boolean) { Index.bUseNameAsShortName = ShortName->AsBool(); }
		else if (!ReadText(TEXT("shortName"), Index.ShortName)) { return false; }
	}

	if (!ReadText(TEXT("sizeNote"), Creature.SizeNote) ||
		!ReadText(TEXT("alignmentPrefix"), Creature.AlignmentPrefix) ||
		!ReadText(TEXT("actionNote"), Creature.ActionNote) ||
		!ReadText(TEXT("reactionNote"), Creature.ReactionNote) ||
		!ReadText(TEXT("summonedBySpell"), Creature.SummonedBySpell) ||
		!ReadText(TEXT("summonedByClass"), Creature.SummonedByClass) ||
		!ReadTexts(TEXT("treasure"), Creature.Treasure) ||
		!ReadTexts(TEXT("group"), Creature.Groups) ||
		!ReadTexts(TEXT("alias"), Creature.Aliases) ||
		!ReadTexts(TEXT("attachedItems"), Creature.AttachedItems) ||
		!ReadOptionalLevel(TEXT("level"), Creature.bHasLevel, Creature.Level) ||
		!ReadOptionalLevel(TEXT("summonedBySpellLevel"), Creature.bHasSummonedBySpellLevel, Creature.SummonedBySpellLevel) ||
		!ReadOptionalBool(Object, TEXT("familiar"), Pointer, Creature.bFamiliar, State) ||
		!ReadInitiative(Object, Pointer, Creature.Initiative, State) ||
		!ReadCitations(Object, TEXT("additionalSources"), Pointer, Creature.AdditionalSources, State) ||
		!ReadCitations(Object, TEXT("otherSources"), Pointer, Creature.OtherSources, State) ||
		!ReadMemberships(Object, Pointer, Creature.Header.Provenance[0].Memberships, State)) { return false; }

	// Keep every remaining source field available for coverage audits and later typed readers.
	static const TSet<FString> TypedFields = {
		TEXT("name"), TEXT("source"), TEXT("page"), TEXT("size"), TEXT("type"), TEXT("alignment"),
		TEXT("ac"), TEXT("hp"), TEXT("speed"), TEXT("str"), TEXT("dex"), TEXT("con"), TEXT("int"), TEXT("wis"), TEXT("cha"),
		TEXT("save"), TEXT("skill"), TEXT("senses"), TEXT("passive"), TEXT("languages"), TEXT("cr"),
		TEXT("vulnerable"), TEXT("resist"), TEXT("immune"), TEXT("conditionImmune"),
		TEXT("trait"), TEXT("action"), TEXT("bonus"), TEXT("reaction"), TEXT("legendary"), TEXT("mythic"),
		TEXT("reactionHeader"), TEXT("legendaryHeader"), TEXT("mythicHeader"), TEXT("legendaryActions"), TEXT("legendaryActionsLair"),
		TEXT("spellcasting"), TEXT("legendaryGroup"), TEXT("gear"), TEXT("variant"), TEXT("reprintedAs"),
		TEXT("environment"), TEXT("referenceSources"), TEXT("pbNote"), TEXT("sizeNote"), TEXT("alignmentPrefix"),
		TEXT("actionNote"), TEXT("reactionNote"), TEXT("treasure"), TEXT("group"), TEXT("alias"), TEXT("attachedItems"),
		TEXT("level"), TEXT("summonedBySpell"), TEXT("summonedByClass"), TEXT("summonedBySpellLevel"), TEXT("familiar"),
		TEXT("initiative"), TEXT("additionalSources"), TEXT("otherSources"), TEXT("srd"), TEXT("srd52"), TEXT("basicRules"), TEXT("basicRules2024"),
		TEXT("token"), TEXT("tokenHref"), TEXT("tokenUrl"), TEXT("soundClip")
	};
	const auto Remaining = MakeShared<FJsonObject>();
	for (const auto& Pair : Object.Values)
	{
		const FString Key(Pair.Key.Len(), *Pair.Key);
		if (!TypedFields.Contains(Key)) { Remaining->SetField(Key, Pair.Value); }
	}
	if (!Remaining->Values.IsEmpty() && !SerializeValue(MakeShared<FJsonValueObject>(Remaining),
		Creature.Header.Provenance[0].AdditionalMetadataJson, Pointer, State)) { return false; }
	const auto Snapshot = MakeShared<FJsonObject>();
	Snapshot->Values = Object.Values;
	return SerializeValue(MakeShared<FJsonValueObject>(Snapshot), Creature.SourceRecordJson, Pointer, State);
}
