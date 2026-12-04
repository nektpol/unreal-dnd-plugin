// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

namespace
{
 FDnd5eJsonDocument ContentDocument(const FString& Entries)
 {
  FDnd5eJsonDocument D;D.Context.DatasetNamespace=TEXT("class-content-test");D.Context.RelativeFilePath=TEXT("forms.json");
  D.JsonText=TEXT(R"({"class":[{"name":"Invented Tome","source":"SYN"}],"subclass":[{"name":"Invented Path","shortName":"Path","source":"SYN","className":"Invented Tome","classSource":"SYN"}],"classFeature":[{"name":"Invented Form","source":"SYN","className":"Invented Tome","classSource":"SYN","level":1,"entries":)")+Entries+TEXT("}]}");return D;
 }
 const FDnd5eClassRecord* Feature(const FDnd5eJsonClassReadResult& R)
 { return R.Records.FindByPredicate([](const auto& X){return X.Header.RecordId.Category==Dnd5e::Category::ClassFeature;}); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassContentFormsTest,"Dnd5e.Classes.Content.TypedForms",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassContentFormsTest::RunTest(const FString& Parameters)
{
 const auto Result=FDnd5eJsonClassReader::ReadDocuments({ContentDocument(TEXT(R"json([
  "{@5etools {@b feats}|feats.html|anchor} {@tip {@spell Visible|SYN}|Literal {@spell Hidden|SYN}} {@class Invented Tome|SYN|Shown Tome|Path|SYN|2-0}",
  {"type":"abilityDc","name":"Maneuver","attributes":["str","dex"]},
  {"type":"abilityAttackMod","name":"Spell","attributes":["spellcasting"]},
  {"type":"item","name":"Training","entry":"Use {@spell Invented Spark|SYN}."},
  {"type":"list","style":"list-hang-notitle","items":[{"type":"refClassFeature","classFeature":"Invented Form|Invented Tome|SYN|1|SYN"}]},
  {"type":"table","caption":"Roll","colLabels":["Result"],"rows":[["{@spell Table Spark|SYN}"]],"data":{"genTables":{"tableInclude":true,"reprintedAs":["Invented Table|SYN"]}}},
  {"type":"tableGroup","data":{"genTables":{"tableInclude":true}},"tables":[{"type":"table","caption":"First","rows":[["One"]]},{"type":"table","caption":"Second","rows":[["Two"]]}]},
  {"type":"statblock","tag":"item","name":"Invented Blade","source":"SYN","page":7,"style":"narrow"}
 ])json"))});
 if (!TestTrue(TEXT("All supported class forms import without opaque diagnostics"),Result.Status==EDnd5eJsonReadStatus::Success&&!Result.Diagnostics.ContainsByPredicate([](const auto& D){return D.Code==FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent"));})))
 { for (const auto& D:Result.Diagnostics) { AddError(D.JsonPointer+TEXT(" ")+D.Message); } return false; }
 const auto* R=Feature(Result);if (!TestNotNull(TEXT("Feature is present"),R)||!TestEqual(TEXT("Every source block is represented"),R->Description.Num(),8)) { return false; }
 FDnd5eParagraphContent P;FDnd5ePageLinkContent Page;FDnd5eTooltipContent Tip;FDnd5eReferenceContent Ref;
 if (!TestTrue(TEXT("Page link, tooltip and class reference retain distinct payloads"),UDnd5eContentLibrary::TryGetParagraph(R->Description[0],P)&&P.Inlines.Num()==5&&UDnd5eContentLibrary::TryGetPageLink(P.Inlines[0],Page)&&UDnd5eContentLibrary::TryGetTooltip(P.Inlines[2],Tip)&&UDnd5eContentLibrary::TryGetReference(P.Inlines[4],Ref))) { return false; }
 TestTrue(TEXT("Internal page and fragment are retained without a guessed external URL"),Page.Page==TEXT("feats.html")&&Page.Fragment==TEXT("anchor")&&Page.SourceReference.Contains(TEXT("@5etools")));
 TestEqual(TEXT("Tooltip title is literal source text"),Tip.Tooltip,FString(TEXT("Literal {@spell Hidden|SYN}")));
 TestTrue(TEXT("Sixth class argument is navigation, separate from subclass identity"),Ref.TargetFragment==TEXT("2-0")&&Ref.TargetSelector.Category==Dnd5e::Category::Subclass&&Ref.TargetSelector.Name==TEXT("Path"));
 FDnd5eClassCatalog Catalog;TArray<FDnd5eDiagnostic> Issues;Catalog.ReplaceRecords(Result.Records,Issues);FDnd5eClassRecord Resolved;TArray<FDnd5eRecordId> Ids;
 TestTrue(TEXT("Navigation does not alter record resolution"),Catalog.ResolveReference(TEXT("class-content-test"),Ref,false,Resolved,Ids)==EDnd5eClassMatchStatus::Matched&&Resolved.ShortName==TEXT("Path"));
 FDnd5eAnnotationContent A;FDnd5eAbilityFormula Formula;
 TestTrue(TEXT("Save formula stores a base, proficiency term and ability alternatives"),UDnd5eContentLibrary::TryGetParagraph(R->Description[1],P)&&UDnd5eContentLibrary::TryGetAnnotation(P.Inlines[0],A)&&UDnd5eContentLibrary::TryGetAnnotationAbilityFormula(A,Formula)&&Formula.Base==8&&Formula.bAddProficiencyBonus&&Formula.Abilities.Num()==2&&!Formula.bUseSpellcastingAbility);
 const auto Snapshot=A;Formula.Abilities.Reset();FDnd5eAbilityFormula Again;UDnd5eContentLibrary::TryGetAnnotationAbilityFormula(A,Again);
 TestEqual(TEXT("Extracted formula is an independent value copy"),Again.Abilities.Num(),2);
 auto Wrong=A;Wrong.Kind=Dnd5e::Content::Annotation::DiceRoll;
 TestTrue(TEXT("Wrong annotation role resets the complete formula output"),!UDnd5eContentLibrary::TryGetAnnotationAbilityFormula(Wrong,Again)&&Again.Base==0&&!Again.bAddProficiencyBonus&&Again.Abilities.IsEmpty()&&!Again.bUseSpellcastingAbility);
 Wrong=A;Wrong.Value.Reset();TestFalse(TEXT("Empty inner storage is rejected"),UDnd5eContentLibrary::TryGetAnnotationAbilityFormula(Wrong,Again));
 TestTrue(TEXT("Contextual spellcasting ability is not guessed as an explicit ability"),UDnd5eContentLibrary::TryGetParagraph(R->Description[2],P)&&UDnd5eContentLibrary::TryGetAnnotation(P.Inlines[0],A)&&UDnd5eContentLibrary::TryGetAnnotationAbilityFormula(A,Formula)&&Formula.Base==0&&Formula.Abilities.IsEmpty()&&Formula.bUseSpellcastingAbility);
 FDnd5eSectionContent Item,Group;FDnd5eListContent List;FDnd5eTableContent Table;
 TestTrue(TEXT("Standalone item retains a heading and typed child Content"),UDnd5eContentLibrary::TryGetSection(R->Description[3],Item)&&!Item.Heading.IsEmpty()&&Item.Blocks.Num()==1&&R->Description[3].Metadata.SourceType==TEXT("item"));
 TestTrue(TEXT("Feature references inside lists remain typed children"),UDnd5eContentLibrary::TryGetList(R->Description[4],List)&&List.Items.Num()==1&&UDnd5eContentLibrary::TryGetParagraph(List.Items[0].Blocks[0],P)&&UDnd5eContentLibrary::TryGetReference(P.Inlines[0],Ref)&&Ref.bHasTargetRecordId);
 TestTrue(TEXT("Table generator hints preserve evidence without hiding cells"),UDnd5eContentLibrary::TryGetTable(R->Description[5],Table)&&Table.Rows.Num()==1&&R->Description[5].Metadata.AdditionalMetadataJson.Contains(TEXT("tableInclude"))&&R->Description[5].Metadata.AdditionalMetadataJson.Contains(TEXT("reprintedAs")));
 TestTrue(TEXT("Table groups preserve every ordered table"),UDnd5eContentLibrary::TryGetSection(R->Description[6],Group)&&Group.Blocks.Num()==2&&UDnd5eContentLibrary::TryGetTable(Group.Blocks[1],Table)&&R->Description[6].Metadata.SourceType==TEXT("tableGroup"));
 TestTrue(TEXT("Embedded stat block remains a reference request with publication and style evidence"),UDnd5eContentLibrary::TryGetBlockReference(R->Description[7],Ref)&&Ref.TargetSelector.Category==Dnd5e::Category::Item&&Ref.TargetSelector.SourceId==TEXT("SYN")&&R->Description[7].Metadata.Page.Number==7&&R->Description[7].Metadata.AdditionalMetadataJson.Contains(TEXT("narrow")));
 const auto Valid=UDnd5eContentValidationLibrary::ValidateContent(R->Header.RecordId,R->Description);
 TestTrue(TEXT("Typed tree validates without opaque leaves"),Valid.bValid&&Valid.Issues.IsEmpty());
 FDnd5eSpell Proxy;Proxy.Header=R->Header;Proxy.Description=R->Description;TArray<FDnd5eContentReferenceOccurrence> Occurrences;
 TestTrue(TEXT("Nested labels, feature lists and embedded stat blocks participate in collection"),UDnd5eSpellContentLibrary::CollectSpellReferences(Proxy,Occurrences,Issues)&&Occurrences.Num()==6&&Issues.IsEmpty());
 TestFalse(TEXT("Literal tooltip metadata does not invent a hidden spell reference"),Occurrences.ContainsByPredicate([](const auto& O){return O.Reference.TargetSelector.Name==TEXT("Hidden");}));
 const FString Preview=Dnd5eBrowserText::FormatDescription(R->Description).ToString();
 TestTrue(TEXT("Existing preview displays readable labels and formulas"),Preview.Contains(TEXT("feats"))&&Preview.Contains(TEXT("Maneuver save DC = 8 + Proficiency Bonus + Strength or Dexterity modifier"))&&Preview.Contains(TEXT("Invented Blade"))&&!Preview.Contains(TEXT("@5etools"))&&!Preview.Contains(TEXT("Hidden")));
 auto Invalid=R->Description;auto& F=Invalid[1].Payload.GetMutable<FDnd5eParagraphContent>().Inlines[0].Payload.GetMutable<FDnd5eAnnotationContent>().Value.GetMutable<FDnd5eAbilityFormula>();F.Abilities.Reset();
 TestFalse(TEXT("Native formulas without an ability source are rejected"),UDnd5eContentValidationLibrary::ValidateContent(R->Header.RecordId,Invalid).bValid);
 return !HasAnyErrors();
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FDnd5eClassContentRejectTest,"Dnd5e.Classes.Content.Malformed",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
void FDnd5eClassContentRejectTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{ for (const TCHAR* C:{TEXT("EmptyAbilities"),TEXT("UnknownAbility"),TEXT("MixedContext"),TEXT("WrongAttributeType"),TEXT("WrongGeneratorMetadata"),TEXT("InvalidGroupChild"),TEXT("InvalidGroupDiscriminator"),TEXT("MixedItemFields"),TEXT("MissingStatblockName"),TEXT("StatblockStyleType")}) { Names.Add(C);Commands.Add(C); } }
bool FDnd5eClassContentRejectTest::RunTest(const FString& Parameters)
{
 const TMap<FString,FString> Inputs={
  {TEXT("EmptyAbilities"),TEXT(R"({"type":"abilityDc","name":"Spell","attributes":[]})")},
  {TEXT("UnknownAbility"),TEXT(R"({"type":"abilityDc","name":"Spell","attributes":["unknown"]})")},
  {TEXT("MixedContext"),TEXT(R"({"type":"abilityDc","name":"Spell","attributes":["spellcasting","int"]})")},
  {TEXT("WrongAttributeType"),TEXT(R"({"type":"abilityAttackMod","name":"Spell","attributes":[1]})")},
  {TEXT("WrongGeneratorMetadata"),TEXT(R"({"type":"table","rows":[["Cell"]],"data":false})")},
  {TEXT("InvalidGroupChild"),TEXT(R"({"type":"tableGroup","tables":[{"type":"entries","entries":[]}]})")},
  {TEXT("InvalidGroupDiscriminator"),TEXT(R"({"type":"tableGroup","tables":[{"type":1}]})")},
  {TEXT("MixedItemFields"),TEXT(R"({"type":"item","entry":"One","entries":["Two"]})")},
  {TEXT("MissingStatblockName"),TEXT(R"({"type":"statblock","tag":"item","source":"SYN"})")},
  {TEXT("StatblockStyleType"),TEXT(R"({"type":"statblock","tag":"item","name":"Blade","style":false})")}
 };
 const auto R=FDnd5eJsonClassReader::ReadDocuments({ContentDocument(TEXT("[")+Inputs[Parameters]+TEXT("]"))});
 TestTrue(TEXT("Malformed known forms fail atomically with source context"),R.Status==EDnd5eJsonReadStatus::Failure&&R.Records.IsEmpty()&&R.Diagnostics.ContainsByPredicate([](const auto& D){return D.Severity==EDnd5eDiagnosticSeverity::Error&&!D.JsonPointer.IsEmpty();}));return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eClassContentFallbackTest,"Dnd5e.Classes.Content.UnknownFormsPreserved",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eClassContentFallbackTest::RunTest(const FString& Parameters)
{
 for (const FString Token:{TEXT("{@5etools Label|https://example.invalid/page.html}"),TEXT("{@5etools Label|../page.html}"),TEXT("{@tip Label}"),TEXT("{@inventedTag Keep all arguments|SYN}")})
 {
  const auto R=FDnd5eJsonClassReader::ReadDocuments({ContentDocument(TEXT("[\"")+Token+TEXT("\"]"))});const auto* F=Feature(R);
  FDnd5eParagraphContent P;FDnd5eUnsupportedContent U;
  TestTrue(TEXT("Unknown or unsupported inline shapes retain their complete token"),R.Status==EDnd5eJsonReadStatus::Success&&F&&UDnd5eContentLibrary::TryGetParagraph(F->Description[0],P)&&UDnd5eContentLibrary::TryGetUnsupportedInline(P.Inlines[0],U)&&U.SourceFragment==Token&&R.Diagnostics.ContainsByPredicate([](const auto& D){return D.Code==FName(TEXT("Dnd5e.Json.PreservedUnsupportedContent"));}));
 }
 const auto R=FDnd5eJsonClassReader::ReadDocuments({ContentDocument(TEXT(R"([{"type":"inventedBlock","entries":["Keep everything."]}])"))});const auto* F=Feature(R);FDnd5eUnsupportedContent U;
 TestTrue(TEXT("Unknown source block behavior remains explicit fallback data"),R.Status==EDnd5eJsonReadStatus::Success&&F&&UDnd5eContentLibrary::TryGetUnsupportedBlock(F->Description[0],U)&&U.SourceFragment.Contains(TEXT("Keep everything.")));
 return !HasAnyErrors();
}
#endif
