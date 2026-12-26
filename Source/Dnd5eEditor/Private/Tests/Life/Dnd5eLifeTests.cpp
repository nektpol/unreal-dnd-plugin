// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Dnd5eLifeFixtures.h"
#include "Life/Dnd5eLifeLibrary.h"
#include "Dnd5eTags.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLifeRollTest,"Dnd5e.Life.Reader.NamesAndHistories",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eLifeRollTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eLifeFixtures;
 TStrongObjectPtr<UDnd5eLifeCatalogObject> Catalog(NewObject<UDnd5eLifeCatalogObject>());
 const auto Loaded=UDnd5eJsonLifeLibrary::BuildCatalog(Catalog.Get(),{First(),History()});
 for (const auto& D:Loaded.Diagnostics) { AddInfo(D.JsonPointer+D.Message); }
 if (!TestEqual(TEXT("Four independent categories"),Loaded.Records.Num(),4)) { return false; }
 const auto& Names=Loaded.Records[0];
 const auto& Career=Loaded.Records[1];
 const auto& Background=Loaded.Records[2];
 const auto& Trinkets=Loaded.Records.Last();
 if (Names.Sections.Num()!=2||Career.Sections.Num()!=3||Trinkets.Sections.IsEmpty()) { AddError(TEXT("Missing life sections"));return false; }
 const auto& Table=Names.Sections[0];
 FDnd5eLifeEntry E;
 TestTrue(TEXT("Inclusive interval"),UDnd5eLifeLibrary::FindLifeEntry(Table,38,E)&&E.Minimum==1&&E.Maximum==38);
 TestTrue(TEXT("Adjacent interval"),UDnd5eLifeLibrary::FindLifeEntry(Table,39,E)&&E.Minimum==39);
 TestTrue(TEXT("00 means 100"),UDnd5eLifeLibrary::FindLifeEntry(Table,100,E)&&E.bPercentileZero);
 TestTrue(TEXT("Reset outside die"),!UDnd5eLifeLibrary::FindLifeEntry(Table,0,E)&&E.Result.IsEmpty());
 TestFalse(TEXT("Reject oversized roll"),UDnd5eLifeLibrary::FindLifeEntry(Table,101,E));
 TestTrue(TEXT("Ordinal list"),Career.Sections[0].bReasons&&Career.Sections[0].DiceExpression.IsEmpty()&&UDnd5eLifeLibrary::FindLifeEntry(Career.Sections[0],2,E)&&E.Minimum==2);
 TestTrue(TEXT("Escaped pointer"),Career.Sections.ContainsByPredicate([](const auto& Group){return Group.Metadata.JsonPointer.EndsWith(TEXT("Promise~1Goal~0Plan"));}));
 TestTrue(TEXT("Different categories retain equal names"),Names.Header.RecordId!=Career.Header.RecordId&&Career.Header.RecordId!=Background.Header.RecordId);
 TestTrue(TEXT("Subject links"),Career.bHasSubject&&Career.Subject.Category==Dnd5e::Category::Class&&Background.Subject.Category==Dnd5e::Category::Background&&
  Career.Subject.SourceId==TEXT("SYN")&&!Trinkets.bHasSubject&&!Names.bHasSubject);
 TArray<FDnd5eDiagnostic> Issues;
 TArray<FDnd5eContentReferenceOccurrence> Links;
 TestTrue(TEXT("Typed class subject"),UDnd5eLifeLibrary::CollectLifeReferences(Career,Links,Issues)&&Links.Num()==1&&Links[0].ContentPath==TEXT("/Subject"));
 TestTrue(TEXT("Trinket reference"),UDnd5eLifeLibrary::CollectLifeReferences(Trinkets,Links,Issues)&&Links.Num()==1&&Links[0].Reference.TargetSelector.Category==Dnd5e::Category::Creature);
 const FString Scope=Names.Header.RecordId.DatasetNamespace;
 FDnd5eReferenceContent Reference;
 Reference.bHasTargetSelector=true;
 Reference.TargetSelector=Names.Identity;
 TArray<FDnd5eRecordId> Matches;
 FDnd5eLifeRecord Resolved;
 TestTrue(TEXT("Selector chooses only the requested category"),
  Catalog->ResolveReference(Scope,Reference,Resolved,Matches)==EDnd5eOptionMatchStatus::Matched&&
  Matches.Num()==1&&Resolved.Header.RecordId==Names.Header.RecordId);
 Reference.TargetSelector=Career.Subject;
 TestTrue(TEXT("Class links belong to the class catalog"),
  Catalog->ResolveReference(Scope,Reference,Resolved,Matches)==EDnd5eOptionMatchStatus::UnsupportedCategory&&
  Matches.IsEmpty()&&Resolved.Sections.IsEmpty());
 TestTrue(TEXT("Namespace isolation"),Catalog->QueryIds(TEXT("unrelated")).IsEmpty());
 FDnd5eRecordSelector Combined=Background.Identity;
 Combined.Name=TEXT("Guild Artisan (Guild Merchant)");
 Combined.SourceId=TEXT("PHB");
 TestTrue(TEXT("Combined PHB history links the base background"),Dnd5e::Life::SubjectName(Combined)==TEXT("Guild Artisan"));
 Combined.SourceId=TEXT("SYN");
 TestTrue(TEXT("Other publications retain literal names"),Dnd5e::Life::SubjectName(Combined)==Combined.Name);
 auto Percentile=First();
 Percentile.JsonText.ReplaceInline(TEXT("38,"),TEXT("99,"));
 Percentile.JsonText.ReplaceInline(TEXT("39,"),TEXT("0,"));
 const auto Single=FDnd5eJsonLifeReader::ReadDocuments({Percentile});
 TestTrue(TEXT("A single 00 row is the hundredth result"),Single.Records.Num()==1&&
  Single.Records[0].Sections[0].Entries.Last().Minimum==100&&Single.Records[0].Sections[0].Entries.Last().Maximum==100);
 const auto InvalidList=Doc(TEXT(R"json({"lifeBackground":[{"name":"Sample","source":"SYN","reasons":[42]}]})json"),TEXT("life.json"));
 const auto InvalidOther=Doc(TEXT(R"json({"lifeClass":[{"name":"Sample","source":"SYN","reasons":["Story"],"other":{"Place":"not an array"}}]})json"),TEXT("life.json"));
 const auto InvalidDie=Doc(First().JsonText.Replace(TEXT("d100"),TEXT("d6+d6")));
 const auto InvalidTable=Doc(First().JsonText.Replace(TEXT("d4"),TEXT("d6")));
 for (const auto& Input:{InvalidList,InvalidOther,InvalidDie,InvalidTable})
 {
  const auto Bad=UDnd5eJsonLifeLibrary::BuildCatalog(Catalog.Get(),{Input});
  TestTrue(TEXT("Malformed section leaves the catalog unchanged"),Bad.Status==EDnd5eJsonReadStatus::Failure&&
   !Bad.Diagnostics.IsEmpty()&&Bad.Records.IsEmpty()&&Catalog->GetRecordCount()==4);
 }
 auto Broken=Loaded.Records;
 Broken[0].Sections[0].Entries[0].Maximum=39;
 TestFalse(TEXT("Reject catalog overlap"),Catalog->ReplaceRecords(Broken,Issues));
 for (const TCHAR* Replacement:{TEXT("37"),TEXT("39"),TEXT("101")})
 {
  auto DocValue=First();
  DocValue.JsonText.ReplaceInline(TEXT("38,"),*(FString(Replacement)+TEXT(",")));
  const auto Bad=UDnd5eJsonLifeLibrary::BuildCatalog(Catalog.Get(),{History(),DocValue});
  TestTrue(TEXT("Bad input preserves published catalog"),Bad.Status==EDnd5eJsonReadStatus::Failure&&!Bad.Diagnostics.IsEmpty()&&Catalog->GetRecordCount()==4);
 }
 const auto Duplicate=UDnd5eJsonLifeLibrary::BuildCatalog(Catalog.Get(),{First(),Doc(First().JsonText,TEXT("second.json"))});
 TestTrue(TEXT("Duplicate publication retains previous records"),Duplicate.Status==EDnd5eJsonReadStatus::Failure&&Catalog->GetRecordCount()==4);
 return !HasAnyErrors();
}
#endif
