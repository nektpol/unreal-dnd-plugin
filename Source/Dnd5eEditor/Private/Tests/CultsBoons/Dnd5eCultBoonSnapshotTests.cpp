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
#include "Subsystems/CultsBoons/Dnd5eEditorCultBoonDatasetSubsystem.h"
#include "Readers/Deities/Dnd5eJsonDeityLibrary.h"
#include "CultsBoons/Dnd5eCultBoonLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eCultBoonSnapshotTest,"Dnd5e.CultsBoons.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eCultBoonSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,DeityRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eCultsBoonsRoot="),Root)) { AddInfo(TEXT("No local cults and boons root supplied."));return true; }
 const FString NS=TEXT("cults-boons-audit");
 using Kind=EDnd5eCultBoonKind;
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eDeityCatalogObject> Deities;
 if (FParse::Value(FCommandLine::Get(),TEXT("Dnd5eDeitiesRoot="),DeityRoot))
 {
  Deities.Reset(NewObject<UDnd5eDeityCatalogObject>());
  if (!TestTrue(TEXT("Deity catalog"),UDnd5eJsonDeityLibrary::LoadCatalog(Deities.Get(),DeityRoot,NS).Status==EDnd5eJsonReadStatus::Success)) { return false; }
 }
 TStrongObjectPtr<UDnd5eEditorCultBoonDatasetSubsystem> Session(NewObject<UDnd5eEditorCultBoonDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS);
 int32 Notices=0;
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Code==TEXT("Dnd5e.CultsBoons.ReprintCategory"))
  { ++Notices;TestTrue(TEXT("Located reprint notice"),D.Severity==EDnd5eDiagnosticSeverity::Info&&D.JsonPointer.EndsWith(TEXT("/tag"))); }
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.CultsBoons.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,Kind::Unspecified);
 const int32 Cults=Catalog->QueryIds(NS,Kind::Cult).Num(),Boons=Catalog->QueryIds(NS,Kind::Boon).Num();
 int32 Goals=0,Cultists=0,Ability=0,Signatures=0,Spells=0,Creatures=0,Citations=0,References=0,Omitted=0;
 int32 Reprints=0,Retagged=0,Prior=0,Resolved=0,Preserved=0,DeityLinks=0;
 TSet<FString> Sources,Types;
 for (const auto& Id:Ids)
 {
  FDnd5eCultBoonRecord R;
  if (!TestTrue(TEXT("ID round trip"),Catalog->TryGetRecord(Id,R)&&R.Header.RecordId==Id)) { continue; }
  Sources.Add(R.Identity.SourceId);Types.Add(R.Classification);Citations+=R.OtherSources.Num();Preserved+=R.PreservedFields.Num();
  Goals+=!R.Goal.IsEmpty();Cultists+=!R.TypicalCultists.IsEmpty();Ability+=!R.AbilityAdjustment.IsEmpty();Signatures+=!R.SignatureSpells.IsEmpty();
  Prior+=Catalog->FindPriorPrintings(Id).Num();Reprints+=R.Reprints.Num();
  for (const auto& Link:R.Reprints) { Retagged+=Link.SourceTag==TEXT("boon")&&Link.Target.Category==Dnd5e::Category::Cult; }
  const auto Preview=[&](const FString& Value)
  {
   TestTrue(*R.Header.DisplayName,!Value.IsEmpty()&&!Value.Contains(TEXT("{@"))&&!Value.Contains(TEXT("[See typed details]"))&&!Value.Contains(TEXT("[Annotation]")));
  };
  Preview(Dnd5eBrowserText::FormatDescription(R.Description).ToString());
  for (const auto* Values:{&R.Goal,&R.TypicalCultists,&R.AbilityAdjustment,&R.SignatureSpells})
  { if (!Values->IsEmpty()) { Preview(Dnd5eBrowserText::FormatInlines(*Values)); } }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(*(R.Header.DisplayName+TEXT(" links")),UDnd5eCultBoonLibrary::CollectCultBoonReferences(R,Links,Issues)&&Issues.IsEmpty());
  References+=Links.Num();
  for (const auto& Link:Links)
  {
   TArray<FDnd5eRecordId> Candidates;
   const auto& Ref=Link.Reference;const auto& S=Ref.TargetSelector;
   Omitted+=!S.bHasSource;
   if (Link.ContentPath.StartsWith(TEXT("/SignatureSpells/")))
   {
    ++Spells;TestTrue(TEXT("Signature spell source omitted"),S.Category==Dnd5e::Category::Spell&&!S.bHasSource&&!Ref.bHasTargetRecordId);
   }
   if (Link.ContentPath.StartsWith(TEXT("/TypicalCultists/")))
   { ++Creatures;TestTrue(TEXT("Typical cultist reference"),S.Category==Dnd5e::Category::Creature); }
   if (S.Category==Dnd5e::Category::Deity&&Deities.IsValid())
   {
    FDnd5eDeityRecord Target;
    if (TestTrue(TEXT("Explicit deity link"),Deities->ResolveReference(NS,Ref,Target,Candidates)==Match::Matched)) { ++DeityLinks; }
   }
   if (Link.ContentPath.StartsWith(TEXT("/Reprints/")))
   {
    FDnd5eCultBoonRecord Target;
    if (TestTrue(TEXT("Reprint resolves"),Catalog->ResolveReference(NS,Ref,Target,Candidates)==Match::Matched&&Candidates.Num()==1))
    {
     ++Resolved;
     TestTrue(TEXT("Correct category and reverse link"),Target.Kind==Kind::Cult&&Catalog->FindPriorPrintings(Target.Header.RecordId).Contains(Id));
    }
   }
  }
 }
 TestTrue(TEXT("All publications"),Ids.Num()==42&&Cults==30&&Boons==12&&Sources.Num()==4&&Types.Num()==4&&Preserved==0);
 TestTrue(TEXT("Typed fields"),Goals==9&&Cultists==10&&Ability==8&&Signatures==18&&Citations==4);
 TestTrue(TEXT("Reference coverage"),References==201&&Spells==65&&Creatures==77&&Omitted==184&&(!Deities.IsValid()||DeityLinks==1));
 TestTrue(TEXT("All reprints in both directions"),Reprints==10&&Resolved==10&&Prior==10&&Notices==9&&Retagged==9);
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};
 ReportValue(TEXT("Cults"),Cults);ReportValue(TEXT("Boons"),Boons);ReportValue(TEXT("Publications"),Sources.Num());
 ReportValue(TEXT("Classifications"),Types.Num());ReportValue(TEXT("Goals"),Goals);ReportValue(TEXT("TypicalCultists"),Cultists);
 ReportValue(TEXT("AbilityAdjustments"),Ability);ReportValue(TEXT("SignatureSpellLists"),Signatures);ReportValue(TEXT("SignatureSpells"),Spells);
 ReportValue(TEXT("CultistReferences"),Creatures);ReportValue(TEXT("Citations"),Citations);ReportValue(TEXT("References"),References);
 ReportValue(TEXT("OmittedSources"),Omitted);ReportValue(TEXT("DeityLinksResolved"),DeityLinks);
 ReportValue(TEXT("Reprints"),Reprints);ReportValue(TEXT("ReprintsResolved"),Resolved);ReportValue(TEXT("PriorPrintings"),Prior);
 ReportValue(TEXT("BoonTagsWithCultTargets"),Retagged);ReportValue(TEXT("PreservedFields"),Preserved);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/CultBoonAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
