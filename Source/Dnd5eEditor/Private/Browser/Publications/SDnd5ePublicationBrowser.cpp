// Developed by Neko Creative Technologies
#include "Browser/Publications/SDnd5ePublicationBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "DetailsViewArgs.h"
#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

using namespace Dnd5eBrowserContent;
void SDnd5ePublicationBrowser::ConstructBrowser(const FString& LoadLabel,FOnClicked Load,FOnClicked Settings,const TCHAR* FirstPage,bool bShowImages)
{
 FDetailsViewArgs DA;DA.bUpdatesFromSelection=false;DA.bLockable=false;DA.bHideSelectionTip=true;DA.NameAreaSettings=FDetailsViewArgs::HideNameArea;
 Details=FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(DA);
 Details->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([](){return false;}));
 auto Buttons=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4));
 SAssignNew(Switcher,SWidgetSwitcher);
 const TCHAR* Labels[]={FirstPage,TEXT("Images"),TEXT("References"),TEXT("Typed details")};
 for (int32 I=0;I<static_cast<int32>(UE_ARRAY_COUNT(Labels));++I)
 {
  if (I!=1||bShowImages)
  { Buttons->AddSlot()[SNew(SButton).Text(FText::FromString(Labels[I])).OnClicked(this,&SDnd5ePublicationBrowser::ShowPage,I)]; }
  if (I==3) { Switcher->AddSlot()[Details.ToSharedRef()]; }
  else
  {
   auto Box=SNew(SVerticalBox);Pages.Add(Box);
   Switcher->AddSlot()[SNew(SScrollBox)+SScrollBox::Slot().Padding(0,0,10,8)[Box]];
  }
 }
 ChildSlot[SNew(SBorder).Padding(10)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(LoadLabel)).OnClicked(Load)]
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[SNew(SButton).Text(FText::FromString(TEXT("Dataset settings"))).OnClicked(Settings)]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(this,&SDnd5ePublicationBrowser::Summary).AutoWrapText(true)]]
  +SVerticalBox::Slot().FillHeight(1)[SNew(SSplitter)
   +SSplitter::Slot().Value(0.31f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,8,8)[SAssignNew(Search,SSearchBox).HintText(FText::FromString(TEXT("Filter by name"))).OnTextChanged(this,&SDnd5ePublicationBrowser::FilterChanged)]
    +SVerticalBox::Slot().FillHeight(1).Padding(0,0,8,0)[SAssignNew(List,SListView<FDnd5ePublicationRowPtr>).ListItemsSource(&Rows).SelectionMode(ESelectionMode::Single).OnGenerateRow(this,&SDnd5ePublicationBrowser::GenerateRow).OnSelectionChanged(this,&SDnd5ePublicationBrowser::Selected)]]
   +SSplitter::Slot().Value(0.69f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,8)[SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text_Lambda([this](){const auto& Name=GetHeader().DisplayName;return FText::FromString(Name.IsEmpty()?TEXT("Choose a record"):Name);}).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),20)).AutoWrapText(true).ColorAndOpacity(Gold)]
     +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text_Lambda([this](){return GetHeader().RecordId.Category.IsValid()?Dnd5eBrowserText::FormatSource(GetHeader()):FText{};}).ColorAndOpacity(Blue)]]
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,10)[Buttons]
    +SVerticalBox::Slot().FillHeight(1).Padding(8,0,0,0)[Switcher.ToSharedRef()]]]]];
}
TSharedRef<ITableRow> SDnd5ePublicationBrowser::GenerateRow(FDnd5ePublicationRowPtr Row,const TSharedRef<STableViewBase>& Owner)
{
 return SNew(STableRow<FDnd5ePublicationRowPtr>,Owner).Padding(4)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Name)).AutoWrapText(true)]
  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Kind+TEXT("  •  ")+Row->Source)).ColorAndOpacity(Blue)]];
}
void SDnd5ePublicationBrowser::RefreshCatalog()
{
 AllRows.Reset();
 PopulateRows();
 AllRows.StableSort([](const auto& A,const auto& B){if (A->SortGroup!=B->SortGroup) { return A->SortGroup<B->SortGroup; }return A->Name==B->Name?A->Source<B->Source:A->Name<B->Name;});
 FilterRows(!GetHeader().RecordId.Category.IsValid());
}
void SDnd5ePublicationBrowser::FilterChanged(const FText& TextValue)
{ if (!bSync) { Filter=TextValue.ToString().TrimStartAndEnd();FilterRows(false); } }
void SDnd5ePublicationBrowser::FilterRows(bool bSelectFirst)
{
 FDnd5ePublicationRowPtr Match;
 {
  TGuardValue<bool> Sync(bSync,true);List->ClearSelection();Rows.Reset();
  for (const auto& Row:AllRows)
  {
   if (!Filter.IsEmpty()&&!Row->Name.Contains(Filter)) { continue; }
   Rows.Add(Row);if (Row->Id==GetHeader().RecordId) { Match=Row; }
  }
  if (!Match&&bSelectFirst&&!Rows.IsEmpty()) { Match=Rows[0]; }
  List->RequestListRefresh();if (Match) { List->SetSelection(Match);List->RequestScrollIntoView(Match); }
 }
 Selected(Match,ESelectInfo::Direct);
}
void SDnd5ePublicationBrowser::Selected(FDnd5ePublicationRowPtr Row,ESelectInfo::Type Type)
{
 if (bSync) { return; }
 Details->SetObject(nullptr);
 for (auto& Box:Pages) { Box->ClearChildren(); }
 bImagesBuilt=false;
 SelectRecord(Row?&Row->Id:nullptr);
 ShowPage(Switcher->GetActiveWidgetIndex());
}
bool SDnd5ePublicationBrowser::SelectById(const FDnd5eRecordId& Id)
{
 const auto* Found=AllRows.FindByPredicate([&](const auto& Row){return Row->Id==Id;});if (!Found) { return false; }
 const auto Target=*Found;
 { TGuardValue<bool> Sync(bSync,true);Filter.Reset();Search->SetText(FText{});Rows=AllRows;List->RequestListRefresh();List->SetSelection(Target);List->RequestScrollIntoView(Target); }
 Switcher->SetActiveWidgetIndex(0);Selected(Target,ESelectInfo::Direct);return true;
}
FReply SDnd5ePublicationBrowser::ShowPage(int32 Index)
{
 Switcher->SetActiveWidgetIndex(Index);
 if (!GetHeader().RecordId.Category.IsValid()) { return FReply::Handled(); }
 if (Index==1&&!bImagesBuilt) { bImagesBuilt=true;BuildImages(*Pages[1]); }
 if (Index==3) { Details->SetObject(GetInspectorObject(),true); }
 return FReply::Handled();
}

void SDnd5ePublicationBrowser::AddRelations(const TArray<FDnd5eContentReferenceOccurrence>& Refs,const TArray<FDnd5eRecordProvenance>& OtherSources,
 TFunctionRef<bool(const FDnd5eRecordSelector&,TArray<FDnd5eRecordId>&)> Match)
{
 auto& Box=*Pages[2];
 Heading(Box,FString::Printf(TEXT("References (%d)"),Refs.Num()));
 int32 Remaining=1024;
 for (const auto& Occurrence:Refs)
 {
  const auto& Ref=Occurrence.Reference;
  if (!Ref.bHasTargetSelector) { continue; }
  const auto& Target=Ref.TargetSelector;
  FString Context=Target.bHasSource?Target.SourceId:TEXT("Source omitted");
  TArray<FDnd5eRecordId> Matches;
  if (--Remaining<0)
  {
   Text(Box,FText::FromString(TEXT("Reference preview limited to 1024 rows.")));break;
  }
  if (Match(Target,Matches)&&Matches.Num()==1)
  {
   const auto Id=Matches[0];
   const FString Label=(Occurrence.ContentPath.StartsWith(TEXT("/ReprintSelectors/"))||Occurrence.ContentPath.StartsWith(TEXT("/Reprints/")))?TEXT("Reprinted as ")+Target.Name:Target.Name;
   Box.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,6)[SNew(SButton)
    .Text(FText::FromString(Label+TEXT("  •  ")+Context+TEXT("  •  ")+Occurrence.ContentPath))
    .OnClicked_Lambda([this,Id](){SelectById(Id);return FReply::Handled();})];
   continue;
  }
  Text(Box,FText::FromString(Target.Category.ToString()+TEXT("  •  ")+Target.Name+TEXT("  •  ")+Context+TEXT("\n")+Occurrence.ContentPath));
 }
 if (!OtherSources.IsEmpty())
 {
  Heading(Box,TEXT("Also published in"));
  for (const auto& Origin:OtherSources)
  {
   FDnd5eRecordHeader Header;Header.Provenance.Add(Origin);
   Text(Box,Dnd5eBrowserText::FormatSource(Header));
  }
 }
 Heading(Box,TEXT("Sources"));
 for (const auto& Origin:GetHeader().Provenance)
 { Text(Box,FText::FromString(Origin.SourceId+TEXT("  •  ")+Origin.RelativeFilePath+TEXT("  ")+Origin.JsonPointer)); }
}
