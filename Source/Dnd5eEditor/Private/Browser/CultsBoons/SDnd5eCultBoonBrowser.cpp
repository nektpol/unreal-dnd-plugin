// Developed by Neko Creative Technologies
#include "Browser/CultsBoons/SDnd5eCultBoonBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Subsystems/CultsBoons/Dnd5eEditorCultBoonDatasetSubsystem.h"
#include "CultsBoons/Dnd5eCultBoonLibrary.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;
void SDnd5eCultBoonBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eCultBoonBrowserSelection>());
 ConstructBrowser(TEXT("Load cults and boons"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadCultBoonDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenCultBoonDatasetSettings();return FReply::Handled();}),TEXT("Overview"),false);
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorCultBoonDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eCultBoonBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eCultBoonBrowser::~SDnd5eCultBoonBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eCultBoonCatalogObject* SDnd5eCultBoonBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eCultBoonBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect cults and boons.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d cults and boons"),Rows.Num(),AllRows.Num()));
}
void SDnd5eCultBoonBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eCultBoonKind::Unspecified))
  {
   FDnd5eCultBoonRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->SortGroup=R.Kind==EDnd5eCultBoonKind::Cult?0:1;
   Row->Kind=(Row->SortGroup==0?FString(TEXT("Cult")):FString(TEXT("Boon")))+TEXT("  •  ")+R.Classification;
   AllRows.Add(Row);
  }
 }
}
void SDnd5eCultBoonBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetRecord(*Id,R)) { return; }
 Overview(*Pages[0]);
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eCultBoonLibrary::CollectCultBoonReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 PriorPrintings(*Pages[2]);
 AddRelations(Refs,R.OtherSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched; });
}

void SDnd5eCultBoonBrowser::Overview(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 const FString Kind=R.Kind==EDnd5eCultBoonKind::Cult?TEXT("Cult"):TEXT("Boon");
 Box.AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(FText::FromString(R.Classification+TEXT("  •  ")+Kind))
  .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12)).ColorAndOpacity(Blue).AutoWrapText(true)];
 const auto Line=[&](const TCHAR* Label,const TArray<FDnd5eInlineContent>& Inlines)
 {
  if (!Inlines.IsEmpty()) { Fact(Box,Label,Dnd5eBrowserText::FormatRichInlines(Inlines).ToString(),true); }
 };
 Line(TEXT("Goal"),R.Goal);
 Line(TEXT("Typical cultists"),R.TypicalCultists);
 Line(TEXT("Ability score adjustment"),R.AbilityAdjustment);
 Line(TEXT("Signature spells"),R.SignatureSpells);
 if (!R.Goal.IsEmpty()||!R.TypicalCultists.IsEmpty()||!R.AbilityAdjustment.IsEmpty()||!R.SignatureSpells.IsEmpty())
 { Heading(Box,TEXT("Description")); }
 Content(Box,R.Description);
}

void SDnd5eCultBoonBrowser::PriorPrintings(SVerticalBox& Box)
{
 const auto Earlier=Catalog()->FindPriorPrintings(Selection->Record.Header.RecordId);
 if (Earlier.IsEmpty()) { return; }
 Heading(Box,TEXT("Earlier printings"));
 for (const auto& Id:Earlier)
 {
  FDnd5eCultBoonRecord R;
  if (!Catalog()->TryGetRecord(Id,R)) { continue; }
  const FString Label=R.Header.DisplayName+TEXT("  •  ")+Dnd5eBrowserText::FormatSource(R.Header).ToString();
  Box.AddSlot().AutoHeight().Padding(0,0,0,4)[SNew(SButton).OnClicked_Lambda([this,Id](){SelectById(Id);return FReply::Handled();})
   [SNew(STextBlock).Text(FText::FromString(Label)).AutoWrapText(true)]];
 }
}
