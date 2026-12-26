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
#include "Subsystems/Recipes/Dnd5eEditorRecipeDatasetSubsystem.h"
#include "Recipes/Dnd5eRecipeLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eRecipeSnapshotTest,"Dnd5e.Recipes.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eRecipeSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eRecipesRoot="),Root)) { AddInfo(TEXT("No local recipes root supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eRecipesArtworkRoot="),ArtRoot);
 const FString NS=TEXT("recipe-audit");
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eEditorRecipeDatasetSubsystem> Session(NewObject<UDnd5eEditorRecipeDatasetSubsystem>());
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.Recipes.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,EDnd5eRecipeDiet::Unspecified);
 int32 Groups=0,Ingredients=0,Equipment=0,Amounts=0,Unused=0,Exact=0,Ranges=0,Yields=0,Notes=0,Attachments=0,Background=0;
 int32 Illustrated=0,Images=0,Decoded=0,Preserved=0,Links=0,Omitted=0,Resolved=0,Copies=0,Aliases=0,References=0;
 for (const auto& D:Load.Diagnostics)
 { if (D.Code==TEXT("Dnd5e.Recipes.UnusedAmount")) { ++Unused; } }
 TSet<FString> Sources,Files;
 const auto Decode=[&](const FDnd5eMediaReference& Media)
 {
  if (Files.Contains(Media.RelativePath)) { return; }
  Files.Add(Media.RelativePath);
  if (!bArtwork) { return; }
  if (Files.Num()%50==0) { CollectGarbage(RF_NoFlags); }
  const auto Art=Dnd5eBrowserArtwork::LoadLocal(Media,ArtRoot,320);
  if (TestTrue(*Media.RelativePath,Art.IsValid()&&Art->Texture.IsValid()&&Art->Texture->GetSizeX()>0&&Art->Texture->GetSizeY()>0)) { ++Decoded; }
 };
 const auto CheckLine=[&](const FDnd5eRecipeLine& L)
 {
  Amounts+=L.Amounts.Num();
  const FString Rendered=Dnd5eBrowserText::FormatInlines(L.Display);
  TestTrue(TEXT("Expanded readable line"),!Rendered.IsEmpty()&&!Rendered.Contains(TEXT("{="))&&!Rendered.Contains(TEXT("{@"))&&!Rendered.Contains(TEXT("[See typed details]")));
  for (const auto& Amount:L.Amounts) { TestFalse(TEXT("Original numeric spelling"),Amount.SourceLiteral.IsEmpty()); }
 };
 for (const auto& Id:Ids)
 {
  FDnd5eRecipeRecord R;if (!TestTrue(TEXT("Record retrieval"),Catalog->TryGetRecord(Id,R))) { return false; }
  Sources.Add(R.Identity.SourceId);Preserved+=R.PreservedFields.Num();Aliases+=R.Aliases.Num();
  Exact+=R.Serves.Exact>0;Ranges+=R.Serves.Minimum>0;Yields+=!R.Makes.IsEmpty();Notes+=!R.CooksNotes.IsEmpty();
  for (const auto& G:R.Ingredients)
  {
   Groups+=!G.Heading.IsEmpty();Ingredients+=G.Lines.Num();
   for (const auto& L:G.Lines) { CheckLine(L); }
  }
  Equipment+=R.Equipment.Num();for (const auto& L:R.Equipment) { CheckLine(L); }
  Attachments+=R.bHasSupplementaryContent;Copies+=R.Header.Provenance.Num()>2;
  Background+=!R.SupplementaryContent.Entries.IsEmpty();Illustrated+=!R.SupplementaryContent.Images.IsEmpty();
  for (const auto* Blocks:{&R.Instructions,&R.CooksNotes,&R.SupplementaryContent.Entries})
  {
   if (Blocks->IsEmpty()) { continue; }
   const FString Body=Dnd5eBrowserText::FormatDescription(*Blocks).ToString();
   TestTrue(*R.Identity.Name,!Body.IsEmpty()&&!Body.Contains(TEXT("{@"))&&!Body.Contains(TEXT("[See typed details]")));
  }
  for (const auto& Block:R.SupplementaryContent.Images)
  {
   FDnd5eImageContent Image;++Images;
   if (TestTrue(TEXT("Typed art"),UDnd5eContentLibrary::TryGetImage(Block,Image))) { Decode(Image.Resource); }
  }
  TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(*R.Identity.Name,UDnd5eRecipeLibrary::CollectRecipeReferences(R,Refs,Issues)&&Issues.IsEmpty());
  References+=Refs.Num();
  for (const auto& Ref:Refs)
  {
   const auto& Selector=Ref.Reference.TargetSelector;
   if (Selector.Category!=Dnd5e::Category::Recipe) { continue; }
   ++Links;FDnd5eRecipeRecord Target;TArray<FDnd5eRecordId> Candidates;
   const auto Status=Catalog->ResolveReference(NS,Ref.Reference,Target,Candidates);
   if (Selector.bHasSource)
   { if (TestTrue(*Selector.Name,Status==Match::Matched&&Candidates.Num()==1)) { ++Resolved; } }
   else if (TestTrue(TEXT("Unqualified link remains open"),Status==Match::MissingSource&&Target.Identity.Name.IsEmpty())) { ++Omitted; }
  }
 }
 TestTrue(TEXT("Recipe coverage"),Ids.Num()==316&&Sources.Num()==5&&Aliases==29&&Preserved==0);
 TestTrue(TEXT("Diet coverage"),Catalog->QueryIds(NS,EDnd5eRecipeDiet::Vegan).Num()==85&&Catalog->QueryIds(NS,EDnd5eRecipeDiet::Vegetarian).Num()==131&&Catalog->QueryIds(NS,EDnd5eRecipeDiet::Omnivore).Num()==100);
 TestTrue(TEXT("Quantities"),Groups==95&&Ingredients==3405&&Equipment==80&&Amounts==3372&&Unused==3);
 TestTrue(TEXT("Yields"),Exact==182&&Ranges==50&&Yields==94&&Notes==199);
 TestTrue(TEXT("Supplements"),Attachments==316&&Copies==1&&Background==315&&Illustrated==230);
 TestTrue(TEXT("Images"),Images==262&&Files.Num()==252&&(!bArtwork||Decoded==252));
 TestTrue(TEXT("Recipe links"),Links==29&&Resolved==27&&Omitted==2);
 FString Report=TEXT("Metric\tCount\n");
 const auto ReportValue=[&](const TCHAR* Key,int32 Count){Report+=FString::Printf(TEXT("%s\t%d\n"),Key,Count);};
 ReportValue(TEXT("Recipes"),Ids.Num());ReportValue(TEXT("Publications"),Sources.Num());ReportValue(TEXT("Aliases"),Aliases);
 ReportValue(TEXT("NamedGroups"),Groups);ReportValue(TEXT("Ingredients"),Ingredients);ReportValue(TEXT("Equipment"),Equipment);
 ReportValue(TEXT("Amounts"),Amounts);ReportValue(TEXT("UnusedAmounts"),Unused);ReportValue(TEXT("ExactServings"),Exact);
 ReportValue(TEXT("ServingRanges"),Ranges);ReportValue(TEXT("Makes"),Yields);ReportValue(TEXT("CookNotes"),Notes);
 ReportValue(TEXT("Attachments"),Attachments);ReportValue(TEXT("Copies"),Copies);ReportValue(TEXT("Background"),Background);
 ReportValue(TEXT("Illustrated"),Illustrated);ReportValue(TEXT("Images"),Images);ReportValue(TEXT("UniqueFiles"),Files.Num());
 ReportValue(TEXT("Decoded"),Decoded);ReportValue(TEXT("References"),References);ReportValue(TEXT("RecipeLinks"),Links);
 ReportValue(TEXT("Resolved"),Resolved);ReportValue(TEXT("MissingSource"),Omitted);ReportValue(TEXT("PreservedFields"),Preserved);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/RecipeAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS,true).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 return !HasAnyErrors();
}
#endif
