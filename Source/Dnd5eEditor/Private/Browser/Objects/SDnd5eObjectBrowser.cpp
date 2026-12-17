// Developed by Neko Creative Technologies
#include "Browser/Objects/SDnd5eObjectBrowser.h"
#include "Browser/Objects/Dnd5eObjectBrowserDetails.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Settings/Objects/Dnd5eEditorObjectDatasetSettings.h"
#include "Subsystems/Objects/Dnd5eEditorObjectDatasetSubsystem.h"
#include "Objects/Dnd5eObjectLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
void SDnd5eObjectBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eObjectBrowserSelection>());
 ConstructBrowser(TEXT("Load objects"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadObjectDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenObjectDatasetSettings();return FReply::Handled();}));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorObjectDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eObjectBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eObjectBrowser::~SDnd5eObjectBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eObjectCatalogObject* SDnd5eObjectBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eObjectBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect objects.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d objects"),Rows.Num(),AllRows.Num()));
}
void SDnd5eObjectBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eObjectKind::Unspecified))
  {
   FDnd5eObjectRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->Kind=Dnd5eObjectBrowserDetails::KindLabel(R);AllRows.Add(Row);
  }
 }
}
void SDnd5eObjectBrowser::BuildImages(SVerticalBox& Box)
{
 Dnd5eObjectBrowserDetails::Images(Box,Selection->Record,GetDefault<UDnd5eEditorObjectDatasetSettings>()->ArtworkRoot.Path);
}
void SDnd5eObjectBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Dnd5eObjectBrowserDetails::StatBlock(*Pages[0],R,GetDefault<UDnd5eEditorObjectDatasetSettings>()->ArtworkRoot.Path);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eObjectLibrary::CollectObjectReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 AddRelations(Refs,{},[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}
