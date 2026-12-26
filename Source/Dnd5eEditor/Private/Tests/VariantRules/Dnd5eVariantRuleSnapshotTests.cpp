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
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Rules/Dnd5eRuleDefinitionLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Publications/Dnd5ePublicationArtwork.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"

namespace Dnd5eVariantRuleAudit
{
 void Tables(const TArray<FDnd5eContentBlock>& Blocks,int32& Count,int32& Rows)
 {
  for (const auto& Block:Blocks)
  {
   if (const auto* Section=Block.Payload.GetPtr<FDnd5eSectionContent>()) { Tables(Section->Blocks,Count,Rows); }
   else if (const auto* Table=Block.Payload.GetPtr<FDnd5eTableContent>()) { ++Count;Rows+=Table->Rows.Num(); }
  }
 }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVariantRuleSnapshotTest,"Dnd5e.VariantRules.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVariantRuleSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eVariantRulesRoot="),Root)) { AddInfo(TEXT("No local variant rules root supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eVariantRulesArtworkRoot="),ArtRoot);
 const FString NS=TEXT("variant-rules-audit");
 using Match=EDnd5eRuleDefinitionMatchStatus;
 using Kind=EDnd5eVariantRuleType;
 TStrongObjectPtr<UDnd5eEditorVariantRuleDatasetSubsystem> Session(NewObject<UDnd5eEditorVariantRuleDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();auto* Hazards=Session->GetHazards();
 if (!TestTrue(TEXT("Atomic local load"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Hazards&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,Dnd5e::Category::Rule,TEXT(""),TEXT(""));
 int32 Tables=0,Rows=0,Citations=0,References=0,Resolved=0,Omitted=0,Reprints=0,Prior=0,HazardLinks=0,Missing=0,Newer=0;
 int32 Plates=0,Decoded=0,Entries=0,Sections=0,Illustrated=0;
 TMap<Kind,int32> Kinds;TSet<FString> Sources,Files;
 const auto Decode=[&](const FDnd5eMediaReference& Media)
 {
  if (Files.Contains(Media.RelativePath)) { return; }
  Files.Add(Media.RelativePath);
  if (!bArtwork) { return; }
  const auto Art=Dnd5eBrowserArtwork::LoadLocal(Media,ArtRoot,320);
  if (TestTrue(*Media.RelativePath,Art.IsValid()&&Art->Texture.IsValid()&&Art->Texture->GetSizeX()>0&&Art->Texture->GetSizeY()>0)) { ++Decoded; }
 };
 for (const auto& Id:Ids)
 {
  FDnd5eRuleDefinition R;FDnd5eVariantRuleDetails D;
  if (!TestTrue(TEXT("Variant details"),Catalog->TryGetDefinition(Id,R)&&R.Header.RecordId==Id&&UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails(R,D))) { continue; }
  Sources.Add(R.Header.Provenance[0].SourceId);++Kinds.FindOrAdd(D.RuleType);
  Entries+=D.Layout==EDnd5eVariantRuleLayout::Entries;Sections+=D.Layout==EDnd5eVariantRuleLayout::Section;
  Citations+=R.AdditionalSources.Num();Prior+=Catalog->FindPriorPrintings(Id).Num();
  Dnd5eVariantRuleAudit::Tables(R.Description,Tables,Rows);
  const auto Preview=Dnd5eBrowserText::FormatDescription(R.Description).ToString();
  TestTrue(*R.Header.DisplayName,!Preview.IsEmpty()&&!Preview.Contains(TEXT("{@"))&&!Preview.Contains(TEXT("[See typed details"))&&!Preview.Contains(TEXT("[Annotation]")));
  TArray<FDnd5eContentBlock> Images;Dnd5ePublicationArtwork::Illustrations(R.Description,Images);
  Plates+=Images.Num();Illustrated+=!Images.IsEmpty();
  for (const auto& Block:Images)
  {
   FDnd5eImageContent Image;
   if (TestTrue(TEXT("Typed art"),UDnd5eContentLibrary::TryGetImage(Block,Image))) { Decode(Image.Resource); }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(*(R.Header.DisplayName+TEXT(" links")),UDnd5eRuleDefinitionLibrary::CollectVariantRuleReferences(R,Links,Issues)&&Issues.IsEmpty());
  References+=Links.Num();
  for (const auto& Link:Links)
  {
   const auto& Ref=Link.Reference;const auto& Target=Ref.TargetSelector;
   const bool bReprint=Link.ContentPath.StartsWith(TEXT("/ReprintSelectors/"));
   Reprints+=bReprint;
   TArray<FDnd5eRecordId> Candidates;
   if (bReprint&&Target.Category==Dnd5e::Category::Hazard)
   {
    FDnd5eTrapHazardRecord H;
    if (TestTrue(TEXT("Hazard reprint"),Hazards->ResolveReference(NS,Ref,H,Candidates)==EDnd5eOptionMatchStatus::Matched&&!H.Description.IsEmpty())) { ++HazardLinks; }
    continue;
   }
   if (Target.Category!=Dnd5e::Category::Rule) { continue; }
   FDnd5eRuleDefinition Related;
   const auto Status=Catalog->ResolveReference(NS,Ref,Related,Candidates);
   if (bReprint)
   {
    if (Status==Match::NoMatch&&Target.SourceId==TEXT("XDMG")) { ++Missing; }
    else if (TestTrue(TEXT("Reverse printing"),Status==Match::Matched&&Catalog->FindPriorPrintings(Related.Header.RecordId).Contains(Id))) { ++Newer; }
   }
   else if (Target.bHasSource)
   {
    if (TestTrue(*Target.Name,Ref.bHasTargetRecordId&&Status==Match::Matched&&Candidates.Num()==1)) { ++Resolved; }
   }
   else if (TestTrue(TEXT("Missing publication stays omitted"),!Ref.bHasTargetRecordId&&Status==Match::MissingSource)) { ++Omitted; }
  }
 }
 TestTrue(TEXT("All variant rule publications"),Ids.Num()==231&&Sources.Num()==15&&Citations==5&&Sections==28&&Entries==17);
 TestTrue(TEXT("Rule types"),Kinds.FindRef(Kind::Core)==115&&Kinds.FindRef(Kind::Optional)==43&&Kinds.FindRef(Kind::Variant)==17&&
  Kinds.FindRef(Kind::VariantOptional)==16&&Kinds.FindRef(Kind::Unspecified)==40);
 TestTrue(TEXT("All authored tables"),Tables==188&&Rows==1138);
 TestTrue(TEXT("All references and inline rule links"),References==1108&&Resolved==200&&Omitted==4);
 TestTrue(TEXT("Reprints"),Reprints==13&&Newer==2&&Prior==2&&HazardLinks==2&&Missing==9);
 TestTrue(TEXT("Art"),Illustrated==7&&Plates==11&&Files.Num()==11&&(!bArtwork||Decoded==11));

 // When the full rules root is supplied, check all five default files alongside variant rules.
 FDnd5eJsonRuleDefinitionLoadRequest Request;Request.DatasetRoot=Root;Request.DatasetNamespace=NS;
 FString RulesRoot;
 const bool bAll=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eRulesRoot="),RulesRoot)&&FPaths::IsSamePath(RulesRoot,Root);
 if (!bAll) { Request.Files={TEXT("actions.json")}; }
 Request.Files.Add(TEXT("variantrules.json"));
 TStrongObjectPtr<UDnd5eRuleDefinitionCatalogObject> Mixed(NewObject<UDnd5eRuleDefinitionCatalogObject>());
 const auto Result=UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Mixed.Get(),Request);
 TestEqual(TEXT("All selected definitions coexist"),Result.Definitions.Num(),bAll?594:279);
 int32 ExplicitActions=0,UnqualifiedActions=0,ActionReprints=0;
 for (const auto& R:Result.Definitions)
 {
  if (R.Header.RecordId.Category!=Dnd5e::Category::Action) { continue; }
  FDnd5eActionDefinitionDetails A;TArray<FDnd5eRecordId> Matches;
  if (UDnd5eRuleDefinitionLibrary::TryGetActionDefinitionDetails(R,A)&&A.bHasVariantRule)
  {
   const auto Status=Mixed->MatchSelector(NS,A.VariantRule,Matches);
   ExplicitActions+=Status==Match::Matched;UnqualifiedActions+=Status==Match::MissingSource;
  }
  for (const auto& Link:R.Relationships)
  {
   if (Link.bHasTargetRecord&&Link.TargetRecordId.Category==Dnd5e::Category::Rule&&Mixed->FindPriorPrintings(Link.TargetRecordId).Contains(R.Header.RecordId)) { ++ActionReprints; }
  }
 }
 TestTrue(TEXT("Action integration"),Result.Status==EDnd5eJsonReadStatus::Success&&ExplicitActions==1&&UnqualifiedActions==7&&ActionReprints==2);
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};
 ReportValue(TEXT("Rules"),Ids.Num());ReportValue(TEXT("Publications"),Sources.Num());ReportValue(TEXT("AdditionalCitations"),Citations);
 ReportValue(TEXT("Core"),Kinds.FindRef(Kind::Core));ReportValue(TEXT("Optional"),Kinds.FindRef(Kind::Optional));ReportValue(TEXT("Variant"),Kinds.FindRef(Kind::Variant));
 ReportValue(TEXT("VariantOptional"),Kinds.FindRef(Kind::VariantOptional));ReportValue(TEXT("Unspecified"),Kinds.FindRef(Kind::Unspecified));
 ReportValue(TEXT("Sections"),Sections);ReportValue(TEXT("Entries"),Entries);ReportValue(TEXT("Tables"),Tables);ReportValue(TEXT("Rows"),Rows);
 ReportValue(TEXT("IllustratedRules"),Illustrated);ReportValue(TEXT("Illustrations"),Plates);ReportValue(TEXT("Decoded"),Decoded);
 ReportValue(TEXT("References"),References);ReportValue(TEXT("RuleReferencesResolved"),Resolved);ReportValue(TEXT("OmittedRuleSources"),Omitted);
 ReportValue(TEXT("Reprints"),Reprints);ReportValue(TEXT("RuleReprintsResolved"),Newer);ReportValue(TEXT("HazardReprintsResolved"),HazardLinks);
 ReportValue(TEXT("AbsentXDMGTargets"),Missing);ReportValue(TEXT("EarlierPrintings"),Prior);
 ReportValue(TEXT("CombinedDefinitions"),Mixed->GetDefinitionCount());
 ReportValue(TEXT("ActionsResolved"),ExplicitActions);ReportValue(TEXT("ActionsWithOmittedSources"),UnqualifiedActions);ReportValue(TEXT("ActionReprints"),ActionReprints);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/VariantRuleAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS,true).Status;
 TestTrue(TEXT("Failed reload retains both catalogs"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Session->GetHazards()==Hazards&&Changes==1);
 return !HasAnyErrors();
}
#endif
