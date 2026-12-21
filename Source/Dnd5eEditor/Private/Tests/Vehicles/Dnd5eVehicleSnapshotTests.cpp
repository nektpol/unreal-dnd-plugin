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
#include "Subsystems/Vehicles/Dnd5eEditorVehicleDatasetSubsystem.h"
#include "Vehicles/Dnd5eVehicleLibrary.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eVehicleSnapshotTest,"Dnd5e.Vehicles.LocalSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ProductFilter)
bool FDnd5eVehicleSnapshotTest::RunTest(const FString& Parameters)
{
 FString Root,ArtRoot;
 if (!FParse::Value(FCommandLine::Get(),TEXT("Dnd5eVehiclesRoot="),Root)) { AddInfo(TEXT("No local vehicles and upgrades root supplied."));return true; }
 const bool bArtwork=FParse::Value(FCommandLine::Get(),TEXT("Dnd5eVehiclesArtworkRoot="),ArtRoot);
 const FString NS=TEXT("vehicle-audit");
 using Kind=EDnd5eVehicleKind;
 using Match=EDnd5eOptionMatchStatus;
 TStrongObjectPtr<UDnd5eEditorVehicleDatasetSubsystem> Session(NewObject<UDnd5eEditorVehicleDatasetSubsystem>());
 TStrongObjectPtr<UDnd5eVehicleCatalogObject> Check(NewObject<UDnd5eVehicleCatalogObject>());
 const auto Joined=UDnd5eJsonVehicleLibrary::LoadCatalog(Check.Get(),Root,NS,true);
 TestTrue(TEXT("All supplemental rows joined"),Joined.Status==EDnd5eJsonReadStatus::Success&&Joined.SupplementsAttached==36&&Joined.UnmatchedSupplements==0);
 int32 Changes=0;Session->OnCatalogChanged().AddLambda([&](){++Changes;});
 const auto& Load=Session->LoadSelection(Root,NS,true);
 for (const auto& D:Load.Diagnostics)
 {
  if (D.Severity==EDnd5eDiagnosticSeverity::Error||D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedContent")||
      D.Code==TEXT("Dnd5e.Json.PreservedUnsupportedMetadata")||D.Code==TEXT("Dnd5e.Vehicles.PreservedDeclaration"))
  { AddError(D.RelativeFilePath+TEXT(" ")+D.JsonPointer+TEXT(" ")+D.Message); }
 }
 auto* Catalog=Session->GetCatalog();
 if (!TestTrue(TEXT("Published local catalog"),Load.Status==EDnd5eJsonReadStatus::Success&&Catalog&&Changes==1)) { return false; }
 const auto Ids=Catalog->QueryIds(NS,Kind::Unspecified);
 TestTrue(TEXT("Vehicle subtypes"),Ids.Num()==70&&Catalog->QueryIds(NS,Kind::Ship).Num()==11&&Catalog->QueryIds(NS,Kind::Spelljammer).Num()==16&&
  Catalog->QueryIds(NS,Kind::InfernalWarMachine).Num()==5&&Catalog->QueryIds(NS,Kind::Object).Num()==3&&
  Catalog->QueryIds(NS,Kind::ElementalAirship).Num()==3&&Catalog->QueryIds(NS,Kind::Creature).Num()==1&&Catalog->QueryIds(NS,Kind::Upgrade).Num()==31);
 int32 Vehicles=0,Upgrades=0,Parts=0,Actions=0,Images=0,Maps=0,PlayerMaps=0,Tokens=0,Decoded=0,Lore=0,Preserved=0;
 int32 Reprints=0,Matched=0,Omitted=0,OtherRefs=0;
 TSet<EDnd5eVehicleUpgradeType> Types;
 TSet<FString> Sources,Files;
 const auto Decode=[&](const FDnd5eMediaReference& Media)
 {
  if (Files.Contains(Media.RelativePath)) { return; }
  Files.Add(Media.RelativePath);
  if (!bArtwork) { return; }
  const auto Art=Dnd5eBrowserArtwork::LoadLocal(Media,ArtRoot,320);
  if (TestTrue(*Media.RelativePath,Art.IsValid()&&Art->Texture.IsValid()&&Art->Texture->GetSizeX()>0&&Art->Texture->GetSizeY()>0)) { ++Decoded; }
 };
 const auto Preview=[&](const TArray<FDnd5eContentBlock>& Blocks,const FString& Pointer)
 {
  if (Blocks.IsEmpty()) { return; }
  const auto Value=Dnd5eBrowserText::FormatDescription(Blocks).ToString();
  TestTrue(*Pointer,!Value.IsEmpty()&&!Value.Contains(TEXT("{@"))&&!Value.Contains(TEXT("[See typed details]"))&&!Value.Contains(TEXT("[Annotation]")));
 };
 for (const auto& Id:Ids)
 {
  FDnd5eVehicleRecord R;
  if (!TestTrue(TEXT("ID round trip"),Catalog->TryGetRecord(Id,R)&&R.Header.RecordId==Id)) { continue; }
  Vehicles+=Id.Category==Dnd5e::Category::Vehicle;Upgrades+=Id.Category==Dnd5e::Category::VehicleUpgrade;
  for (const auto V:R.UpgradeTypes) { Types.Add(V); }
  Sources.Add(R.Identity.SourceId);Preserved+=R.PreservedFields.Num();Parts+=R.Components.Num();
  if (R.Token.Kind==EDnd5eMediaReferenceKind::DatasetRelative) { ++Tokens;Decode(R.Token); }
  Lore+=!R.SupplementaryContent.Entries.IsEmpty();
  TestTrue(TEXT("Art hint and attachment agree"),(R.SupplementaryImagesHint==EDnd5eDataAvailability::Present)==!R.SupplementaryContent.Images.IsEmpty());
  TestTrue(TEXT("Text hint and attachment agree"),(R.SupplementaryTextHint==EDnd5eDataAvailability::Present)==!R.SupplementaryContent.Entries.IsEmpty());
  for (const auto* Blocks:{&R.Description,&R.Traits,&R.Actions,&R.ActionStations,&R.Reactions,&R.SupplementaryContent.Entries})
  { Preview(*Blocks,R.Header.DisplayName); }
  for (const auto& C:R.Components)
  {
   Actions+=C.Actions.Num();
   Preview(C.Description,R.Header.DisplayName);Preview(C.Actions,R.Header.DisplayName);
   for (const auto& Speed:C.Speeds) { Preview(Speed.Description,R.Header.DisplayName); }
  }
  for (const auto& Block:R.SupplementaryContent.Images)
  {
   FDnd5eImageContent Image;
   if (!TestTrue(TEXT("Gallery image"),UDnd5eContentLibrary::TryGetImage(Block,Image))) { continue; }
   ++Images;Decode(Image.Resource);
   if (Image.Classification.HasTag(Dnd5e::Content::ImageRole::Map)) { TestTrue(TEXT("Grid retained"),Image.Grid.Size>0); }
   Maps+=Image.Classification.HasTagExact(Dnd5e::Content::ImageRole::Map);
   if (Image.Classification.HasTagExact(Dnd5e::Content::ImageRole::PlayerMap))
   {
    ++PlayerMaps;
    TestTrue(TEXT("Player map links to its local plan"),!Image.ParentAnchorId.IsEmpty()&&R.SupplementaryContent.Images.ContainsByPredicate([&](const FDnd5eContentBlock& Other)
    {return Other.Metadata.AnchorId==Image.ParentAnchorId;}));
   }
  }
  TArray<FDnd5eContentReferenceOccurrence> Links;TArray<FDnd5eDiagnostic> Issues;
  TestTrue(*(R.Header.DisplayName+TEXT(" references")),UDnd5eVehicleLibrary::CollectVehicleReferences(R,Links,Issues)&&Issues.IsEmpty());
  for (const auto& D:Issues) { AddError(D.JsonPointer+TEXT(" ")+D.Message); }
  for (const auto& Link:Links)
  {
   FDnd5eVehicleRecord Target;TArray<FDnd5eRecordId> Candidates;
   const auto Status=Catalog->ResolveReference(NS,Link.Reference,Target,Candidates);
   if (Link.ContentPath.StartsWith(TEXT("/ReprintSelectors/"))) { ++Reprints;TestTrue(TEXT("Reprint resolves"),Status==Match::Matched); }
   else if (Status==Match::Matched) { ++Matched; }
   else if (Status==Match::MissingSource) { ++Omitted; }
   else { ++OtherRefs; }
  }
 }
 TestTrue(TEXT("Publication totals"),Vehicles==39&&Upgrades==31&&Sources.Num()==11&&Types.Num()==8&&Preserved==0);
 TestTrue(TEXT("Component actions"),Parts==75&&Actions==46);
 TestTrue(TEXT("Vehicle links"),Reprints==1&&Matched==1&&Omitted==2);
 TestTrue(TEXT("Artwork totals"),Lore==34&&Tokens==39&&Images==64&&Maps==22&&PlayerMaps==17&&Files.Num()==102&&(!bArtwork||Decoded==102));
 const FString Report=FString::Printf(TEXT("Metric\tCount\nVehicles\t%d\nUpgrades\t%d\nUpgradeTypes\t%d\nPublications\t%d\nComponents\t%d\nComponentActions\t%d\nLore\t%d\nTokens\t%d\nImages\t%d\nMaps\t%d\nPlayerMaps\t%d\nDistinctFiles\t%d\nDecoded\t%d\nReprints\t%d\nMatchedInline\t%d\nOmittedSourceInline\t%d\nOtherReferences\t%d\nPreservedFields\t%d\n"),
  Vehicles,Upgrades,Types.Num(),Sources.Num(),Parts,Actions,Lore,Tokens,Images,Maps,PlayerMaps,Files.Num(),Decoded,Reprints,Matched,Omitted,OtherRefs,Preserved);
 const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Automation/VehicleAudit"));
 IFileManager::Get().MakeDirectory(*Dir,true);
 TestTrue(TEXT("Write aggregate evidence"),FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Dir,TEXT("coverage.tsv"))));AddInfo(Report);
 CollectGarbage(RF_NoFlags);
 const auto Failed=Session->LoadSelection(FPaths::Combine(Root,TEXT("missing-directory")),NS,true).Status;
 TestTrue(TEXT("Failed reload retains catalog"),Failed==EDnd5eJsonReadStatus::Failure&&Session->GetCatalog()==Catalog&&Changes==1);
 const auto Plain=Session->LoadSelection(Root,NS,false).Status;
 TestTrue(TEXT("Primary only"),Plain==EDnd5eJsonReadStatus::Success&&Session->GetRecordCount()==70&&Changes==2);
 return !HasAnyErrors();
}
#endif
