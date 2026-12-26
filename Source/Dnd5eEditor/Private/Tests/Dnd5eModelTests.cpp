// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS

#include "Dnd5eTestSupport.h"
#include "Volume/Dnd5eVolumeRecord.h"
#include "Readers/Volume/Dnd5eJsonVolumeReader.h"
#include "Life/Dnd5eLifeRecord.h"
#include "Encounter/Dnd5eEncounterRecord.h"
#include "Readers/Life/Dnd5eJsonLifeReader.h"
#include "Readers/Encounter/Dnd5eJsonEncounterReader.h"
#include "Loot/Dnd5eLootRecord.h"
#include "Readers/Loot/Dnd5eJsonLootReader.h"
#include "Readers/Tables/Dnd5eJsonTableReader.h"
#include "Readers/Homecrafts/Dnd5eJsonHomecraftReader.h"
#include "Readers/Recipes/Dnd5eJsonRecipeReader.h"
#include "Rules/Dnd5eVariantRuleDetails.h"
#include "Grants/Dnd5eGrantTypes.h"
#include "Options/Dnd5eOptionLibrary.h"
#include "Bastions/Dnd5eFacility.h"
#include "Objects/Dnd5eObjectRecord.h"
#include "TrapsHazards/Dnd5eTrapHazardRecord.h"
#include "Vehicles/Dnd5eVehicleRecord.h"
#include "Deities/Dnd5eDeityRecord.h"
#include "CultsBoons/Dnd5eCultBoonRecord.h"
#include "Decks/Dnd5eDeckRecord.h"
#include "Grants/Dnd5eEquipmentGrant.h"
#include "Grants/Dnd5eSpellGrant.h"
#include "Catalog/Dnd5eItemDefinitionCatalog.h"
#include "Readers/Spells/Dnd5eJsonSpellReferenceNormalizer.h"
#include "UObject/Package.h"

using namespace Dnd5eTests;

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eModelContractTest, "Dnd5e.Model.Contract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FDnd5eModelContractTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const FModelContract& Case : ModelContracts()) { Names.Add(Case.Name); Commands.Add(Case.Name); }
}

bool FDnd5eModelContractTest::RunTest(const FString& Parameters)
{
	const FModelContract* Case = FindContract(Parameters);
	if (!TestNotNull(TEXT("The requested public model is in the contract"), Case)) { return false; }
	UScriptStruct* Type = Case->Type();
	if (!TestNotNull(TEXT("The public struct is reflected and linked across modules"), Type)) { return false; }
	TestTrue(TEXT("The value is available as a Blueprint type"), Type->GetBoolMetaData(TEXT("BlueprintType")));
	TestEqual(TEXT("The struct belongs to its declared runtime module"), Type->GetOutermost()->GetName(), FString(Case->Module));
	int32 ReflectedCount = 0;
	for (TFieldIterator<FProperty> It(Type); It; ++It) { ++ReflectedCount; }
	TestEqual(TEXT("No public field was silently omitted or added"), ReflectedCount, Case->Fields.Num());
	for (const FFieldContract& Field : Case->Fields)
	{
		const FProperty* Property = Type->FindPropertyByName(Field.Name);
		if (!TestNotNull(*FString::Printf(TEXT("%s is reflected"), Field.Name), Property)) { continue; }
		FString ExtendedType;
		const FString CppType = Property->GetCPPType(&ExtendedType) + ExtendedType;
		TestEqual(*FString::Printf(TEXT("%s keeps its public type and array element type"), Field.Name),
			CppType, FString(Field.CppType));
		TestTrue(*FString::Printf(TEXT("%s is editable"), Field.Name), Property->HasAnyPropertyFlags(CPF_Edit) == !Field.bReadOnly);
		TestTrue(*FString::Printf(TEXT("%s is Blueprint-visible"), Field.Name), Property->HasAnyPropertyFlags(CPF_BlueprintVisible));
		TestTrue(*FString::Printf(TEXT("%s keeps its Blueprint access contract"), Field.Name), Property->HasAnyPropertyFlags(CPF_BlueprintReadOnly) == Field.bReadOnly);
	}
	FInstancedStruct Defaults(Type);
	CheckDefaults(*this, Type, Defaults.GetMemory(), Case->Name);
	return !HasAnyErrors();
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eModelRoundTripTest, "Dnd5e.Model.CopyAndSerialization",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FDnd5eModelRoundTripTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const FModelContract& Case : ModelContracts()) { Names.Add(Case.Name); Commands.Add(Case.Name); }
}

bool FDnd5eModelRoundTripTest::RunTest(const FString& Parameters)
{
	const FModelContract* Case = FindContract(Parameters);
	if (!TestNotNull(TEXT("The requested model exists"), Case)) { return false; }
	UScriptStruct* Type = Case->Type();
	FInstancedStruct Original = MakeStorageProbe(Type);
	const FInstancedStruct Snapshot = Original;
	FInstancedStruct Copy = Original;
	TestTrue(TEXT("Ordinary value copy initially preserves every reflected field"),
		Equal(Type, Original.GetMemory(), Copy.GetMemory()));
	TestTrue(TEXT("The copy has an editable leaf"), MutateOneLeaf(Type, Copy.GetMutableMemory()));
	TestFalse(TEXT("The edit really changed the copy"), Equal(Type, Original.GetMemory(), Copy.GetMemory()));
	TestTrue(TEXT("Editing a stored leaf in the copy preserves the original"),
		Equal(Type, Original.GetMemory(), Snapshot.GetMemory()));
	FInstancedStruct Restored(Type);
	RoundTrip(*this, Type, Original.GetMemory(), Restored.GetMutableMemory());
	TestTrue(TEXT("Serialization is read-only for the original"),
		Equal(Type, Original.GetMemory(), Snapshot.GetMemory()));
	return !HasAnyErrors();
}

namespace
{
	struct FEnumContract
	{
		const TCHAR* Name;
		UEnum* (*Type)();
		TArray<FString> Members;
	};
	const TArray<FEnumContract>& EnumContracts()
	{
		static const TArray<FEnumContract> Cases =
		{
			{ TEXT("EDnd5eOptionRequirementKind"), &StaticEnum<EDnd5eOptionRequirementKind>, { TEXT("Level"), TEXT("Ability"), TEXT("Feat"), TEXT("OptionalFeature"), TEXT("Species"), TEXT("Background"), TEXT("Spell"), TEXT("Proficiency"), TEXT("Campaign"), TEXT("Feature"), TEXT("Item"), TEXT("Pact"), TEXT("FeatCategory"), TEXT("ExclusiveFeatCategory"), TEXT("Spellcasting"), TEXT("Spellcasting2020"), TEXT("SpellcastingFeature"), TEXT("Other"), TEXT("OtherSummary"), TEXT("Membership"), TEXT("SpellcastingFocus"), TEXT("Expertise") } },
			{ TEXT("EDnd5eFacilityKind"), &StaticEnum<EDnd5eFacilityKind>, { TEXT("Unspecified"), TEXT("Basic"), TEXT("Special") } },
			{ TEXT("EDnd5eCreatureDefenseEntryKind"), &StaticEnum<EDnd5eCreatureDefenseEntryKind>, { TEXT("Type"), TEXT("Group"), TEXT("Special") } },
			{ TEXT("EDnd5eObjectKind"), &StaticEnum<EDnd5eObjectKind>, { TEXT("Unspecified"), TEXT("Generic"), TEXT("SiegeWeapon"), TEXT("Other") } },
			{ TEXT("EDnd5eTrapHazardKind"), &StaticEnum<EDnd5eTrapHazardKind>, { TEXT("Unspecified"), TEXT("MechanicalTrap"), TEXT("MagicalTrap"), TEXT("SimpleTrap"), TEXT("ComplexTrap"), TEXT("HauntedTrap"), TEXT("Trap"), TEXT("Hazard"), TEXT("Weather"), TEXT("EnvironmentalHazard"), TEXT("WildernessHazard"), TEXT("Generic"), TEXT("EldritchStorm") } },
			{ TEXT("EDnd5eCreatureMovementMode"), &StaticEnum<EDnd5eCreatureMovementMode>, { TEXT("Walk"), TEXT("Burrow"), TEXT("Climb"), TEXT("Fly"), TEXT("Swim") } },
			{ TEXT("EDnd5eVehicleComponentKind"), &StaticEnum<EDnd5eVehicleComponentKind>, { TEXT("Unspecified"), TEXT("Control"), TEXT("Movement"), TEXT("Weapon"), TEXT("Station") } },
			{ TEXT("EDnd5eVehicleUpgradeType"), &StaticEnum<EDnd5eVehicleUpgradeType>, { TEXT("Unspecified"), TEXT("ShipHull"), TEXT("ShipMovement"), TEXT("ShipWeapon"), TEXT("ShipFigurehead"), TEXT("ShipMiscellaneous"), TEXT("WarMachineWeapon"), TEXT("WarMachineArmor"), TEXT("WarMachineGadget") } },
			{ TEXT("EDnd5eVehicleTerrain"), &StaticEnum<EDnd5eVehicleTerrain>, { TEXT("Unspecified"), TEXT("Land"), TEXT("Sea"), TEXT("Air"), TEXT("Space") } },
			{ TEXT("EDnd5eVehicleKind"), &StaticEnum<EDnd5eVehicleKind>, { TEXT("Unspecified"), TEXT("Ship"), TEXT("Spelljammer"), TEXT("InfernalWarMachine"), TEXT("ElementalAirship"), TEXT("Creature"), TEXT("Object"), TEXT("Upgrade") } },
			{ TEXT("EDnd5eVariantRuleType"), &StaticEnum<EDnd5eVariantRuleType>, { TEXT("Unspecified"), TEXT("Core"), TEXT("Optional"), TEXT("Prerelease"), TEXT("Variant"), TEXT("VariantOptional"), TEXT("VariantVariant"), TEXT("Unknown") } },
			{ TEXT("EDnd5eVariantRuleLayout"), &StaticEnum<EDnd5eVariantRuleLayout>, { TEXT("Unspecified"), TEXT("Entries"), TEXT("Section") } },
			{ TEXT("EDnd5eLootKind"), &StaticEnum<EDnd5eLootKind>, { TEXT("Unspecified"), TEXT("Individual"), TEXT("Hoard"), TEXT("Dragon"), TEXT("Gems"), TEXT("ArtObjects"), TEXT("MagicItems"), TEXT("DragonMundaneItems") } },
			{ TEXT("EDnd5eLootCoin"), &StaticEnum<EDnd5eLootCoin>, { TEXT("Unspecified"), TEXT("Copper"), TEXT("Silver"), TEXT("Electrum"), TEXT("Gold"), TEXT("Platinum") } },
			{ TEXT("EDnd5eLootChoiceKind"), &StaticEnum<EDnd5eLootChoiceKind>, { TEXT("None"), TEXT("Items"), TEXT("Generic"), TEXT("Group"), TEXT("Matching") } },
			{ TEXT("EDnd5eTableKind"), &StaticEnum<EDnd5eTableKind>, { TEXT("Unspecified"), TEXT("Table"), TEXT("Group") } },
			{ TEXT("EDnd5eHomecraftLevel"), &StaticEnum<EDnd5eHomecraftLevel>, { TEXT("Unspecified"), TEXT("Beginner"), TEXT("Intermediate"), TEXT("Advanced") } },
			{ TEXT("EDnd5eRecipeDiet"), &StaticEnum<EDnd5eRecipeDiet>, { TEXT("Unspecified"), TEXT("Vegan"), TEXT("Vegetarian"), TEXT("Omnivore") } },
			{ TEXT("EDnd5eCultBoonKind"), &StaticEnum<EDnd5eCultBoonKind>, { TEXT("Unspecified"), TEXT("Cult"), TEXT("Boon") } },
			{ TEXT("EDnd5eDeckKind"), &StaticEnum<EDnd5eDeckKind>, { TEXT("Unspecified"), TEXT("Deck"), TEXT("Card") } },
			{ TEXT("EDnd5eThreat"), &StaticEnum<EDnd5eThreat>, { TEXT("Unspecified"), TEXT("Setback"), TEXT("Nuisance"), TEXT("Moderate"), TEXT("Dangerous"), TEXT("Deadly") } },
			{ TEXT("EDnd5eTrapInitiative"), &StaticEnum<EDnd5eTrapInitiative>, { TEXT("Unspecified"), TEXT("Count10"), TEXT("Count20"), TEXT("Counts20And10") } },
			{ TEXT("EDnd5eFacilitySpace"), &StaticEnum<EDnd5eFacilitySpace>, { TEXT("Unspecified"), TEXT("Cramped"), TEXT("Roomy"), TEXT("Vast") } },
			{ TEXT("EDnd5eFacilityOrder"), &StaticEnum<EDnd5eFacilityOrder>, { TEXT("Unspecified"), TEXT("Craft"), TEXT("Empower"), TEXT("Harvest"), TEXT("Recruit"), TEXT("Research"), TEXT("Trade") } },
			{ TEXT("EDnd5eHirelingCountKind"), &StaticEnum<EDnd5eHirelingCountKind>, { TEXT("Unspecified"), TEXT("Exact"), TEXT("Minimum"), TEXT("Range") } },
			{ TEXT("EDnd5eOptionMatchStatus"), &StaticEnum<EDnd5eOptionMatchStatus>, { TEXT("NotAttempted"), TEXT("Matched"), TEXT("MissingSource"), TEXT("Ambiguous"), TEXT("NoMatch"), TEXT("InvalidInput"), TEXT("UnsupportedCategory") } },
			{ TEXT("EDnd5eItemDefinitionMatchStatus"), &StaticEnum<EDnd5eItemDefinitionMatchStatus>, { TEXT("NotAttempted"), TEXT("Matched"), TEXT("MissingSource"), TEXT("InvalidSelector"), TEXT("NoMatch") } },
			{ TEXT("EDnd5eEquipmentGrantKind"), &StaticEnum<EDnd5eEquipmentGrantKind>, { TEXT("Unspecified"), TEXT("Item"), TEXT("CategoryChoice"), TEXT("Money"), TEXT("Special") } },
			{ TEXT("EDnd5eSpellGrantMode"), &StaticEnum<EDnd5eSpellGrantMode>, { TEXT("Unspecified"), TEXT("Known"), TEXT("Innate"), TEXT("Prepared"), TEXT("Expanded") } },
			{ TEXT("EDnd5eSpellGrantUnlock"), &StaticEnum<EDnd5eSpellGrantUnlock>, { TEXT("Unspecified"), TEXT("Level"), TEXT("SpellLevel") } },
			{ TEXT("EDnd5eSpellGrantUsageKind"), &StaticEnum<EDnd5eSpellGrantUsageKind>, { TEXT("Unspecified"), TEXT("AtWill"), TEXT("Ritual"), TEXT("Daily"), TEXT("Rest"), TEXT("Resource"), TEXT("Limited") } },
			{ TEXT("EDnd5eSpellGrantSelection"), &StaticEnum<EDnd5eSpellGrantSelection>, { TEXT("Unspecified"), TEXT("Specific"), TEXT("Choose"), TEXT("All") } },
			{ TEXT("EDnd5eProficiencyDomain"), &StaticEnum<EDnd5eProficiencyDomain>, { TEXT("Unspecified"), TEXT("Skill"), TEXT("Weapon"), TEXT("Armor"), TEXT("Tool") } },
			{ TEXT("EDnd5eWeaponCategory"), &StaticEnum<EDnd5eWeaponCategory>, { TEXT("Unspecified"), TEXT("Simple"), TEXT("Martial") } },
			{ TEXT("EDnd5eArmorClassValueKind"), &StaticEnum<EDnd5eArmorClassValueKind>, { TEXT("Unspecified"), TEXT("Base"), TEXT("Bonus") } },
			{ TEXT("EDnd5eArmorClassDexterityMode"), &StaticEnum<EDnd5eArmorClassDexterityMode>, { TEXT("Unspecified"), TEXT("NotAdded"), TEXT("Uncapped"), TEXT("Capped") } },
			{ TEXT("EDnd5eSize"), &StaticEnum<EDnd5eSize>, { TEXT("Unspecified"), TEXT("Tiny"), TEXT("Small"), TEXT("Medium"), TEXT("Large"), TEXT("Huge"), TEXT("Gargantuan") } },
			{ TEXT("EDnd5eMassUnit"), &StaticEnum<EDnd5eMassUnit>, { TEXT("Unspecified"), TEXT("Ounces"), TEXT("Pounds"), TEXT("Grams"), TEXT("Kilograms"), TEXT("Tons") } },
			{ TEXT("EDnd5eValuePresence"), &StaticEnum<EDnd5eValuePresence>, { TEXT("Unspecified"), TEXT("ExplicitNull"), TEXT("Present") } },
			{ TEXT("EDnd5eItemChargeAmountKind"), &StaticEnum<EDnd5eItemChargeAmountKind>, { TEXT("Unspecified"), TEXT("ExplicitNull"), TEXT("Fixed"), TEXT("Dice") } },
			{ TEXT("EDnd5eItemRechargeTrigger"), &StaticEnum<EDnd5eItemRechargeTrigger>, { TEXT("Unspecified"), TEXT("Dawn"), TEXT("Dusk"), TEXT("Midnight"), TEXT("ShortRest"), TEXT("LongRest"), TEXT("Decade"), TEXT("Special") } },
			{ TEXT("EDnd5eItemBonusKind"), &StaticEnum<EDnd5eItemBonusKind>, { TEXT("Unspecified"), TEXT("ArmorClass"), TEXT("WeaponAttackAndDamage"), TEXT("WeaponAttack"), TEXT("WeaponDamage"), TEXT("SpellAttack"), TEXT("SpellDamage"), TEXT("SpellSaveDc"), TEXT("SavingThrow"), TEXT("ConcentrationSavingThrow"), TEXT("AbilityCheck"), TEXT("ProficiencyBonus") } },
			{ TEXT("EDnd5eItemSpellUse"), &StaticEnum<EDnd5eItemSpellUse>, { TEXT("Unspecified"), TEXT("AtWill"), TEXT("Ritual"), TEXT("Other"), TEXT("Charges"), TEXT("Daily"), TEXT("Rest"), TEXT("Limited") } },
			{ TEXT("EDnd5eAttunementMode"), &StaticEnum<EDnd5eAttunementMode>, { TEXT("Unspecified"), TEXT("NotRequired"), TEXT("Required"), TEXT("Optional") } },
			{ TEXT("EDnd5eSourceInclusion"), &StaticEnum<EDnd5eSourceInclusion>, { TEXT("Unspecified"), TEXT("Excluded"), TEXT("Included"), TEXT("IncludedWithAlternateName") } },
			{ TEXT("EDnd5eDataAvailability"), &StaticEnum<EDnd5eDataAvailability>, { TEXT("Unknown"), TEXT("Absent"), TEXT("Present") } },
			{ TEXT("EDnd5eListMarkerStyle"), &StaticEnum<EDnd5eListMarkerStyle>, { TEXT("Unspecified"), TEXT("Bullet"), TEXT("Decimal"), TEXT("LowerRoman"), TEXT("UpperRoman"), TEXT("None") } },
			{ TEXT("EDnd5eContentAlignment"), &StaticEnum<EDnd5eContentAlignment>, { TEXT("Unspecified"), TEXT("Left"), TEXT("Center"), TEXT("Right"), TEXT("Justify") } },
			{ TEXT("EDnd5ePageReferenceKind"), &StaticEnum<EDnd5ePageReferenceKind>, { TEXT("Unspecified"), TEXT("Number"), TEXT("Text") } },
			{ TEXT("EDnd5eSourceFragmentKind"), &StaticEnum<EDnd5eSourceFragmentKind>, { TEXT("Unspecified"), TEXT("Text"), TEXT("Json") } },
			{ TEXT("EDnd5eNumberKind"), &StaticEnum<EDnd5eNumberKind>, { TEXT("Unspecified"), TEXT("Integer"), TEXT("Decimal"), TEXT("Literal") } },
			{ TEXT("EDnd5eMediaReferenceKind"), &StaticEnum<EDnd5eMediaReferenceKind>, { TEXT("Unspecified"), TEXT("DatasetRelative"), TEXT("ExternalUrl") } },
			{ TEXT("EDnd5eAreaDimensionKind"), &StaticEnum<EDnd5eAreaDimensionKind>, { TEXT("Unspecified"), TEXT("Radius"), TEXT("Diameter"), TEXT("Length"), TEXT("Width"), TEXT("Height"), TEXT("EdgeLength"), TEXT("Extent") } },
			{ TEXT("EDnd5eDistanceUnit"), &StaticEnum<EDnd5eDistanceUnit>, { TEXT("Unspecified"), TEXT("Inches"), TEXT("Feet"), TEXT("Yards"), TEXT("Miles") } },
			{ TEXT("EDnd5eTimeUnit"), &StaticEnum<EDnd5eTimeUnit>, { TEXT("Unspecified"), TEXT("Turn"), TEXT("Round"), TEXT("Minute"), TEXT("Hour"), TEXT("Day"), TEXT("Week"), TEXT("Month"), TEXT("Year") } },
			{ TEXT("EDnd5eDurationKind"), &StaticEnum<EDnd5eDurationKind>, { TEXT("Unspecified"), TEXT("Instantaneous"), TEXT("Timed"), TEXT("Permanent"), TEXT("Special") } },
			{ TEXT("EDnd5eCurrency"), &StaticEnum<EDnd5eCurrency>, { TEXT("Unspecified"), TEXT("Copper"), TEXT("Silver"), TEXT("Electrum"), TEXT("Gold"), TEXT("Platinum") } },
			{ TEXT("EDnd5eMaterialConsumption"), &StaticEnum<EDnd5eMaterialConsumption>, { TEXT("Unspecified"), TEXT("Consumed"), TEXT("Optional"), TEXT("NotConsumed") } },
			{ TEXT("EDnd5eDiagnosticSeverity"), &StaticEnum<EDnd5eDiagnosticSeverity>, { TEXT("Unspecified"), TEXT("Info"), TEXT("Warning"), TEXT("Error") } },
			{ TEXT("EDnd5eJsonReadStatus"), &StaticEnum<EDnd5eJsonReadStatus>, { TEXT("NotAttempted"), TEXT("Success"), TEXT("Failure") } },
			{ TEXT("EDnd5eReferenceResolveStatus"), &StaticEnum<EDnd5eReferenceResolveStatus>, { TEXT("NotAttempted"), TEXT("Resolved"), TEXT("MissingTargetId"), TEXT("InvalidTargetId"), TEXT("UnsupportedCategory"), TEXT("TargetNotFound") } },
			{ TEXT("EDnd5eSpellSelectorMatchStatus"), &StaticEnum<EDnd5eSpellSelectorMatchStatus>, { TEXT("NotAttempted"), TEXT("Matched"), TEXT("MissingSource"), TEXT("InvalidSelector"), TEXT("NoMatch"), TEXT("Ambiguous") } },
			{ TEXT("EDnd5eJsonSpellReferenceNormalizeStatus"), &StaticEnum<EDnd5eJsonSpellReferenceNormalizeStatus>, { TEXT("NotAttempted"), TEXT("Normalized"), TEXT("UnsupportedReference"), TEXT("MissingSource"), TEXT("InvalidSelector"), TEXT("NoMatch"), TEXT("Ambiguous"), TEXT("InvalidCatalog") } },
		};
		return Cases;
	}
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eEnumContractTest, "Dnd5e.Model.EnumContract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

void FDnd5eEnumContractTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (const FEnumContract& Case : EnumContracts()) { Names.Add(Case.Name); Commands.Add(Case.Name); }
}

bool FDnd5eEnumContractTest::RunTest(const FString& Parameters)
{
	const FEnumContract* Case = EnumContracts().FindByPredicate([&](const FEnumContract& Item) { return Parameters == Item.Name; });
	if (!TestNotNull(TEXT("The enum contract exists"), Case)) { return false; }
	UEnum* Type = Case->Type();
	if (!TestNotNull(TEXT("The enum is reflected and linked"), Type)) { return false; }
	TestTrue(TEXT("The enum is exposed to Blueprints"), Type->GetBoolMetaData(TEXT("BlueprintType")));
	// UHT appends one hidden _MAX entry. Public values are the fixed names below.
	TestEqual(TEXT("The public enum vocabulary has not silently changed"), Type->NumEnums() - 1, Case->Members.Num());
	for (int32 Index = 0; Index < Case->Members.Num(); ++Index)
	{
		TestEqual(*Case->Members[Index], Type->GetNameStringByValue(Index), Case->Members[Index]);
	}
	return !HasAnyErrors();
}

#endif
