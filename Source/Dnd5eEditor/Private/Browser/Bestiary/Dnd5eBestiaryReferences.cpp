// Developed by Neko Creative Technologies
#include "Browser/Bestiary/Dnd5eBestiaryReferences.h"

#include "Browser/Bestiary/Dnd5eBestiaryStatBlockText.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Dnd5eItemBrowserDetails.h"
#include "Browser/Dnd5eSpellBrowserDetails.h"
#include "Catalog/Dnd5eCreatureCatalogObject.h"
#include "Catalog/Dnd5eItemCatalogObject.h"
#include "Catalog/Dnd5eSpellCatalogObject.h"
#include "Catalog/Rules/Dnd5eRuleDefinitionCatalogObject.h"
#include "Dnd5eTags.h"

namespace Dnd5eBestiaryReferences
{
	namespace
	{
		bool IsSharedRule(FGameplayTag Category)
		{
			using namespace Dnd5e::Category;
			return Category == Condition || Category == Disease || Category == Status || Category == Action ||
				Category == Skill || Category == Sense || Category == Language || Category == LanguageScript || Category == Rule;
		}

		const TCHAR* DefaultSource(const FDnd5eReferenceContent& Reference)
		{
			if (Reference.SourceFormat != TEXT("5etools")) { return TEXT(""); }
			using namespace Dnd5e::Category;
			const auto Category = Reference.TargetSelector.Category;
			if (Category == Creature) { return TEXT("MM"); }
			if (Category == Item || Category == Disease || Category == Rule) { return TEXT("DMG"); }
			if (Category == Spell || IsSharedRule(Category)) { return TEXT("PHB"); }
			return TEXT("");
		}
	}

	TOptional<FDnd5eRecordId> Resolve(const FCatalogs& Catalogs, const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference)
	{
		using namespace Dnd5e::Category;
		const auto& Id = Reference.TargetRecordId;
		if (Reference.bHasTargetRecordId && Id.DatasetNamespace == DatasetNamespace)
		{
			if (Id.Category == Spell && Catalogs.Spells)
			{
				FDnd5eSpell Value;
				if (Catalogs.Spells->TryGetSpell(Id, Value)) { return Id; }
			}
			else if (Id.Category == Item && Catalogs.Items)
			{
				FDnd5eItem Value;
				if (Catalogs.Items->TryGetItem(Id, Value)) { return Id; }
			}
			else if (Id.Category == Creature && Catalogs.Creatures)
			{
				FDnd5eCreature Value;
				if (Catalogs.Creatures->TryGetCreature(Id, Value)) { return Id; }
			}
			else if (Catalogs.Rules && IsSharedRule(Id.Category))
			{
				FDnd5eRuleDefinition Value;
				if (Catalogs.Rules->TryGetDefinition(Id, Value)) { return Id; }
			}
		}

		if (!Reference.bHasTargetSelector || DatasetNamespace.IsEmpty() || Reference.TargetSelector.Name.IsEmpty()) { return {}; }
		auto Target = Reference.TargetSelector;
		if (!Target.bHasSource) { Target.SourceId = DefaultSource(Reference); }
		if (Target.SourceId.IsEmpty()) { return {}; }
		Target.bHasSource = true;

		TArray<FDnd5eRecordId> Candidates;
		if (Target.Category == Spell && Catalogs.Spells)
		{
			FDnd5eSpellSelector Selector;
			Selector.DatasetNamespace = DatasetNamespace;
			Selector.SourceId = Target.SourceId;
			Selector.Name = Target.Name;
			TArray<FDnd5eDiagnostic> Diagnostics;
			if (Catalogs.Spells->MatchSpellSelector(Selector, Candidates, Diagnostics) != EDnd5eSpellSelectorMatchStatus::Matched) { return {}; }
		}
		else if (Target.Category == Item && Catalogs.Items)
		{
			FDnd5eItemGroupMember Selector;
			Selector.Name = Target.Name;
			Selector.SourceId = Target.SourceId;
			Selector.bHasSource = true;
			if (Catalogs.Items->MatchItemSelector(DatasetNamespace, Selector, Candidates) != EDnd5eItemSelectorMatchStatus::Matched) { return {}; }
		}
		else if (Target.Category == Creature && Catalogs.Creatures)
		{
			FDnd5eCreatureQuery Query;
			Query.DatasetNamespace = DatasetNamespace;
			Query.Name = Target.Name;
			Query.SourceId = Target.SourceId;
			Candidates = Catalogs.Creatures->QueryCreatureIds(Query);
		}
		else if (Catalogs.Rules && IsSharedRule(Target.Category))
		{
			if (Catalogs.Rules->MatchSelector(DatasetNamespace, Target, Candidates) != EDnd5eRuleDefinitionMatchStatus::Matched) { return {}; }
		}
		if (Candidates.Num() == 1) { return Candidates[0]; }
		return {};
	}

	bool ReadPreview(const FCatalogs& Catalogs, const FDnd5eRecordId& Id, FPreview& Out)
	{
		using namespace Dnd5e::Category;
		Out = {};
		if (Id.Category == Spell && Catalogs.Spells)
		{
			FDnd5eSpell Record;
			if (!Catalogs.Spells->TryGetSpell(Id, Record)) { return false; }
			const auto Details = Dnd5eSpellBrowserDetails::Build(Record);
			Out = { Details.Title, Details.Source, Details.Classification, Details.Mechanics, Details.Description };
			return true;
		}
		if (Id.Category == Item && Catalogs.Items)
		{
			FDnd5eItem Record;
			if (!Catalogs.Items->TryGetItem(Id, Record)) { return false; }
			const auto Details = Dnd5eItemBrowserDetails::Build(Record, Catalogs.ItemDefinitions);
			FString Facts = Details.Facts.ToString();
			if (!Details.Equipment.IsEmpty())
			{
				if (!Facts.IsEmpty()) { Facts += TEXT("\n"); }
				Facts += Details.Equipment.ToString();
			}
			Out = { Details.Title, Details.Source, Details.Classification, FText::FromString(MoveTemp(Facts)), Details.Description };
			return true;
		}
		if (Id.Category == Creature && Catalogs.Creatures)
		{
			FDnd5eCreature CreatureRecord;
			if (!Catalogs.Creatures->TryGetCreature(Id, CreatureRecord)) { return false; }
			Out = { FText::FromString(CreatureRecord.Header.DisplayName), Dnd5eBrowserText::FormatSource(CreatureRecord.Header),
				{}, {}, Dnd5eBestiaryStatBlockText::Format(CreatureRecord) };
			return true;
		}
		if (Catalogs.Rules && IsSharedRule(Id.Category))
		{
			FDnd5eRuleDefinition RuleRecord;
			if (!Catalogs.Rules->TryGetDefinition(Id, RuleRecord)) { return false; }
			FString Body;
			Dnd5eBrowserText::AppendBlocks(RuleRecord.Description, Body, 0);
			if (RuleRecord.bHasSupplementaryContent)
			{
				Dnd5eBrowserText::AppendBlocks(RuleRecord.SupplementaryContent.Entries, Body, 0);
			}
			Out = { FText::FromString(RuleRecord.Header.DisplayName), Dnd5eBrowserText::FormatSource(RuleRecord.Header),
				{}, {}, Body.IsEmpty() ? FText::GetEmpty() : Dnd5eBrowserText::FinishPreview(MoveTemp(Body)) };
			return true;
		}
		return false;
	}
}
