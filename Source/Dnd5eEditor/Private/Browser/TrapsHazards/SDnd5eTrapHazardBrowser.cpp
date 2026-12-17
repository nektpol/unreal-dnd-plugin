// Developed by Neko Creative Technologies
#include "Browser/TrapsHazards/SDnd5eTrapHazardBrowser.h"
#include "Browser/TrapsHazards/Dnd5eTrapHazardBrowserDetails.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Settings/TrapsHazards/Dnd5eEditorTrapHazardDatasetSettings.h"
#include "Subsystems/TrapsHazards/Dnd5eEditorTrapHazardDatasetSubsystem.h"
#include "TrapsHazards/Dnd5eTrapHazardLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
void SDnd5eTrapHazardBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eTrapHazardBrowserSelection>());
 ConstructBrowser(TEXT("Load traps and hazards"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadTrapHazardDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenTrapHazardDatasetSettings();return FReply::Handled();}));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorTrapHazardDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eTrapHazardBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eTrapHazardBrowser::~SDnd5eTrapHazardBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eTrapHazardCatalogObject* SDnd5eTrapHazardBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eTrapHazardBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect traps and hazards.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d traps and hazards"),Rows.Num(),AllRows.Num()));
}
void SDnd5eTrapHazardBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eTrapHazardKind::Unspecified))
  {
   FDnd5eTrapHazardRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->Kind=Dnd5eTrapHazardBrowserDetails::KindLabel(R);AllRows.Add(Row);
  }
 }
}
void SDnd5eTrapHazardBrowser::BuildImages(SVerticalBox& Box)
{
 Dnd5eTrapHazardBrowserDetails::Images(Box,Selection->Record,GetDefault<UDnd5eEditorTrapHazardDatasetSettings>()->ArtworkRoot.Path);
}
void SDnd5eTrapHazardBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Dnd5eTrapHazardBrowserDetails::StatBlock(*Pages[0],R);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eTrapHazardLibrary::CollectTrapHazardReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 AddRelations(Refs,R.OtherSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}
