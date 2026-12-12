// Developed by Neko Creative Technologies
#include "Browser/Classes/SDnd5eClassBrowser.h"
#include "Browser/Classes/Dnd5eClassBrowserDetails.h"
#include "Browser/Options/Dnd5eOptionBrowserDetails.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Settings/Classes/Dnd5eEditorClassDatasetSettings.h"
#include "Options/Dnd5eOptionLibrary.h"
#include "Classes/Dnd5eClassContentLibrary.h"
#include "Browser/Classes/Dnd5eClassBrowserSelection.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Dnd5eEditor.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include "DetailsViewArgs.h"
#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

namespace
{
 const FLinearColor Gold(0.82f,0.52f,0.16f),Blue(0.30f,0.63f,0.92f);
 void Text(SVerticalBox& Box,const FText& Value)
 { if (!Value.IsEmpty()) { Box.AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(Value).AutoWrapText(true)]; } }
 void Heading(SVerticalBox& Box,const FText& Value)
 {
  Box.AddSlot().AutoHeight().Padding(0,10,0,4)[SNew(STextBlock).Text(Value).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),13)).ColorAndOpacity(Gold)];
  Box.AddSlot().AutoHeight().Padding(0,0,0,7)[SNew(SBox).HeightOverride(1)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(Gold).Padding(0)]];
 }
 TSharedRef<SWidget> Rich(const FText& Markup)
 { return SNew(SRichTextBlock).Text(Markup).TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>(TEXT("NormalText"))).DecoratorStyleSet(&Dnd5eBrowserStyles::GetContentTextStyles()).AutoWrapText(true); }
 void Content(SVerticalBox& Box,const TArray<FDnd5eContentBlock>& Blocks)
 { if (!Blocks.IsEmpty()) { Box.AddSlot().AutoHeight().Padding(0,0,0,8)[Rich(Dnd5eBrowserText::FormatRichDescription(Blocks))]; } }
 FString Tooltip(const TArray<FDnd5eInlineContent>& Inlines,int32 Depth=0)
 {
  if (Depth>16) { return {}; } FString Out;
  for (const auto& I:Inlines)
  {
   if (const auto* T=I.Payload.GetPtr<FDnd5eTooltipContent>()) { if (!Out.IsEmpty()) { Out+=TEXT("\n"); } Out+=T->Tooltip; }
   else if (const auto* F=I.Payload.GetPtr<FDnd5eFormattedContent>()) { Out+=Tooltip(F->Inlines,Depth+1); }
  } return Out;
 }
 TSharedRef<SWidget> TableWidget(const FDnd5eTableContent& Table)
 {
  auto Grid=SNew(SGridPanel);int32 RowIndex=0,Remaining=4096,ColumnCount=Table.Columns.Num();
  const auto Measure=[&ColumnCount](const TArray<FDnd5eTableRowContent>& Rows)
  {
   for (const auto& Row:Rows) { int32 Width=0;for (const auto& C:Row.Cells) { Width+=FMath::Max(1,C.ColumnSpan); } ColumnCount=FMath::Max(ColumnCount,Width); }
  };
  Measure(Table.HeaderRows);Measure(Table.Rows);ColumnCount=FMath::Clamp(ColumnCount,0,64);
  const auto AddRow=[&](const FDnd5eTableRowContent& Row,bool bHeader)
  {
   if (RowIndex>=256||Remaining<=0) { return; } int32 Column=0;
   for (const auto& Cell:Row.Cells)
   {
    if (Column>=64||Remaining--<=0) { break; } const int32 Span=FMath::Clamp(Cell.ColumnSpan,1,64-Column);
    FString Full=Dnd5eBrowserText::FormatDescription(Cell.Blocks).ToString(),Tip;
    if (Full.IsEmpty()&&Cell.bHasRollRange) { Full=Dnd5eBrowserText::FormatTableRoll(Cell.RollRange); }
    for (const auto& B:Cell.Blocks) { if (const auto* P=B.Payload.GetPtr<FDnd5eParagraphContent>()) { Tip+=Tooltip(P->Inlines); } }
    if (Full.Len()>512) { Tip+=TEXT("\n")+Full; }
    const auto Align=Cell.Alignment!=EDnd5eContentAlignment::Unspecified?Cell.Alignment:Table.Columns.IsValidIndex(Column)?Table.Columns[Column].Alignment:EDnd5eContentAlignment::Left;
    Grid->AddSlot(Column,RowIndex).ColumnSpan(Span).Padding(1)
    [SNew(SBox).MinDesiredWidth(72.f*Span)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(bHeader?FLinearColor(0.12f,0.10f,0.06f):RowIndex%2?FLinearColor(0.045f,0.045f,0.045f):FLinearColor(0.075f,0.075f,0.075f)).Padding(FMargin(8,5))
     [SNew(STextBlock).Text(FText::FromString(Full.Len()>512?Full.Left(509)+TEXT("..."):Full)).ToolTipText(FText::FromString(Tip)).Font(FCoreStyle::GetDefaultFontStyle(bHeader?TEXT("Bold"):TEXT("Regular"),10)).ColorAndOpacity(bHeader?FSlateColor(Gold):FSlateColor::UseForeground()).Justification(Align==EDnd5eContentAlignment::Center?ETextJustify::Center:Align==EDnd5eContentAlignment::Right?ETextJustify::Right:ETextJustify::Left).AutoWrapText(true)]]];
    Column+=Span;
    }
    while (Column<ColumnCount&&Remaining-->0)
    {
     Grid->AddSlot(Column++,RowIndex).Padding(1)
     [SNew(SBox).MinDesiredWidth(72.f)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(bHeader?FLinearColor(0.12f,0.10f,0.06f):RowIndex%2?FLinearColor(0.045f,0.045f,0.045f):FLinearColor(0.075f,0.075f,0.075f)).Padding(FMargin(8,5))]];
    }
    ++RowIndex;
  };
  for (const auto& R:Table.HeaderRows) { AddRow(R,true); } for (const auto& R:Table.Rows) { AddRow(R,false); }
  auto Layout=SNew(SVerticalBox);
  if (!Table.Caption.IsEmpty())
  {
   Layout->AddSlot().AutoHeight().Padding(0,4,0,5)
   [SNew(STextBlock).Text(FText::FromString(Dnd5eBrowserText::FormatInlines(Table.Caption))).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12)).ColorAndOpacity(Gold).AutoWrapText(true)];
  }
  Layout->AddSlot().AutoHeight()[SNew(SScrollBox).Orientation(Orient_Horizontal)+SScrollBox::Slot()[Grid]];
  if (Remaining<=0||Table.Rows.Num()+Table.HeaderRows.Num()>256||Table.Columns.Num()>64) { Text(*Layout,FText::FromString(TEXT("Large table preview limited; the complete table is available in Typed details."))); }
  return Layout;
 }
 FDnd5eTableCellContent Cell(const FString& Value)
 {
  FDnd5eTextContent T;T.Text=Value;FDnd5eInlineContent I;I.Kind=Dnd5e::Content::Inline::Text;I.Payload=FInstancedStruct::Make<FDnd5eTextContent>(T);
  FDnd5eParagraphContent P;P.Inlines.Add(MoveTemp(I));FDnd5eContentBlock B;B.Kind=Dnd5e::Content::Block::Paragraph;B.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);
  FDnd5eTableCellContent C;C.Blocks.Add(MoveTemp(B));return C;
 }
 void Progressions(SVerticalBox& Box,const FDnd5eClassRecord& R)
 {
  Heading(Box,R.Header.DisplayName.IsEmpty()?FText::FromString(TEXT("Progression")):FText::FromString(R.Header.DisplayName));
  for (const auto& B:R.LevelTables)
  {
   FDnd5eTableContent T;if (UDnd5eContentLibrary::TryGetTable(B,T))
   {
    T.Columns.Insert(FDnd5eTableColumnContent{},0);T.Columns[0].Alignment=EDnd5eContentAlignment::Center;
    if (T.HeaderRows.IsEmpty()) { T.HeaderRows.AddDefaulted(); }
    for (int32 H=0;H<T.HeaderRows.Num();++H) { T.HeaderRows[H].Cells.Insert(Cell(H==0?TEXT("Level"):TEXT("")),0); }
    for (int32 L=0;L<T.Rows.Num();++L) { T.Rows[L].Cells.Insert(Cell(FString::FromInt(L+1)),0); }
    Content(Box,T.Intro);Box.AddSlot().AutoHeight().Padding(0,0,0,12)[TableWidget(T)];Content(Box,T.Footnotes);Content(Box,T.Outro);
   }
   else { Content(Box,{B}); }
  }
  if (!R.Progressions.IsEmpty())
  {
   Heading(Box,FText::FromString(TEXT("Spell progression")));FDnd5eTableContent T;FDnd5eTableRowContent H;H.Cells.Add(Cell(TEXT("Level")));int32 Levels=0;
   for (const auto& P:R.Progressions) { H.Cells.Add(Cell(Dnd5eClassBrowserDetails::ProgressionName(P.Field)));Levels=FMath::Max(Levels,P.Values.Num()); }
   T.HeaderRows.Add(MoveTemp(H));T.Columns.SetNum(R.Progressions.Num()+1);
   for (int32 L=0;L<Levels;++L)
   { FDnd5eTableRowContent Row;Row.Cells.Add(Cell(FString::FromInt(L+1)));for (const auto& P:R.Progressions) { Row.Cells.Add(Cell(P.Values.IsValidIndex(L)?Dnd5eBrowserText::FormatNumber(P.Values[L]):TEXT("-"))); } T.Rows.Add(MoveTemp(Row)); }
   Box.AddSlot().AutoHeight().Padding(0,0,0,12)[TableWidget(T)];
  }
  if (!R.FixedKnownSpells.IsEmpty())
  {
   Heading(Box,FText::FromString(TEXT("Fixed known-spell selections")));FDnd5eTableContent T;FDnd5eTableRowContent H;H.Cells={Cell(TEXT("Class level")),Cell(TEXT("Spell level")),Cell(TEXT("Count"))};T.HeaderRows.Add(MoveTemp(H));T.Columns.SetNum(3);
   for (const auto& P:R.FixedKnownSpells) { FDnd5eTableRowContent Row;Row.Cells={Cell(FString::FromInt(P.Level)),Cell(FString::FromInt(P.SpellLevel)),Cell(FString::FromInt(P.Count))};T.Rows.Add(MoveTemp(Row)); }
   Box.AddSlot().AutoHeight()[TableWidget(T)];
  }
  if (R.bHasFixedSpellsAllowLowerLevel) { Text(Box,FText::FromString(R.bFixedSpellsAllowLowerLevel?TEXT("Fixed spell selections may use a lower spell level."):TEXT("Fixed spell selections do not allow a lower spell level."))); }
 }
}

void SDnd5eClassBrowser::Construct(const FArguments& Args)
{
 Selection=TStrongObjectPtr<UDnd5eClassBrowserSelection>(NewObject<UDnd5eClassBrowserSelection>());
 FDetailsViewArgs DA;DA.bUpdatesFromSelection=false;DA.bLockable=false;DA.bHideSelectionTip=true;DA.NameAreaSettings=FDetailsViewArgs::HideNameArea;
 Details=FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(DA);
 Details->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([](){return false;}));
 auto Buttons=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4));const TCHAR* Names[]={TEXT("Overview"),TEXT("Progression"),TEXT("Features"),TEXT("Choices & grants"),TEXT("Lore"),TEXT("Typed details"),TEXT("Options & feats"),TEXT("Images"),TEXT("References")};
 SAssignNew(Switcher,SWidgetSwitcher);
 for (int32 I=0;I<9;++I)
 {
  Buttons->AddSlot()[SNew(SButton).Text(FText::FromString(Names[I])).OnClicked(this,&SDnd5eClassBrowser::ShowPage,I)];
  if (I==5) { Switcher->AddSlot()[Details.ToSharedRef()]; }
  else { TSharedPtr<SVerticalBox> Page;Switcher->AddSlot()[SNew(SScrollBox)+SScrollBox::Slot().Padding(0,0,12,12)[SAssignNew(Page,SVerticalBox)]];Pages.Add(Page); }
 }
 ChildSlot[SNew(SBorder).Padding(10)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(TEXT("Load classes"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadClassDataset();return FReply::Handled();})]
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[SNew(SButton).Text(FText::FromString(TEXT("Dataset settings"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenClassDatasetSettings();return FReply::Handled();})]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(this,&SDnd5eClassBrowser::Summary).AutoWrapText(true)]]
  +SVerticalBox::Slot().FillHeight(1)[SNew(SSplitter)
   +SSplitter::Slot().Value(0.27f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,8,8)[SAssignNew(SearchBox,SSearchBox).HintText(FText::FromString(TEXT("Search class names"))).OnTextChanged(this,&SDnd5eClassBrowser::SearchChanged)]
    +SVerticalBox::Slot().FillHeight(1).Padding(0,0,8,0)[SAssignNew(ClassList,SListView<FDnd5eClassBrowserRowPtr>).ListItemsSource(&Model.GetRows()).SelectionMode(ESelectionMode::Single).OnGenerateRow(this,&SDnd5eClassBrowser::GenerateRow).OnSelectionChanged(this,&SDnd5eClassBrowser::ClassChanged)]]
   +SSplitter::Slot().Value(0.73f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,6)[SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text_Lambda([this](){return FText::FromString(Model.HasClass()?Model.GetClass().Header.DisplayName:TEXT("Choose a class"));}).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),20)).ColorAndOpacity(Gold)]
     +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text_Lambda([this](){return Model.HasClass()?Dnd5eBrowserText::FormatSource(Model.GetClass().Header):FText{};}).ColorAndOpacity(Blue)]]
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,10)[SAssignNew(SubclassCombo,SComboBox<FDnd5eClassBrowserRowPtr>).OptionsSource(&SubclassOptions).OnSelectionChanged(this,&SDnd5eClassBrowser::SubclassChanged).OnGenerateWidget_Lambda([](FDnd5eClassBrowserRowPtr R){return SNew(STextBlock).Text(FText::FromString(R->Label));})
     [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(Model.HasSubclass()?Model.GetSubclass().Header.DisplayName+TEXT(" | ")+Model.GetSubclass().Identity.SourceId:TEXT("Class only - choose a subclass"));})]]
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,8)[Buttons]
    +SVerticalBox::Slot().FillHeight(1).Padding(8,0,0,0)[Switcher.ToSharedRef()]]]]];
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorClassDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eClassBrowser::RefreshCatalog); }
 RefreshCatalog();
}
SDnd5eClassBrowser::~SDnd5eClassBrowser()
{ if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); } }
FText SDnd5eClassBrowser::Summary() const
{
 const int32 Count=Session.IsValid()?Session->GetRecordCount():0;FString Prefix;
 if (Session.IsValid()&&Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure) { Prefix=TEXT("Load failed; keeping the active catalog. "); }
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d classes | %d class records | %d option definitions"),Model.GetRows().Num(),Model.GetClassCount(),Count,Session.IsValid()&&Session->GetOptionCatalog()?Session->GetOptionCatalog()->GetRecordCount():0));
}
void SDnd5eClassBrowser::RefreshCatalog()
{
 const bool HadClass=Model.HasClass();Model.Refresh(Session.IsValid()?Session->GetCatalog():nullptr);
 if (!HadClass&&!Model.HasClass()&&!Model.GetRows().IsEmpty()) { Model.SelectClass(Model.GetRows()[0]->Id); }
 SyncControls();RebuildPages();
}
void SDnd5eClassBrowser::SyncControls()
{
 TGuardValue<bool> Guard(bSyncing,true);ClassList->RequestListRefresh();ClassList->ClearSelection();
 if (Model.HasClass()) { for (const auto& R:Model.GetRows()) { if (R->Id==Model.GetClass().Header.RecordId) { ClassList->SetSelection(R,ESelectInfo::Direct);break; } } }
 SubclassOptions.Reset();auto None=MakeShared<FDnd5eClassBrowserRow>();None->Label=TEXT("Class only");SubclassOptions.Add(None);SubclassOptions.Append(Model.GetSubclasses());SubclassCombo->RefreshOptions();
 FDnd5eClassBrowserRowPtr Selected=None;if (Model.HasSubclass()) { for (const auto& R:SubclassOptions) { if (R->Id==Model.GetSubclass().Header.RecordId) { Selected=R;break; } } }
 SubclassCombo->SetSelectedItem(Selected);SubclassCombo->SetEnabled(Model.HasClass());
}
void SDnd5eClassBrowser::SearchChanged(const FText& TextValue)
{ if (bSyncing) { return; } Model.SetFilter(TextValue.ToString());SyncControls();RebuildPages(); }
void SDnd5eClassBrowser::ClassChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type)
{ if (bSyncing||!Row.IsValid()) { return; } const auto Id=Row->Id;SelectClassById(Id); }
void SDnd5eClassBrowser::SubclassChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type)
{ if (bSyncing||!Row.IsValid()) { return; } const auto Id=Row->Id;if (Model.SelectSubclass(Id)) { SyncControls();RebuildPages(); } }
bool SDnd5eClassBrowser::SelectClassById(const FDnd5eRecordId& Id)
{
 if (!Model.SelectClass(Id)) { return false; }
 if (!Model.GetRows().ContainsByPredicate([&](const auto& R){return R->Id==Id;}))
 { Model.SetFilter(TEXT(""));TGuardValue<bool> Guard(bSyncing,true);SearchBox->SetText(FText{}); }
 SyncControls();RebuildPages();return true;
}
TSharedRef<ITableRow> SDnd5eClassBrowser::GenerateRow(FDnd5eClassBrowserRowPtr Row,const TSharedRef<STableViewBase>& Owner)
{ return SNew(STableRow<FDnd5eClassBrowserRowPtr>,Owner)[SNew(STextBlock).Text(FText::FromString(Row->Label)).Margin(FMargin(4,5))]; }
FReply SDnd5eClassBrowser::ShowPage(int32 Index)
{
 if (Index==7)
 {
  const int32 Previous=Switcher->GetActiveWidgetIndex();const bool OptionContext=Previous==6||(Previous==5&&!Selection->Option.Header.DisplayName.IsEmpty());
  if (Previous!=7&&!OptionContext&&Model.HasClass())
  { auto Images=Model.GetClass().SupplementaryContent.Images;if (Model.HasSubclass()) { Images.Append(Model.GetSubclass().SupplementaryContent.Images); }SetArtwork(Model.HasSubclass()?Model.GetClass().Header.DisplayName+TEXT(" / ")+Model.GetSubclass().Header.DisplayName:Model.GetClass().Header.DisplayName,Images); }
  if (!bArtworkBuilt) { RebuildArtwork(); }
 }
 if (Index==8&&!bReferencesBuilt) { RebuildReferenceInventory(); }Switcher->SetActiveWidgetIndex(Index);return FReply::Handled();
}
void SDnd5eClassBrowser::AddRecordGrants(SVerticalBox& Box,const FDnd5eClassRecord& R,const FText& Label)
{
 if (!Dnd5eClassBrowserDetails::HasGrants(R)) { return; } Heading(Box,Label);
 Text(Box,Dnd5eClassBrowserDetails::Training(R));
 if (R.bHasStartingEquipment)
 { Content(Box,R.StartingEquipment.DefaultDescription);Content(Box,R.StartingEquipment.Entries);Text(Box,Dnd5eClassBrowserDetails::Equipment(R)); }
 Text(Box,Dnd5eClassBrowserDetails::SpellGrants(R));Text(Box,Dnd5eClassBrowserDetails::ProgressionChoices(R));AddOptionLinks(Box,R);
}
void SDnd5eClassBrowser::AddReferencedFeatures(SVerticalBox& Box,const FDnd5eClassRecord& R,TSet<FDnd5eRecordId> Active,int32 Depth,int32& Remaining)
{
 if (!Session.IsValid()||!Session->GetCatalog()||Depth>=6||Remaining<=0) { return; } Active.Add(R.Header.RecordId);
 FDnd5eSpell Proxy;Proxy.Header=R.Header;Proxy.Description=R.Description;TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eSpellContentLibrary::CollectSpellReferences(Proxy,Refs,Issues)) { return; } TSet<FDnd5eRecordId> Shown;
 for (const auto& Ref:Refs)
 {
  const auto C=Ref.Reference.TargetSelector.Category;if (C!=Dnd5e::Category::ClassFeature&&C!=Dnd5e::Category::SubclassFeature) { continue; }
  FDnd5eClassRecord Target;TArray<FDnd5eRecordId> Ids;
  if (Session->GetCatalog()->ResolveReference(R.Header.RecordId.DatasetNamespace,Ref.Reference,false,Target,Ids)!=EDnd5eClassMatchStatus::Matched||Active.Contains(Target.Header.RecordId)||Shown.Contains(Target.Header.RecordId)) { continue; }
  Shown.Add(Target.Header.RecordId);if (--Remaining<0) { break; } auto Body=SNew(SVerticalBox);Content(*Body,Target.Description);
  Text(*Body,Dnd5eClassBrowserDetails::Overview(Target));Text(*Body,Dnd5eClassBrowserDetails::SpellGrants(Target));Text(*Body,Dnd5eClassBrowserDetails::ProgressionChoices(Target));
  const auto Id=Target.Header.RecordId;Body->AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Inspect feature"))).OnClicked(this,&SDnd5eClassBrowser::InspectFeature,Id)];
  AddReferencedFeatures(*Body,Target,Active,Depth+1,Remaining);
  Box.AddSlot().AutoHeight().Padding(12,4,0,6)[SNew(SExpandableArea).InitiallyCollapsed(true).HeaderContent()[SNew(STextBlock).Text(FText::FromString(Target.Header.DisplayName+TEXT(" | ")+Target.Identity.SourceId))].BodyContent()[Body]];
 }
}
void SDnd5eClassBrowser::AddFeatures()
{
 auto& Box=*Pages[2];int32 Remaining=256;
 for (const auto& F:Model.GetFeatures())
 {
  Heading(Box,FText::FromString(FString::Printf(TEXT("Level %d - %s"),F.Level,F.bSubclass?TEXT("Subclass"):TEXT("Class"))));
  if (!F.bResolved) { Text(Box,FText::FromString(TEXT("Feature not loaded: ")+F.Link.SourceUid));continue; }
  const auto Id=F.Record.Header.RecordId;
  Box.AddSlot().AutoHeight().Padding(0,0,0,5)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(F.Record.Header.DisplayName)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12))]
   +SHorizontalBox::Slot().AutoWidth().Padding(8,0)[SNew(STextBlock).Text(Dnd5eBrowserText::FormatSource(F.Record.Header)).ColorAndOpacity(Blue)]
   +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Inspect"))).OnClicked(this,&SDnd5eClassBrowser::InspectFeature,Id)]];
  if (F.Link.bGainSubclassFeature) { Text(Box,FText::FromString(TEXT("Subclass feature level"))); }
  Content(Box,F.Record.Description);Text(Box,Dnd5eClassBrowserDetails::Overview(F.Record));AddOptionLinks(Box,F.Record);AddReferencedFeatures(Box,F.Record,{},0,Remaining);
 }
 const int64 Declared=static_cast<int64>(Model.GetClass().Features.Num())+(Model.HasSubclass()?Model.GetSubclass().Features.Num():0);
 if (Declared>Model.GetFeatures().Num()) { Text(Box,FText::FromString(TEXT("Large feature-list preview limited to 1024 links; all declarations remain in Typed details."))); }
 if (Model.GetFeatures().IsEmpty()) { Text(Box,FText::FromString(TEXT("No feature links are declared for this selection."))); }
 if (Remaining<=0) { Text(Box,FText::FromString(TEXT("Referenced-feature preview limit reached. Use Inspect to read individual records."))); }
}
FReply SDnd5eClassBrowser::InspectFeature(FDnd5eRecordId Id)
{
 FDnd5eClassRecord R;if (Session.IsValid()&&Session->GetCatalog()&&Session->GetCatalog()->TryGetRecord(Id,R))
 { Details->SetObject(nullptr);Selection->Option={};Selection->Feature=MoveTemp(R);Details->SetObject(Selection.Get());Details->ForceRefresh();ShowPage(5); } return FReply::Handled();
}
void SDnd5eClassBrowser::RebuildPages()
{
 Details->SetObject(nullptr);
 for (const auto& P:Pages) { P->ClearChildren(); }bReferencesBuilt=false;Text(*Pages[7],FText::FromString(TEXT("Open References to inspect Content and structured targets."))); Selection->Class={};Selection->Subclass={};Selection->Feature={};Selection->Option={};SetArtwork(TEXT(""),{});RebuildOptionChoices();
 if (!Model.HasClass())
 { for (int32 I=0;I<5;++I) { const auto& P=Pages[I];Text(*P,FText::FromString(Model.GetClassCount()==0?TEXT("Choose a local class dataset in Dataset settings, then Load classes."):TEXT("Select a class from the list."))); } return; }
 auto Images=Model.GetClass().SupplementaryContent.Images;if (Model.HasSubclass()) { Images.Append(Model.GetSubclass().SupplementaryContent.Images); }SetArtwork(Model.HasSubclass()?Model.GetClass().Header.DisplayName+TEXT(" / ")+Model.GetSubclass().Header.DisplayName:Model.GetClass().Header.DisplayName,Images);
 Selection->Class=Model.GetClass();if (Model.HasSubclass()) { Selection->Subclass=Model.GetSubclass(); } Details->SetObject(Selection.Get());Details->ForceRefresh();
 Heading(*Pages[0],FText::FromString(TEXT("Class overview")));Text(*Pages[0],Dnd5eClassBrowserDetails::Overview(Model.GetClass()));Content(*Pages[0],Model.GetClass().Description);Text(*Pages[0],Dnd5eClassBrowserDetails::Citations(Model.GetClass()));AddOptionLinks(*Pages[0],Model.GetClass());
 if (Model.HasSubclass()) { Heading(*Pages[0],FText::FromString(Model.GetSubclass().Header.DisplayName));Text(*Pages[0],Dnd5eClassBrowserDetails::Overview(Model.GetSubclass()));Content(*Pages[0],Model.GetSubclass().Description);Text(*Pages[0],Dnd5eClassBrowserDetails::Citations(Model.GetSubclass()));AddOptionLinks(*Pages[0],Model.GetSubclass()); }
 Progressions(*Pages[1],Model.GetClass());if (Model.HasSubclass()) { Progressions(*Pages[1],Model.GetSubclass()); }
 AddFeatures();AddRecordGrants(*Pages[3],Model.GetClass(),FText::FromString(TEXT("Class choices & grants")));
 if (Model.HasSubclass()) { AddRecordGrants(*Pages[3],Model.GetSubclass(),FText::FromString(Model.GetSubclass().Header.DisplayName)); }
 for (const auto& F:Model.GetFeatures()) { if (F.bResolved) { AddRecordGrants(*Pages[3],F.Record,FText::FromString(FString::Printf(TEXT("Level %d - %s"),F.Level,*F.Record.Header.DisplayName))); } }
 const auto Lore=[&](const FDnd5eClassRecord& R)
 {
  Heading(*Pages[4],FText::FromString(R.Header.DisplayName));Content(*Pages[4],R.SupplementaryContent.Entries);
  if (!R.bHasSupplementaryContent||R.SupplementaryContent.Entries.IsEmpty()) { Text(*Pages[4],FText::FromString(TEXT("No lore text is available for this record in the loaded dataset."))); }
  if (!R.SupplementaryContent.Images.IsEmpty()) { Pages[4]->AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("View artwork"))).OnClicked(this,&SDnd5eClassBrowser::ShowPage,7)]; }
 };
 Lore(Model.GetClass());if (Model.HasSubclass()) { Lore(Model.GetSubclass()); }
 if (Switcher->GetActiveWidgetIndex()==7) { RebuildArtwork(); }if (Switcher->GetActiveWidgetIndex()==8) { RebuildReferenceInventory(); }

}

void SDnd5eClassBrowser::RebuildOptionChoices()
{
 TGuardValue<bool> Guard(bSyncing,true);OptionRows.Reset();auto& Page=*Pages[5];
 auto* Catalog=Session.IsValid()?Session->GetOptionCatalog():nullptr;
 if (!Catalog) { Text(Page,FText::FromString(TEXT("Enable Load Character Options in Dataset settings, then Load classes. The option root must contain feats.json and optionalfeatures.json.")));return; }
 for (const auto& Id:Catalog->QueryIds(TEXT(""),FGameplayTag{}))
 {
  FDnd5eCharacterOption R;if (!Catalog->TryGetRecord(Id,R)) { continue; }auto Row=MakeShared<FDnd5eClassBrowserRow>();Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->Label=Row->Name+TEXT(" | ")+Row->Source+(Id.Category==Dnd5e::Category::Feat?TEXT(" | Feat"):TEXT(" | Optional feature"));OptionRows.Add(Row);
 }
 OptionRows.Sort([](const auto& A,const auto& B){return A->Label.Compare(B->Label,ESearchCase::IgnoreCase)<0;});
 Text(Page,FText::FromString(FString::Printf(TEXT("%d loaded definitions. These are inspection candidates; prerequisites and grants are not applied."),OptionRows.Num())));
 Page.AddSlot().AutoHeight().Padding(0,0,0,12)[SAssignNew(OptionCombo,SComboBox<FDnd5eClassBrowserRowPtr>).OptionsSource(&OptionRows).OnGenerateWidget_Lambda([](FDnd5eClassBrowserRowPtr R){return SNew(STextBlock).Text(FText::FromString(R->Label));}).OnSelectionChanged(this,&SDnd5eClassBrowser::OptionChanged)
 [SNew(STextBlock).Text_Lambda([this](){auto R=OptionCombo->GetSelectedItem();return FText::FromString(R.IsValid()?R->Label:TEXT("Choose an optional feature or feat"));})]];
 Page.AddSlot().AutoHeight()[SAssignNew(OptionBody,SVerticalBox)];
}
void SDnd5eClassBrowser::OptionChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type)
{ if (!bSyncing&&Row.IsValid()) { const auto Id=Row->Id;SelectOptionById(Id); } }
FReply SDnd5eClassBrowser::InspectOption(FDnd5eRecordId Id) { SelectOptionById(Id);return FReply::Handled(); }
bool SDnd5eClassBrowser::SelectOptionById(const FDnd5eRecordId& Id)
{
 auto* C=Session.IsValid()?Session->GetOptionCatalog():nullptr;FDnd5eCharacterOption R;if (!C||!OptionBody.IsValid()||!C->TryGetRecord(Id,R)) { return false; }
 SetArtwork(R.Header.DisplayName,R.SupplementaryContent.Images);Details->SetObject(nullptr);Selection->Option=R;Selection->Feature={};Details->SetObject(Selection.Get());Details->ForceRefresh();OptionBody->ClearChildren();
 { TGuardValue<bool> Guard(bSyncing,true);for (const auto& Row:OptionRows) { if (Row->Id==Id) { OptionCombo->SetSelectedItem(Row);break; } } }
 auto& Box=*OptionBody;Heading(Box,FText::FromString(R.Header.DisplayName));Text(Box,Dnd5eBrowserText::FormatSource(R.Header));Text(Box,Dnd5eOptionBrowserDetails::Summary(R));Text(Box,Dnd5eOptionBrowserDetails::Prerequisites(R));Content(Box,R.Description);Text(Box,Dnd5eOptionBrowserDetails::Grants(R));
 if (R.bHasSupplementaryContent) { Heading(Box,FText::FromString(TEXT("Lore")));Content(Box,R.SupplementaryContent.Entries);if (!R.SupplementaryContent.Images.IsEmpty()) { Box.AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("View artwork"))).OnClicked(this,&SDnd5eClassBrowser::ShowPage,7)]; } }
 const auto Report=UDnd5eOptionLibrary::ReportOptionReferences(C,R);
 for (const auto& Link:Report.Resolutions)
 {
  Text(Box,FText::FromString(Link.Selector.Name+TEXT(" | ")+UEnum::GetValueAsString(Link.Status)));if (Link.Status==EDnd5eOptionMatchStatus::Matched) { const auto Target=Link.Candidates[0];Box.AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Inspect ")+Link.Selector.Name)).OnClicked(this,&SDnd5eClassBrowser::InspectOption,Target)]; }
 }
 for (const auto& S:R.ReprintSelectors)
 { TArray<FDnd5eRecordId> Ids;const auto Status=C->MatchSelector(Id.DatasetNamespace,S,Ids);Text(Box,FText::FromString(TEXT("Reprinted as: ")+S.Name+TEXT(" | ")+S.SourceId+TEXT(" | ")+UEnum::GetValueAsString(Status)));if (Status==EDnd5eOptionMatchStatus::Matched) { Box.AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Inspect reprint"))).OnClicked(this,&SDnd5eClassBrowser::InspectOption,Ids[0])]; } }
 FDnd5eClassRecord Proxy;Proxy.Header=R.Header;Proxy.OtherSources=R.OtherSources;Proxy.OtherSources.Append(R.AdditionalSources);Text(Box,Dnd5eClassBrowserDetails::Citations(Proxy));Box.AddSlot().AutoHeight().Padding(0,8)[SNew(SButton).Text(FText::FromString(TEXT("Inspect full typed option"))).OnClicked(this,&SDnd5eClassBrowser::ShowPage,5)];ShowPage(6);return true;
}
void SDnd5eClassBrowser::AddOptionLinks(SVerticalBox& Box,const FDnd5eClassRecord& R)
{
 auto* C=Session.IsValid()?Session->GetOptionCatalog():nullptr;if (!C) { return; }
 const auto Report=UDnd5eOptionLibrary::ReportClassReferences(C,R);
 for (const auto& Link:Report.Resolutions)
 {
  Text(Box,FText::FromString(TEXT("Definition: ")+Link.Selector.Name+TEXT(" | ")+UEnum::GetValueAsString(Link.Status)));
  if (Link.Status==EDnd5eOptionMatchStatus::Matched) { Box.AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Inspect ")+Link.Selector.Name)).OnClicked(this,&SDnd5eClassBrowser::InspectOption,Link.Candidates[0])]; }
 }
 for (const auto& P:R.GrantProgressions)
 {
  if (!Dnd5e::Options::IsCategory(P.Category)) { continue; }const auto Ids=C->QueryProgression(R.Header.RecordId.DatasetNamespace,P);auto Choices=SNew(SVerticalBox);int32 Count=0;
  for (const auto& Id:Ids)
  { if (Count++>=1024) { break; }FDnd5eCharacterOption O;if (C->TryGetRecord(Id,O)) { Choices->AddSlot().AutoHeight().Padding(0,1)[SNew(SButton).Text(FText::FromString(O.Header.DisplayName+TEXT(" | ")+O.Identity.SourceId)).OnClicked(this,&SDnd5eClassBrowser::InspectOption,Id)]; } }
  Box.AddSlot().AutoHeight().Padding(0,4)[SNew(SExpandableArea).InitiallyCollapsed(true).HeaderContent()[SNew(STextBlock).Text(FText::FromString(P.Name+FString::Printf(TEXT(" - %d matching definitions (eligibility not evaluated)"),Ids.Num())))].BodyContent()[Choices]];
 }
}

void SDnd5eClassBrowser::SetArtwork(const FString& Label,const TArray<FDnd5eContentBlock>& Images)
{ SelectedArtwork=Images;ArtworkLabel=Label;bArtworkBuilt=false;Pages[6]->ClearChildren();Text(*Pages[6],FText::FromString(TEXT("Open Images to load artwork for this selection."))); }
void SDnd5eClassBrowser::RebuildArtwork()
{
 auto& Box=*Pages[6];Box.ClearChildren();Heading(Box,FText::FromString(ArtworkLabel.IsEmpty()?TEXT("Artwork"):ArtworkLabel));
 Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(SelectedArtwork,GetDefault<UDnd5eEditorClassDatasetSettings>()->ArtworkRoot.Path)];bArtworkBuilt=true;
}

void SDnd5eClassBrowser::AddReferenceInventory(SVerticalBox& Box,const FDnd5eClassRecord& R)
{
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eClassContentLibrary::CollectClassReferences(R,Refs,Issues)) { Text(Box,FText::FromString(TEXT("Reference collection failed for ")+R.Header.DisplayName));return; }
 if (Refs.IsEmpty()) { return; }Heading(Box,FText::FromString(R.Header.DisplayName+FString::Printf(TEXT(" - %d reference occurrences"),Refs.Num())));
 int32 Shown=0;for (const auto& F:Refs)
 {
  if (Shown++>=1024) { Text(Box,FText::FromString(TEXT("Reference preview limited to 1024 occurrences for this record; the collector API returns the complete bounded result.")));break; }
  const auto& S=F.Reference.TargetSelector;FString Status=TEXT("Target domain: ")+S.Category.ToString();FDnd5eRecordId Target;bool bOption=false,bClass=false;
  if (!S.bHasSource) { Status=TEXT("Publication context required"); }
  if (Session.IsValid()&&Dnd5e::Options::IsCategory(S.Category)&&Session->GetOptionCatalog())
  { FDnd5eCharacterOption O;TArray<FDnd5eRecordId> Ids;const auto Result=Session->GetOptionCatalog()->ResolveReference(R.Header.RecordId.DatasetNamespace,F.Reference,O,Ids);Status=UEnum::GetValueAsString(Result);if (Result==EDnd5eOptionMatchStatus::Matched) { Target=Ids[0];bOption=true; } }
  else if (Session.IsValid()&&Dnd5e::Classes::IsCategory(S.Category)&&Session->GetCatalog())
  { FDnd5eClassRecord O;TArray<FDnd5eRecordId> Ids;const auto Result=Session->GetCatalog()->ResolveReference(R.Header.RecordId.DatasetNamespace,F.Reference,false,O,Ids);Status=UEnum::GetValueAsString(Result);if (Result==EDnd5eClassMatchStatus::Matched) { Target=Ids[0];bClass=true; } }
  auto Row=SNew(SVerticalBox);Row->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(S.Name+(S.bHasSource?TEXT(" | ")+S.SourceId:TEXT(" | source omitted")))).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10))];
  Row->AddSlot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Status+TEXT("\n")+F.ContentPath)).AutoWrapText(true)];
  if (bOption) { Row->AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Inspect option"))).OnClicked(this,&SDnd5eClassBrowser::InspectOption,Target)]; }
  else if (bClass) { Row->AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Inspect class record"))).OnClicked(this,&SDnd5eClassBrowser::InspectClassRecord,Target)]; }
  Box.AddSlot().AutoHeight().Padding(0,0,0,8)[Row];
 }
 for (const auto& D:Issues) { Text(Box,FText::FromString(D.Message)); }
}

void SDnd5eClassBrowser::RebuildReferenceInventory()
{
 auto& Box=*Pages[7];Box.ClearChildren();bReferencesBuilt=true;
 if (!Model.HasClass()) { Text(Box,FText::FromString(TEXT("Select a class to inspect its reference inventory.")));return; }
 AddReferenceInventory(Box,Model.GetClass());if (Model.HasSubclass()) { AddReferenceInventory(Box,Model.GetSubclass()); }
 for (const auto& F:Model.GetFeatures()) { if (F.bResolved) { AddReferenceInventory(Box,F.Record); } }
}
FReply SDnd5eClassBrowser::InspectClassRecord(FDnd5eRecordId Id)
{
 if (Id.Category==Dnd5e::Category::Class) { if (SelectClassById(Id)) { ShowPage(0); }return FReply::Handled(); }
 FDnd5eClassRecord R;FDnd5eRecordId Parent;
 if (Id.Category==Dnd5e::Category::Subclass&&Session.IsValid()&&Session->GetCatalog()&&Session->GetCatalog()->TryGetRecord(Id,R)&&Dnd5e::Classes::TryMakeId(Id.DatasetNamespace,R.ParentClass,Parent)&&SelectClassById(Parent)&&Model.SelectSubclass(Id))
 { SyncControls();RebuildPages();ShowPage(0);return FReply::Handled(); }
 return InspectFeature(Id);
}
