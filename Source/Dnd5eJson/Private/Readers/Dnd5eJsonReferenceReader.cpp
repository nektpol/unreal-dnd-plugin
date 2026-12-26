
// Developed by Neko Creative Technologies

#include "Readers/Dnd5eJsonReaderInternal.h"
#include "Dnd5eTags.h"
#include "Items/Dnd5eItemIdentity.h"
#include "Rules/Dnd5eRuleDefinition.h"
#include "Classes/Dnd5eClassTypes.h"
#include "Options/Dnd5eCharacterOption.h"
#include "Rewards/Dnd5eReward.h"
#include "Bastions/Dnd5eFacility.h"
#include "Objects/Dnd5eObjectRecord.h"
#include "TrapsHazards/Dnd5eTrapHazardRecord.h"
#include "Vehicles/Dnd5eVehicleRecord.h"
#include "Deities/Dnd5eDeityRecord.h"
#include "Tables/Dnd5eTableRecord.h"
#include "Homecrafts/Dnd5eHomecraftRecord.h"
#include "Recipes/Dnd5eRecipeRecord.h"
#include "CultsBoons/Dnd5eCultBoonRecord.h"
#include "Decks/Dnd5eDeckRecord.h"
#include "Psionics/Dnd5ePsionic.h"
#include "Origins/Dnd5eOriginRecord.h"
#include "Items/Dnd5eItemDefinitionIdentity.h"

namespace Dnd5eJsonReader
{
	namespace
	{
		FGameplayTag ReferenceCategory(const FString& Tag)
		{
			if (Tag.Equals(TEXT("spell"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("spellFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Spell; }
			if (Tag.Equals(TEXT("item"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("itemFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Item; }
			if (Tag.Equals(TEXT("creature"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("creatureFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Creature; }
			if (Tag.Equals(TEXT("condition"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Condition; }
			if (Tag.Equals(TEXT("status"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Status; }
			if (Tag.Equals(TEXT("action"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Action; }
			if (Tag.Equals(TEXT("skill"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Skill; }
			if (Tag.Equals(TEXT("sense"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Sense; }
			if (Tag.Equals(TEXT("cult"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Cult; }
			if (Tag.Equals(TEXT("boon"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Boon; }
			if (Tag.Equals(TEXT("deity"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Deity; }
			if (Tag.Equals(TEXT("language"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Language; }
			if (Tag.Equals(TEXT("object"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Object; }
			if (Tag.Equals(TEXT("deck"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Deck; }
			if (Tag.Equals(TEXT("card"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Card; }
			if (Tag.Equals(TEXT("crochet"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("crochetFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Homecraft; }
			if (Tag.Equals(TEXT("recipe"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("recipeFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Recipe; }
			if (Tag.Equals(TEXT("reward"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Reward; }
			if (Tag.Equals(TEXT("psionic"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Psionic; }
			if (Tag.Equals(TEXT("facility"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Facility; }
			if (Tag.Equals(TEXT("hazard"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Hazard; }
			if (Tag.Equals(TEXT("trap"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Trap; }
			if (Tag.Equals(TEXT("vehicle"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Vehicle; }
			if (Tag.Equals(TEXT("vehupgrade"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::VehicleUpgrade; }
			if (Tag.Equals(TEXT("disease"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Disease; }
			if (Tag.Equals(TEXT("table"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Table; }
			if (Tag.Equals(TEXT("variantrule"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Rule; }
			if (Tag.Equals(TEXT("race"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("raceFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Species; }
			if (Tag.Equals(TEXT("optfeature"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("optionalfeature"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::OptionalFeature; }
			if (Tag.Equals(TEXT("charoption"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::CharacterOption; }
			if (Tag.Equals(TEXT("feat"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Feat; }
			if (Tag.Equals(TEXT("background"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("backgroundFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Background; }
			if (Tag.Equals(TEXT("class"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("classFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Class; }
			if (Tag.Equals(TEXT("subclassFeature"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::SubclassFeature; }
			if (Tag.Equals(TEXT("classFeature"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::ClassFeature; }
			if (Tag.Equals(TEXT("subclass"), ESearchCase::CaseSensitive) || Tag.Equals(TEXT("subclassFluff"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::Subclass; }
			if (Tag.Equals(TEXT("itemMastery"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::ItemMastery; }
			if (Tag.Equals(TEXT("itemProperty"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::ItemProperty; }
			if (Tag.Equals(TEXT("itemEntry"), ESearchCase::CaseSensitive)) { return Dnd5e::Category::ItemEntry; }
			return {};
		}
	}

	bool IsRecordReferenceTag(const FString& Tag) { return ReferenceCategory(Tag).IsValid(); }

	bool TryReadRecordSelector(const FString& Tag, const TArray<FString>& Parts, FDnd5eRecordSelector& Selector, FString& Display)
	{
		Selector = {}; Display.Reset();
		FDnd5eRecordSelector Candidate; Candidate.Category = ReferenceCategory(Tag);
		const bool Feature = Candidate.Category == Dnd5e::Category::ClassFeature;
		const bool SubclassFeature = Candidate.Category == Dnd5e::Category::SubclassFeature;
		const bool Subclass = Candidate.Category == Dnd5e::Category::Subclass;
		const bool Class = Candidate.Category == Dnd5e::Category::Class;
		const bool Card = Candidate.Category == Dnd5e::Category::Card;
		const bool Deity = Candidate.Category == Dnd5e::Category::Deity;
		const bool Creature = Candidate.Category == Dnd5e::Category::Creature;
		// Some item cells end their display override with an empty fourth field.
		const bool EmptyItemSuffix = Tag.Equals(TEXT("item"), ESearchCase::CaseSensitive) &&
			Parts.Num() == 4 && !Parts[2].IsEmpty() && Parts[3].IsEmpty();
		const bool SameSourceRuleSuffix = Tag == TEXT("variantrule") && Parts.Num() == 4 &&
			!Parts[1].IsEmpty() && Parts[3].Equals(Parts[1], ESearchCase::IgnoreCase);
		if (!Candidate.Category.IsValid() || Parts.IsEmpty() || Parts.Num() > (SubclassFeature ? 8 : Feature ? 6 : Class ? 6 : Subclass ? 5 : (Card || Deity || Creature || EmptyItemSuffix || SameSourceRuleSuffix) ? 4 : 3) || (Feature && Parts.Num() < 4) || (SubclassFeature && Parts.Num() < 6) || (Subclass && Parts.Num() < 2)) { return false; }
		Candidate.Name = Parts[0].TrimStartAndEnd();
		if (!IsValidIdentityText(Candidate.Name) || Candidate.Name.Contains(TEXT("{")) || Candidate.Name.Contains(TEXT("}"))) { return false; }
		if (Subclass || (Class && Parts.Num()>3 && !Parts[3].IsEmpty()))
		{
			FDnd5eSubclassSelector Qualifier; Candidate.Category=Dnd5e::Category::Subclass;
			Qualifier.ClassName=(Subclass?Parts[1]:Parts[0]).TrimStartAndEnd();
			Qualifier.ClassSourceId=(Subclass?(Parts.Num()>2?Parts[2]:FString{}):Parts.Num()>1?Parts[1]:FString{}).TrimStartAndEnd();
			Qualifier.bHasClassSource=!Qualifier.ClassSourceId.IsEmpty();
			if (Class) { Candidate.Name=Parts[3].TrimStartAndEnd(); }
			Candidate.SourceId=(Subclass?(Parts.Num()>3?Parts[3]:FString{}):Parts.Num()>4?Parts[4]:FString{}).TrimStartAndEnd();
			if (!IsValidIdentityText(Candidate.Name) || !IsValidIdentityText(Qualifier.ClassName) || (Qualifier.bHasClassSource&&!IsValidIdentityText(Qualifier.ClassSourceId))) { return false; }
			for (const FString* Text : {&Candidate.Name,&Qualifier.ClassName,&Qualifier.ClassSourceId}) { if (Text->Contains(TEXT("{")) || Text->Contains(TEXT("}"))) { return false; } }
			Candidate.Qualifier=FInstancedStruct::Make<FDnd5eSubclassSelector>(Qualifier);
			Display=Subclass?(Parts.Num()>4&&!Parts[4].IsEmpty()?Parts[4]:Candidate.Name):(Parts.Num()>2&&!Parts[2].IsEmpty()?Parts[2]:Candidate.Name);
		}
		else if (SubclassFeature)
		{
			FDnd5eSubclassFeatureSelector Qualifier;
			Qualifier.ClassFeature.ClassName = Parts[1].TrimStartAndEnd();
			Qualifier.ClassFeature.ClassSourceId = Parts[2].TrimStartAndEnd();
			Qualifier.ClassFeature.bHasClassSource = !Qualifier.ClassFeature.ClassSourceId.IsEmpty();
			Qualifier.SubclassShortName = Parts[3].TrimStartAndEnd();
			Qualifier.SubclassSourceId = Parts[4].TrimStartAndEnd();
			Qualifier.bHasSubclassSource = !Qualifier.SubclassSourceId.IsEmpty();
			if (!IsValidIdentityText(Qualifier.ClassFeature.ClassName) || !IsValidIdentityText(Qualifier.SubclassShortName) ||
				(Qualifier.ClassFeature.bHasClassSource && !IsValidIdentityText(Qualifier.ClassFeature.ClassSourceId)) ||
				(Qualifier.bHasSubclassSource && !IsValidIdentityText(Qualifier.SubclassSourceId)) ||
				!TryParseBoundedIntegerToken(Parts[5].TrimStartAndEnd(), 1, 20, Qualifier.ClassFeature.Level)) { return false; }
			for (int32 Index = 1; Index < 5; ++Index) { if (Parts[Index].Contains(TEXT("{")) || Parts[Index].Contains(TEXT("}"))) { return false; } }
			Candidate.SourceId = Parts.Num() > 6 ? Parts[6].TrimStartAndEnd() : FString{};
			Candidate.Qualifier = FInstancedStruct::Make<FDnd5eSubclassFeatureSelector>(MoveTemp(Qualifier));
			Display = Parts.Num() > 7 && !Parts[7].IsEmpty() ? Parts[7] : Candidate.Name;
		}
		else if (Feature)
		{
			FDnd5eClassFeatureSelector Qualifier;
			Qualifier.ClassName = Parts[1].TrimStartAndEnd(); Qualifier.ClassSourceId = Parts[2].TrimStartAndEnd();
			Qualifier.bHasClassSource = !Qualifier.ClassSourceId.IsEmpty();
			if (!IsValidIdentityText(Qualifier.ClassName) || Qualifier.ClassName.Contains(TEXT("{")) || Qualifier.ClassName.Contains(TEXT("}")) ||
				(Qualifier.bHasClassSource && (!IsValidIdentityText(Qualifier.ClassSourceId) || Qualifier.ClassSourceId.Contains(TEXT("{")) || Qualifier.ClassSourceId.Contains(TEXT("}")))) ||
				!TryParseBoundedIntegerToken(Parts[3].TrimStartAndEnd(), 1, 20, Qualifier.Level)) { return false; }
			Candidate.SourceId = Parts.Num() > 4 ? Parts[4].TrimStartAndEnd() : FString{};
			Candidate.Qualifier = FInstancedStruct::Make<FDnd5eClassFeatureSelector>(MoveTemp(Qualifier));
			Display = Parts.Num() > 5 && !Parts[5].IsEmpty() ? Parts[5] : Candidate.Name;
		}
		else if (Card)
		{
			if (Parts.Num() < 2) { return false; }
			FDnd5eCardSelector Qualifier;
			Qualifier.SetName = Parts[1].TrimStartAndEnd();
			if (!IsValidIdentityText(Qualifier.SetName) || Qualifier.SetName.Contains(TEXT("{")) || Qualifier.SetName.Contains(TEXT("}"))) { return false; }
			Candidate.Qualifier = FInstancedStruct::Make<FDnd5eCardSelector>(MoveTemp(Qualifier));
			Candidate.SourceId = Parts.Num() > 2 ? Parts[2].TrimStartAndEnd() : FString{};
			Display = Parts.Num() > 3 && !Parts[3].IsEmpty() ? Parts[3] : Candidate.Name;
		}
		else if (Deity)
		{
			if (Parts.Num() > 1 && !Parts[1].IsEmpty())
			{
				FDnd5eDeitySelector Qualifier;
				Qualifier.Pantheon = Parts[1].TrimStartAndEnd();
				if (!IsValidIdentityText(Qualifier.Pantheon) || Qualifier.Pantheon.Contains(TEXT("{")) || Qualifier.Pantheon.Contains(TEXT("}"))) { return false; }
				Candidate.Qualifier = FInstancedStruct::Make<FDnd5eDeitySelector>(MoveTemp(Qualifier));
			}
			Candidate.SourceId = Parts.Num() > 2 ? Parts[2].TrimStartAndEnd() : FString();
			Display = Parts.Num() > 3 && !Parts[3].IsEmpty() ? Parts[3] : Candidate.Name;
		}
		else
		{
			Candidate.SourceId = Parts.Num() > 1 ? Parts[1].TrimStartAndEnd() : FString{};
			Display = Parts.Num() > 2 && !Parts[2].IsEmpty() ? Parts[2] : Candidate.Name;
		}
		const int32 FragmentIndex = Class ? 5 : Creature ? 3 : INDEX_NONE;
		if (Parts.IsValidIndex(FragmentIndex) && !Parts[FragmentIndex].IsEmpty() &&
			(!IsValidIdentityText(Parts[FragmentIndex]) || Parts[FragmentIndex].Len() > 8192)) { return false; }
		Candidate.bHasSource = !Candidate.SourceId.IsEmpty();
		if (Candidate.bHasSource && (!IsValidIdentityText(Candidate.SourceId) || Candidate.SourceId.Contains(TEXT("{")) || Candidate.SourceId.Contains(TEXT("}")))) { return false; }
		Selector = MoveTemp(Candidate); return true;
	}

	FDnd5eRecordId MakeCreatureRecordId(const FString& Name, const FString& SourceId, const FString& DatasetNamespace)
	{
		FDnd5eRecordId Id;
		Id.DatasetNamespace = DatasetNamespace;
		Id.Category = Dnd5e::Category::Creature;
		Id.SourceKey = TEXT("5etools:creature:v1:") + EscapeIdentityComponent(Name) +
			TEXT("|") + EscapeIdentityComponent(SourceId);
		return Id;
	}

	bool TryMakeReferenceTargetId(const FString& DatasetNamespace, const FDnd5eRecordSelector& Selector, FDnd5eRecordId& Out)
	{
		const auto Category = Selector.Category;
		if (Dnd5e::Classes::IsCategory(Category)) { return Dnd5e::Classes::TryMakeId(DatasetNamespace, Selector, Out); }
		if (!Selector.bHasSource) { return false; }
		if (Category == Dnd5e::Category::Spell)
		{
			Out = MakeSpellRecordId(Selector.Name, Selector.SourceId, DatasetNamespace);
			return true;
		}
		if (Category == Dnd5e::Category::Creature)
		{
			Out = MakeCreatureRecordId(Selector.Name, Selector.SourceId, DatasetNamespace);
			return true;
		}
		if (Category == Dnd5e::Category::Item) { return Dnd5e::Items::TryMakeId(DatasetNamespace, Selector.Name, Selector.SourceId, Out); }
		if (Category == Dnd5e::Category::ItemEntry) { return Dnd5e::Items::TryMakeEntryTemplateId(DatasetNamespace, Selector.Name, Selector.SourceId, Out); }
		if (Category == Dnd5e::Category::ItemMastery || Category == Dnd5e::Category::ItemProperty || Category == Dnd5e::Category::ItemType)
		{
			return Dnd5e::ItemDefinitions::TryMakeId(DatasetNamespace, Category, Selector.Name, Selector.SourceId, Out);
		}
		if (Dnd5e::Rules::IsDefinitionCategory(Category))
		{
			return Dnd5e::Rules::TryMakeId(DatasetNamespace, Category, Selector.Name, Selector.SourceId, Out);
		}
		return Dnd5e::Tables::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Homecrafts::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Recipes::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::CultsBoons::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Deities::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Decks::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Vehicles::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::TrapsHazards::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Objects::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Bastions::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Psionics::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Rewards::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Options::TryMakeId(DatasetNamespace, Selector, Out) ||
			Dnd5e::Origins::TryMakeId(DatasetNamespace, Selector, Out);
	}

	bool ReadRecordReference(const FString& Tag, const TArray<FString>& Parts, const FString& Token, const FString& Pointer,
		TArray<FDnd5eInlineContent>& Inlines, FReadState& State, int32 Depth)
	{
		FDnd5eReferenceContent Reference; FString Display;
		if (!TryReadRecordSelector(Tag, Parts, Reference.TargetSelector, Display)) { UnsupportedInline(Token, Pointer, Inlines, State); return true; }
		if (Tag==TEXT("class")&&Parts.Num()>5) { Reference.TargetFragment=Parts[5]; }
		if (Tag==TEXT("creature")&&Parts.Num()>3) { Reference.TargetFragment=Parts[3]; }
		Reference.bHasTargetSelector = true; Reference.SourceFormat = TEXT("5etools"); Reference.SourceReference = Token;
		if (!ReadInlines(Display, Pointer, Reference.Display, State, Depth + 1)) { return false; }
		Reference.bHasTargetRecordId = TryMakeReferenceTargetId(State.Context.DatasetNamespace, Reference.TargetSelector, Reference.TargetRecordId);
		if (!Reference.bHasTargetRecordId)
		{
			AddDiagnostic(State, EDnd5eDiagnosticSeverity::Warning, Codes::UnresolvedReference, Pointer, TEXT("Typed selector retained without an effective target ID; source/default or domain lookup remains unresolved."));
		}
		FDnd5eInlineContent Inline; Inline.Kind = Dnd5e::Content::Inline::Reference;
		Inline.Payload = FInstancedStruct::Make<FDnd5eReferenceContent>(MoveTemp(Reference)); Inline.Metadata = MakeContentMetadata(Pointer, State);
		Inlines.Add(MoveTemp(Inline)); return true;
	}
}
