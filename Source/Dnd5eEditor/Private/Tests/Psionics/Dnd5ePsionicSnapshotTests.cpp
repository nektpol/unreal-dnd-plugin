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
#include "Subsystems/Psionics/Dnd5eEditorPsionicDatasetSubsystem.h"
#include "Psionics/Dnd5ePsionicLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5ePsionicSnapshotTest,"Dnd5e.Psionics.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5ePsionicSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5ePsionicsRoot="),Root)) { AddInfo(TEXT("No local psionics directory supplied."));return true; }
 using Kind=EDnd5ePsionicKind;
 const FString NS=TEXT("psionic-local");
 TStrongObjectPtr<UDnd5eEditorPsionicDatasetSubsystem> Session(NewObject<UDnd5eEditorPsionicDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code!=TEXT("Dnd5e.Json.UnresolvedReference"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Local psionics publish once"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,Kind::Unspecified);
 const int32 Disciplines=Catalog->QueryIds(NS,Kind::Discipline).Num(),Talents=Catalog->QueryIds(NS,Kind::Talent).Num();
 TestTrue(TEXT("All disciplines and talents"),Ids.Num()==52&&Disciplines==40&&Talents==12);
 int32 Focus=0,Modes=0,Submodes=0,Fixed=0,Ranged=0,Groups=0,Rounds=0,Minutes=0,Hours=0,Scaled=0,Tables=0,Preserved=0,References=0;
 TMap<FString,int32> Orders;
 TMap<FGameplayTag,int32> Categories;
 const auto CheckContent=[&](const TArray<FDnd5eContentBlock>& Blocks)
 {
  if (Blocks.IsEmpty()) { return; }
  const FString Preview=Dnd5eBrowserText::FormatDescription(Blocks).ToString();
  TestTrue(TEXT("Readable text for every description"),!Preview.IsEmpty()&&!Preview.Contains(TEXT("[See typed details]"))&&
   !Preview.Contains(TEXT("[Annotation]"))&&!Preview.Contains(TEXT("{@")));
  for (const auto& Block:Blocks)
  {
   FDnd5eParagraphContent Paragraph;
   if (Block.Kind==Dnd5e::Content::Block::Table) { ++Tables;continue; }
   if (!UDnd5eContentLibrary::TryGetParagraph(Block,Paragraph)) { continue; }
   for (const auto& Inline:Paragraph.Inlines)
   {
    FDnd5eAnnotationContent Annotation;FDnd5eScaledRoll Roll;
    if (UDnd5eContentLibrary::TryGetAnnotation(Inline,Annotation)&&UDnd5eContentLibrary::TryGetAnnotationScaledRoll(Annotation,Roll))
    {
     TestTrue(TEXT("Scaled roll retains psi input"),Roll.InputKind==Dnd5e::Scaling::Input::PsiPoints&&Roll.SourceRenderMode==TEXT("psi")&&
      !Roll.InputValues.IsEmpty()&&!Roll.BaseExpressions.IsEmpty()&&!Roll.Increment.Expression.IsEmpty());
     ++Scaled;
    }
   }
  }
 };
 const auto CheckEffect=[&](const FDnd5ePsionicEffect& Effect)
 {
  if (!Effect.bHasCost) { ++Groups; }
  else if (Effect.MinCost==Effect.MaxCost) { ++Fixed; }
  else { ++Ranged; }
  if (Effect.bRequiresConcentration)
  {
   const auto& Time=Effect.ConcentrationDuration;
   TestTrue(TEXT("Concentration length preserved"),Time.Amount.Kind==EDnd5eNumberKind::Integer&&Time.Amount.Integer>0);
   Rounds+=Time.Unit==EDnd5eTimeUnit::Round;
   Minutes+=Time.Unit==EDnd5eTimeUnit::Minute;
   Hours+=Time.Unit==EDnd5eTimeUnit::Hour;
  }
  CheckContent(Effect.Description);
 };
 for (const auto& Id:Ids)
 {
  FDnd5ePsionic R;
  if (!TestTrue(TEXT("Publication lookup round trip"),Catalog->TryGetRecord(Id,R)&&Id==R.Header.RecordId)) { continue; }
  TestTrue(TEXT("Source, page and primary evidence"),R.Header.Provenance.Num()==1&&R.Header.Provenance[0].Page.Kind==EDnd5ePageReferenceKind::Number&&
   !R.SourceRecordJson.IsEmpty()&&!R.Description.IsEmpty());
  TArray<FDnd5eRecordId> Candidates;
  TestTrue(TEXT("Identity returns exactly this record"),Catalog->MatchSelector(NS,R.Identity,Candidates)==EDnd5eOptionMatchStatus::Matched&&Candidates.Num()==1&&Candidates[0]==Id);
  Preserved+=R.PreservedFields.Num();
  if (R.Kind==Kind::Discipline) { ++Orders.FindOrAdd(R.Order); }
  Focus+=!R.Focus.IsEmpty();
  CheckContent(R.Description);CheckContent(R.Focus);
  Modes+=R.Modes.Num();
  for (const auto& M:R.Modes)
  {
   CheckEffect(M.Effect);
   Submodes+=M.Submodes.Num();
   if (!M.Effect.bHasCost) { TestEqual(TEXT("All alternatives under the grouping mode"),M.Submodes.Num(),7); }
   for (const auto& Sub:M.Submodes) { CheckEffect(Sub); }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(TEXT("Traverse the complete psionic record"),UDnd5ePsionicLibrary::CollectPsionicReferences(R,Links,Issues));
  References+=Links.Num();
  for (const auto& Link:Links)
  {
   const auto& Ref=Link.Reference;
   TestTrue(TEXT("Source omissions preserved"),Ref.bHasTargetSelector&&!Ref.TargetSelector.bHasSource&&!Ref.bHasTargetRecordId&&!Link.ContentPath.IsEmpty());
   ++Categories.FindOrAdd(Ref.TargetSelector.Category);
  }
 }
 TestTrue(TEXT("Five discipline orders"),Orders.Num()==5&&Orders.FindRef(TEXT("Immortal"))==10&&Orders.FindRef(TEXT("Awakened"))==9&&
  Orders.FindRef(TEXT("Avatar"))==8&&Orders.FindRef(TEXT("Wu Jen"))==8&&Orders.FindRef(TEXT("Nomad"))==5);
 TestTrue(TEXT("Focus, modes and submodes"),Focus==40&&Modes==172&&Submodes==7);
 TestTrue(TEXT("Fixed and variable costs"),Fixed==141&&Ranged==37&&Groups==1);
 TestTrue(TEXT("Concentration times"),Rounds==2&&Minutes==57&&Hours==18);
 TestTrue(TEXT("Scaling and table coverage"),Scaled==32&&Tables==1);
 TestTrue(TEXT("Condition, status, skill and creature occurrences"),References==170&&Categories.FindRef(Dnd5e::Category::Condition)==68&&
  Categories.FindRef(Dnd5e::Category::Status)==71&&Categories.FindRef(Dnd5e::Category::Skill)==24&&Categories.FindRef(Dnd5e::Category::Creature)==7);
 TestEqual(TEXT("All fields mapped"),Preserved,0);
 const FString Report=FString::Printf(TEXT("Metric\tCount\nPsionics\t%d\nDisciplines\t%d\nTalents\t%d\nOrders\t%d\nFocus\t%d\nModes\t%d\nSubmodes\t%d\nFixedCosts\t%d\nRangedCosts\t%d\nGroupingModes\t%d\nConcentration\t%d\nScaledRolls\t%d\nTables\t%d\nReferences\t%d\nPreservedFields\t%d\n"),
  Ids.Num(),Disciplines,Talents,Orders.Num(),Focus,Modes,Submodes,Fixed,Ranged,Groups,Rounds+Minutes+Hours,Scaled,Tables,References,Preserved);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/PsionicAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-psionics")),NS).Status;
 TestTrue(TEXT("Failed reload keeps catalog and selection"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Session->GetRecordCount()==52&&Changes==1);
 return !HasAnyErrors();
}
#endif
