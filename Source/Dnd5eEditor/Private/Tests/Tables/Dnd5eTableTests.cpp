// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Dnd5eTableFixtures.h"
#include "Tables/Dnd5eTableLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"
#include "Content/Dnd5eTablePresentation.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eTableImportTest,"Dnd5e.Tables.Reader.GroupsAndReferences",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eTableImportTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eTableFixtures;
 using Status=EDnd5eOptionMatchStatus;
 const FString NS=TEXT("table-test");
 TStrongObjectPtr<UDnd5eTableCatalogObject> C(NewObject<UDnd5eTableCatalogObject>());
 const auto Result=UDnd5eJsonTableLibrary::BuildCatalog(C.Get(),{First(),Later()});
 for (const auto& Issue:Result.Diagnostics)
 { if (Issue.Severity==EDnd5eDiagnosticSeverity::Error) { AddError(Issue.JsonPointer+TEXT(" ")+Issue.Message); } }
 if (!TestTrue(TEXT("Two documents"),Result.Status==EDnd5eJsonReadStatus::Success&&Result.Records.Num()==4)) { return false; }
 const auto& R=Result.Records[0];
 const auto& G=Result.Records.Last();
 TestTrue(TEXT("Chapter position"),R.Chapter.Index==1&&R.Chapter.OrdinalIdentifier==TEXT("2"));
 TestTrue(TEXT("Group order and section"),G.Kind==EDnd5eTableKind::Group&&G.Tables.Num()==2&&
  G.Tables[0].SectionIndex==1&&G.Tables[0].Path.Num()==1&&G.Tables[0].Path[0].Page.Number==4&&G.Tables[0].Page.Number==5);
 FDnd5eTableContent Grid;
 if (!TestTrue(TEXT("Shared payload"),R.Tables.Num()==1&&UDnd5eContentLibrary::TryGetTable(R.Tables[0].Content,Grid)&&
     Grid.HeaderRows.Num()==1&&Grid.Rows.Num()==2&&Grid.Rows[0].Cells.Num()==2)) { return false; }
 TestTrue(TEXT("Styled row"),Grid.Rows[1].Presentation.HasTagExact(Dnd5e::Content::Presentation::IndentFirstCell));
 const auto& FirstCell=Grid.Rows[0].Cells[0];
 TestTrue(TEXT("Range remains typed"),FirstCell.bHasRollRange&&FirstCell.RollRange.Minimum==1&&FirstCell.RollRange.Maximum==3);
 TestTrue(TEXT("Filter by kind"),C->QueryIds(NS,EDnd5eTableKind::Group).Num()==1&&C->QueryIds(NS,EDnd5eTableKind::Table).Num()==3);
 TArray<FDnd5eContentReferenceOccurrence> Links;
 TArray<FDnd5eDiagnostic> Issues;
 if (!TestTrue(TEXT("Cell and reprint"),UDnd5eTableLibrary::CollectTableReferences(R,Links,Issues)&&Links.Num()==3)) { return false; }
 TestTrue(TEXT("Empty item suffix preserves selector"),Links[1].Reference.TargetSelector.Category==Dnd5e::Category::Item&&
  Links[1].Reference.TargetSelector.Name==TEXT("Example")&&!Links[1].Reference.TargetSelector.bHasSource);
 TArray<FDnd5eRecordId> Candidates;
 FDnd5eTableRecord Target;
 TestTrue(TEXT("Cell navigation"),C->ResolveReference(NS,Links[0].Reference,Target,Candidates)==Status::Matched&&Target.Identity.Name==TEXT("South"));
 TestTrue(TEXT("Reprint navigation"),C->ResolveReference(NS,Links[2].Reference,Target,Candidates)==Status::Matched&&Target.Identity.SourceId==TEXT("NEW"));
 auto Selector=R.Identity;
 Selector.bHasSource=false;
 Selector.SourceId.Reset();
 TestTrue(TEXT("Missing publication"),C->MatchSelector(NS,Selector,Candidates)==Status::MissingSource&&Candidates.Num()==2);
 TestTrue(TEXT("Namespace isolation"),C->QueryIds(TEXT("other"),EDnd5eTableKind::Unspecified).IsEmpty());
 const auto Plain=FDnd5eJsonTableReader::ReadDocuments({First()});
 TestTrue(TEXT("Optional generated data"),Plain.Records.Num()==2);
 return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eTableFailureTest,"Dnd5e.Tables.Reader.FailuresAndRetention",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eTableFailureTest::RunTest(const FString& Parameters)
{
 using namespace Dnd5eTableFixtures;
 TStrongObjectPtr<UDnd5eTableCatalogObject> C(NewObject<UDnd5eTableCatalogObject>());
 const auto Good=UDnd5eJsonTableLibrary::BuildCatalog(C.Get(),{First()});
 if (!TestEqual(TEXT("Baseline"),Good.Records.Num(),2)) { return false; }
 const auto Reject=[&](const TCHAR* From,const TCHAR* To)
 {
  auto Broken=First();
  TestTrue(TEXT("Fixture changed"),Broken.JsonText.ReplaceInline(From,To,ESearchCase::CaseSensitive)>0);
  const auto Bad=UDnd5eJsonTableLibrary::BuildCatalog(C.Get(),{Broken});
  TestTrue(From,Bad.Status==EDnd5eJsonReadStatus::Failure&&Bad.Records.IsEmpty()&&!Bad.Diagnostics.IsEmpty()&&
   !Bad.Diagnostics.Last().JsonPointer.IsEmpty()&&C->GetRecordCount()==2);
 };
 Reject(TEXT("South"),TEXT("North"));
 Reject(TEXT("North|NEW"),TEXT("North|SYN"));
 Reject(TEXT("North|NEW"),TEXT("North"));
 Reject(TEXT("\"index\":1"),TEXT("\"index\":-1"));
 Reject(TEXT("\"min\":1"),TEXT("\"min\":6"));
 Reject(TEXT("[[\"Warm air\"]]"),TEXT("[]"));
 auto Broken=Later();
 Broken.JsonText.ReplaceInline(TEXT("\"type\":\"table\""),TEXT("\"type\":\"tableGroup\""));
 const auto Bad=UDnd5eJsonTableLibrary::BuildCatalog(C.Get(),{First(),Broken});
 TestTrue(TEXT("Atomic group failure"),Bad.Records.IsEmpty()&&C->GetRecordCount()==2);
 TArray<FDnd5eDiagnostic> Issues;
 auto Records=Good.Records;
 Records[0].Tables.Reset();
 TestFalse(TEXT("Reject empty bounds"),C->ReplaceRecords(Records,Issues));
 TestFalse(TEXT("Reject duplicates"),C->ReplaceRecords({Good.Records[0],Good.Records[0]},Issues));
 TestEqual(TEXT("Atomic catalog"),C->GetRecordCount(),2);
 return !HasAnyErrors();
}
#endif
