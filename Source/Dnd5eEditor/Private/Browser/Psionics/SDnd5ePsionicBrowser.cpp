// Developed by Neko Creative Technologies
#include "Browser/Psionics/SDnd5ePsionicBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Subsystems/Psionics/Dnd5eEditorPsionicDatasetSubsystem.h"
#include "Psionics/Dnd5ePsionicLibrary.h"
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

namespace Dnd5ePsionicBrowser
{
 FString KindLabel(const FDnd5ePsionic& Record)
 {
  return Record.Kind==EDnd5ePsionicKind::Discipline?Record.Order+TEXT(" discipline"):TEXT("Psionic talent");
 }

 FString EffectLabel(const FDnd5ePsionicEffect& Effect)
 {
  TArray<FString> Terms;
  if (Effect.bHasCost)
  {
   const FString Cost=Effect.MinCost==Effect.MaxCost?FString::FromInt(Effect.MinCost):FString::Printf(TEXT("%d-%d"),Effect.MinCost,Effect.MaxCost);
   Terms.Add(Cost+TEXT(" psi"));
  }
  if (Effect.bRequiresConcentration)
  {
   const auto& Time=Effect.ConcentrationDuration;
   const int32 Count=Time.Amount.Integer;
   const TCHAR* Unit=Time.Unit==EDnd5eTimeUnit::Round?TEXT("round"):Time.Unit==EDnd5eTimeUnit::Minute?TEXT("minute"):TEXT("hour");
   Terms.Add(FString::Printf(TEXT("concentration, %d %s%s"),Count,Unit,Count==1?TEXT(""):TEXT("s")));
  }
  return Terms.IsEmpty()?Effect.Name:Effect.Name+TEXT(" (")+FString::Join(Terms,TEXT(", "))+TEXT(")");
 }
}

void SDnd5ePsionicBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5ePsionicBrowserSelection>());
 FDetailsViewArgs DA;DA.bUpdatesFromSelection=false;DA.bLockable=false;DA.bHideSelectionTip=true;DA.NameAreaSettings=FDetailsViewArgs::HideNameArea;
 Details=FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(DA);
 Details->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([](){return false;}));
 auto Buttons=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4));
 SAssignNew(Switcher,SWidgetSwitcher);
 const TCHAR* Labels[]={TEXT("Overview"),TEXT("References"),TEXT("Typed details")};
 for (int32 I=0;I<static_cast<int32>(UE_ARRAY_COUNT(Labels));++I)
 {
  Buttons->AddSlot()[SNew(SButton).Text(FText::FromString(Labels[I])).OnClicked(this,&SDnd5ePsionicBrowser::ShowPage,I)];
  if (I==2) { Switcher->AddSlot()[Details.ToSharedRef()]; }
  else
  {
   auto Box=SNew(SVerticalBox);Pages.Add(Box);
   Switcher->AddSlot()[SNew(SScrollBox)+SScrollBox::Slot().Padding(0,0,10,8)[Box]];
  }
 }
 ChildSlot[SNew(SBorder).Padding(10)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(TEXT("Load psionics"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadPsionicDataset();return FReply::Handled();})]
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[SNew(SButton).Text(FText::FromString(TEXT("Dataset settings"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenPsionicDatasetSettings();return FReply::Handled();})]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(this,&SDnd5ePsionicBrowser::Summary).AutoWrapText(true)]]
  +SVerticalBox::Slot().FillHeight(1)[SNew(SSplitter)
   +SSplitter::Slot().Value(0.31f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,8,8)[SAssignNew(Search,SSearchBox).HintText(FText::FromString(TEXT("Filter by name"))).OnTextChanged(this,&SDnd5ePsionicBrowser::FilterChanged)]
    +SVerticalBox::Slot().FillHeight(1).Padding(0,0,8,0)[SAssignNew(List,SListView<FDnd5ePsionicRowPtr>).ListItemsSource(&Rows).SelectionMode(ESelectionMode::Single).OnGenerateRow(this,&SDnd5ePsionicBrowser::GenerateRow).OnSelectionChanged(this,&SDnd5ePsionicBrowser::Selected)]]
   +SSplitter::Slot().Value(0.69f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,8)[SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text_Lambda([this](){const auto& Name=Selection->Record.Header.DisplayName;return FText::FromString(Name.IsEmpty()?TEXT("Choose a psionic"):Name);}).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),20)).AutoWrapText(true).ColorAndOpacity(Gold)]
     +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text_Lambda([this](){return Selection->Record.Identity.Category.IsValid()?Dnd5eBrowserText::FormatSource(Selection->Record.Header):FText{};}).ColorAndOpacity(Blue)]]
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,10)[Buttons]
    +SVerticalBox::Slot().FillHeight(1).Padding(8,0,0,0)[Switcher.ToSharedRef()]]]]];
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorPsionicDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5ePsionicBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5ePsionicBrowser::~SDnd5ePsionicBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
UDnd5ePsionicCatalogObject* SDnd5ePsionicBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5ePsionicBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect psionics.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d psionics"),Rows.Num(),AllRows.Num()));
}
TSharedRef<ITableRow> SDnd5ePsionicBrowser::GenerateRow(FDnd5ePsionicRowPtr Row,const TSharedRef<STableViewBase>& Owner)
{
 return SNew(STableRow<FDnd5ePsionicRowPtr>,Owner).Padding(4)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Name)).AutoWrapText(true)]
  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Kind+TEXT("  •  ")+Row->Source)).ColorAndOpacity(Blue)]];
}
void SDnd5ePsionicBrowser::RefreshCatalog()
{
 AllRows.Reset();
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),EDnd5ePsionicKind::Unspecified))
  {
   FDnd5ePsionic R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5ePsionicBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->Kind=Dnd5ePsionicBrowser::KindLabel(R);AllRows.Add(Row);
  }
  AllRows.StableSort([](const auto& A,const auto& B){return A->Name==B->Name?A->Source<B->Source:A->Name<B->Name;});
 }
 FilterRows(!Selection->Record.Identity.Category.IsValid());
}
void SDnd5ePsionicBrowser::FilterChanged(const FText& TextValue)
{ if (!bSync) { Filter=TextValue.ToString().TrimStartAndEnd();FilterRows(false); } }
void SDnd5ePsionicBrowser::FilterRows(bool bSelectFirst)
{
 FDnd5ePsionicRowPtr Match;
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
void SDnd5ePsionicBrowser::Selected(FDnd5ePsionicRowPtr Row,ESelectInfo::Type Type)
{
 if (bSync) { return; }
 Details->SetObject(nullptr);Selection->Record={};
 if (Row&&Catalog()) { Catalog()->TryGetRecord(Row->Id,Selection->Record); }
 Rebuild();
}
bool SDnd5ePsionicBrowser::SelectById(const FDnd5eRecordId& Id)
{
 const auto* Found=AllRows.FindByPredicate([&](const auto& Row){return Row->Id==Id;});if (!Found) { return false; }
 const auto Target=*Found;
 { TGuardValue<bool> Sync(bSync,true);Filter.Reset();Search->SetText(FText{});Rows=AllRows;List->RequestListRefresh();List->SetSelection(Target);List->RequestScrollIntoView(Target); }
 Switcher->SetActiveWidgetIndex(0);Selected(Target,ESelectInfo::Direct);return true;
}
FReply SDnd5ePsionicBrowser::ShowPage(int32 Index)
{
 Switcher->SetActiveWidgetIndex(Index);
 if (Index==2&&Selection->Record.Identity.Category.IsValid()) { Details->SetObject(Selection.Get(),true); }
 return FReply::Handled();
}

void SDnd5ePsionicBrowser::Rebuild()
{
 for (auto& Box:Pages) { Box->ClearChildren(); }
 const auto& R=Selection->Record;
 if (!R.Identity.Category.IsValid()) { return; }
 auto& Overview=*Pages[0];
 Overview.AddSlot().AutoHeight().Padding(0,0,0,10)[SNew(STextBlock).Text(FText::FromString(Dnd5ePsionicBrowser::KindLabel(R)))
  .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"),11)).ColorAndOpacity(Blue)];
 Content(Overview,R.Description);
 if (!R.Focus.IsEmpty())
 {
  Heading(Overview,TEXT("Psychic Focus"));
  Content(Overview,R.Focus);
 }
 for (const auto& Mode:R.Modes)
 {
  Heading(Overview,Dnd5ePsionicBrowser::EffectLabel(Mode.Effect));
  Content(Overview,Mode.Effect.Description);
  for (const auto& Sub:Mode.Submodes)
  {
   auto Body=SNew(SVerticalBox);
   Body->AddSlot().AutoHeight().Padding(0,4,0,5)[SNew(STextBlock).Text(FText::FromString(Dnd5ePsionicBrowser::EffectLabel(Sub)))
    .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),11)).ColorAndOpacity(Blue).AutoWrapText(true)];
   Content(*Body,Sub.Description);
   Overview.AddSlot().AutoHeight().Padding(18,0,0,0)[Body];
  }
 }
 AddRelations(*Pages[1]);
 ShowPage(Switcher->GetActiveWidgetIndex());
}

void SDnd5ePsionicBrowser::AddRelations(SVerticalBox& Box)
{
 const auto& R=Selection->Record;
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (UDnd5ePsionicLibrary::CollectPsionicReferences(R,Refs,Issues))
 {
  Heading(Box,FString::Printf(TEXT("References (%d)"),Refs.Num()));
  int32 Remaining=1024;
  for (const auto& Occurrence:Refs)
  {
   if (--Remaining<0) { Text(Box,FText::FromString(TEXT("Reference preview limited to 1024 rows.")));break; }
   const auto& Ref=Occurrence.Reference;
   if (!Ref.bHasTargetSelector) { Text(Box,FText::FromString(Ref.SourceReference+TEXT("\n")+Occurrence.ContentPath));continue; }
   const auto& Target=Ref.TargetSelector;
   FString Context=Target.bHasSource?Target.SourceId:TEXT("Source omitted");
   TArray<FDnd5eRecordId> Matches;
   if (Target.Category==Dnd5e::Category::Psionic&&Catalog()->MatchSelector(R.Header.RecordId.DatasetNamespace,Target,Matches)==EDnd5eOptionMatchStatus::Matched)
   {
    const auto Id=Matches[0];
    Box.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,6)[SNew(SButton)
     .Text(FText::FromString(Target.Name+TEXT("  •  ")+Context+TEXT("  •  ")+Occurrence.ContentPath))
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
