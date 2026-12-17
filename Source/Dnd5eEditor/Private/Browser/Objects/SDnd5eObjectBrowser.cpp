// Developed by Neko Creative Technologies
#include "Browser/Objects/SDnd5eObjectBrowser.h"
#include "Browser/Objects/Dnd5eObjectBrowserDetails.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Settings/Objects/Dnd5eEditorObjectDatasetSettings.h"
#include "Subsystems/Objects/Dnd5eEditorObjectDatasetSubsystem.h"
#include "Objects/Dnd5eObjectLibrary.h"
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
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

using namespace Dnd5eBrowserContent;
void SDnd5eObjectBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eObjectBrowserSelection>());
 FDetailsViewArgs DA;DA.bUpdatesFromSelection=false;DA.bLockable=false;DA.bHideSelectionTip=true;DA.NameAreaSettings=FDetailsViewArgs::HideNameArea;
 Details=FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(DA);
 Details->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([](){return false;}));
 auto Buttons=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4));
 SAssignNew(Switcher,SWidgetSwitcher);
 const TCHAR* Labels[]={TEXT("Stat Block"),TEXT("Images"),TEXT("References"),TEXT("Typed details")};
 for (int32 I=0;I<static_cast<int32>(UE_ARRAY_COUNT(Labels));++I)
 {
  Buttons->AddSlot()[SNew(SButton).Text(FText::FromString(Labels[I])).OnClicked(this,&SDnd5eObjectBrowser::ShowPage,I)];
  if (I==3) { Switcher->AddSlot()[Details.ToSharedRef()]; }
  else
  {
   auto Box=SNew(SVerticalBox);Pages.Add(Box);
   Switcher->AddSlot()[SNew(SScrollBox)+SScrollBox::Slot().Padding(0,0,10,8)[Box]];
  }
 }
 ChildSlot[SNew(SBorder).Padding(10)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(TEXT("Load objects"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadObjectDataset();return FReply::Handled();})]
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[SNew(SButton).Text(FText::FromString(TEXT("Dataset settings"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenObjectDatasetSettings();return FReply::Handled();})]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(this,&SDnd5eObjectBrowser::Summary).AutoWrapText(true)]]
  +SVerticalBox::Slot().FillHeight(1)[SNew(SSplitter)
   +SSplitter::Slot().Value(0.31f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,8,8)[SAssignNew(Search,SSearchBox).HintText(FText::FromString(TEXT("Filter by name"))).OnTextChanged(this,&SDnd5eObjectBrowser::FilterChanged)]
    +SVerticalBox::Slot().FillHeight(1).Padding(0,0,8,0)[SAssignNew(List,SListView<FDnd5eObjectRowPtr>).ListItemsSource(&Rows).SelectionMode(ESelectionMode::Single).OnGenerateRow(this,&SDnd5eObjectBrowser::GenerateRow).OnSelectionChanged(this,&SDnd5eObjectBrowser::Selected)]]
   +SSplitter::Slot().Value(0.69f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,8)[SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text_Lambda([this](){const auto& Name=Selection->Record.Header.DisplayName;return FText::FromString(Name.IsEmpty()?TEXT("Choose an object"):Name);}).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),20)).AutoWrapText(true).ColorAndOpacity(Gold)]
     +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text_Lambda([this](){return Selection->Record.Identity.Category.IsValid()?Dnd5eBrowserText::FormatSource(Selection->Record.Header):FText{};}).ColorAndOpacity(Blue)]]
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,10)[Buttons]
    +SVerticalBox::Slot().FillHeight(1).Padding(8,0,0,0)[Switcher.ToSharedRef()]]]]];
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
TSharedRef<ITableRow> SDnd5eObjectBrowser::GenerateRow(FDnd5eObjectRowPtr Row,const TSharedRef<STableViewBase>& Owner)
{
 return SNew(STableRow<FDnd5eObjectRowPtr>,Owner).Padding(4)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Name)).AutoWrapText(true)]
  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Kind+TEXT("  •  ")+Row->Source)).ColorAndOpacity(Blue)]];
}
void SDnd5eObjectBrowser::RefreshCatalog()
{
 AllRows.Reset();
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5eObjectKind::Unspecified))
  {
   FDnd5eObjectRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5eObjectBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->Kind=Dnd5eObjectBrowserDetails::KindLabel(R);AllRows.Add(Row);
  }
  AllRows.StableSort([](const auto& A,const auto& B){return A->Name==B->Name?A->Source<B->Source:A->Name<B->Name;});
 }
 FilterRows(!Selection->Record.Identity.Category.IsValid());
}
void SDnd5eObjectBrowser::FilterChanged(const FText& TextValue)
{ if (!bSync) { Filter=TextValue.ToString().TrimStartAndEnd();FilterRows(false); } }
void SDnd5eObjectBrowser::FilterRows(bool bSelectFirst)
{
 FDnd5eObjectRowPtr Match;
 {
  TGuardValue<bool> Sync(bSync,true);List->ClearSelection();Rows.Reset();
  for (const auto& Row:AllRows)
  {
   if (!Filter.IsEmpty()&&!Row->Name.Contains(Filter)) { continue; }
   Rows.Add(Row);if (Row->Id==Selection->Record.Header.RecordId) { Match=Row; }
  }
  if (!Match&&bSelectFirst&&!Rows.IsEmpty()) { Match=Rows[0]; }
  List->RequestListRefresh();if (Match) { List->SetSelection(Match);List->RequestScrollIntoView(Match); }
 }
 Selected(Match,ESelectInfo::Direct);
}
void SDnd5eObjectBrowser::Selected(FDnd5eObjectRowPtr Row,ESelectInfo::Type Type)
{
 if (bSync) { return; }
 Details->SetObject(nullptr);Selection->Record={};
 if (Row&&Catalog()) { Catalog()->TryGetRecord(Row->Id,Selection->Record); }
 Rebuild();
}
bool SDnd5eObjectBrowser::SelectById(const FDnd5eRecordId& Id)
{
 const auto* Found=AllRows.FindByPredicate([&](const auto& Row){return Row->Id==Id;});if (!Found) { return false; }
 const auto Target=*Found;
 { TGuardValue<bool> Sync(bSync,true);Filter.Reset();Search->SetText(FText{});Rows=AllRows;List->RequestListRefresh();List->SetSelection(Target);List->RequestScrollIntoView(Target); }
 Switcher->SetActiveWidgetIndex(0);Selected(Target,ESelectInfo::Direct);return true;
}
FReply SDnd5eObjectBrowser::ShowPage(int32 Index)
{
 Switcher->SetActiveWidgetIndex(Index);
 const auto& R=Selection->Record;
 if (Index==1&&!bImagesBuilt&&R.Identity.Category.IsValid())
 {
  bImagesBuilt=true;
  Dnd5eObjectBrowserDetails::Images(*Pages[1],R,GetDefault<UDnd5eEditorObjectDatasetSettings>()->ArtworkRoot.Path);
 }
 if (Index==3&&R.Identity.Category.IsValid()) { Details->SetObject(Selection.Get(),true); }
 return FReply::Handled();
}
void SDnd5eObjectBrowser::Rebuild()
{
 for (auto& Box:Pages) { Box->ClearChildren(); }
 bImagesBuilt=false;const auto& R=Selection->Record;
 if (!R.Identity.Category.IsValid()) { return; }
 Dnd5eObjectBrowserDetails::StatBlock(*Pages[0],R,GetDefault<UDnd5eEditorObjectDatasetSettings>()->ArtworkRoot.Path);
 AddRelations(*Pages[2]);
 ShowPage(Switcher->GetActiveWidgetIndex());
}

void SDnd5eObjectBrowser::AddRelations(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (UDnd5eObjectLibrary::CollectObjectReferences(R,Refs,Issues))
 {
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
   if (Target.Category==Dnd5e::Category::Object&&Catalog()->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched)
   {
    const auto Id=Matches[0];
    const FString Label=Occurrence.ContentPath.StartsWith(TEXT("/ReprintSelectors/"))?TEXT("Reprinted as ")+Target.Name:Target.Name;
    Box.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,6)[SNew(SButton)
     .Text(FText::FromString(Label+TEXT("  •  ")+Context+TEXT("  •  ")+Occurrence.ContentPath))
     .OnClicked_Lambda([this,Id](){SelectById(Id);return FReply::Handled();})];
    continue;
   }
   Text(Box,FText::FromString(Target.Category.ToString()+TEXT("  •  ")+Target.Name+TEXT("  •  ")+Context+TEXT("\n")+Occurrence.ContentPath));
  }
 }
 else { Text(Box,FText::FromString(TEXT("Unable to collect references."))); }
 Heading(Box,TEXT("Sources"));
 for (const auto& Origin:R.Header.Provenance)
 { Text(Box,FText::FromString(Origin.SourceId+TEXT("  •  ")+Origin.RelativeFilePath+TEXT("  ")+Origin.JsonPointer)); }
}
