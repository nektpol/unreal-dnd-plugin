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
#include "Subsystems/Life/Dnd5eEditorLifeDatasetSubsystem.h"
#include "Dnd5eTags.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Subsystems/Origins/Dnd5eEditorOriginDatasetSubsystem.h"
#include "Readers/Bestiary/Dnd5eJsonCreatureCatalogLoader.h"
#include "Encounter/Dnd5eEncounterLibrary.h"
#include "Life/Dnd5eLifeLibrary.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eLifeSnapshotTest,"Dnd5e.Life.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eLifeSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eLifeRoot="),Root)) { AddInfo(TEXT("No local life root supplied."));return true; }
 const FString NS=TEXT("life-audit");
 TStrongObjectPtr<UDnd5eEditorLifeDatasetSubsystem> Session(NewObject<UDnd5eEditorLifeDatasetSubsystem>());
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
 TStrongObjectPtr<UDnd5eEditorClassDatasetSubsystem> ClassSession(NewObject<UDnd5eEditorClassDatasetSubsystem>());
 TStrongObjectPtr<UDnd5eEditorOriginDatasetSubsystem> OriginSession(NewObject<UDnd5eEditorOriginDatasetSubsystem>());
 if (!TestTrue(TEXT("Class catalog"),ClassSession->LoadSelection(FPaths::Combine(Root,TEXT("class")),NS,false).Status==EDnd5eJsonReadStatus::Success&&ClassSession->GetCatalog())) { return false; }
 if (!TestTrue(TEXT("Origin catalog"),OriginSession->LoadSelection(Root,NS,false).Status==EDnd5eJsonReadStatus::Success&&OriginSession->GetCatalog())) { return false; }
 TStrongObjectPtr<UDnd5eCreatureCatalogObject> CreaturesCatalog(NewObject<UDnd5eCreatureCatalogObject>());
 FDnd5eJsonCreatureCatalogLoadRequest Request;
 Request.DatasetRoot=FPaths::Combine(Root,TEXT("bestiary"));
 Request.DatasetNamespace=NS;
 Request.TemplateFile=TEXT("template.json");
 Request.bIncludeVersions=false;
 const auto Bestiary=FDnd5eJsonCreatureCatalogLoader::LoadCatalog(Request,CreaturesCatalog->GetMutableCatalog());
 if (!TestTrue(TEXT("Bestiary catalog"),Bestiary.Status==EDnd5eJsonReadStatus::Success)) { return false; }
 int32 HistoryLinks=0,CreatureLinks=0;
 int32 NameTables=0,NameRows=0,Zeroes=0,Classes=0,Backgrounds=0,Reasons=0,Extras=0,ExtraEntries=0,Trinkets=0,Subjects=0,Creatures=0;
 for (const auto& Id:Ids)
 {
  FDnd5eLifeRecord Record;
  if (!Catalog->TryGetRecord(Id,Record)) { AddError(TEXT("Missing life record"));return false; }
  TestFalse(TEXT("Serialized source evidence"),Record.SourceRecordJson.IsEmpty());
  const auto Category=Id.Category;
  Classes+=Category==Dnd5e::Life::ClassHistory;
  Backgrounds+=Category==Dnd5e::Life::BackgroundHistory;
  for (const auto& Section:Record.Sections)
  {
   if (Category==Dnd5e::Life::NameTable) { ++NameTables;NameRows+=Section.Entries.Num(); }
   else if (Category==Dnd5e::Life::Trinkets) { Trinkets+=Section.Entries.Num(); }
   else if (Section.bReasons) { Reasons+=Section.Entries.Num(); }
   else { ++Extras;ExtraEntries+=Section.Entries.Num(); }
   for (const auto& Entry:Section.Entries)
   {
    Zeroes+=Entry.bPercentileZero;
    for (int32 N=Entry.Minimum;N<=Entry.Maximum;++N)
    {
     FDnd5eLifeEntry Hit;
     TestTrue(TEXT("Lookup covers each roll or ordinal"),UDnd5eLifeLibrary::FindLifeEntry(Section,N,Hit)&&
      Hit.Minimum==Entry.Minimum&&Hit.Maximum==Entry.Maximum&&!Hit.Result.IsEmpty());
    }
   }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;
  TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Collect subject and inline links"),UDnd5eLifeLibrary::CollectLifeReferences(Record,Links,Issues));
  for (const auto& Link:Links)
  {
   if (Link.ContentPath==TEXT("/Subject"))
   {
    ++Subjects;
    const auto& Target=Link.Reference.TargetSelector;
    TestTrue(TEXT("Exact history target"),Target.Category==Dnd5e::Life::SubjectCategory(Category)&&Target.Name==Dnd5e::Life::SubjectName(Record.Identity)&&
     Target.bHasSource&&Target.SourceId==Record.Identity.SourceId);
    TArray<FDnd5eRecordId> Candidates;
    if (Category==Dnd5e::Life::ClassHistory) { ClassSession->GetCatalog()->MatchSelector(NS,Target,Candidates); }
    else { OriginSession->GetCatalog()->MatchSelector(NS,Target,Candidates); }
    if (Candidates.Num()==1) { ++HistoryLinks; }
    else { AddError(TEXT("Expected one history target for ")+Target.Name); }
   }
   if (Link.Reference.bHasTargetSelector&&Link.Reference.TargetSelector.Category==Dnd5e::Category::Creature) {
    ++Creatures;
    if (UDnd5eEncounterLibrary::FindEncounterCreatures(CreaturesCatalog.Get(),Link.Reference.TargetSelector).Num()==1) { ++CreatureLinks; }
   }
  }
 }
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};

 ReportValue(TEXT("Records"),Ids.Num()); TestEqual(TEXT("Records"),Ids.Num(),36);
 ReportValue(TEXT("NameTables"),NameTables); TestEqual(TEXT("NameTables"),NameTables,61);
 ReportValue(TEXT("NameRows"),NameRows); TestEqual(TEXT("NameRows"),NameRows,2822);
 ReportValue(TEXT("Zeroes"),Zeroes); TestEqual(TEXT("Zeroes"),Zeroes,55);
 ReportValue(TEXT("Classes"),Classes); TestEqual(TEXT("Classes"),Classes,12);
 ReportValue(TEXT("Backgrounds"),Backgrounds); TestEqual(TEXT("Backgrounds"),Backgrounds,13);
 ReportValue(TEXT("Reasons"),Reasons); TestEqual(TEXT("Reasons"),Reasons,150);
 ReportValue(TEXT("Extras"),Extras); TestEqual(TEXT("Extras"),Extras,38);
 ReportValue(TEXT("ExtraEntries"),ExtraEntries); TestEqual(TEXT("ExtraEntries"),ExtraEntries,244);
 ReportValue(TEXT("Trinkets"),Trinkets); TestEqual(TEXT("Trinkets"),Trinkets,100);
 ReportValue(TEXT("Subjects"),Subjects); TestEqual(TEXT("Subjects"),Subjects,25);
 ReportValue(TEXT("Creatures"),Creatures); TestEqual(TEXT("Creatures"),Creatures,2);
 ReportValue(TEXT("HistoryLinks"),HistoryLinks);
 ReportValue(TEXT("CreatureLinks"),CreatureLinks);
 TestEqual(TEXT("All history targets resolve uniquely"),HistoryLinks,25);
 TestEqual(TEXT("All creature references resolve uniquely"),CreatureLinks,2);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/LifeAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
