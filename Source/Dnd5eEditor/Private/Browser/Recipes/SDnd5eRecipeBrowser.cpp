// Developed by Neko Creative Technologies
#include "Browser/Recipes/SDnd5eRecipeBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Styling/CoreStyle.h"
#include "Settings/Recipes/Dnd5eEditorRecipeDatasetSettings.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Widgets/Text/STextBlock.h"
#include "Subsystems/Recipes/Dnd5eEditorRecipeDatasetSubsystem.h"
#include "Recipes/Dnd5eRecipeLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Dnd5eTags.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
namespace
{
 FString RecipeDietLabel(EDnd5eRecipeDiet Diet)
 {
  switch (Diet)
  {
   case EDnd5eRecipeDiet::Vegan:return TEXT("Vegan");
   case EDnd5eRecipeDiet::Vegetarian:return TEXT("Vegetarian");
   case EDnd5eRecipeDiet::Omnivore:return TEXT("Omnivore");
   default:return {};
  }
 }
}
void SDnd5eRecipeBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eRecipeBrowserSelection>());
 ConstructBrowser(TEXT("Load recipes"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadRecipeDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenRecipeDatasetSettings();return FReply::Handled();}),TEXT("Recipe"));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorRecipeDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eRecipeBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eRecipeBrowser::~SDnd5eRecipeBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eRecipeCatalogObject* SDnd5eRecipeBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eRecipeBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect recipes.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d recipes"),Rows.Num(),AllRows.Num()));
}
void SDnd5eRecipeBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eRecipeDiet::Unspecified))
  {
   FDnd5eRecipeRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;
   Row->Kind=RecipeDietLabel(R.Diet);
   if (!R.RecipeType.IsEmpty()) { Row->Kind+=(Row->Kind.IsEmpty()?TEXT(""):TEXT("  |  "))+R.RecipeType; }
   AllRows.Add(Row);
  }
 }
}
void SDnd5eRecipeBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eRecipeLibrary::CollectRecipeReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 AddRelations(Refs,R.OtherSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}

void SDnd5eRecipeBrowser::Overview(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 Fact(Box,TEXT("Type"),R.RecipeType);
 Fact(Box,TEXT("Dishes"),FString::Join(R.DishTypes,TEXT(", ")));
 Fact(Box,TEXT("Diet"),RecipeDietLabel(R.Diet));
 Fact(Box,TEXT("Allergen groups"),FString::Join(R.AllergenGroups,TEXT(", ")));
 Fact(Box,TEXT("Tags"),FString::Join(R.MiscTags,TEXT(", ")));
 Fact(Box,TEXT("Also known as"),FString::Join(R.Aliases,TEXT(", ")));
 Fact(Box,TEXT("Makes"),R.Makes);
 const auto& S=R.Serves;
 if (S.Exact||S.Minimum)
 {
  FString Count=S.Exact?FString::FromInt(S.Exact):FString::Printf(TEXT("%d\u2013%d"),S.Minimum,S.Maximum);
  if (!S.Note.IsEmpty()) { Count+=TEXT(" ")+Dnd5eBrowserText::FormatRichInlines(S.Note).ToString(); }
  Fact(Box,TEXT("Serves"),Count,true);
 }
 const auto Lines=[&](const TArray<FDnd5eRecipeLine>& Items)
 {
  for (const auto& Item:Items)
  { Fact(Box,TEXT("\u2022"),Dnd5eBrowserText::FormatRichInlines(Item.Display).ToString(),true); }
 };
 Heading(Box,TEXT("Ingredients"));
 for (const auto& G:R.Ingredients)
 {
  if (!G.Heading.IsEmpty()) { Fact(Box,TEXT(""),TEXT("<ContentBold>")+Dnd5eBrowserText::FormatRichInlines(G.Heading).ToString()+TEXT("</>"),true); }
  Lines(G.Lines);
 }
 if (!R.Equipment.IsEmpty()) { Heading(Box,TEXT("Equipment"));Lines(R.Equipment); }
 Heading(Box,TEXT("Instructions"));
 int32 Step=0;
 for (const auto& Block:R.Instructions)
 {
  if (Block.Kind==Dnd5e::Content::Block::Paragraph)
  {
   const auto* Paragraph=Block.Payload.GetPtr<FDnd5eParagraphContent>();
   if (Paragraph)
   {
    Fact(Box,*FString::Printf(TEXT("%d."),++Step),Dnd5eBrowserText::FormatRichInlines(Paragraph->Inlines).ToString(),true);
    continue;
   }
  }
  Content(Box,{Block});
 }
 if (!R.CooksNotes.IsEmpty()) { Heading(Box,TEXT("Cook's notes"));Content(Box,R.CooksNotes); }
 if (!R.SupplementaryContent.Entries.IsEmpty()) { Heading(Box,TEXT("Background"));Content(Box,R.SupplementaryContent.Entries); }
}

void SDnd5eRecipeBrowser::BuildImages(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 if (R.SupplementaryContent.Images.IsEmpty())
 {
  Text(Box,FText::FromString(!R.bHasSupplementaryContent&&R.SupplementaryImagesHint==EDnd5eDataAvailability::Present?
   TEXT("Include supplementary data to load the artwork."):TEXT("No illustrations supplied for this recipe.")));
  return;
 }
 const FString Root=GetDefault<UDnd5eEditorRecipeDatasetSettings>()->ArtworkRoot.Path;
 Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(R.SupplementaryContent.Images,Root)];
}
