// Developed by Neko Creative Technologies
#include "Browser/Rewards/SDnd5eRewardBrowser.h"
#include "Browser/Bastions/Dnd5eFacilityBrowserDetails.h"
#include "Browser/Classes/Dnd5eClassBrowserDetails.h"
#include "Browser/Options/Dnd5eOptionBrowserDetails.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Settings/Rewards/Dnd5eEditorRewardDatasetSettings.h"
#include "Subsystems/Rewards/Dnd5eEditorRewardDatasetSubsystem.h"
#include "Rewards/Dnd5eRewardLibrary.h"
#include "Dnd5eEditor.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include "DetailsViewArgs.h"
#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

using namespace Dnd5eBrowserContent;
void SDnd5eRewardBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eRewardBrowserSelection>());
 FDetailsViewArgs DA;DA.bUpdatesFromSelection=false;DA.bLockable=false;DA.bHideSelectionTip=true;DA.NameAreaSettings=FDetailsViewArgs::HideNameArea;
 Details=FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(DA);
 Details->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([](){return false;}));
 auto Buttons=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4));
 SAssignNew(Switcher,SWidgetSwitcher);
 const TCHAR* Labels[]={TEXT("Overview"),TEXT("Spell grants"),TEXT("Lore"),TEXT("Images"),TEXT("References"),TEXT("Typed details")};
 for (int32 I=0;I<6;++I)
 {
  Buttons->AddSlot()[SNew(SButton).Text(FText::FromString(Labels[I])).OnClicked(this,&SDnd5eRewardBrowser::ShowPage,I)];
  if (I==5) { Switcher->AddSlot()[Details.ToSharedRef()]; }
  else
  {
   auto Box=SNew(SVerticalBox);Pages.Add(Box);
   Switcher->AddSlot()[SNew(SScrollBox)+SScrollBox::Slot().Padding(0,0,10,8)[Box]];
  }
 }
 ChildSlot[SNew(SBorder).Padding(10)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(TEXT("Load rewards"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadRewardDataset();return FReply::Handled();})]
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[SNew(SButton).Text(FText::FromString(TEXT("Dataset settings"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenRewardDatasetSettings();return FReply::Handled();})]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(this,&SDnd5eRewardBrowser::Summary).AutoWrapText(true)]]
  +SVerticalBox::Slot().FillHeight(1)[SNew(SSplitter)
   +SSplitter::Slot().Value(0.31f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,8,8)[SAssignNew(Search,SSearchBox).HintText(FText::FromString(TEXT("Filter by name"))).OnTextChanged(this,&SDnd5eRewardBrowser::FilterChanged)]
    +SVerticalBox::Slot().FillHeight(1).Padding(0,0,8,0)[SAssignNew(List,SListView<FDnd5eRewardRowPtr>).ListItemsSource(&Rows).SelectionMode(ESelectionMode::Single).OnGenerateRow(this,&SDnd5eRewardBrowser::GenerateRow).OnSelectionChanged(this,&SDnd5eRewardBrowser::Selected)]]
   +SSplitter::Slot().Value(0.69f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,8)[SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text_Lambda([this](){const auto& Name=Selection->Record.Header.DisplayName;return FText::FromString(Name.IsEmpty()?TEXT("Choose a reward"):Name);}).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),20)).AutoWrapText(true).ColorAndOpacity(Gold)]
     +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text_Lambda([this](){return Selection->Record.Identity.Category.IsValid()?Dnd5eBrowserText::FormatSource(Selection->Record.Header):FText{};}).ColorAndOpacity(Blue)]]
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,10)[Buttons]
    +SVerticalBox::Slot().FillHeight(1).Padding(8,0,0,0)[Switcher.ToSharedRef()]]]]];
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorRewardDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eRewardBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eRewardBrowser::~SDnd5eRewardBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5eRewardCatalogObject* SDnd5eRewardBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eRewardBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect rewards.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d rewards"),Rows.Num(),AllRows.Num()));
}
TSharedRef<ITableRow> SDnd5eRewardBrowser::GenerateRow(FDnd5eRewardRowPtr Row,const TSharedRef<STableViewBase>& Owner)
{
 return SNew(STableRow<FDnd5eRewardRowPtr>,Owner).Padding(4)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Name)).AutoWrapText(true)]
  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Kind+TEXT("  •  ")+Row->Source)).ColorAndOpacity(Blue)]];
}
void SDnd5eRewardBrowser::RefreshCatalog()
{
 AllRows.Reset();
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),TEXT("")))
  {
   FDnd5eReward R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5eRewardBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->Kind=R.RewardType;AllRows.Add(Row);
  }
  AllRows.StableSort([](const auto& A,const auto& B){return A->Name==B->Name?A->Source<B->Source:A->Name<B->Name;});
 }
 FilterRows(!Selection->Record.Identity.Category.IsValid());
}
void SDnd5eRewardBrowser::FilterChanged(const FText& TextValue)
{ if (!bSync) { Filter=TextValue.ToString().TrimStartAndEnd();FilterRows(false); } }
void SDnd5eRewardBrowser::FilterRows(bool bSelectFirst)
{
 FDnd5eRewardRowPtr Match;
 {
  TGuardValue<bool> Sync(bSync,true);List->ClearSelection();Rows.Reset();
  for (const auto& Row:AllRows)
  {
   if ((!Filter.IsEmpty()&&!Row->Name.Contains(Filter))) { continue; }
   Rows.Add(Row);if (Row->Id==Selection->Record.Header.RecordId) { Match=Row; }
  }
  if (!Match&&bSelectFirst&&!Rows.IsEmpty()) { Match=Rows[0]; }
  List->RequestListRefresh();if (Match) { List->SetSelection(Match);List->RequestScrollIntoView(Match); }
 }
 Selected(Match,ESelectInfo::Direct);
}
void SDnd5eRewardBrowser::Selected(FDnd5eRewardRowPtr Row,ESelectInfo::Type Type)
{
 if (bSync) { return; }
 Details->SetObject(nullptr);Selection->Record={};
 if (Row&&Catalog()) { Catalog()->TryGetRecord(Row->Id,Selection->Record); }
 Rebuild();
}
bool SDnd5eRewardBrowser::SelectById(const FDnd5eRecordId& Id)
{
 const auto* Found=AllRows.FindByPredicate([&](const auto& Row){return Row->Id==Id;});if (!Found) { return false; }
 const auto Target=*Found;
 { TGuardValue<bool> Sync(bSync,true);Filter.Reset();Search->SetText(FText{});Rows=AllRows;List->RequestListRefresh();List->SetSelection(Target);List->RequestScrollIntoView(Target); }
 Switcher->SetActiveWidgetIndex(0);Selected(Target,ESelectInfo::Direct);return true;
}
FReply SDnd5eRewardBrowser::ShowPage(int32 Index)
{
 Switcher->SetActiveWidgetIndex(Index);
 const auto& R=Selection->Record;
 if (Index==3&&!bImagesBuilt&&R.Identity.Category.IsValid())
 {
  bImagesBuilt=true;
  Pages[3]->AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(R.SupplementaryContent.Images,GetDefault<UDnd5eEditorRewardDatasetSettings>()->ArtworkRoot.Path)];
 }
 if (Index==5&&R.Identity.Category.IsValid()) { Details->SetObject(Selection.Get(),true); }
 return FReply::Handled();
}
void SDnd5eRewardBrowser::Rebuild()
{
 for (auto& Box:Pages) { Box->ClearChildren(); }
 bImagesBuilt=false;const auto& R=Selection->Record;
 if (!R.Identity.Category.IsValid()) { return; }
 auto& Overview=*Pages[0];auto& Grants=*Pages[1];auto& Lore=*Pages[2];
 FString Caption=R.RewardType;
 if (!R.Rarity.IsEmpty()) { Caption+=TEXT("  •  ")+R.Rarity; }
 Overview.AddSlot().AutoHeight().Padding(0,0,0,10)[SNew(STextBlock).Text(FText::FromString(Caption))
  .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"),11)).ColorAndOpacity(Blue)];
 Content(Overview,R.Description);
 if (!R.Facilities.IsEmpty())
 {
  Heading(Overview,TEXT("Related facilities"));
  auto* Facilities=Session->GetFacilityCatalog();
  for (const auto& Target:R.Facilities)
  {
   const FString Label=Target.Name+TEXT("  •  ")+(Target.bHasSource?Target.SourceId:TEXT("Source omitted"));
   TArray<FDnd5eRecordId> Matches;
   FDnd5eFacility Facility;
   if (Facilities&&Facilities->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched&&
       Facilities->TryGetRecord(Matches[0],Facility))
   {
    auto Body=SNew(SVerticalBox);
    Dnd5eFacilityBrowserDetails::Overview(*Body,Facility);
    Overview.AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(SExpandableArea).InitiallyCollapsed(true)
     .HeaderContent()[SNew(STextBlock).Text(FText::FromString(Label))].BodyContent()[Body]];
   }
   else { Text(Overview,FText::FromString(Label+(Facilities?TEXT(" (no exact match)"):TEXT(" (facility definitions not loaded)")))); }
  }
 }
 if (!R.ReprintSelectors.IsEmpty())
 {
  Heading(Overview,TEXT("Reprinted as"));
  for (const auto& Target:R.ReprintSelectors)
  {
   const bool bFeat=Target.Category==Dnd5e::Category::Feat;
   FString Label=Target.Name+TEXT("  •  ")+Target.SourceId;
   TArray<FDnd5eRecordId> Matches;
   if (bFeat)
   {
    auto* Options=Session->GetOptionCatalog();FDnd5eCharacterOption Definition;
    if (Options&&Options->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched&&
        Options->TryGetRecord(Matches[0],Definition))
    {
     auto Detail=SNew(SVerticalBox);
     Text(*Detail,Dnd5eOptionBrowserDetails::Summary(Definition));
     Text(*Detail,Dnd5eOptionBrowserDetails::Prerequisites(Definition));
     Content(*Detail,Definition.Description);Text(*Detail,Dnd5eOptionBrowserDetails::Grants(Definition));
     Overview.AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(SExpandableArea).InitiallyCollapsed(true)
      .HeaderContent()[SNew(STextBlock).Text(FText::FromString(TEXT("Feat  •  ")+Label))].BodyContent()[Detail]];
    }
    else { Text(Overview,FText::FromString(TEXT("Feat  •  ")+Label+(Options?TEXT(" (no exact match)"):TEXT(" (definitions not loaded)")))); }
   }
   else if (Catalog()->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched)
   {
    const auto Id=Matches[0];
    Overview.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,6)[SNew(SButton).Text(FText::FromString(Label))
     .OnClicked_Lambda([this,Id](){SelectById(Id);return FReply::Handled();})];
   }
   else { Text(Overview,FText::FromString(Label+TEXT(" (no exact match)"))); }
  }
 }
 for (const auto& Source:R.OtherSources)
 {
  FDnd5eRecordHeader Header;Header.Provenance.Add(Source);
  Text(Overview,FText::FromString(TEXT("Also published in ")+Dnd5eBrowserText::FormatSource(Header).ToString()));
 }
 if (!R.AdditionalSpells.IsEmpty()) { Text(Grants,Dnd5eClassBrowserDetails::SpellGrants(R.AdditionalSpells)); }
 else { Text(Grants,FText::FromString(TEXT("No separate spell grants are declared."))); }
 if (R.SupplementaryContent.Entries.IsEmpty()) { Text(Lore,FText::FromString(TEXT("No supplementary lore is loaded for this reward."))); }
 else { Content(Lore,R.SupplementaryContent.Entries); }
 AddRelations(*Pages[4]);ShowPage(Switcher->GetActiveWidgetIndex());
}

void SDnd5eRewardBrowser::AddRelations(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (UDnd5eRewardLibrary::CollectRewardReferences(R,Refs,Issues))
 {
  Heading(Box,FString::Printf(TEXT("References (%d)"),Refs.Num()));
  int32 Remaining=1024;
  for (const auto& Occurrence:Refs)
  {
   if (--Remaining<0) { Text(Box,FText::FromString(TEXT("Reference preview limited to 1024 rows.")));break; }
   const auto& Ref=Occurrence.Reference;
   if (!Ref.bHasTargetSelector) { continue; }
   const auto& Target=Ref.TargetSelector;
   FString Context=Target.bHasSource?Target.SourceId:TEXT("Source omitted");
   TArray<FDnd5eRecordId> Matches;
   if (Target.Category==Dnd5e::Category::Reward&&Catalog()->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched)
   {
    const auto Id=Matches[0];
    Box.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,6)[SNew(SButton)
     .Text(FText::FromString(Target.Name+TEXT("  •  ")+Context+TEXT("  •  ")+Occurrence.ContentPath))
     .OnClicked_Lambda([this,Id](){SelectById(Id);return FReply::Handled();})];
    continue;
   }
   if (Target.Category==Dnd5e::Category::Facility&&Session->GetFacilityCatalog())
   {
    const auto Status=Session->GetFacilityCatalog()->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches);
    Context+=Status==EDnd5eOptionMatchStatus::Matched?TEXT(" (matched)"):TEXT(" (no exact match)");
   }
   if (Target.bHasSource&&Dnd5e::Options::IsCategory(Target.Category)&&Session->GetOptionCatalog())
   {
    const auto Status=Session->GetOptionCatalog()->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches);
    Context+=Status==EDnd5eOptionMatchStatus::Matched?TEXT(" (matched)"):TEXT(" (no exact match)");
   }
   Text(Box,FText::FromString(Target.Category.ToString()+TEXT("  •  ")+Target.Name+TEXT("  •  ")+Context+TEXT("\n")+Occurrence.ContentPath));
  }
 }
 else { Text(Box,FText::FromString(TEXT("Unable to collect references."))); }
 Heading(Box,TEXT("Sources"));
 for (const auto& Origin:R.Header.Provenance)
 { Text(Box,FText::FromString(Origin.SourceId+TEXT("  •  ")+Origin.RelativeFilePath+TEXT("  ")+Origin.JsonPointer)); }
}
