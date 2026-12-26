// Developed by Neko Creative Technologies
#include "Browser/Homecrafts/SDnd5eHomecraftBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Styling/CoreStyle.h"
#include "Settings/Homecrafts/Dnd5eEditorHomecraftDatasetSettings.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Widgets/Text/STextBlock.h"
#include "Subsystems/Homecrafts/Dnd5eEditorHomecraftDatasetSubsystem.h"
#include "Homecrafts/Dnd5eHomecraftLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Dnd5eTags.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
namespace
{
 FString HomecraftLevelLabel(EDnd5eHomecraftLevel Level)
 {
  switch (Level)
  {
   case EDnd5eHomecraftLevel::Beginner:return TEXT("Beginner");
   case EDnd5eHomecraftLevel::Intermediate:return TEXT("Intermediate");
   case EDnd5eHomecraftLevel::Advanced:return TEXT("Advanced");
   default:return {};
  }
 }
}
void SDnd5eHomecraftBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eHomecraftBrowserSelection>());
 ConstructBrowser(TEXT("Load homecrafts"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadHomecraftDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenHomecraftDatasetSettings();return FReply::Handled();}),TEXT("Homecraft"));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorHomecraftDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eHomecraftBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eHomecraftBrowser::~SDnd5eHomecraftBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eHomecraftCatalogObject* SDnd5eHomecraftBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eHomecraftBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect homecrafts.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d homecrafts"),Rows.Num(),AllRows.Num()));
}
void SDnd5eHomecraftBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eHomecraftLevel::Unspecified))
  {
   FDnd5eHomecraftRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;
   Row->Kind=HomecraftLevelLabel(R.Level);
   if (!R.PatternType.IsEmpty()) { Row->Kind+=(Row->Kind.IsEmpty()?TEXT(""):TEXT("  |  "))+R.PatternType; }
   AllRows.Add(Row);
  }
 }
}
void SDnd5eHomecraftBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eHomecraftLibrary::CollectHomecraftReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 AddRelations(Refs,R.OtherSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}

void SDnd5eHomecraftBrowser::Overview(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 Fact(Box,TEXT("Designers"),FString::Join(R.Designers,TEXT(", ")));
 Fact(Box,TEXT("Type"),R.PatternType);
 Fact(Box,TEXT("Level"),HomecraftLevelLabel(R.Level));
 Fact(Box,TEXT("Sizing"),R.SizeNote);
 for (const auto& Size:R.Sizes)
 {
  if (!Size.Name.IsEmpty()) { Heading(Box,Size.Name); }
  Fact(Box,TEXT("Width"),Size.Width.Display);
  Fact(Box,TEXT("Height"),Size.Height.Display);
 }
 Heading(Box,TEXT("Materials"));
 for (const auto& Group:R.Hooks)
 {
  TArray<FString> Sizes;
  for (double Mm:Group.Millimeters) { Sizes.Add(FString::SanitizeFloat(Mm,0)+TEXT(" mm")); }
  const FString Label=Group.Name.IsEmpty()?TEXT("Hooks"):Group.Name+TEXT(" hooks");
  Fact(Box,*Label,FString::Join(Sizes,TEXT(", ")));
 }
 if (!R.Yarn.IsEmpty()) { Heading(Box,TEXT("Yarn"));Content(Box,R.Yarn); }
 if (!R.Notions.IsEmpty()) { Heading(Box,TEXT("Notions"));Content(Box,R.Notions); }
 if (!R.Gauge.IsEmpty()) { Heading(Box,TEXT("Gauge"));Content(Box,R.Gauge); }
 if (!R.Abbreviations.IsEmpty()) { Heading(Box,TEXT("Abbreviations"));Content(Box,R.Abbreviations); }
 if (!R.Stitches.IsEmpty()) { Heading(Box,TEXT("Stitches"));Content(Box,R.Stitches); }
 if (!R.Notes.IsEmpty()) { Heading(Box,TEXT("Notes"));Content(Box,R.Notes); }
 if (!R.Instructions.IsEmpty()) { Heading(Box,TEXT("Instructions"));Content(Box,R.Instructions); }
 if (!R.Finishing.IsEmpty()) { Heading(Box,TEXT("Finishing"));Content(Box,R.Finishing); }
 for (const auto* Links:{&R.RelatedItems,&R.RelatedCreatures})
 {
  for (const auto& Link:*Links)
  { Fact(Box,Links==&R.RelatedItems?TEXT("Related item"):TEXT("Related creature"),Link.Name+TEXT(" (")+Link.SourceId+TEXT(")")); }
 }
 if (!R.SupplementaryContent.Entries.IsEmpty()) { Heading(Box,TEXT("Background"));Content(Box,R.SupplementaryContent.Entries); }
}

void SDnd5eHomecraftBrowser::BuildImages(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 if (R.SupplementaryContent.Images.IsEmpty())
 {
  Text(Box,FText::FromString(!R.bHasSupplementaryContent&&R.SupplementaryImagesHint==EDnd5eDataAvailability::Present?
   TEXT("Include supplementary data to load the artwork."):TEXT("No illustrations supplied for this homecraft.")));
  return;
 }
 const FString Root=GetDefault<UDnd5eEditorHomecraftDatasetSettings>()->ArtworkRoot.Path;
 Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(R.SupplementaryContent.Images,Root)];
}
