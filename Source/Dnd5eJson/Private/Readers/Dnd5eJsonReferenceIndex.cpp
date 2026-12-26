// Developed by Neko Creative Technologies

#include "Readers/Dnd5eJsonReferenceIndex.h"
#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Dnd5eTags.h"
#include "Classes/Dnd5eClassTypes.h"

namespace
{
	FDnd5eRecordId LookupKey(const FString& Dataset, FGameplayTag Category, const FString& Name, const FString& Source)
	{
		using Dnd5eJsonReader::EscapeIdentityComponent;
		FDnd5eRecordId Key;
		Key.DatasetNamespace = Dataset;
		Key.Category = Category;
		Key.SourceKey = EscapeIdentityComponent(Name.TrimStartAndEnd().ToLower()) + TEXT("|") +
			EscapeIdentityComponent(Source.TrimStartAndEnd().ToLower());
		return Key;
	}

	// 5etools 2.39.0 Renderer tag defaults for the supported record categories.
	const TCHAR* GetDefaultSource(FGameplayTag Category)
	{
		using namespace Dnd5e::Category;
		static const struct { FGameplayTag Category; const TCHAR* Source; } Defaults[] =
		{
			{Action, TEXT("PHB")}, {Background, TEXT("PHB")}, {Boon, TEXT("MTF")}, {Card, TEXT("DMG")},
			{CharacterOption, TEXT("MOT")}, {Class, TEXT("PHB")}, {ClassFeature, TEXT("PHB")}, {Condition, TEXT("PHB")},
			{Creature, TEXT("MM")}, {Cult, TEXT("MTF")}, {Deck, TEXT("DMG")}, {Deity, TEXT("PHB")},
			{Disease, TEXT("DMG")}, {Facility, TEXT("XDMG")}, {Feat, TEXT("PHB")}, {Hazard, TEXT("DMG")},
			{Homecraft, TEXT("CaBoMP")}, {Item, TEXT("DMG")}, {ItemEntry, TEXT("DMG")}, {ItemMastery, TEXT("XPHB")},
			{ItemProperty, TEXT("PHB")}, {Language, TEXT("PHB")}, {Object, TEXT("DMG")}, {OptionalFeature, TEXT("PHB")},
			{Psionic, TEXT("UATMC")}, {Recipe, TEXT("HF")}, {Reward, TEXT("DMG")}, {Rule, TEXT("DMG")},
			{Sense, TEXT("PHB")}, {Skill, TEXT("PHB")}, {Species, TEXT("PHB")}, {Spell, TEXT("PHB")},
			{Status, TEXT("PHB")}, {Subclass, TEXT("PHB")}, {SubclassFeature, TEXT("PHB")}, {Table, TEXT("DMG")},
			{Trap, TEXT("DMG")}, {Vehicle, TEXT("GoS")}, {VehicleUpgrade, TEXT("GoS")}
		};
		for (const auto& Entry : Defaults) { if (Entry.Category == Category) { return Entry.Source; } }
		return nullptr;
	}
}

void FDnd5eJsonReferenceIndex::Add(const FDnd5eRecordHeader& Header)
{
	const auto& Id = Header.RecordId;
	if (!Id.Category.IsValid() || Id.DatasetNamespace.IsEmpty() || Id.SourceKey.IsEmpty() || Ids.Contains(Id)) { return; }
	Ids.Add(Id);
	if (Header.Provenance.IsEmpty() || Header.Provenance[0].SourceId.IsEmpty()) { return; }
	const FString& Source = Header.Provenance[0].SourceId;
	if (!Header.DisplayName.IsEmpty())
	{
		Names.FindOrAdd(LookupKey(Id.DatasetNamespace, Id.Category, Header.DisplayName, Source)).Add(Id);
	}
	for (const FString& Alias : Header.Aliases)
	{
		if (!Alias.IsEmpty()) { Aliases.FindOrAdd(LookupKey(Id.DatasetNamespace, Id.Category, Alias, Source)).AddUnique(Id); }
	}
}

EDnd5eJsonReferenceMatch FDnd5eJsonReferenceIndex::Resolve(const FString& DatasetNamespace,
	const FDnd5eReferenceContent& Reference, FDnd5eRecordId& Out, bool bUse5etoolsDefaultSource) const
{
	using EMatch = EDnd5eJsonReferenceMatch;
	// Out can alias the reference's candidate ID.
	const FDnd5eRecordId OriginalId = Reference.TargetRecordId;
	Out = {};
	if (!Dnd5eJsonReader::IsValidIdentityText(DatasetNamespace)) { return EMatch::InvalidReference; }

	const auto& Selector = Reference.TargetSelector;
	if (!Reference.bHasTargetSelector)
	{
		if (!Reference.bHasTargetRecordId) { return EMatch::InvalidReference; }
		if (!OriginalId.DatasetNamespace.Equals(DatasetNamespace, ESearchCase::CaseSensitive) || !Ids.Contains(OriginalId))
		{
			return EMatch::TargetNotFound;
		}
		Out = OriginalId;
		return EMatch::Matched;
	}
	if (!Selector.Category.IsValid() || !Dnd5eJsonReader::IsValidIdentityText(Selector.Name))
	{
		return EMatch::InvalidReference;
	}

	FDnd5eRecordSelector Effective = Selector;
	const bool bUseDefaults = bUse5etoolsDefaultSource && Reference.SourceFormat.Equals(TEXT("5etools"), ESearchCase::CaseSensitive);
	if (bUseDefaults)
	{
		using namespace Dnd5e::Category;
		if (Effective.Category == ClassFeature || Effective.Category == SubclassFeature)
		{
			if (!Dnd5e::Classes::CompleteSelector(Selector, Effective)) { return EMatch::InvalidReference; }
		}
		if (auto* Sub = Effective.Qualifier.GetMutablePtr<FDnd5eSubclassSelector>(); Sub && !Sub->bHasClassSource)
		{
			Sub->bHasClassSource = true;
			Sub->ClassSourceId = TEXT("PHB");
		}
		if (Effective.Category == Deity && !Effective.Qualifier.IsValid())
		{
			FDnd5eDeitySelector DeityQualifier;
			DeityQualifier.Pantheon = TEXT("forgotten realms");
			Effective.Qualifier = FInstancedStruct::Make<FDnd5eDeitySelector>(MoveTemp(DeityQualifier));
		}
		if (!Effective.bHasSource)
		{
			if (const TCHAR* Source = GetDefaultSource(Selector.Category))
			{
				Effective.SourceId = Source;
				Effective.bHasSource = true;
			}
		}
	}
	if (!Effective.bHasSource) { return EMatch::MissingSource; }
	if (!Dnd5eJsonReader::IsValidIdentityText(Effective.SourceId)) { return EMatch::InvalidReference; }

	FDnd5eRecordId Candidate;
	if (Dnd5eJsonReader::TryMakeReferenceTargetId(DatasetNamespace, Effective, Candidate) && Ids.Contains(Candidate))
	{
		Out = Candidate;
		return EMatch::Matched;
	}
	// Name lookup cannot drop a set, pantheon, class, subclass, or level qualifier.
	if (Effective.Qualifier.IsValid() || Effective.Category == Dnd5e::Category::Card ||
		Effective.Category == Dnd5e::Category::Deity || (Dnd5e::Classes::IsCategory(Effective.Category) &&
		Effective.Category != Dnd5e::Category::Class))
	{
		return EMatch::TargetNotFound;
	}

	const auto Key = LookupKey(DatasetNamespace, Effective.Category, Effective.Name, Effective.SourceId);
	const auto* Matches = Names.Find(Key);
	if (!Matches) { Matches = Aliases.Find(Key); }
	if (!Matches && Effective.Category == Dnd5e::Category::Item)
	{
		const auto GroupKey = LookupKey(DatasetNamespace, Dnd5e::Category::ItemGroup, Effective.Name, Effective.SourceId);
		Matches = Names.Find(GroupKey);
		if (!Matches) { Matches = Aliases.Find(GroupKey); }
	}
	if (!Matches) { return EMatch::TargetNotFound; }
	if (Matches->Num() != 1) { return EMatch::Ambiguous; }
	Out = (*Matches)[0];
	return EMatch::Matched;
}
