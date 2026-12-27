// Developed by Neko Creative Technologies

#include "Browser/Dnd5eItemBrowserLinks.h"
#include "Content/Dnd5eContentType.h"
#include "Catalog/Dnd5eItemCatalogObject.h"
#include "Catalog/Dnd5eItemDefinitionCatalogObject.h"
#include "Catalog/Dnd5eSpellCatalogObject.h"
#include "Dnd5eTags.h"
#include "Items/Dnd5eItemLibrary.h"

#define LOCTEXT_NAMESPACE "Dnd5eItemBrowserLinks"

namespace
{
	template<typename TStatus>
	FText MatchStatus(TStatus Status)
	{
		switch (Status)
		{
		case TStatus::Matched: return LOCTEXT("Available", "Available");
		case TStatus::MissingSource: return LOCTEXT("MissingSource", "Source omitted");
		case TStatus::InvalidSelector: return LOCTEXT("Invalid", "Invalid reference");
		case TStatus::NoMatch: return LOCTEXT("NoMatch", "Target unavailable");
		default: return LOCTEXT("NotAttempted", "Catalog unavailable");
		}
	}

	template<typename TStatus>
	FDnd5eItemBrowserLink MakeLink(EDnd5eItemBrowserLinkKind Kind, const FText& Label, TStatus Status,
		const TArray<FDnd5eRecordId>& Candidates)
	{
		FDnd5eItemBrowserLink Link{Kind, Label, MatchStatus(Status), {}};
		if (Status == TStatus::Matched && Candidates.Num() == 1) { Link.Target = Candidates[0]; }
		return Link;
	}

	FString SelectorLabel(const FString& Name, bool bHasSource, const FString& Source)
	{
		return bHasSource ? Name + TEXT(" | ") + Source : Name;
	}
}

TArray<FDnd5eItemBrowserLink> Dnd5eItemBrowserLinks::Build(const FDnd5eItem& Item, const FDnd5eItemGroup* Group,
	const Dnd5eBrowserReferences::FCatalogs& Catalogs)
{
	TArray<FDnd5eItemBrowserLink> Links;
	TArray<FDnd5eRecordId> Candidates;
	TArray<FDnd5eDiagnostic> Diagnostics;
	const FString& Namespace = Item.Header.RecordId.DatasetNamespace;
	using EKind = EDnd5eItemBrowserLinkKind;
	using EDefinition = EDnd5eItemDefinitionMatchStatus;
	using EMember = EDnd5eItemSelectorMatchStatus;
	using ESpell = EDnd5eSpellSelectorMatchStatus;

	const auto* Items = Catalogs.Items;
	const auto* Definitions = Catalogs.ItemDefinitions;
	const auto* Spells = Catalogs.Spells;

	const auto AddRelated = [&](const FText& Label, TOptional<FDnd5eRecordId> Target)
	{
		Links.Add({EKind::Related, Label, Target.IsSet() ? FText::GetEmpty() : LOCTEXT("NoMatch", "Target unavailable"), MoveTemp(Target)});
	};
	const auto AddSelector = [&](const FDnd5eRecordSelector& Selector, const FText& Pattern)
	{
		if (Selector.Name.IsEmpty()) { return; }
		FDnd5eReferenceContent Reference;
		Reference.bHasTargetSelector = true;
		Reference.TargetSelector = Selector;
		Reference.SourceFormat = TEXT("5etools");
		const FText Label = FText::Format(Pattern, FText::FromString(SelectorLabel(Selector.Name, Selector.bHasSource, Selector.SourceId)));
		AddRelated(Label, Dnd5eBrowserReferences::Resolve(Catalogs, Namespace, Reference));
	};

	if (Item.bHasBaseItemId)
	{
		FDnd5eItem Base;
		const bool bFound = Items && Item.BaseItemId.DatasetNamespace == Namespace && Items->TryGetItem(Item.BaseItemId, Base);
		const FString Label = bFound ? Base.Header.DisplayName : Item.BaseItemId.SourceKey;
		AddRelated(FText::Format(LOCTEXT("BaseItem", "Base item: {0}"), FText::FromString(Label)),
			bFound ? TOptional<FDnd5eRecordId>(Item.BaseItemId) : TOptional<FDnd5eRecordId>{});
	}
	const auto& Details = Item.SourceDetails;
	AddSelector(Details.Ammunition, LOCTEXT("Ammunition", "Ammunition: {0}"));
	for (const auto& Capacity : Details.Container.Items)
	{
		for (const auto& Limit : Capacity.Limits) { AddSelector(Limit.Item, LOCTEXT("Contains", "Capacity item: {0}")); }
	}
	for (const auto& Selector : Details.Decks) { AddSelector(Selector, LOCTEXT("Deck", "Deck: {0}")); }
	for (const auto& Selector : Details.Vehicles) { AddSelector(Selector, LOCTEXT("Vehicle", "Vehicle: {0}")); }

	for (const FString& Uid : Details.FocusClasses)
	{
		FDnd5eRecordSelector Selector;
		Selector.Category = Dnd5e::Category::Class;
		Selector.Name = Uid;
		FString Source;
		if (Uid.Split(TEXT("|"), &Selector.Name, &Source) && !Source.IsEmpty())
		{
			Selector.SourceId = MoveTemp(Source);
			Selector.bHasSource = true;
		}
		AddSelector(Selector, LOCTEXT("FocusClass", "Spellcasting focus: {0}"));
	}
	for (const FString& Uid : Details.OptionalFeatures)
	{
		FDnd5eRecordSelector Selector;
		Selector.Category = Dnd5e::Category::OptionalFeature;
		Selector.Name = Uid;
		FString Source;
		if (Uid.Split(TEXT("|"), &Selector.Name, &Source) && !Source.IsEmpty())
		{
			Selector.SourceId = MoveTemp(Source);
			Selector.bHasSource = true;
		}
		AddSelector(Selector, LOCTEXT("OptionalFeature", "Optional feature: {0}"));
	}
	for (const FString& Uid : Details.ClassFeatures)
	{
		TArray<FString> Parts;
		Uid.ParseIntoArray(Parts, TEXT("|"), false);
		FDnd5eRecordSelector Selector;
		FDnd5eClassFeatureSelector Qualifier;
		if (Parts.Num() < 4 || !LexTryParseString(Qualifier.Level, *Parts[3]))
		{
			AddRelated(FText::Format(LOCTEXT("ClassFeature", "Class feature: {0}"), FText::FromString(Uid)), {});
			continue;
		}
		Selector.Category = Dnd5e::Category::ClassFeature;
		Selector.Name = Parts[0];
		Selector.bHasSource = Parts.IsValidIndex(4) && !Parts[4].IsEmpty();
		if (Selector.bHasSource) { Selector.SourceId = Parts[4]; }
		Qualifier.ClassName = Parts[1];
		Qualifier.ClassSourceId = Parts[2];
		Qualifier.bHasClassSource = !Qualifier.ClassSourceId.IsEmpty();
		Selector.Qualifier.InitializeAs<FDnd5eClassFeatureSelector>(Qualifier);
		AddSelector(Selector, LOCTEXT("ClassFeature", "Class feature: {0}"));
	}

	if (Group)
	{
		for (const auto& Member : Group->Members)
		{
			Candidates.Reset();
			FDnd5eItemGroupMember Lookup = Member;
			if (!Lookup.bHasSource && !Lookup.SourceUid.IsEmpty())
			{
				Lookup.bHasSource = true;
				Lookup.SourceId = TEXT("DMG");
			}
			const auto Status = Items ? Items->MatchItemSelector(Namespace, Lookup, Candidates) : EMember::NotAttempted;
			const FText Label = FText::Format(LOCTEXT("Member", "Member: {0}"),
				FText::FromString(SelectorLabel(Member.Name, Member.bHasSource, Member.SourceId)));
			auto& Link = Links.Add_GetRef(MakeLink(EKind::Member, Label, Status, Candidates));
			if (Status == EMember::Ambiguous) { Link.Status = LOCTEXT("MemberAmbiguous", "Multiple item matches"); }
		}
	}

	const auto AddDefinition = [&](const FDnd5eItemDefinitionSelector& Selector, const FText& Pattern)
	{
		Candidates.Reset();
		FDnd5eItemDefinitionSelector Lookup = Selector;
		if (!Lookup.bHasSource && !Item.Header.Provenance.IsEmpty())
		{
			const FString& ItemSource = Item.Header.Provenance[0].SourceId;
			if (ItemSource == TEXT("PHB") || ItemSource == TEXT("XPHB"))
			{
				Lookup.bHasSource = true;
				Lookup.SourceId = ItemSource;
			}
		}
		const auto Status = Definitions ? Definitions->MatchDefinitionSelector(Namespace, Lookup, Candidates, Diagnostics)
			: EDefinition::NotAttempted;
		const FText Label = FText::Format(Pattern,
			FText::FromString(SelectorLabel(Selector.Abbreviation, Selector.bHasSource, Selector.SourceId)));
		Links.Add(MakeLink(EKind::Definition, Label, Status, Candidates));
	};
	if (Item.bHasType) { AddDefinition(Item.Type, LOCTEXT("Type", "Type: {0}")); }
	if (!Details.AlternativeType.Abbreviation.IsEmpty()) { AddDefinition(Details.AlternativeType, LOCTEXT("AlternateType", "Alternate type: {0}")); }
	for (const auto& Property : Item.Properties) { AddDefinition(Property, LOCTEXT("Property", "Property: {0}")); }
	for (const auto& Mastery : Item.Masteries)
	{
		Candidates.Reset();
		const auto Status = Definitions ? Definitions->MatchMasterySelector(Namespace, Mastery.Selector, Candidates, Diagnostics)
			: EDefinition::NotAttempted;
		const auto& Selector = Mastery.Selector;
		const FText Label = FText::Format(LOCTEXT("Mastery", "Mastery: {0}"),
			FText::FromString(SelectorLabel(Selector.Name, Selector.bHasSource, Selector.SourceId)));
		Links.Add(MakeLink(EKind::Definition, Label, Status, Candidates));
	}

	for (const auto& Attachment : Item.AttachedSpells.Spells)
	{
		Candidates.Reset();
		FDnd5eItemAttachedSpell Lookup = Attachment;
		if (!Lookup.Selector.bHasSource && !Lookup.SourceUid.IsEmpty())
		{
			Lookup.Selector.bHasSource = true;
			Lookup.Selector.SourceId = TEXT("PHB");
		}
		const auto Status = Spells ? UDnd5eItemLibrary::MatchItemAttachedSpell(Namespace, Lookup, Spells, Candidates, Diagnostics)
			: ESpell::NotAttempted;
		const auto& Selector = Attachment.Selector;
		const FText Label = FText::Format(LOCTEXT("Spell", "Spell: {0}"),
			FText::FromString(SelectorLabel(Selector.Name, Selector.bHasSource, Selector.SourceId)));
		auto& Link = Links.Add_GetRef(MakeLink(EKind::Spell, Label, Status, Candidates));
		if (Status == ESpell::Ambiguous) { Link.Status = LOCTEXT("SpellAmbiguous", "Multiple spell matches"); }
	}
	return Links;
}

#undef LOCTEXT_NAMESPACE
