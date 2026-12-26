// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Dnd5eTestSupport.h"
#include "Items/Dnd5eItemLibrary.h"
#include "Readers/Items/Dnd5eJsonBaseItemLibrary.h"
#include "UObject/StructOnScope.h"
#include "Readers/Items/Dnd5eJsonItemLibrary.h"

namespace
{
	FDnd5eJsonDocument StandaloneItemDocument(const TCHAR* Text)
	{
		FDnd5eJsonDocument Document;
		Document.Context.DatasetNamespace = TEXT("ordinary-test");
		Document.Context.RelativeFilePath = TEXT("fixtures/items.json");
		Document.JsonText = Text;
		return Document;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOrdinaryItemConversionTest, "Dnd5e.Items.OrdinaryJson.Conversion", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eOrdinaryItemConversionTest::RunTest(const FString& Parameters)
{
	const auto Document = StandaloneItemDocument(TEXT(R"json({"item":[
		{"name":"Charm","source":"SYN","rarity":"rare","reqAttune":"Invented condition",
		 "reqAttuneTags":[{"background":"SYN"}]},
		{"name":"Thrower","source":"SYN","rarity":"uncommon","type":"T1","range":"20",
		 "dmg1":"1d6","dmgType":"O","reqAttune":false,"reqAttuneAlt":"optional"},
		{"name":"Plain","source":"SYN","rarity":"unknown (magic)"}
	]})json"));
	const auto Charm = UDnd5eJsonItemLibrary::ReadItemAtIndex(Document, 0);
	if (!TestTrue(TEXT("Read selected row without a type"), Charm.Status == EDnd5eJsonReadStatus::Success &&
		!Charm.Item.bHasType && Charm.Item.Rarity == Dnd5e::Item::Rarity::Rare &&
		Charm.Item.Header.Provenance.Num() == 1)) { return false; }
	const auto& Attunement = Charm.Item.Attunement;
	TestTrue(TEXT("Readable condition and typed index coexist"), Attunement.Mode == EDnd5eAttunementMode::Required &&
		Attunement.Conditions.Num() == 1 && Attunement.bHasIndex && Attunement.Index.bIsFullyRepresented &&
		Attunement.Index.Groups.Num() == 1 && Attunement.Index.Groups[0].RecordRequirements.Num() == 1 &&
		Attunement.Index.Groups[0].RecordRequirements[0].Category == Dnd5e::Category::Background &&
		!Charm.Item.Header.Provenance[0].AdditionalMetadataJson.Contains(TEXT("reqAttuneTags")));
	TestEqual(TEXT("Selected row pointer"), Charm.Item.Header.Provenance[0].JsonPointer, FString(TEXT("/item/0")));

	const auto Weapon = FDnd5eJsonItemReader::ReadAtIndex(Document, 1);
	TestTrue(TEXT("Single range and additional damage code are typed"), Weapon.Status == EDnd5eJsonReadStatus::Success &&
		Weapon.Item.WeaponData.bHasRange && !Weapon.Item.WeaponData.Range.bHasLong &&
		Weapon.Item.WeaponData.Range.Normal.Amount.Integer == 20 &&
		Weapon.Item.WeaponData.PrimaryDamage.Type == Dnd5e::Damage::Type::Force);
	TestTrue(TEXT("False primary and optional alternative keep independent presence"),
		Weapon.Item.Attunement.Mode == EDnd5eAttunementMode::NotRequired && Weapon.Item.bHasAlternativeAttunement &&
		Weapon.Item.AlternativeAttunement.Mode == EDnd5eAttunementMode::Optional);
	const auto Plain = FDnd5eJsonItemReader::ReadAtIndex(Document, 2);
	TestTrue(TEXT("Omitted attunement and explicit rarity stay distinct"), Plain.Status == EDnd5eJsonReadStatus::Success &&
		Plain.Item.Attunement.Mode == EDnd5eAttunementMode::Unspecified && !Plain.Item.bHasAlternativeAttunement &&
		Plain.Item.Rarity == Dnd5e::Item::Rarity::UnknownMagic);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOrdinaryItemFailureTest, "Dnd5e.Items.OrdinaryJson.SelectionAndFailure", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eOrdinaryItemFailureTest::RunTest(const FString& Parameters)
{
	const auto Document = StandaloneItemDocument(TEXT(R"json({"item":[
		{"name":"Bad base link","source":"SYN","rarity":"none","baseItem":"Base"},
		{"name":"Copy","source":"SYN","rarity":"none","_copy":{},"baseItem":"Base|SYN"},
		{"name":"Bad condition","source":"SYN","rarity":"none","reqAttune":7},
		{"name":"Valid","source":"SYN","rarity":"none"}
	]})json"));
	struct FCase { int32 Index; const TCHAR* Pointer; };
	for (const FCase& Case : {FCase{-1, TEXT("/item")}, {4, TEXT("/item")},
		{0, TEXT("/item/0/baseItem")}, {1, TEXT("/item/1/_copy")}, {2, TEXT("/item/2/reqAttune")}})
	{
		const auto Result = FDnd5eJsonItemReader::ReadAtIndex(Document, Case.Index);
		TestTrue(FString::Printf(TEXT("Failure clears output and identifies %s"), Case.Pointer),
			Result.Status == EDnd5eJsonReadStatus::Failure && Result.Item.Header.RecordId == FDnd5eRecordId{} &&
			Result.Diagnostics.Num() == 1 && Result.Diagnostics[0].JsonPointer == Case.Pointer);
	}
	TestTrue(TEXT("A valid row can be selected after unsupported rows"),
		FDnd5eJsonItemReader::ReadAtIndex(Document, 3).Status == EDnd5eJsonReadStatus::Success);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOrdinaryItemAttunementIndexTest, "Dnd5e.Items.OrdinaryJson.AttunementIndex", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eOrdinaryItemAttunementIndexTest::RunTest(const FString& Parameters)
{
	const auto Document = StandaloneItemDocument(TEXT(R"json({"item":[{
		"name":"Invented Lens","source":"SYN","rarity":"rare","reqAttune":false,
		"reqAttuneTags":[
			{"class":"Invented Class|SYN","race":"Invented Species","spellcasting":false,"psionics":true,"int":13,
			 "alignment":["G"],"size":"S","languageProficiency":"invented language","creatureType":"fey"},
			{"skillProficiency":"Invented Skill","alignment":["E"],"creatureType":"humanoid"}],
		"reqAttuneAltTags":[{"background":"Invented Background|ALT"}]
	}]})json"));
	const auto Result = FDnd5eJsonItemReader::ReadAtIndex(Document, 0);
	const auto& Primary = Result.Item.Attunement;
	const auto& Alternative = Result.Item.AlternativeAttunement;
	if (!TestTrue(TEXT("Both indexes are typed with their own group boundaries"),
		Result.Status == EDnd5eJsonReadStatus::Success && Result.Diagnostics.IsEmpty() &&
		Primary.bHasIndex && Primary.Index.bIsFullyRepresented && Primary.Index.Groups.Num() == 2 &&
		Result.Item.bHasAlternativeAttunement && Alternative.bHasIndex && Alternative.Index.bIsFullyRepresented &&
		Alternative.Index.Groups.Num() == 1)) { return false; }

	TestTrue(TEXT("Index presence leaves each readable mode intact"), Primary.Mode == EDnd5eAttunementMode::NotRequired &&
		Alternative.Mode == EDnd5eAttunementMode::Unspecified);
	const auto& First = Primary.Index.Groups[0];
	const auto& Second = Primary.Index.Groups[1];
	const auto& AlternateGroup = Alternative.Index.Groups[0];
	TestTrue(TEXT("Class and species selectors keep explicit source presence"), First.RecordRequirements.Num() == 2 &&
		First.RecordRequirements[0].Category == Dnd5e::Category::Class && First.RecordRequirements[0].bHasSource &&
		First.RecordRequirements[0].Name == TEXT("Invented Class") && First.RecordRequirements[0].SourceId == TEXT("SYN") &&
		First.RecordRequirements[1].Category == Dnd5e::Category::Species && !First.RecordRequirements[1].bHasSource &&
		First.RecordRequirements[1].Name == TEXT("Invented Species"));
	TestTrue(TEXT("Boolean presence, intelligence, language, creature type and size are typed"),
		First.bHasSpellcasting && !First.bSpellcasting && First.bHasPsionics && First.bPsionics &&
		First.MinimumAbilityScores.Num() == 1 && First.MinimumAbilityScores[0].Ability == Dnd5e::Ability::Intelligence &&
		First.MinimumAbilityScores[0].Minimum == 13 && First.LanguageProficiencies == TArray<FString>{TEXT("invented language")} &&
		First.CreatureType == Dnd5e::Creature::Type::Fey && First.Size == EDnd5eSize::Small);
	TestTrue(TEXT("Groups retain their own selectors and alignment traits"), First.bHasAlignmentFilter &&
		First.AlignmentOptions.Num() == 1 && First.AlignmentOptions[0].RequiredTraits.HasTagExact(Dnd5e::Alignment::Good) &&
		Second.bHasAlignmentFilter && Second.AlignmentOptions.Num() == 1 &&
		Second.AlignmentOptions[0].RequiredTraits.HasTagExact(Dnd5e::Alignment::Evil) &&
		Second.RecordRequirements.Num() == 1 && Second.RecordRequirements[0].Category == Dnd5e::Category::Skill &&
		Second.CreatureType == Dnd5e::Creature::Type::Humanoid && !Second.bHasSpellcasting);
	TestTrue(TEXT("Alternative index preserves its background selector"), AlternateGroup.RecordRequirements.Num() == 1 &&
		AlternateGroup.RecordRequirements[0].Category == Dnd5e::Category::Background &&
		AlternateGroup.RecordRequirements[0].bHasSource && AlternateGroup.RecordRequirements[0].SourceId == TEXT("ALT"));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOrdinaryItemAttunementFallbackTest, "Dnd5e.Items.OrdinaryJson.AttunementFallback", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eOrdinaryItemAttunementFallbackTest::RunTest(const FString& Parameters)
{
	const auto Document = StandaloneItemDocument(TEXT(R"json({"item":[
		{"name":"Partial","source":"SYN","rarity":"none","reqAttune":"Invented condition",
		 "reqAttuneTags":[{"class":"Broken|SYN|EXTRA","spellcasting":true,"x/y~z":null},{},5],
		 "reqAttuneAltTags":null},
		{"name":"Empty","source":"SYN","rarity":"none","reqAttuneTags":[]},
		{"name":"Absent","source":"SYN","rarity":"none"}
	]})json"));
	const auto Partial = FDnd5eJsonItemReader::ReadAtIndex(Document, 0);
	const auto& Primary = Partial.Item.Attunement;
	const auto& Alternative = Partial.Item.AlternativeAttunement;
	if (!TestTrue(TEXT("Partial indexes retain evidence at the correct level"),
		Partial.Status == EDnd5eJsonReadStatus::Success && Primary.bHasIndex && !Primary.Index.bIsFullyRepresented &&
		Primary.Index.Groups.Num() == 1 && Primary.Index.UnsupportedContent.Num() == 2 &&
		Partial.Item.bHasAlternativeAttunement && Alternative.bHasIndex && !Alternative.Index.bIsFullyRepresented &&
		Alternative.Index.Groups.IsEmpty() && Alternative.Index.UnsupportedContent.Num() == 1 &&
		Partial.Item.Header.Provenance.Num() == 1))
	{
		for (const auto& Diagnostic : Partial.Diagnostics)
		{
			AddInfo(FString::Printf(TEXT("%s %s"), *Diagnostic.JsonPointer, *Diagnostic.Message));
		}
		return false;
	}
	const auto& Group = Primary.Index.Groups[0];
	TestTrue(TEXT("Mixed group keeps supported fields and separate JSON fragments"), Group.bHasSpellcasting && Group.bSpellcasting &&
		Group.RecordRequirements.IsEmpty() && Group.UnsupportedContent.Num() == 2 &&
		Group.UnsupportedContent[0].FragmentKind == EDnd5eSourceFragmentKind::Json &&
		Group.UnsupportedContent[0].SourceFragment.Contains(TEXT("Broken|SYN|EXTRA")) &&
		Group.UnsupportedContent[1].SourceFragment.Contains(TEXT("x/y~z")) &&
		Primary.Index.UnsupportedContent[0].SourceFragment.TrimStartAndEnd().StartsWith(TEXT("{")) &&
		Primary.Index.UnsupportedContent[0].SourceFragment.TrimStartAndEnd().EndsWith(TEXT("}")) &&
		Primary.Index.UnsupportedContent[1].SourceFragment == TEXT("5") &&
		Alternative.Index.UnsupportedContent[0].SourceFragment == TEXT("null"));
	TestTrue(TEXT("Fallback leaves readable conditions and consumes original index keys"),
		Primary.Mode == EDnd5eAttunementMode::Required && Primary.Conditions.Num() == 1 &&
		!Partial.Item.Header.Provenance[0].AdditionalMetadataJson.Contains(TEXT("reqAttuneTags")) &&
		!Partial.Item.Header.Provenance[0].AdditionalMetadataJson.Contains(TEXT("reqAttuneAltTags")));
	const TArray<FString> ExpectedPointers{TEXT("/item/0/reqAttuneTags/0/class"), TEXT("/item/0/reqAttuneTags/0/x~1y~0z"),
		TEXT("/item/0/reqAttuneTags/1"), TEXT("/item/0/reqAttuneTags/2"), TEXT("/item/0/reqAttuneAltTags")};
	TArray<FString> ActualPointers;
	for (const auto& Diagnostic : Partial.Diagnostics)
	{
		TestTrue(TEXT("Retained fragment produces a warning"), Diagnostic.Severity == EDnd5eDiagnosticSeverity::Warning);
		ActualPointers.Add(Diagnostic.JsonPointer);
	}
	TestTrue(TEXT("Warnings identify each fragment in deterministic order"), ActualPointers == ExpectedPointers);

	const auto Empty = FDnd5eJsonItemReader::ReadAtIndex(Document, 1);
	const auto Absent = FDnd5eJsonItemReader::ReadAtIndex(Document, 2);
	TestTrue(TEXT("Explicit empty index and omitted index stay distinct"), Empty.Status == EDnd5eJsonReadStatus::Success &&
		Empty.Item.Attunement.bHasIndex && Empty.Item.Attunement.Index.bIsFullyRepresented &&
		Empty.Item.Attunement.Index.Groups.IsEmpty() && Empty.Diagnostics.IsEmpty() &&
		Absent.Status == EDnd5eJsonReadStatus::Success && !Absent.Item.Attunement.bHasIndex &&
		!Absent.Item.bHasAlternativeAttunement && Absent.Diagnostics.IsEmpty());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOrdinaryItemBaseLinkTest, "Dnd5e.Items.OrdinaryJson.BaseItemLink", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eOrdinaryItemBaseLinkTest::RunTest(const FString& Parameters)
{
	const auto Document = StandaloneItemDocument(TEXT(R"json({"item":[
		{"name":"Invented Moonblade","source":"SYN","rarity":"rare","baseItem":"inVENTed blade: mark %|bas",
		 "entries":["An invented description."]},
		{"name":"Invented Plain","source":"SYN","rarity":"none"}
	]})json"));
	auto BaseDocument = StandaloneItemDocument(TEXT(R"json({"baseitem":[
		{"name":"Invented Blade: Mark %","source":"ALT","type":"M","rarity":"none","weight":2},
		{"name":"Invented Blade: Mark %","source":"BAS","type":"M","rarity":"none","weight":3}
	]})json"));
	BaseDocument.Context.RelativeFilePath = TEXT("fixtures/base-items.json");
	const auto Read = UDnd5eJsonItemLibrary::ReadItemAtIndex(Document, 0);
	const auto Bases = UDnd5eJsonBaseItemLibrary::ReadBaseItems(BaseDocument);
	if (!TestTrue(TEXT("Ordinary and base documents convert independently"),
		Read.Status == EDnd5eJsonReadStatus::Success && Read.Diagnostics.IsEmpty() &&
		Bases.Status == EDnd5eJsonReadStatus::Success && Bases.Items.Num() == 2 &&
		Read.Item.Header.Provenance.Num() == 1)) { return false; }
	const auto& Item = Read.Item;
	TestTrue(TEXT("The link uses the same canonical key as the base reader"),
		Item.bHasBaseItemId && Item.BaseItemId == Bases.Items[1].Header.RecordId &&
		Item.BaseItemId != Bases.Items[0].Header.RecordId && Item.BaseItemId != Item.Header.RecordId &&
		Item.BaseItemId.SourceKey == TEXT("dnd5e:item:v1:invented blade%3A mark %25|bas"));
	TestTrue(TEXT("The child owns only its own data"), !Item.bHasWeight && Item.Description.Num() == 1 &&
		Item.Header.DisplayName == TEXT("Invented Moonblade") && Item.Rarity == Dnd5e::Item::Rarity::Rare &&
		Item.Header.Provenance[0].RelativeFilePath == TEXT("fixtures/items.json") &&
		!Item.Header.Provenance[0].AdditionalMetadataJson.Contains(TEXT("baseItem")));
	FDnd5eItem Out;
	if (TestTrue(TEXT("Lookup picks the exact publication"), UDnd5eItemLibrary::TryGetReferencedBaseItem(Item, Bases.Items, Out) &&
		Out.Header.RecordId == Item.BaseItemId && Out.bHasWeight && Out.Weight.Amount.Integer == 3 &&
		Out.Header.Provenance.Num() == 1 && Out.Header.Provenance[0].RelativeFilePath == TEXT("fixtures/base-items.json")))
	{
		Out.Weight.Amount.Integer = 9;
		TestEqual(TEXT("Output owns its value"), Bases.Items[1].Weight.Amount.Integer, 3);
	}
	const auto Plain = FDnd5eJsonItemReader::ReadAtIndex(Document, 1);
	TestTrue(TEXT("Omitted link leaves the ID inactive and default"), Plain.Status == EDnd5eJsonReadStatus::Success &&
		!Plain.Item.bHasBaseItemId && Plain.Item.BaseItemId == FDnd5eRecordId{});
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eOrdinaryItemBadBaseLinkTest, "Dnd5e.Items.OrdinaryJson.InvalidBaseItemLinks", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eOrdinaryItemBadBaseLinkTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* Value : {TEXT("null"), TEXT("5"), TEXT(R"("Blade")"), TEXT(R"("|BAS")"), TEXT(R"("Blade|")"),
		TEXT(R"("Blade|BAS|Other")"), TEXT(R"("Blade| BAS")"), TEXT(R"("SELF|syn")")})
	{
		const FString Json = FString::Printf(TEXT(R"json({"item":[{"name":"Self","source":"SYN","rarity":"none","baseItem":%s}]})json"), Value);
		const auto Result = FDnd5eJsonItemReader::ReadAtIndex(StandaloneItemDocument(*Json), 0);
		TestTrue(FString::Printf(TEXT("Invalid base link is located and leaves default item: %s"), Value),
			Result.Status == EDnd5eJsonReadStatus::Failure && !Result.Item.bHasBaseItemId &&
			Result.Item.Header.RecordId == FDnd5eRecordId{} && Result.Diagnostics.Num() == 1 &&
			Result.Diagnostics[0].JsonPointer == TEXT("/item/0/baseItem"));
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBaseItemLookupReflectionTest, "Dnd5e.Items.BaseItemLookup.ReflectedInvocation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eBaseItemLookupReflectionTest::RunTest(const FString& Parameters)
{
	auto* Library = GetMutableDefault<UDnd5eItemLibrary>();
	auto* Function = Library->FindFunction(GET_FUNCTION_NAME_CHECKED(UDnd5eItemLibrary, TryGetReferencedBaseItem));
	if (!TestNotNull(TEXT("Lookup UFunction"), Function)) { return false; }
	TestTrue(TEXT("Lookup is Blueprint callable and owned by Core"),
		Function->HasAllFunctionFlags(FUNC_Static | FUNC_BlueprintCallable) &&
		Function->GetOutermost()->GetName() == TEXT("/Script/Dnd5e"));
	const auto* Input = FindFProperty<FStructProperty>(Function, TEXT("Item"));
	const auto* Candidates = FindFProperty<FArrayProperty>(Function, TEXT("BaseItems"));
	const auto* Output = FindFProperty<FStructProperty>(Function, TEXT("OutBaseItem"));
	const auto* Return = FindFProperty<FBoolProperty>(Function, TEXT("ReturnValue"));
	const auto* Inner = Candidates ? CastField<FStructProperty>(Candidates->Inner) : nullptr;
	if (!TestTrue(TEXT("Reflected parameter types and directions"), Input && Inner && Output && Return &&
		Input->Struct == FDnd5eItem::StaticStruct() && Inner->Struct == FDnd5eItem::StaticStruct() &&
		Output->Struct == FDnd5eItem::StaticStruct() && Input->HasAllPropertyFlags(CPF_ConstParm | CPF_Parm) &&
		Candidates->HasAllPropertyFlags(CPF_ConstParm | CPF_Parm) && Output->HasAllPropertyFlags(CPF_OutParm | CPF_Parm) &&
		!Output->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReferenceParm) && Return->HasAnyPropertyFlags(CPF_ReturnParm))) { return false; }

	FStructOnScope Frame(Function);
	auto* Item = Input->ContainerPtrToValuePtr<FDnd5eItem>(Frame.GetStructMemory());
	auto* BaseItems = Candidates->ContainerPtrToValuePtr<TArray<FDnd5eItem>>(Frame.GetStructMemory());
	auto* Out = Output->ContainerPtrToValuePtr<FDnd5eItem>(Frame.GetStructMemory());
	const auto Invoke = [&]()
	{
		Library->ProcessEvent(Function, Frame.GetStructMemory());
		return Return->GetPropertyValue_InContainer(Frame.GetStructMemory());
	};

	Item->bHasBaseItemId = true;
	Item->BaseItemId.DatasetNamespace = TEXT("ordinary-test");
	Item->BaseItemId.Category = Dnd5e::Category::Item;
	Item->BaseItemId.SourceKey = TEXT("dnd5e:item:v1:invented base|syn");
	FDnd5eItem Base;
	Base.Header.RecordId = Item->BaseItemId;
	Base.Header.DisplayName = TEXT("Invented Base");
	FDnd5eItem OtherDataset = Base;
	OtherDataset.Header.RecordId.DatasetNamespace = TEXT("other");
	*BaseItems = {OtherDataset, Base};
	TestTrue(TEXT("Blueprint invocation returns one exact match"), Invoke() && Out->Header.RecordId == Base.Header.RecordId &&
		Out->Header.DisplayName == Base.Header.DisplayName);
	*BaseItems = {OtherDataset};
	TestTrue(TEXT("A cross-namespace record is missing and clears the previous output"), !Invoke() &&
		Out->Header.RecordId == FDnd5eRecordId{} && Out->Header.DisplayName.IsEmpty());
	*BaseItems = {Base, Base};
	*Out = Base;
	TestTrue(TEXT("Duplicate matches are ambiguous and clear the output"), !Invoke() && Out->Header.RecordId == FDnd5eRecordId{});
	*BaseItems = {Base};
	Item->bHasBaseItemId = false;
	TestFalse(TEXT("Inactive link ignores populated storage"), Invoke());
	Item->bHasBaseItemId = true;
	Item->Header.RecordId = Item->BaseItemId;
	TestFalse(TEXT("Authored self links cannot resolve"), Invoke());
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eItemSourceDetailsTest, "Dnd5e.Items.OrdinaryJson.AuditSourceDetails",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FDnd5eItemSourceDetailsTest::RunTest(const FString& Parameters)
{
	const auto Document = StandaloneItemDocument(TEXT(R"json({"item":[
		{"name":"Invented kit","source":"SYN","rarity":"none","alias":["Field kit"],"weapon":true,"firearm":true,"ammoType":"Pellet|SYN",
		"typeAlt":"G|SYN","staff":true,"wondrous":true,"grantsLanguage":true,
		"focus":["Wizard"],"scfType":"arcane","light":[{"bright":20,"dim":40,"shape":"cone"}],
		"modifySpeed":{"equal":{"fly":"walk"},"bonus":{"*":-5}},"containerCapacity":{"weight":[30,45.5],
		"item":[{"Pellet|SYN":20},{"Needle":5}],"weightless":true},
		"barDimensions":{"l":5,"w":2,"h":0.5},"vehSpeed":2.5,"crewMin":1,"crewMax":4,
		"weightNote":"With a case","seeAlsoVehicle":["Invented Cart|SYN"],"seeAlsoDeck":["Invented Deck"],
		"classFeatures":["Invented Feature|Class|SYN|2"],"additionalSources":[{"source":"SYN-B","page":6}],
		"additionalEntries":["A spare part."],"entries":[{"type":"table","srd52":true,"data":{"genTables":{"tableInclude":true}},
		"colLabels":["Roll","Result"],"rows":[["1","Works"],["2","Works again"]]}]},
		{"name":"Plain","source":"SYN","rarity":"none","focus":true,"spellScrollLevel":0}
	]})json"));
	const auto Result = UDnd5eJsonItemLibrary::ReadItemAtIndex(Document, 0);
	if (!TestTrue(TEXT("Item and table read successfully"), Result.Status == EDnd5eJsonReadStatus::Success))
	{
		for (const auto& Diagnostic : Result.Diagnostics) { AddInfo(Diagnostic.JsonPointer + TEXT(" ") + Diagnostic.Message); }
		return false;
	}
	TestTrue(TEXT("Aliases populate the record header"), Result.Item.Header.Aliases.Contains(TEXT("Field kit")));
	const auto& Details = Result.Item.SourceDetails;
	TestTrue(TEXT("Item classifications are typed"), Details.bFirearm && Details.bStaff && Details.bWondrous &&
		Details.bGrantsLanguage && Details.WeaponAndAmmunitionKinds.Contains(TEXT("weapon")));
	TestTrue(TEXT("Known and omitted sources remain distinct"), Details.Ammunition.bHasSource && Details.Ammunition.SourceId == TEXT("SYN") &&
		Details.AlternativeType.SourceId == TEXT("SYN") && Details.Decks.Num() == 1 && !Details.Decks[0].bHasSource &&
		Details.Vehicles.Num() == 1 && Details.Vehicles[0].bHasSource);
	TestTrue(TEXT("Focus and light data are available"), Details.FocusClasses.Contains(TEXT("Wizard")) &&
		Details.Light.Num() == 1 && Details.Light[0].Bright.Integer == 20 && Details.Light[0].Shape == TEXT("cone"));
	TestTrue(TEXT("Signed and relative movement modifiers survive"), Details.SpeedModifiers.Num() == 2 &&
		Details.SpeedModifiers.ContainsByPredicate([](const auto& Entry) { return Entry.Amount.Integer == -5; }) &&
		Details.SpeedModifiers.ContainsByPredicate([](const auto& Entry) { return Entry.EqualToMovement == TEXT("walk"); }));
	TestTrue(TEXT("Container capacity keeps separate groups and fractional limits"), Details.Container.bWeightless &&
		Details.Container.Weight.Num() == 2 && Details.Container.Weight[1].Decimal == 45.5 &&
		Details.Container.Items.Num() == 2 && Details.Container.Items[0].Limits.Num() == 1 &&
		Details.Container.Items[0].Limits[0].Count.Integer == 20);
	TestTrue(TEXT("Transport and dimensions retain numeric precision"), Details.Transport.Speed.Decimal == 2.5 &&
		Details.Transport.MaximumCrew.Integer == 4 && Details.BarHeight.Decimal == 0.5);
	TestTrue(TEXT("Additional entries, citations and existing weight note are populated"), Details.AdditionalEntries.Num() == 1 &&
		Details.AdditionalSources.Num() == 1 && Details.AdditionalSources[0].SourceId == TEXT("SYN-B") &&
		Result.Item.WeightNote.Num() == 1);
	TestTrue(TEXT("Table keeps its rows and publication metadata"), Result.Item.Description.Num() == 1 &&
		Result.Item.Description[0].Kind == Dnd5e::Content::Block::Table &&
		Result.Item.Description[0].Payload.Get<FDnd5eTableContent>().Rows.Num() == 2 &&
		Result.Item.Description[0].Metadata.AdditionalMetadataJson.Contains(TEXT("srd52")));
	TestFalse(TEXT("Known table metadata does not emit a content fallback"), Result.Diagnostics.ContainsByPredicate([](const auto& Diagnostic)
	{
		return Diagnostic.Code == TEXT("Dnd5e.Json.PreservedUnsupportedContent");
	}));
	const auto Plain = UDnd5eJsonItemLibrary::ReadItemAtIndex(Document, 1);
	TestTrue(TEXT("Boolean focus and zero-level scroll differ from an omitted field"), Plain.Status == EDnd5eJsonReadStatus::Success &&
		Plain.Item.SourceDetails.bFocusForAllClasses && Plain.Item.SourceDetails.SpellScrollLevel.Kind == EDnd5eNumberKind::Integer &&
		Plain.Item.SourceDetails.SpellScrollLevel.Integer == 0 && Plain.Item.SourceDetails.Transport.Speed.Kind == EDnd5eNumberKind::Unspecified);
	return !HasAnyErrors();
}

#endif
