// Developed by Neko Creative Technologies
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/GarbageCollection.h"
#include "Subsystems/Loot/Dnd5eEditorLootDatasetSubsystem.h"
#include "Loot/Dnd5eLootLibrary.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLootSnapshotTest,"Dnd5e.Loot.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eLootSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eLootRoot="),Root)) { AddInfo(TEXT("No local loot root supplied."));return true; }
 const FString NS=TEXT("loot-audit");
 TStrongObjectPtr<UDnd5eEditorLootDatasetSubsystem> Session(NewObject<UDnd5eEditorLootDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error)
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,EDnd5eLootKind::Unspecified);
 int32 Rows=0,Children=0,Choices=0,Items=0,Levels=0,Options=0,Reprints=0,Grants=0;
 for (const auto& Id:Ids)
 {
  FDnd5eLootRecord R;
  if (!Catalog->TryGetRecord(Id,R)) { AddError(TEXT("Missing record"));return false; }
  Rows+=R.Rows.Num();
  Grants+=R.BaseGrants.Num();
  for (const auto& G:R.BaseGrants)
  {
   Options+=G.TypeTable.Num();
   if (G.TypeTable.IsEmpty()) { continue; }
   for (int32 Roll=1;Roll<=100;++Roll)
   {
    FDnd5eLootTypeOption Option;
    TestTrue(TEXT("Dragon grant roll resolves"),UDnd5eLootLibrary::FindLootType(G,Roll,Option)&&Option.Minimum<=Roll&&Option.Maximum>=Roll);
   }
  }
  for (const auto& Row:R.Rows)
  {
   FDnd5eLootRow Result;
   for (int32 Roll=Row.Result.Minimum;Roll<=Row.Result.Maximum;++Roll)
   {
    TestTrue(TEXT("Direct roll resolves to owning interval"),UDnd5eLootLibrary::FindLootRow(R,Roll,Result)&&Result.Result.Minimum==Row.Result.Minimum);
   }
   for (const auto& Sub:Row.Subtable)
   {
    FDnd5eLootEntry Entry;
    for (int32 Roll=Sub.Minimum;Roll<=Sub.Maximum;++Roll)
    {
     TestTrue(TEXT("Nested roll resolves to owning interval"),UDnd5eLootLibrary::FindLootSubrow(Row,Roll,Entry)&&Entry.Minimum==Sub.Minimum);
    }
   }
   Children+=Row.Subtable.Num();
   Grants+=Row.Grants.Num();
   for (const auto& G:Row.Grants) { Options+=G.TypeTable.Num(); }
   Choices+=Row.Result.Choice.Kind!=EDnd5eLootChoiceKind::None;
   Items+=Row.Result.Choice.Items.Num();
   Levels+=Row.Result.SpellLevel>=0;
  }
  for (const auto& Link:R.Reprints)
  {
   TArray<FDnd5eRecordId> Candidates;
   TestTrue(TEXT("Qualified reprint resolves"),Catalog->MatchSelector(NS,Link,Candidates)==EDnd5eOptionMatchStatus::Matched&&Candidates.Num()==1);
   ++Reprints;
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;
  TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Collect references"),UDnd5eLootLibrary::CollectLootReferences(R,Links,Issues));
 }
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};

 ReportValue(TEXT("Records"),Ids.Num()); TestEqual(TEXT("Records"),Ids.Num(),76);
 ReportValue(TEXT("Rows"),Rows); TestEqual(TEXT("Rows"),Rows,1280);
 ReportValue(TEXT("Children"),Children); TestEqual(TEXT("Children"),Children,14);
 ReportValue(TEXT("Choices"),Choices); TestEqual(TEXT("Choices"),Choices,172);
 ReportValue(TEXT("Items"),Items); TestEqual(TEXT("Items"),Items,299);
 ReportValue(TEXT("Levels"),Levels); TestEqual(TEXT("Levels"),Levels,12);
 ReportValue(TEXT("Options"),Options); TestEqual(TEXT("Options"),Options,60);
 ReportValue(TEXT("Reprints"),Reprints); TestEqual(TEXT("Reprints"),Reprints,11);
 ReportValue(TEXT("Grants"),Grants); TestEqual(TEXT("Grants"),Grants,217);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/LootAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
