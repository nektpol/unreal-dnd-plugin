// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Dnd5eEncounterFixtures.h"
#include "Encounter/Dnd5eEncounterLibrary.h"
#include "Dnd5eTags.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eEncounterRollTest,"Dnd5e.Encounter.Reader.RangesAndLinks",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eEncounterRollTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eEncounterFixtures;
 TStrongObjectPtr<UDnd5eEncounterCatalogObject> Catalog(NewObject<UDnd5eEncounterCatalogObject>());
 const auto Loaded=UDnd5eJsonEncounterLibrary::BuildCatalog(Catalog.Get(),{First()});
 for (const auto& D:Loaded.Diagnostics) { AddInfo(D.JsonPointer+D.Message); }
 if (!TestEqual(TEXT("Two collections"),Loaded.Records.Num(),2)) { return false; }
 const auto& R=Loaded.Records[0];
 if (R.Tables.Num()!=1||R.Tables[0].Rows.Num()!=2) { AddError(TEXT("Missing rows"));return false; }
 const auto& B=R.Tables[0];
 TestTrue(TEXT("By namespace"),Catalog->QueryIds(TEXT("encounter-test")).Num()==2&&Catalog->QueryIds(TEXT("other")).IsEmpty());
 TestTrue(TEXT("Includes level endpoints"),UDnd5eEncounterLibrary::FindEncounterTables(R,1).Num()==1&&UDnd5eEncounterLibrary::FindEncounterTables(R,4).Num()==1);
 TestTrue(TEXT("Level cutoff"),UDnd5eEncounterLibrary::FindEncounterTables(R,5).IsEmpty());
 TestTrue(TEXT("Without restrictions"),UDnd5eEncounterLibrary::FindEncounterTables(Loaded.Records.Last(),20).Num()==1);
 FDnd5eEncounterRow Hit;
 TestTrue(TEXT("Maximum ordinary result"),UDnd5eEncounterLibrary::FindEncounterRow(B,99,Hit)&&Hit.Maximum==99&&!Hit.Attitude.IsEmpty());
 TestTrue(TEXT("Percentile zero means 100"),UDnd5eEncounterLibrary::FindEncounterRow(B,100,Hit)&&Hit.Minimum==100&&Hit.bPercentileZero);
 TestTrue(TEXT("Outside clears output"),!UDnd5eEncounterLibrary::FindEncounterRow(B,0,Hit)&&Hit.Result.IsEmpty());
 const auto& Other=Loaded.Records.Last().Tables[0];
 TestTrue(TEXT("Mixed dice"),!UDnd5eEncounterLibrary::FindEncounterRow(Other,1,Hit)&&UDnd5eEncounterLibrary::FindEncounterRow(Other,2,Hit)&&UDnd5eEncounterLibrary::FindEncounterRow(Other,20,Hit));
 TArray<FDnd5eDiagnostic> Issues;
 TArray<FDnd5eContentReferenceOccurrence> Links;
 if (!TestTrue(TEXT("Outcome and note references"),UDnd5eEncounterLibrary::CollectEncounterReferences(R,Links,Issues)&&Links.Num()==2)) { return false; }
 TestTrue(TEXT("Creature identity survives display override"),Links[0].Reference.TargetSelector.Category==Dnd5e::Category::Creature&&
  Links[0].Reference.TargetSelector.Name==TEXT("Guard")&&Links[0].Reference.TargetSelector.SourceId==TEXT("SYN"));
 TestTrue(TEXT("Footnote path"),Links[1].ContentPath.Contains(TEXT("/Footnotes/0/")));
 TStrongObjectPtr<UDnd5eCreatureCatalogObject> Empty(NewObject<UDnd5eCreatureCatalogObject>());
 TestTrue(TEXT("No loaded Bestiary"),UDnd5eEncounterLibrary::FindEncounterCreatures(nullptr,Links[0].Reference.TargetSelector).IsEmpty());
 TestTrue(TEXT("Missing creature remains unresolved"),UDnd5eEncounterLibrary::FindEncounterCreatures(Empty.Get(),Links[0].Reference.TargetSelector).IsEmpty());
 auto Extra=R;
 Extra.Tables.Add(Other);
 TestTrue(TEXT("Keep all eligible tables"),UDnd5eEncounterLibrary::FindEncounterTables(Extra,3).Num()==2);
 auto Broken=Loaded.Records;
 Broken[0].Tables[0].Rows[0].Maximum=98;
 TestFalse(TEXT("Direct catalog rejects gaps"),Catalog->ReplaceRecords(Broken,Issues));
 for (const TCHAR* Replacement:{TEXT("98"),TEXT("100"),TEXT("101")})
 {
  auto DocValue=First();
  DocValue.JsonText.ReplaceInline(TEXT("99,"),*(FString(Replacement)+TEXT(",")));
  const auto Bad=UDnd5eJsonEncounterLibrary::BuildCatalog(Catalog.Get(),{DocValue});
  TestTrue(TEXT("Malformed range retains old catalog"),Bad.Status==EDnd5eJsonReadStatus::Failure&&!Bad.Diagnostics.IsEmpty()&&Catalog->GetRecordCount()==2);
 }
 int32 Low,High;
 for (const TCHAR* Bad:{TEXT("d0"),TEXT("d10+"),TEXT("d20xyz"),TEXT("9999999d6"),TEXT("d8 - d6")})
 { TestFalse(TEXT("Invalid dice"),Dnd5e::Encounter::DiceBounds(Bad,Low,High)); }
 return !HasAnyErrors();
}
#endif
