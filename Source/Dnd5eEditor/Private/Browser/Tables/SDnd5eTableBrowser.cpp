// Developed by Neko Creative Technologies
#include "Browser/Tables/SDnd5eTableBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Settings/Tables/Dnd5eEditorTableDatasetSettings.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Text/STextBlock.h"
#include "Subsystems/Tables/Dnd5eEditorTableDatasetSubsystem.h"
#include "Tables/Dnd5eTableLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Dnd5eTags.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
void SDnd5eTableBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eTableBrowserSelection>());
 ConstructBrowser(TEXT("Load tables"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadTableDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenTableDatasetSettings();return FReply::Handled();}),TEXT("Table"));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorTableDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eTableBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eTableBrowser::~SDnd5eTableBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eTableCatalogObject* SDnd5eTableBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eTableBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect tables.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d tables"),Rows.Num(),AllRows.Num()));
}
void SDnd5eTableBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eTableKind::Unspecified))
  {
   FDnd5eTableRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;
   Row->Kind=R.Kind==EDnd5eTableKind::Group?TEXT("Table group"):TEXT("Table");
   if (!R.Chapter.Name.IsEmpty()) { Row->Kind+=TEXT("  |  ")+R.Chapter.Name; }
   AllRows.Add(Row);
  }
 }
}
void SDnd5eTableBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eTableLibrary::CollectTableReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 AddRelations(Refs,R.OtherSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}

void SDnd5eTableBrowser::Overview(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 if (!R.Chapter.Name.IsEmpty()) { Fact(Box,TEXT("Chapter"),R.Chapter.Name); }
 if (!R.ParentUid.IsEmpty()) { Fact(Box,*R.ParentType,R.ParentUid); }
 for (int32 I=0;I<R.Tables.Num();++I)
 {
  const auto& Member=R.Tables[I];
  if (R.Kind==EDnd5eTableKind::Group)
  {
   Heading(Box,FString::Printf(TEXT("Table %d of %d"),I+1,R.Tables.Num()));
   TArray<FString> Trail;
   for (const auto& Entry:Member.Path) { Trail.Add(Entry.Name); }
   Fact(Box,TEXT("Location"),FString::Join(Trail,TEXT(" / ")));
   Fact(Box,TEXT("Section"),Member.Section);
   if (Member.Page.Kind==EDnd5ePageReferenceKind::Number) { Fact(Box,TEXT("Page"),FString::FromInt(Member.Page.Number)); }
   else if (!Member.Page.Text.IsEmpty()) { Fact(Box,TEXT("Page"),Member.Page.Text); }
  }
  Content(Box,{Member.Content});
 }
}

void SDnd5eTableBrowser::BuildImages(SVerticalBox& Box)
{
 TArray<FDnd5eContentBlock> Images;
 for (const auto& Member:Selection->Record.Tables)
 {
  const auto* Grid=Member.Content.Payload.GetPtr<FDnd5eTableContent>();
  if (!Grid) { continue; }
  for (const auto* Band:{&Grid->HeaderRows,&Grid->Rows})
  {
   for (const auto& Row:*Band)
   {
    for (const auto& Cell:Row.Cells)
    {
     for (const auto& Block:Cell.Blocks)
     {
      if (Block.Payload.GetPtr<FDnd5eImageContent>()) { Images.Add(Block); }
     }
    }
   }
  }
 }
 if (Images.IsEmpty())
 {
  Text(Box,FText::FromString(TEXT("No illustrations in these cells.")));
  return;
 }
 const FString Root=GetDefault<UDnd5eEditorTableDatasetSettings>()->ArtworkRoot.Path;
 Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(Images,Root)];
}
