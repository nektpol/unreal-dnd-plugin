// Developed by Neko Creative Technologies
#include "Browser/VariantRules/SDnd5eVariantRuleBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Rules/Dnd5eRuleDefinitionLibrary.h"
#include "Settings/VariantRules/Dnd5eEditorVariantRuleDatasetSettings.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Browser/Publications/Dnd5ePublicationArtwork.h"
#include "Dnd5eTags.h"
#include "Dnd5eEditor.h"
#include "Editor.h"
#include "Widgets/SBoxPanel.h"

using namespace Dnd5eBrowserContent;

namespace
{
 FString RuleLabel(const FDnd5eRuleDefinition& R)
 {
  if (R.Header.RecordId.Category != Dnd5e::Category::Rule)
  {
   FString Label = R.Header.RecordId.Category.ToString();
   int32 Separator;
   if (Label.FindLastChar(TEXT('.'), Separator)) { Label.RightChopInline(Separator + 1); }
   return Label;
  }
  FDnd5eVariantRuleDetails D;
  if (!UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails(R,D)||D.RuleType==EDnd5eVariantRuleType::Unspecified) { return TEXT("Rule"); }
  return StaticEnum<EDnd5eVariantRuleType>()->GetDisplayNameTextByValue(static_cast<int64>(D.RuleType)).ToString()+TEXT(" rule");
 }
}

void SDnd5eVariantRuleBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eVariantRuleBrowserSelection>());
 ConstructBrowser(TEXT("Load variant rules"),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadVariantRuleDataset();return FReply::Handled();}),
  FOnClicked::CreateLambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenVariantRuleDatasetSettings();return FReply::Handled();}),TEXT("Overview"));
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorVariantRuleDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eVariantRuleBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eVariantRuleBrowser::~SDnd5eVariantRuleBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eRuleDefinitionCatalogObject* SDnd5eVariantRuleBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eVariantRuleBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect variant rules.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d rule definitions"),Rows.Num(),AllRows.Num()));
}
void SDnd5eVariantRuleBrowser::PopulateRows()
{
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),FGameplayTag(),TEXT(""),TEXT("")))
  {
   FDnd5eRuleDefinition R;if (!C->TryGetDefinition(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePublicationBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;
   Row->Source=R.Header.Provenance[0].SourceId;Row->Kind=RuleLabel(R);
   AllRows.Add(Row);
  }
 }
}

void SDnd5eVariantRuleBrowser::SelectRecord(const FDnd5eRecordId* Id)
{
 auto& R=Selection->Record;R={};
 auto* C=Catalog();
 if (!Id||!C||!C->TryGetDefinition(*Id,R)) { return; }
 Heading(*Pages[0],RuleLabel(R));
 Content(*Pages[0],R.Description);
 if (R.bHasSupplementaryContent) { Content(*Pages[0],R.SupplementaryContent.Entries); }
 if (R.Header.RecordId.Category != Dnd5e::Category::Rule) { return; }
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eRuleDefinitionLibrary::CollectVariantRuleReferences(R,Refs,Issues))
 { Text(*Pages[2],FText::FromString(TEXT("Unable to collect references.")));return; }
 PriorPrintings(*Pages[2]);
 Reprints(*Pages[2]);
 AddRelations(Refs,R.OtherSources,[&](const FDnd5eRecordSelector& Target,TArray<FDnd5eRecordId>& Matches)
 { return Target.Category==Dnd5e::Category::Rule&&C->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eRuleDefinitionMatchStatus::Matched; });
 if (!R.AdditionalSources.IsEmpty())
 {
  Heading(*Pages[2],TEXT("Additional sources"));
  for (const auto& Origin:R.AdditionalSources)
  { FDnd5eRecordHeader Header;Header.Provenance.Add(Origin);Text(*Pages[2],Dnd5eBrowserText::FormatSource(Header)); }
 }
}

void SDnd5eVariantRuleBrowser::BuildImages(SVerticalBox& Box)
{
 TArray<FDnd5eContentBlock> Plates;
 Dnd5ePublicationArtwork::Illustrations(Selection->Record.Description,Plates);
 if (Selection->Record.bHasSupplementaryContent)
 {
  Plates.Append(Selection->Record.SupplementaryContent.Images);
 }
 if (Plates.IsEmpty()) { Text(Box,FText::FromString(TEXT("No illustrations supplied for this rule.")));return; }
 const FString Root=GetDefault<UDnd5eEditorVariantRuleDatasetSettings>()->ArtworkRoot.Path;
 Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(Plates,Root)];
}

void SDnd5eVariantRuleBrowser::Reprints(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 for (int32 I=0;I<R.ReprintSelectors.Num();++I)
 {
  const auto& Target=R.ReprintSelectors[I];
  const auto& Id=R.Relationships[I].TargetRecordId;
  const FString Label=Target.Name+TEXT("  •  ")+Target.SourceId;
  if (Target.Category==Dnd5e::Category::Hazard)
  {
   Heading(Box,TEXT("Reprinted as hazard: ")+Label);
   auto* Hazards=Session->GetHazards();FDnd5eTrapHazardRecord Hazard;
   if (!Hazards) { Text(Box,FText::FromString(TEXT("Enable Load Hazards in Dataset settings to preview this hazard."))); }
   else if (Hazards->TryGetRecord(Id,Hazard)) { Content(Box,Hazard.Description); }
   else { Text(Box,FText::FromString(TEXT("Hazard unavailable in this dataset."))); }
  }
  else
  {
   FDnd5eRuleDefinition Other;
   if (!Catalog()->TryGetDefinition(Id,Other)) { Fact(Box,TEXT("Reprint unavailable in this dataset"),Label); }
  }
 }
}

void SDnd5eVariantRuleBrowser::PriorPrintings(SVerticalBox& Box)
{
 const auto Earlier=Catalog()->FindPriorPrintings(Selection->Record.Header.RecordId);
 if (Earlier.IsEmpty()) { return; }
 Heading(Box,TEXT("Earlier printings"));
 for (const auto& Id:Earlier)
 {
  FDnd5eRuleDefinition R;
  if (!Catalog()->TryGetDefinition(Id,R)) { continue; }
  const FString Label=R.Header.DisplayName+TEXT("  •  ")+Dnd5eBrowserText::FormatSource(R.Header).ToString();
  Box.AddSlot().AutoHeight().Padding(0,0,0,4)[SNew(SButton).OnClicked_Lambda([this,Id](){SelectById(Id);return FReply::Handled();})
   [SNew(STextBlock).Text(FText::FromString(Label)).AutoWrapText(true)]];
 }
}
