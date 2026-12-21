// Developed by Neko Creative Technologies
#include "Browser/Decks/SDnd5eDeckBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Settings/Decks/Dnd5eEditorDeckDatasetSettings.h"
#include "Subsystems/Decks/Dnd5eEditorDeckDatasetSubsystem.h"
#include "Decks/Dnd5eDeckLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
void SDnd5eDeckBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eDeckBrowserSelection>());
 ConstructBrowser(TEXT("Load decks and cards"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadDeckDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenDeckDatasetSettings();return FReply::Handled();}),TEXT("Overview"));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorDeckDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eDeckBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eDeckBrowser::~SDnd5eDeckBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eDeckCatalogObject* SDnd5eDeckBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eDeckBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect decks and cards.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d decks and cards"),Rows.Num(),AllRows.Num()));
}
void SDnd5eDeckBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eDeckKind::Unspecified))
  {
   FDnd5eDeckRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->SortGroup=R.Kind==EDnd5eDeckKind::Deck?0:1;
   Row->Kind=Row->SortGroup==0?FString(TEXT("Deck")):TEXT("Card • ")+UDnd5eDeckLibrary::GetCardSet(R.Identity);
   AllRows.Add(Row);
  }
 }
}
void SDnd5eDeckBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};CardIndex=0;
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eDeckLibrary::CollectDeckReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 AddRelations(Refs,R.OtherSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}
