// Developed by Neko Creative Technologies
#include "Browser/Dnd5eBrowserReferences.h"

#include "Browser/Bestiary/Dnd5eBestiaryStatBlockText.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Dnd5eItemBrowserDetails.h"
#include "Browser/Classes/Dnd5eClassBrowserDetails.h"
#include "Browser/Options/Dnd5eOptionBrowserDetails.h"
#include "Browser/Dnd5eSpellBrowserDetails.h"
#include "Catalog/Dnd5eCreatureCatalogObject.h"
#include "Catalog/Dnd5eItemCatalogObject.h"
#include "Catalog/Dnd5eItemDefinitionCatalogObject.h"
#include "Catalog/Dnd5eSpellCatalogObject.h"
#include "Catalog/Decks/Dnd5eDeckCatalogObject.h"
#include "Catalog/Vehicles/Dnd5eVehicleCatalogObject.h"
#include "Catalog/Rules/Dnd5eRuleDefinitionCatalogObject.h"
#include "Catalog/Tables/Dnd5eTableCatalogObject.h"
#include "Catalog/Classes/Dnd5eClassCatalogObject.h"
#include "Catalog/Options/Dnd5eOptionCatalogObject.h"
#include "Catalog/TrapsHazards/Dnd5eTrapHazardCatalogObject.h"
#include "Catalog/Origins/Dnd5eOriginCatalogObject.h"
#include "Catalog/Rewards/Dnd5eRewardCatalogObject.h"
#include "Dnd5eTags.h"

#include "Editor.h"
#include "Subsystems/Dnd5eEditorDatasetSubsystem.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Subsystems/Decks/Dnd5eEditorDeckDatasetSubsystem.h"
#include "Subsystems/Origins/Dnd5eEditorOriginDatasetSubsystem.h"
#include "Subsystems/Rewards/Dnd5eEditorRewardDatasetSubsystem.h"
#include "Subsystems/Tables/Dnd5eEditorTableDatasetSubsystem.h"
#include "Subsystems/TrapsHazards/Dnd5eEditorTrapHazardDatasetSubsystem.h"
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Subsystems/Vehicles/Dnd5eEditorVehicleDatasetSubsystem.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
#include "Subsystems/Dnd5eEditorItemDatasetSubsystem.h"

namespace Dnd5eBrowserReferences
{
	namespace
	{
		template<typename T>
		T* EditorSession()
		{
			return GEditor ? GEditor->GetEditorSubsystem<T>() : nullptr;
		}

		bool IsSharedRule(FGameplayTag Category)
		{
			using namespace Dnd5e::Category;
			return Category == Condition || Category == Disease || Category == Status || Category == Action ||
				Category == Skill || Category == Sense || Category == Language || Category == LanguageScript || Category == Rule;
		}

		FString SourceId(const FDnd5eRecordHeader& Header)
		{
			return Header.Provenance.IsEmpty() ? FString() : Header.Provenance[0].SourceId;
		}

		FString GetDefinitionTitle(const FDnd5eRecordHeader& Header, const TArray<FDnd5eContentBlock>& Blocks,
			const FString& Fallback, TArray<FDnd5eContentBlock>& Body)
		{
			const auto* FirstSection = Blocks.IsEmpty() ? nullptr : Blocks[0].Payload.GetPtr<FDnd5eSectionContent>();
			const FString Heading = FirstSection ? Dnd5eBrowserText::FormatInlines(FirstSection->Heading) : FString();
			FString Title = Header.DisplayName;
			if (Title.IsEmpty()) { Title = Heading.IsEmpty() ? Fallback : Heading; }

			// The first section can carry the definition's name. Keep its rules in the card body.
			if (FirstSection && !Heading.IsEmpty() && Heading.Equals(Title, ESearchCase::IgnoreCase))
			{
				Body.Append(FirstSection->Blocks);
				Body.Append(Blocks.GetData() + 1, Blocks.Num() - 1);
			}
			else { Body = Blocks; }
			return Title;
		}

		bool IsItemDefinition(FGameplayTag Category)
		{
			return Category == Dnd5e::Category::ItemType || Category == Dnd5e::Category::ItemProperty ||
				Category == Dnd5e::Category::ItemMastery;
		}

		template<typename TRecord, typename TCatalog>
		bool ReadCatalogPreview(const TCatalog& Catalog, const FDnd5eRecordId& Id, FPreview& Out)
		{
			TRecord Record;
			if (!Catalog.TryGetRecord(Id, Record)) { return false; }
			Out = {FText::FromString(Record.Header.DisplayName), Dnd5eBrowserText::FormatSource(Record.Header),
				{}, {}, Dnd5eBrowserText::FormatDescription(Record.Description), SourceId(Record.Header)};
			return true;
		}

		bool IsClassReference(FGameplayTag Category)
		{
			using namespace Dnd5e::Category;
			return Category == Class || Category == Subclass || Category == ClassFeature || Category == SubclassFeature;
		}

		bool IsOptionReference(FGameplayTag Category)
		{
			using namespace Dnd5e::Category;
			return Category == Feat || Category == OptionalFeature || Category == CharacterOption;
		}

		const TCHAR* DefaultSource(const FDnd5eReferenceContent& Reference)
		{
			if (Reference.SourceFormat != TEXT("5etools")) { return TEXT(""); }
			using namespace Dnd5e::Category;
			const auto Category = Reference.TargetSelector.Category;
			if (Category == Creature) { return TEXT("MM"); }
			if (Category == Vehicle || Category == VehicleUpgrade) { return TEXT("GoS"); }
			if (Category == Item || Category == Deck || Category == Card || Category == Disease || Category == Rule ||
				Category == Table || Category == Hazard || Category == Trap || Category == Reward) { return TEXT("DMG"); }
			if (Category == ItemMastery) { return TEXT("XPHB"); }
			if (Category == Spell || Category == Species || Category == Background || IsSharedRule(Category) || IsItemDefinition(Category) || IsOptionReference(Category)) { return TEXT("PHB"); }
			return TEXT("");
		}
	}

	FCatalogs GetEditorCatalogs()
	{
		const auto* Spells = EditorSession<UDnd5eEditorDatasetSubsystem>();
		const auto* Items = EditorSession<UDnd5eEditorItemDatasetSubsystem>();
		const auto* Bestiary = EditorSession<UDnd5eEditorBestiaryDatasetSubsystem>();
		const auto* Rules = EditorSession<UDnd5eEditorVariantRuleDatasetSubsystem>();
		const auto* Decks = EditorSession<UDnd5eEditorDeckDatasetSubsystem>();
		const auto* Vehicles = EditorSession<UDnd5eEditorVehicleDatasetSubsystem>();
		const auto* Tables = EditorSession<UDnd5eEditorTableDatasetSubsystem>();
		const auto* Classes = EditorSession<UDnd5eEditorClassDatasetSubsystem>();
		const auto* Hazards = EditorSession<UDnd5eEditorTrapHazardDatasetSubsystem>();
		const auto* Origins = EditorSession<UDnd5eEditorOriginDatasetSubsystem>();
		const auto* Rewards = EditorSession<UDnd5eEditorRewardDatasetSubsystem>();
		return {
			.Spells = Spells ? Spells->GetCatalog() : nullptr,
			.Items = Items ? Items->GetItemCatalog() : nullptr,
			.Creatures = Bestiary ? Bestiary->GetCatalog() : nullptr,
			.Rules = Rules ? Rules->GetCatalog() : nullptr,
			.ItemDefinitions = Items ? Items->GetDefinitionCatalog() : nullptr,
			.Decks = Decks ? Decks->GetCatalog() : nullptr,
			.Vehicles = Vehicles ? Vehicles->GetCatalog() : nullptr,
			.Tables = Tables ? Tables->GetCatalog() : nullptr,
			.Classes = Classes ? Classes->GetCatalog() : nullptr,
			.Options = Classes ? Classes->GetOptionCatalog() : nullptr,
			.Hazards = Hazards ? Hazards->GetCatalog() : nullptr,
			.Origins = Origins ? Origins->GetCatalog() : nullptr,
			.Rewards = Rewards ? Rewards->GetCatalog() : nullptr
		};
	}

	void WatchEditorCatalogs(const UEditorSubsystem* Excluded, const FSimpleDelegate& OnChanged, TArray<TFunction<void()>>& Removers)
	{
		const auto Subscribe = [&]<typename T>(T* Session)
		{
			if (!Session || Session == Excluded) { return; }
			const FDelegateHandle Handle = Session->OnCatalogChanged().Add(OnChanged);
			Removers.Add([Weak = TWeakObjectPtr<T>(Session), Handle]()
			{
				if (auto* Active = Weak.Get()) { Active->OnCatalogChanged().Remove(Handle); }
			});
		};
		Subscribe(EditorSession<UDnd5eEditorDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorClassDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorDeckDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorOriginDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorRewardDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorTableDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorTrapHazardDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorVariantRuleDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorVehicleDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorBestiaryDatasetSubsystem>());
		Subscribe(EditorSession<UDnd5eEditorItemDatasetSubsystem>());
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
			else if (Catalogs.ItemDefinitions && IsItemDefinition(Id.Category))
			{
				FPreview Value;
				if (ReadPreview(Catalogs, Id, Value)) { return Id; }
			}
			else if (Id.Category == ItemGroup && Catalogs.Items)
			{
				FDnd5eItemGroup Value;
				if (Catalogs.Items->TryGetGroup(Id, Value)) { return Id; }
			}
			else if (Catalogs.Decks && (Id.Category == Deck || Id.Category == Card))
			{
				FDnd5eDeckRecord Value;
				if (Catalogs.Decks->TryGetRecord(Id, Value)) { return Id; }
			}
			else if (Catalogs.Vehicles && (Id.Category == Vehicle || Id.Category == VehicleUpgrade))
			{
				FDnd5eVehicleRecord Value;
				if (Catalogs.Vehicles->TryGetRecord(Id, Value)) { return Id; }
			}
			else if (Catalogs.Tables && Id.Category == Table)
			{
				FDnd5eTableRecord Value;
				if (Catalogs.Tables->TryGetRecord(Id, Value)) { return Id; }
			}
			else if (Catalogs.Options && IsOptionReference(Id.Category))
			{
				FDnd5eCharacterOption Value;
				if (Catalogs.Options->TryGetRecord(Id, Value)) { return Id; }
			}
			else if (Catalogs.Hazards && (Id.Category == Hazard || Id.Category == Trap))
			{
				FDnd5eTrapHazardRecord Value;
				if (Catalogs.Hazards->TryGetRecord(Id, Value)) { return Id; }
			}
			else if (Catalogs.Origins && (Id.Category == Species || Id.Category == Background))
			{
				FDnd5eOriginRecord Value;
				if (Catalogs.Origins->TryGetRecord(Id, Value)) { return Id; }
			}
			else if (Catalogs.Rewards && Id.Category == Reward)
			{
				FDnd5eReward Value;
				if (Catalogs.Rewards->TryGetRecord(Id, Value)) { return Id; }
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

		if (Catalogs.Classes && (IsClassReference(Reference.TargetSelector.Category) || IsClassReference(Id.Category)))
		{
			FDnd5eReferenceContent Lookup = Reference;
			if (Lookup.SourceFormat == TEXT("5etools") && Lookup.bHasTargetSelector &&
				Lookup.TargetSelector.Category == Class && !Lookup.TargetSelector.bHasSource)
			{
				Lookup.TargetSelector.bHasSource = true;
				Lookup.TargetSelector.SourceId = TEXT("PHB");
			}
			FDnd5eClassRecord Record;
			TArray<FDnd5eRecordId> Candidates;
			const bool bApplyDefaults = Reference.SourceFormat == TEXT("5etools");
			if (Catalogs.Classes->ResolveReference(DatasetNamespace, Lookup, bApplyDefaults, Record, Candidates) ==
				EDnd5eClassMatchStatus::Matched) { return Record.Header.RecordId; }
			return {};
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
		else if (Catalogs.ItemDefinitions && IsItemDefinition(Target.Category))
		{
			TArray<FDnd5eDiagnostic> Diagnostics;
			if (Target.Category == ItemMastery)
			{
				if (Catalogs.ItemDefinitions->MatchMasterySelector(DatasetNamespace, Target, Candidates, Diagnostics) !=
					EDnd5eItemDefinitionMatchStatus::Matched) { return {}; }
			}
			else
			{
				FDnd5eItemDefinitionSelector Selector;
				Selector.Category = Target.Category;
				Selector.Abbreviation = Target.Name;
				Selector.bHasSource = true;
				Selector.SourceId = Target.SourceId;
				if (Catalogs.ItemDefinitions->MatchDefinitionSelector(DatasetNamespace, Selector, Candidates, Diagnostics) !=
					EDnd5eItemDefinitionMatchStatus::Matched) { return {}; }
			}
		}
		else if (Catalogs.Decks && (Target.Category == Deck || Target.Category == Card))
		{
			if (Catalogs.Decks->MatchSelector(DatasetNamespace, Target, Candidates) != EDnd5eOptionMatchStatus::Matched) { return {}; }
		}
		else if (Catalogs.Vehicles && (Target.Category == Vehicle || Target.Category == VehicleUpgrade))
		{
			if (Catalogs.Vehicles->MatchSelector(DatasetNamespace, Target, Candidates) != EDnd5eOptionMatchStatus::Matched) { return {}; }
		}
		else if (Catalogs.Tables && Target.Category == Table)
		{
			if (Catalogs.Tables->MatchSelector(DatasetNamespace, Target, Candidates) != EDnd5eOptionMatchStatus::Matched) { return {}; }
		}
		else if (Catalogs.Options && IsOptionReference(Target.Category))
		{
			if (Catalogs.Options->MatchSelector(DatasetNamespace, Target, Candidates) != EDnd5eOptionMatchStatus::Matched) { return {}; }
		}
		else if (Catalogs.Hazards && (Target.Category == Hazard || Target.Category == Trap))
		{
			if (Catalogs.Hazards->MatchSelector(DatasetNamespace, Target, Candidates) != EDnd5eOptionMatchStatus::Matched) { return {}; }
		}
		else if (Catalogs.Origins && (Target.Category == Species || Target.Category == Background))
		{
			if (Catalogs.Origins->MatchSelector(DatasetNamespace, Target, Candidates) != EDnd5eOptionMatchStatus::Matched) { return {}; }
		}
		else if (Catalogs.Rewards && Target.Category == Reward)
		{
			if (Catalogs.Rewards->MatchSelector(DatasetNamespace, Target, Candidates) != EDnd5eOptionMatchStatus::Matched) { return {}; }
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
			auto Details = Dnd5eSpellBrowserDetails::Build(Record);
			Out = { Details.Title, Details.Source, Details.Classification, Details.Mechanics, Details.Description, Details.SourceId, MoveTemp(Details.DescriptionBlocks) };
			return true;
		}
		if ((Id.Category == Item || Id.Category == ItemGroup) && Catalogs.Items)
		{
			FDnd5eItem Record;
			if (Id.Category == ItemGroup)
			{
				FDnd5eItemGroup Group;
				if (!Catalogs.Items->TryGetGroup(Id, Group)) { return false; }
				Record = MoveTemp(Group.Details);
			}
			else if (!Catalogs.Items->TryGetItem(Id, Record)) { return false; }
			auto Details = Dnd5eItemBrowserDetails::Build(Record, Catalogs.ItemDefinitions);
			FString Facts = Details.Facts.ToString();
			if (!Details.Equipment.IsEmpty())
			{
				if (!Facts.IsEmpty()) { Facts += TEXT("\n"); }
				Facts += Details.Equipment.ToString();
			}
			Out = { Details.Title, Details.Source, Details.Classification, FText::FromString(MoveTemp(Facts)), Details.Description, SourceId(Record.Header), MoveTemp(Details.DescriptionBlocks) };
			return true;
		}
		if (Catalogs.Decks && (Id.Category == Deck || Id.Category == Card))
		{
			return ReadCatalogPreview<FDnd5eDeckRecord>(*Catalogs.Decks, Id, Out);
		}
		if (Catalogs.Vehicles && (Id.Category == Vehicle || Id.Category == VehicleUpgrade))
		{
			return ReadCatalogPreview<FDnd5eVehicleRecord>(*Catalogs.Vehicles, Id, Out);
		}
		if (Catalogs.Tables && Id.Category == Table)
		{
			FDnd5eTableRecord Record;
			if (!Catalogs.Tables->TryGetRecord(Id, Record)) { return false; }
			TArray<FDnd5eContentBlock> Blocks;
			for (auto& TableMember : Record.Tables) { Blocks.Add(MoveTemp(TableMember.Content)); }
			Out = {FText::FromString(Record.Header.DisplayName), Dnd5eBrowserText::FormatSource(Record.Header), {}, {},
				Dnd5eBrowserText::FormatDescription(Blocks), SourceId(Record.Header), MoveTemp(Blocks)};
			return true;
		}
		if (Catalogs.Classes && IsClassReference(Id.Category))
		{
			FDnd5eClassRecord Record;
			if (!Catalogs.Classes->TryGetRecord(Id, Record)) { return false; }
			TArray<FDnd5eContentBlock> Blocks = MoveTemp(Record.Description);
			if (Record.bHasSupplementaryContent) { Blocks.Append(Record.SupplementaryContent.Entries); }
			Out = {FText::FromString(Record.Header.DisplayName), Dnd5eBrowserText::FormatSource(Record.Header),
				{}, Dnd5eClassBrowserDetails::Overview(Record), Blocks.IsEmpty() ? FText{} : Dnd5eBrowserText::FormatDescription(Blocks),
				SourceId(Record.Header), MoveTemp(Blocks)};
			return true;
		}
		if (Catalogs.Options && IsOptionReference(Id.Category))
		{
			FDnd5eCharacterOption Record;
			if (!Catalogs.Options->TryGetRecord(Id, Record)) { return false; }
			TArray<FDnd5eContentBlock> Blocks = MoveTemp(Record.Description);
			if (Record.bHasSupplementaryContent) { Blocks.Append(Record.SupplementaryContent.Entries); }
			Out = {FText::FromString(Record.Header.DisplayName), Dnd5eBrowserText::FormatSource(Record.Header),
				FText::FromString(Dnd5eOptionBrowserDetails::KindLabel(Record)), Dnd5eOptionBrowserDetails::Prerequisites(Record),
				Blocks.IsEmpty() ? FText{} : Dnd5eBrowserText::FormatDescription(Blocks), SourceId(Record.Header), MoveTemp(Blocks)};
			return true;
		}
		if (Catalogs.Hazards && (Id.Category == Hazard || Id.Category == Trap))
		{
			return ReadCatalogPreview<FDnd5eTrapHazardRecord>(*Catalogs.Hazards, Id, Out);
		}
		if (Catalogs.Origins && (Id.Category == Species || Id.Category == Background))
		{
			FDnd5eOriginRecord Record;
			if (!Catalogs.Origins->TryGetRecord(Id, Record)) { return false; }
			TArray<FDnd5eContentBlock> Blocks = MoveTemp(Record.Description);
			if (Record.bHasSupplementaryContent) { Blocks.Append(Record.SupplementaryContent.Entries); }
			const TCHAR* Kind = Id.Category == Background ? TEXT("Background") :
				Record.bIsSubspecies ? TEXT("Subspecies") : TEXT("Species");
			Out = {FText::FromString(Record.Header.DisplayName), Dnd5eBrowserText::FormatSource(Record.Header),
				FText::FromString(Kind), Dnd5eOptionBrowserDetails::Prerequisites(Record.Prerequisites),
				Blocks.IsEmpty() ? FText{} : Dnd5eBrowserText::FormatDescription(Blocks), SourceId(Record.Header), MoveTemp(Blocks)};
			return true;
		}
		if (Catalogs.Rewards && Id.Category == Reward)
		{
			return ReadCatalogPreview<FDnd5eReward>(*Catalogs.Rewards, Id, Out);
		}
		if (Id.Category == Creature && Catalogs.Creatures)
		{
			FDnd5eCreature CreatureRecord;
			if (!Catalogs.Creatures->TryGetCreature(Id, CreatureRecord)) { return false; }
			Out = { FText::FromString(CreatureRecord.Header.DisplayName), Dnd5eBrowserText::FormatSource(CreatureRecord.Header),
				{}, {}, Dnd5eBestiaryStatBlockText::Format(CreatureRecord), SourceId(CreatureRecord.Header) };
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
				{}, {}, Body.IsEmpty() ? FText::GetEmpty() : Dnd5eBrowserText::FinishPreview(MoveTemp(Body)), SourceId(RuleRecord.Header) };
			return true;
		}
		if (Catalogs.ItemDefinitions && IsItemDefinition(Id.Category))
		{
			const auto SetDefinition = [&Out](const auto& Definition, const FString& Fallback)
			{
				TArray<FDnd5eContentBlock> Body;
				const FString Title = GetDefinitionTitle(Definition.Header, Definition.Description, Fallback, Body);
				if constexpr (requires { Definition.Supplements; })
				{
					for (const auto& Supplement : Definition.Supplements) { Body.Append(Supplement.Description); }
				}
				Out = {FText::FromString(Title), Dnd5eBrowserText::FormatSource(Definition.Header), {}, {},
					Dnd5eBrowserText::FormatDescription(Body), SourceId(Definition.Header), MoveTemp(Body)};
				return true;
			};
			FDnd5eItemTypeDefinition Type;
			FDnd5eItemPropertyDefinition Property;
			FDnd5eItemMasteryDefinition Mastery;
			if (Id.Category == ItemType && Catalogs.ItemDefinitions->TryGetType(Id, Type)) { return SetDefinition(Type, Type.Abbreviation); }
			if (Id.Category == ItemProperty && Catalogs.ItemDefinitions->TryGetProperty(Id, Property)) { return SetDefinition(Property, Property.Abbreviation); }
			if (Id.Category == ItemMastery && Catalogs.ItemDefinitions->TryGetMastery(Id, Mastery)) { return SetDefinition(Mastery, Id.SourceKey); }
		}
		return false;
	}
}
