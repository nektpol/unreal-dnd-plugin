// Developed by Neko Creative Technologies
#include "Browser/Vehicles/SDnd5eVehicleBrowser.h"
#include "Browser/Vehicles/Dnd5eVehicleBrowserDetails.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Settings/Vehicles/Dnd5eEditorVehicleDatasetSettings.h"
#include "Subsystems/Vehicles/Dnd5eEditorVehicleDatasetSubsystem.h"
#include "Vehicles/Dnd5eVehicleLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
void SDnd5eVehicleBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eVehicleBrowserSelection>());
 ConstructBrowser(TEXT("Load vehicles and upgrades"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadVehicleDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenVehicleDatasetSettings();return FReply::Handled();}));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorVehicleDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eVehicleBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eVehicleBrowser::~SDnd5eVehicleBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eVehicleCatalogObject* SDnd5eVehicleBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eVehicleBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect vehicles and upgrades.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d vehicles and upgrades"),Rows.Num(),AllRows.Num()));
}
void SDnd5eVehicleBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eVehicleKind::Unspecified))
  {
   FDnd5eVehicleRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->Kind=Dnd5eVehicleBrowserDetails::KindLabel(R);AllRows.Add(Row);
  }
 }
}
void SDnd5eVehicleBrowser::BuildImages(SVerticalBox& Box)
{
 Dnd5eVehicleBrowserDetails::Images(Box,Selection->Record,GetDefault<UDnd5eEditorVehicleDatasetSettings>()->ArtworkRoot.Path);
}
void SDnd5eVehicleBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Dnd5eVehicleBrowserDetails::StatBlock(*Pages[0],R,GetDefault<UDnd5eEditorVehicleDatasetSettings>()->ArtworkRoot.Path);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eVehicleLibrary::CollectVehicleReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 AddRelations(Refs,R.OtherSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}
