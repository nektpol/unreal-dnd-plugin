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
#include "Subsystems/Encounter/Dnd5eEditorEncounterDatasetSubsystem.h"
#include "Dnd5eTags.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureCatalogLoader.h"
#include "Encounter/Dnd5eEncounterLibrary.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eEncounterSnapshotTest,"Dnd5e.Encounter.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eEncounterSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eEncounterRoot="),Root)) { AddInfo(TEXT("No local encounter root supplied."));return true; }
 const FString NS=TEXT("encounter-audit");
 TStrongObjectPtr<UDnd5eEditorEncounterDatasetSubsystem> Session(NewObject<UDnd5eEditorEncounterDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error)
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS);
 TStrongObjectPtr<UDnd5eCreatureCatalogObject> CreaturesCatalog(NewObject<UDnd5eCreatureCatalogObject>());
 FDnd5eJsonCreatureCatalogLoadRequest Request;
 Request.DatasetRoot=FPaths::Combine(Root,TEXT("bestiary"));
 Request.DatasetNamespace=TEXT("encounter-bestiary");
 Request.TemplateFile=TEXT("template.json");
 Request.bIncludeVersions=false;
 const auto Bestiary=FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request,CreaturesCatalog->GetMutableCatalog());
 if (!TestTrue(TEXT("Local Bestiary ready"),Bestiary.Status==EDnd5eJsonReadStatus::Success&&Bestiary.CreatureCount>0)) { return false; }
 int32 Resolved=0,Missing=0,Ambiguous=0;
 int32 Rows=0,Tables=0,Levels=0,Notes=0,Attitudes=0,Creatures=0;
 for (const auto& Id:Ids)
 {
  FDnd5eEncounterRecord R;
  if (!Catalog->TryGetRecord(Id,R)) { AddError(TEXT("Missing encounter"));return false; }
  Tables+=R.Tables.Num();
  for (const auto& B:R.Tables)
  {
   Levels+=B.MinLevel>0;
   Rows+=B.Rows.Num();
   Notes+=B.Footnotes.Num();
   for (const auto& Row:B.Rows)
   {
    Attitudes+=!Row.Attitude.IsEmpty();
    for (int32 Roll=Row.Minimum;Roll<=Row.Maximum;++Roll)
    {
     FDnd5eEncounterRow Hit;
     TestTrue(TEXT("Every outcome maps to its declared interval"),UDnd5eEncounterLibrary::FindEncounterRow(B,Roll,Hit)&&Hit.Minimum==Row.Minimum);
    }
   }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;
  TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Collect references"),UDnd5eEncounterLibrary::CollectEncounterReferences(R,Links,Issues));
  for (const auto& Link:Links)
  {
   if (Link.Reference.bHasTargetSelector&&Link.Reference.TargetSelector.Category==Dnd5e::Category::Creature)
   {
    ++Creatures;
    const auto Matches=UDnd5eEncounterLibrary::FindEncounterCreatures(CreaturesCatalog.Get(),Link.Reference.TargetSelector);
    if (Matches.Num()==1) { ++Resolved; }
    else if (Matches.IsEmpty()) { ++Missing; }
    else { ++Ambiguous; }
   }
  }
 }
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};

 ReportValue(TEXT("Collections"),Ids.Num()); TestEqual(TEXT("Collections"),Ids.Num(),42);
 ReportValue(TEXT("Tables"),Tables); TestEqual(TEXT("Tables"),Tables,93);
 ReportValue(TEXT("Rows"),Rows); TestEqual(TEXT("Rows"),Rows,2299);
 ReportValue(TEXT("Levels"),Levels); TestEqual(TEXT("Levels"),Levels,48);
 ReportValue(TEXT("Attitudes"),Attitudes); TestEqual(TEXT("Attitudes"),Attitudes,59);
 ReportValue(TEXT("Notes"),Notes); TestEqual(TEXT("Notes"),Notes,10);
 ReportValue(TEXT("Creatures"),Creatures); TestEqual(TEXT("Creatures"),Creatures,2568);
 ReportValue(TEXT("Unique matches"),Resolved);
 ReportValue(TEXT("Missing"),Missing);
 ReportValue(TEXT("Multiple"),Ambiguous);
 TestTrue(TEXT("Bestiary links resolve"),Resolved==Creatures&&Missing==0&&Ambiguous==0);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/EncounterAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
