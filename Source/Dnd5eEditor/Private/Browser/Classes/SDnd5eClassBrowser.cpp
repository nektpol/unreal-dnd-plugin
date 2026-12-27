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
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserReferenceWidgets.h"
#include "Browser/Dnd5eBrowserTable.h"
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
#include "Widgets/Input/SHyperlink.h"
#include "Styling/SlateStyle.h"
#include "Widgets/Input/SCheckBox.h"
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
 const FLinearColor Gold(0.82f, 0.52f, 0.16f);
 const FLinearColor WorkspaceColor(FColor(23, 23, 23));
 const FLinearColor PanelColor(FColor(32, 32, 32));
 const FLinearColor HeaderColor(FColor(44, 44, 44));
 const FLinearColor ActiveTabColor(FColor(123, 87, 44));

 FSlateColor SourceColor(const FDnd5eRecordHeader& Header)
 {
  return Dnd5eBrowserStyles::GetSourceColor(Header.Provenance.IsEmpty() ? FString() : Header.Provenance[0].SourceId);
 }

 void RecordHeading(SVerticalBox& Box, const FDnd5eRecordHeader& Header)
 {
  Box.AddSlot().AutoHeight().Padding(0, 8, 0, 6)
  [
   SNew(SHorizontalBox)
   + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 10, 0)
   [
    SNew(STextBlock).Text(FText::FromString(Header.DisplayName)).AutoWrapText(true)
    .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 15)).ColorAndOpacity(Dnd5eBrowserStyles::GetTitleColor())
   ]
   + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
   [
    SNew(STextBlock).Text(Dnd5eBrowserText::FormatSource(Header)).ColorAndOpacity(SourceColor(Header))
   ]
  ];
 }
 void Text(SVerticalBox& Box,const FText& Value)
 { if (!Value.IsEmpty()) { Box.AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(Value).AutoWrapText(true)]; } }
 void Heading(SVerticalBox& Box,const FText& Value)
 {
  Box.AddSlot().AutoHeight().Padding(0,10,0,4)[SNew(STextBlock).Text(Value).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),13)).ColorAndOpacity(Gold)];
  Box.AddSlot().AutoHeight().Padding(0,0,0,7)[SNew(SBox).HeightOverride(1)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).BorderBackgroundColor(Gold).Padding(0)]];
 }
 using Dnd5eBrowserTable::TableWidget;
 FDnd5eInlineContent TextInline(const FString& Value)
 {
  FDnd5eTextContent TextPayload;
  TextPayload.Text = Value;
  FDnd5eInlineContent Inline;
  Inline.Kind = Dnd5e::Content::Inline::Text;
  Inline.Payload.InitializeAs<FDnd5eTextContent>(MoveTemp(TextPayload));
  return Inline;
 }

 FDnd5eTableCellContent Cell(const FString& Value)
 {
  FDnd5eParagraphContent Paragraph;
  Paragraph.Inlines.Add(TextInline(Value));
  FDnd5eTableCellContent Result;
  auto& Block = Result.Blocks.AddDefaulted_GetRef();
  Block.Kind = Dnd5e::Content::Block::Paragraph;
  Block.Payload.InitializeAs<FDnd5eParagraphContent>(MoveTemp(Paragraph));
  return Result;
 }
 void Progressions(SVerticalBox& Box,const FDnd5eClassRecord& R, const Dnd5eBrowserContent::FLinks& Links)
 {
  RecordHeading(Box, R.Header);
  for (const auto& B:R.LevelTables)
  {
   FDnd5eTableContent T;if (UDnd5eContentLibrary::TryGetTable(B,T))
   {
    T.Columns.Insert(FDnd5eTableColumnContent{},0);T.Columns[0].Alignment=EDnd5eContentAlignment::Center;
    if (T.HeaderRows.IsEmpty()) { T.HeaderRows.AddDefaulted(); }
    for (int32 H=0;H<T.HeaderRows.Num();++H) { T.HeaderRows[H].Cells.Insert(Cell(H==0?TEXT("Level"):TEXT("")),0); }
    for (int32 L=0;L<T.Rows.Num();++L) { T.Rows[L].Cells.Insert(Cell(FString::FromInt(L+1)),0); }
    Dnd5eBrowserContent::Content(Box, T.Intro, 0, &Links);
    Box.AddSlot().AutoHeight().Padding(0, 0, 0, 12)[TableWidget(T, &Links)];
    Dnd5eBrowserContent::Content(Box, T.Footnotes, 0, &Links);
    Dnd5eBrowserContent::Content(Box, T.Outro, 0, &Links);
   }
   else { Dnd5eBrowserContent::Content(Box, {B}, 0, &Links); }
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
 auto Buttons = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5, 4));
 const TCHAR* Names[] = {TEXT("Overview"), TEXT("Progression"), TEXT("Choices & grants"), TEXT("Lore"),
  TEXT("Typed details"), TEXT("Options & feats"), TEXT("Images"), TEXT("References")};
 static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EPage::Count));
 SAssignNew(Switcher, SWidgetSwitcher);
 for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
 {
  const auto Page = static_cast<EPage>(Index);
  Buttons->AddSlot()
  [
   SNew(SButton).Text(FText::FromString(Names[Index])).OnClicked(this, &SDnd5eClassBrowser::ShowPage, Page)
   .ButtonColorAndOpacity_Lambda([this, Page]()
   {
    return FSlateColor(GetActivePage() == Page ? ActiveTabColor : HeaderColor);
   })
  ];
  if (Page == EPage::Typed) { Switcher->AddSlot()[Details.ToSharedRef()]; }
  else
  {
   auto Body = SNew(SVerticalBox);
   auto Scroll = SNew(SScrollBox) + SScrollBox::Slot().Padding(12)[Body];
   if (Page == EPage::Overview) { OverviewScroll = Scroll; }
   Switcher->AddSlot()[Scroll];
   Pages.Add(Page, Body);
  }
 }

 const FSlateBrush* PanelBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
 ChildSlot
 [
  SNew(SBorder).BorderImage(PanelBrush).BorderBackgroundColor(WorkspaceColor).Padding(12)
  [
   SNew(SVerticalBox)
   + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
   [
    SNew(SHorizontalBox)
    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
    [
     SNew(SButton).Text(FText::FromString(TEXT("Load classes"))).OnClicked_Lambda([]()
     {
      FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadClassDataset();
      return FReply::Handled();
     })
    ]
    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 12, 0)
    [
     SNew(SButton).Text(FText::FromString(TEXT("Dataset settings"))).OnClicked_Lambda([]()
     {
      FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenClassDatasetSettings();
      return FReply::Handled();
     })
    ]
    + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
    [
     SNew(STextBlock).Text(this, &SDnd5eClassBrowser::Summary).AutoWrapText(true)
    ]
   ]
   + SVerticalBox::Slot().FillHeight(1)
   [
    SNew(SSplitter)
    + SSplitter::Slot().Value(0.28f)
    [
     SNew(SBorder).BorderImage(PanelBrush).BorderBackgroundColor(PanelColor).Padding(10)
     [
      SNew(SVerticalBox)
      + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)
      [
       SAssignNew(SearchBox, SSearchBox).HintText(FText::FromString(TEXT("Search class names")))
       .OnTextChanged(this, &SDnd5eClassBrowser::SearchChanged)
      ]
      + SVerticalBox::Slot().AutoHeight()
      [
       SNew(SBorder).BorderImage(PanelBrush).BorderBackgroundColor(HeaderColor).Padding(FMargin(6, 4))
       [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(TEXT("Class")))]
        + SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(TEXT("Source")))]
       ]
      ]
      + SVerticalBox::Slot().FillHeight(0.53f)
      [
       SAssignNew(ClassList, SListView<FDnd5eClassBrowserRowPtr>).ListItemsSource(&Model.GetRows())
       .SelectionMode(ESelectionMode::Single).OnGenerateRow(this, &SDnd5eClassBrowser::GenerateRow)
       .OnSelectionChanged(this, &SDnd5eClassBrowser::ClassChanged)
      ]
      + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 4)
      [
       SNew(SBorder).BorderImage(PanelBrush).BorderBackgroundColor(HeaderColor).Padding(FMargin(6, 4))
       [
        SNew(STextBlock).Text(FText::FromString(TEXT("Feature outline")))
       ]
      ]
      + SVerticalBox::Slot().FillHeight(0.47f)
      [
       SNew(SScrollBox) + SScrollBox::Slot()[SAssignNew(FeatureOutline, SVerticalBox)]
      ]
     ]
    ]
    + SSplitter::Slot().Value(0.72f)
    [
     SNew(SVerticalBox)
     + SVerticalBox::Slot().AutoHeight().Padding(8, 0, 0, 6)
     [
      SNew(SBorder).BorderImage(PanelBrush).BorderBackgroundColor(PanelColor).Padding(12)
      [
       SNew(SVerticalBox)
       + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
       [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1)
        [
         SNew(STextBlock).Text_Lambda([this]()
         {
          return FText::FromString(Model.HasClass() ? Model.GetClass().Header.DisplayName : TEXT("Choose a class"));
         }).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 22)).ColorAndOpacity(Dnd5eBrowserStyles::GetTitleColor())
         .AutoWrapText(true)
        ]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [
         SNew(STextBlock).Text_Lambda([this]()
         {
          return Model.HasClass() ? Dnd5eBrowserText::FormatSource(Model.GetClass().Header) : FText{};
         }).ColorAndOpacity_Lambda([this]()
         {
          return Model.HasClass() ? SourceColor(Model.GetClass().Header) : FSlateColor::UseForeground();
         })
        ]
       ]

      ]
     ]
     + SVerticalBox::Slot().AutoHeight().Padding(8, 0, 0, 6)[Buttons]
     + SVerticalBox::Slot().FillHeight(1).Padding(8, 0, 0, 0)
     [
      SNew(SBorder).BorderImage(PanelBrush).BorderBackgroundColor(PanelColor).Padding(0)[Switcher.ToSharedRef()]
     ]
    ]
   ]
  ]
 ];
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorClassDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eClassBrowser::RefreshCatalog); }
 Dnd5eBrowserReferences::WatchEditorCatalogs(Session.Get(),
  FSimpleDelegate::CreateSP(this, &SDnd5eClassBrowser::ScheduleReferenceRefresh), RemoveCatalogSubscriptions);
 RefreshCatalog();
}
SDnd5eClassBrowser::~SDnd5eClassBrowser()
{
 if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); }
 for (const auto& Remove : RemoveCatalogSubscriptions) { Remove(); }
 Dnd5eBrowserReferenceWidgets::CloseWindow(ReferencePreviewWindow);
}
void SDnd5eClassBrowser::ScheduleReferenceRefresh()
{
 if (bReferenceRefreshPending) { return; }
 bReferenceRefreshPending = true;
 RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SDnd5eClassBrowser::RefreshReferencePages));
}

EActiveTimerReturnType SDnd5eClassBrowser::RefreshReferencePages(double Time, float DeltaTime)
{
 bReferenceRefreshPending = false;
 RebuildPages(true);
 if (OptionBody && !Selection->Option.Header.DisplayName.IsEmpty()) { RebuildOptionContent(Selection->Option); }
 return EActiveTimerReturnType::Stop;
}

void SDnd5eClassBrowser::WithReferenceLinks(const FString& DatasetNamespace,
 TFunctionRef<void(const Dnd5eBrowserContent::FLinks&)> Render)
{
 using namespace Dnd5eBrowserReferenceWidgets;
 const auto Catalogs = Dnd5eBrowserReferences::GetEditorCatalogs();
 const auto Ids = MakeShared<TArray<FDnd5eRecordId>>();
 const Dnd5eBrowserText::FReferenceLink Resolve = [&](const FDnd5eReferenceContent& Reference) -> TOptional<int32>
 {
  const auto Id = Dnd5eBrowserReferences::Resolve(Catalogs, DatasetNamespace, Reference);
  return Id.IsSet() ? TOptional<int32>(Ids->AddUnique(Id.GetValue())) : TOptional<int32>{};
 };
 const auto Decorators = MakeDecorators(Ids, FOpenPreview::CreateSP(this, &SDnd5eClassBrowser::OpenReferencePreview),
  FMakeTooltip::CreateSP(this, &SDnd5eClassBrowser::MakeReferenceToolTip));
 Render({Resolve, Decorators});
}

void SDnd5eClassBrowser::AddContent(SVerticalBox& Box, const TArray<FDnd5eContentBlock>& Blocks, const FDnd5eRecordHeader& Owner)
{
 if (Blocks.IsEmpty()) { return; }
 WithReferenceLinks(Owner.RecordId.DatasetNamespace, [&](const Dnd5eBrowserContent::FLinks& Links)
 {
  Dnd5eBrowserContent::Content(Box, Blocks, 0, &Links);
 });
}

void SDnd5eClassBrowser::AddPreviewLink(SVerticalBox& Box, const FText& Label, const TOptional<FDnd5eRecordId>& Target)
{
 if (!Target.IsSet()) { Text(Box, Label); return; }
 const auto Open = Dnd5eBrowserReferenceWidgets::FOpenPreview::CreateSP(this, &SDnd5eClassBrowser::OpenReferencePreview);
 const auto Id = Target.GetValue();
 const auto& Styles = Dnd5eBrowserStyles::GetContentTextStyles();
 Box.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 4)
 [
  SNew(SHyperlink).Tag(TEXT("Dnd5eClassReference")).Text(Label).Style(&Styles.GetWidgetStyle<FHyperlinkStyle>(TEXT("Hyperlink")))
  .ToolTip(MakeReferenceToolTip(Id)).OnNavigate_Lambda([Open, Id]() { Open.ExecuteIfBound(Id); })
 ];
}

TSharedRef<IToolTip> SDnd5eClassBrowser::MakeReferenceToolTip(const FDnd5eRecordId& Id)
{
 using namespace Dnd5eBrowserReferenceWidgets;
 return MakeTooltip(FReadPreview::CreateSPLambda(this, [Id](Dnd5eBrowserReferences::FPreview& Preview)
 {
  return Dnd5eBrowserReferences::ReadPreview(Dnd5eBrowserReferences::GetEditorCatalogs(), Id, Preview);
 }));
}

void SDnd5eClassBrowser::OpenReferencePreview(const FDnd5eRecordId& Id)
{
 Dnd5eBrowserReferences::FPreview Preview;
 if (Dnd5eBrowserReferences::ReadPreview(Dnd5eBrowserReferences::GetEditorCatalogs(), Id, Preview))
 {
  Dnd5eBrowserReferenceWidgets::OpenWindow(SharedThis(this), Preview, ReferencePreviewWindow);
 }
}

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

}
void SDnd5eClassBrowser::SearchChanged(const FText& TextValue)
{ if (bSyncing) { return; } Model.SetFilter(TextValue.ToString());SyncControls();RebuildPages(); }
void SDnd5eClassBrowser::ClassChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type)
{ if (bSyncing||!Row.IsValid()) { return; } const auto Id=Row->Id;SelectClassById(Id); }
void SDnd5eClassBrowser::AddSubclassPicker(SVerticalBox& Box)
{
 if (Model.GetSubclasses().IsEmpty()) { return; }
 Heading(Box, FText::FromString(TEXT("Compare subclasses")));
 const auto Choices = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10, 5));
 for (const auto& Row : Model.GetSubclasses())
 {
  const auto Id = Row->Id;
  Choices->AddSlot()
  [
   SNew(SCheckBox)
   .IsChecked_Lambda([this, Id]() { return Model.IsSubclassSelected(Id) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
   .OnCheckStateChanged(this, &SDnd5eClassBrowser::SubclassChanged, Id)
   [
    SNew(SHorizontalBox)
    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 5, 0)[SNew(STextBlock).Text(FText::FromString(Row->Name))]
    + SHorizontalBox::Slot().AutoWidth()
    [
     SNew(STextBlock).Text(FText::FromString(Row->Source)).ColorAndOpacity(Dnd5eBrowserStyles::GetSourceColor(Row->Source))
    ]
   ]
  ];
 }
 Box.AddSlot().AutoHeight().Padding(0, 0, 0, 14)
 [
  SNew(SBox).MaxDesiredHeight(132)
  [
   SNew(SScrollBox).ConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible) + SScrollBox::Slot()[Choices]
  ]
 ];
}

void SDnd5eClassBrowser::SubclassChanged(ECheckBoxState State, FDnd5eRecordId Id)
{
 const float ScrollOffset = OverviewScroll->GetScrollOffset();
 if (!Model.SetSubclassSelected(Id, State == ECheckBoxState::Checked)) { return; }
 RebuildPages();
 OverviewScroll->SetScrollOffset(ScrollOffset);
}

bool SDnd5eClassBrowser::SelectClassById(const FDnd5eRecordId& Id)
{
 if (!Model.SelectClass(Id)) { return false; }
 if (!Model.GetRows().ContainsByPredicate([&](const auto& R){return R->Id==Id;}))
 { Model.SetFilter(TEXT(""));TGuardValue<bool> Guard(bSyncing,true);SearchBox->SetText(FText{}); }
 SyncControls();RebuildPages();return true;
}
TSharedRef<ITableRow> SDnd5eClassBrowser::GenerateRow(FDnd5eClassBrowserRowPtr Row, const TSharedRef<STableViewBase>& Owner)
{
 return SNew(STableRow<FDnd5eClassBrowserRowPtr>, Owner).Padding(FMargin(6, 3))
 [
  SNew(SHorizontalBox)
  + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 6, 0)[SNew(STextBlock).Text(FText::FromString(Row->Name))]
  + SHorizontalBox::Slot().AutoWidth()
  [
   SNew(STextBlock).Text(FText::FromString(Row->Source)).ColorAndOpacity(Dnd5eBrowserStyles::GetSourceColor(Row->Source))
  ]
 ];
}
SDnd5eClassBrowser::EPage SDnd5eClassBrowser::GetActivePage() const
{
 return static_cast<EPage>(Switcher->GetActiveWidgetIndex());
}

FReply SDnd5eClassBrowser::ShowPage(EPage Page)
{
 if (Page == EPage::Images)
 {
  const auto Previous = GetActivePage();
  const bool bOptionContext = Previous == EPage::Options ||
   (Previous == EPage::Typed && !Selection->Option.Header.DisplayName.IsEmpty());
  if (Previous != EPage::Images && bOptionContext && !bOptionArtwork && !Selection->Option.Header.DisplayName.IsEmpty())
  {
   SetArtwork(Selection->Option.Header.DisplayName, Selection->Option.SupplementaryContent.Images);
   bOptionArtwork = true;
  }
  if (Previous != EPage::Images && !bOptionContext && Model.HasClass()) { SetClassArtwork(); }
  if (!bArtworkBuilt) { RebuildArtwork(); }
 }
 if (Page == EPage::References && !bReferencesBuilt) { RebuildReferenceInventory(); }
 Switcher->SetActiveWidgetIndex(static_cast<int32>(Page));
 return FReply::Handled();
}
void SDnd5eClassBrowser::AddRecordGrants(SVerticalBox& Box,const FDnd5eClassRecord& R,const FText& Label)
{
 if (!Dnd5eClassBrowserDetails::HasGrants(R)) { return; } Heading(Box,Label);
 Text(Box,Dnd5eClassBrowserDetails::Training(R));
 if (R.bHasStartingEquipment)
 { AddContent(Box, R.StartingEquipment.DefaultDescription, R.Header);AddContent(Box, R.StartingEquipment.Entries, R.Header);Text(Box,Dnd5eClassBrowserDetails::Equipment(R)); }
 Text(Box,Dnd5eClassBrowserDetails::SpellGrants(R));Text(Box,Dnd5eClassBrowserDetails::ProgressionChoices(R));AddOptionLinks(Box,R);
 const auto Catalogs = Dnd5eBrowserReferences::GetEditorCatalogs();
 TArray<FDnd5eContentReferenceOccurrence> Occurrences;
 TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eClassContentLibrary::CollectClassReferences(R, Occurrences, Issues)) { return; }
 TSet<FDnd5eRecordId> Shown;
 for (const auto& Occurrence : Occurrences)
 {
  if (!Occurrence.ContentPath.StartsWith(TEXT("/StartingEquipment/Choices/")) &&
   !Occurrence.ContentPath.StartsWith(TEXT("/AdditionalSpells/"))) { continue; }
  const auto Target = Dnd5eBrowserReferences::Resolve(Catalogs, R.Header.RecordId.DatasetNamespace, Occurrence.Reference);
  if (!Target.IsSet() || Shown.Contains(Target.GetValue())) { continue; }
  Shown.Add(Target.GetValue());
  const auto& Selector = Occurrence.Reference.TargetSelector;
  AddPreviewLink(Box, FText::FromString(Selector.Name + TEXT(" | ") + Selector.SourceId), Target);
 }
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
  Shown.Add(Target.Header.RecordId);if (--Remaining<0) { break; } auto Body=SNew(SVerticalBox);AddContent(*Body, Target.Description, Target.Header);
  Text(*Body,Dnd5eClassBrowserDetails::Overview(Target));Text(*Body,Dnd5eClassBrowserDetails::SpellGrants(Target));Text(*Body,Dnd5eClassBrowserDetails::ProgressionChoices(Target));
  const auto Id=Target.Header.RecordId;Body->AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("Inspect feature"))).OnClicked(this,&SDnd5eClassBrowser::InspectFeature,Id)];
  AddPreviewLink(*Body, FText::FromString(TEXT("Preview feature")), Id);
  AddReferencedFeatures(*Body,Target,Active,Depth+1,Remaining);
  Box.AddSlot().AutoHeight().Padding(12,4,0,6)[SNew(SExpandableArea).InitiallyCollapsed(true).HeaderContent()[SNew(STextBlock).Text(FText::FromString(Target.Header.DisplayName+TEXT(" | ")+Target.Identity.SourceId))].BodyContent()[Body]];
 }
}
void SDnd5eClassBrowser::AddFeatures()
{
 auto& Page = *Pages[EPage::Overview];
 Heading(Page, FText::FromString(TEXT("Features")));
 int32 Remaining = 256;
 for (const auto& F : Model.GetFeatures())
 {
  const auto Card = SNew(SVerticalBox);
  FeatureAnchors.Add(Card);
  Page.AddSlot().AutoHeight().Padding(0, 0, 0, 12)[Card];
  auto& Box = *Card;

  if (!F.bResolved) { Text(Box,FText::FromString(TEXT("Feature not loaded: ")+F.Link.SourceUid));continue; }
  const auto Id=F.Record.Header.RecordId;
  Box.AddSlot().AutoHeight().Padding(0,0,0,5)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(F.Record.Header.DisplayName)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12)).ColorAndOpacity(Dnd5eBrowserStyles::GetTitleColor())]
   +SHorizontalBox::Slot().AutoWidth().Padding(8,0)[SNew(STextBlock).Text(Dnd5eBrowserText::FormatSource(F.Record.Header)).ColorAndOpacity(SourceColor(F.Record.Header))]
   +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("Inspect"))).OnClicked(this,&SDnd5eClassBrowser::InspectFeature,Id)]];
  FText Level = FText::FromString(FString::Printf(TEXT("Level %d · %s"), F.Level,
   F.bSubclass ? *F.SubclassName : *Model.GetClass().Header.DisplayName));
  Box.AddSlot().AutoHeight().Padding(0, 0, 0, 6)
  [
   SNew(STextBlock).Text(Level).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"), 10))
  ];
  AddPreviewLink(Box, FText::FromString(TEXT("Preview feature")), Id);
  if (F.Link.bGainSubclassFeature) { Text(Box,FText::FromString(TEXT("Subclass feature level"))); }
  AddContent(Box, F.Record.Description, F.Record.Header);Text(Box,Dnd5eClassBrowserDetails::Overview(F.Record));AddOptionLinks(Box,F.Record);AddReferencedFeatures(Box,F.Record,{},0,Remaining);
 }
 int64 Declared = Model.GetClass().Features.Num();
 for (const auto& Subclass : Model.GetSelectedSubclasses()) { Declared += Subclass.Features.Num(); }
 if (Declared>Model.GetFeatures().Num()) { Text(Page,FText::FromString(TEXT("Large feature-list preview limited to 1024 links; all declarations remain in Typed details."))); }
 if (Model.GetFeatures().IsEmpty()) { Text(Page,FText::FromString(TEXT("No feature links are declared for this selection."))); }
 if (Remaining<=0) { Text(Page,FText::FromString(TEXT("Referenced-feature preview limit reached. Use Inspect to read individual records."))); }
}
void SDnd5eClassBrowser::RebuildFeatureOutline()
{
 FeatureOutline->ClearChildren();
 const auto& Features = Model.GetFeatures();
 const auto& Style = Dnd5eBrowserStyles::GetContentTextStyles();
 for (int32 Index = 0; Index < Features.Num(); ++Index)
 {
  const auto& Feature = Features[Index];
  const FText Name = FText::FromString(Feature.bResolved ? Feature.Record.Header.DisplayName : Feature.Link.EffectiveSelector.Name);
  FeatureOutline->AddSlot().AutoHeight().Padding(6, 3)
  [
   SNew(SHorizontalBox)
   + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
   [
    SNew(SBox).WidthOverride(24)
    [
     SNew(STextBlock).Text(FText::AsNumber(Feature.Level)).Justification(ETextJustify::Center)
      .ColorAndOpacity(Dnd5eBrowserStyles::GetTitleColor())
    ]
   ]
   + SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Left)
   [
    SNew(SHyperlink).Text(Name).Style(&Style.GetWidgetStyle<FHyperlinkStyle>(TEXT("Hyperlink")))
     .OnNavigate(this, &SDnd5eClassBrowser::JumpToFeature, Index)
   ]
  ];
 }
}

void SDnd5eClassBrowser::JumpToFeature(int32 Index)
{
 if (!FeatureAnchors.IsValidIndex(Index)) { return; }
 if (const auto Anchor = FeatureAnchors[Index].Pin())
 {
  ShowPage(EPage::Overview);
  OverviewScroll->ScrollDescendantIntoView(Anchor, false, EDescendantScrollDestination::TopOrLeft);
 }
}

void SDnd5eClassBrowser::AddAdvancementTable(SVerticalBox& Box)
{
 const auto& Record = Model.GetClass();
 FDnd5eTableContent Advancement;
 TArray<const FDnd5eTableContent*> Groups;
 int32 LevelCount = 0;
 int32 HeaderCount = 1;
 int32 ColumnCount = 3;
 bool bHasGroupTitles = false;
 for (const auto& Block : Record.LevelTables)
 {
  const auto* Table = Block.Payload.GetPtr<FDnd5eTableContent>();
  if (!Table || Table->Columns.IsEmpty() || ColumnCount + Table->Columns.Num() > 64) { continue; }
  Groups.Add(Table);
  LevelCount = FMath::Max(LevelCount, Table->Rows.Num());
  HeaderCount = FMath::Max(HeaderCount, Table->HeaderRows.Num());
  ColumnCount += Table->Columns.Num();
  bHasGroupTitles |= !Table->Caption.IsEmpty();
 }
 TArray<TArray<const FDnd5eClassBrowserFeature*>> FeaturesByLevel;
 FeaturesByLevel.SetNum(20);
 for (const auto& Feature : Model.GetFeatures())
 {
  if (!FeaturesByLevel.IsValidIndex(Feature.Level - 1)) { continue; }
  FeaturesByLevel[Feature.Level - 1].Add(&Feature);
  LevelCount = FMath::Max(LevelCount, Feature.Level);
 }
 if (LevelCount == 0) { return; }

 Advancement.Columns.SetNum(3);
 Advancement.Columns[0].Alignment = EDnd5eContentAlignment::Center;
 Advancement.Columns[1].Alignment = EDnd5eContentAlignment::Center;
 Advancement.HeaderRows.SetNum(HeaderCount);
 auto& Labels = Advancement.HeaderRows.Last().Cells;
 Labels = { Cell(TEXT("Level")), Cell(TEXT("Prof.")), Cell(TEXT("Features")) };
 for (int32 Index = 0; Index < HeaderCount - 1; ++Index)
 {
  Advancement.HeaderRows[Index].Cells = {Cell(TEXT("")), Cell(TEXT("")), Cell(TEXT(""))};
 }
 Advancement.Rows.SetNum(LevelCount);
 FDnd5eTableRowContent GroupTitles;
 if (bHasGroupTitles) { GroupTitles.Cells.AddDefaulted_GetRef().ColumnSpan = 3; }

 const auto AppendGroupRow = [](FDnd5eTableRowContent& Destination, const FDnd5eTableRowContent* Source, int32 Width)
 {
  if (Source)
  {
   int32 Used = 0;
   for (const auto& Cell : Source->Cells)
   {
    if (Used >= Width) { break; }
    auto& Copy = Destination.Cells.Add_GetRef(Cell);
    Copy.ColumnSpan = FMath::Clamp(Copy.ColumnSpan, 1, Width - Used);
    Used += Copy.ColumnSpan;
   }
   Width -= Used;
  }
  if (Width > 0) { Destination.Cells.AddDefaulted_GetRef().ColumnSpan = Width; }
 };

 for (const auto* Group : Groups)
 {
  const int32 Width = Group->Columns.Num();
  Advancement.Columns.Append(Group->Columns);
  if (bHasGroupTitles)
  {
   auto& CellTitle = GroupTitles.Cells.Add_GetRef(Cell(Dnd5eBrowserText::FormatInlines(Group->Caption)));
   CellTitle.ColumnSpan = Width;
   CellTitle.Alignment = EDnd5eContentAlignment::Center;
  }
  for (int32 Index = 0; Index < HeaderCount; ++Index)
  {
   const int32 SourceIndex = Index - (HeaderCount - Group->HeaderRows.Num());
   AppendGroupRow(Advancement.HeaderRows[Index],
    Group->HeaderRows.IsValidIndex(SourceIndex) ? &Group->HeaderRows[SourceIndex] : nullptr, Width);
  }
  for (int32 Index = 0; Index < LevelCount; ++Index)
  {
   AppendGroupRow(Advancement.Rows[Index], Group->Rows.IsValidIndex(Index) ? &Group->Rows[Index] : nullptr, Width);
  }
 }
 if (bHasGroupTitles) { Advancement.HeaderRows.Insert(MoveTemp(GroupTitles), 0); }

 for (int32 Index = 0; Index < LevelCount; ++Index)
 {
  FDnd5eParagraphContent Paragraph;
  if (FeaturesByLevel.IsValidIndex(Index))
  {
   for (const auto* Feature : FeaturesByLevel[Index])
   {
    if (!Paragraph.Inlines.IsEmpty()) { Paragraph.Inlines.Add(TextInline(TEXT(", "))); }
    if (!Feature->bResolved) { Paragraph.Inlines.Add(TextInline(Feature->Link.EffectiveSelector.Name)); continue; }
    FDnd5eReferenceContent Reference;
    Reference.bHasTargetRecordId = true;
    Reference.TargetRecordId = Feature->Record.Header.RecordId;
    Reference.Display.Add(TextInline(Feature->Record.Header.DisplayName));
    auto& Inline = Paragraph.Inlines.AddDefaulted_GetRef();
    Inline.Kind = Dnd5e::Content::Inline::Reference;
    Inline.Payload.InitializeAs<FDnd5eReferenceContent>(MoveTemp(Reference));
   }
  }
  if (Paragraph.Inlines.IsEmpty()) { Paragraph.Inlines.Add(TextInline(TEXT("—"))); }
  FDnd5eTableCellContent FeatureCell;
  auto& Block = FeatureCell.Blocks.AddDefaulted_GetRef();
  Block.Kind = Dnd5e::Content::Block::Paragraph;
  Block.Payload.InitializeAs<FDnd5eParagraphContent>(MoveTemp(Paragraph));
  auto& Cells = Advancement.Rows[Index].Cells;
  Cells.Insert(MoveTemp(FeatureCell), 0);
  Cells.Insert(Cell(Index < 20 ? FString::Printf(TEXT("+%d"), 2 + Index / 4) : TEXT("—")), 0);
  Cells.Insert(Cell(FString::FromInt(Index + 1)), 0);
 }
 Heading(Box, FText::FromString(TEXT("Advancement")));
 WithReferenceLinks(Record.Header.RecordId.DatasetNamespace, [&](const Dnd5eBrowserContent::FLinks& Links)
 {
  Box.AddSlot().AutoHeight().Padding(0, 0, 0, 16)[TableWidget(Advancement, &Links)];
 });
}


FReply SDnd5eClassBrowser::InspectFeature(FDnd5eRecordId Id)
{
 FDnd5eClassRecord R;if (Session.IsValid()&&Session->GetCatalog()&&Session->GetCatalog()->TryGetRecord(Id,R))
 { Details->SetObject(nullptr);Selection->Option={};Selection->Feature=MoveTemp(R);Details->SetObject(Selection.Get());Details->ForceRefresh();ShowPage(EPage::Typed); } return FReply::Handled();
}
void SDnd5eClassBrowser::RebuildPages(bool bRefreshLinksOnly)
{
 for (const auto& [Page, Body] : Pages)
 {
  if (!bRefreshLinksOnly || (Page != EPage::Options && Page != EPage::Images)) { Body->ClearChildren(); }
 }
 bReferencesBuilt = false;
 FeatureAnchors.Reset();
 FeatureOutline->ClearChildren();
 Text(*Pages[EPage::References], FText::FromString(TEXT("Open References to inspect Content and structured targets.")));
 if (!bRefreshLinksOnly)
 {
  Details->SetObject(nullptr);
  Selection->Class = {};
  Selection->Subclasses.Reset();
  Selection->Feature = {};
  Selection->Option = {};
  SetArtwork(TEXT(""), {});
  RebuildOptionChoices();
 }
 if (!Model.HasClass())
 {
  const FText Message = FText::FromString(Model.GetClassCount() == 0 ? TEXT("Choose a local class dataset in Dataset settings, then Load classes.") :
   TEXT("Select a class from the list."));
  for (const auto Page : {EPage::Overview, EPage::Progression, EPage::Grants, EPage::Lore}) { Text(*Pages[Page], Message); }
  return;
 }
 if (!bRefreshLinksOnly)
 {
  SetClassArtwork();
  Selection->Class = Model.GetClass();
  Selection->Subclasses = Model.GetSelectedSubclasses();
  Details->SetObject(Selection.Get());
  Details->ForceRefresh();
 }
 AddAdvancementTable(*Pages[EPage::Overview]);
 AddSubclassPicker(*Pages[EPage::Overview]);
 AddFeatures();
 RebuildFeatureOutline();
 Heading(*Pages[EPage::Overview],FText::FromString(TEXT("Class overview")));Text(*Pages[EPage::Overview],Dnd5eClassBrowserDetails::Overview(Model.GetClass()));AddContent(*Pages[EPage::Overview], Model.GetClass().Description, Model.GetClass().Header);Text(*Pages[EPage::Overview],Dnd5eClassBrowserDetails::Citations(Model.GetClass()));AddOptionLinks(*Pages[EPage::Overview],Model.GetClass());
 for (const auto& Subclass : Model.GetSelectedSubclasses())
 {
  RecordHeading(*Pages[EPage::Overview], Subclass.Header);
  Text(*Pages[EPage::Overview], Dnd5eClassBrowserDetails::Overview(Subclass));
  AddContent(*Pages[EPage::Overview], Subclass.Description, Subclass.Header);
  Text(*Pages[EPage::Overview], Dnd5eClassBrowserDetails::Citations(Subclass));
  AddOptionLinks(*Pages[EPage::Overview], Subclass);
 }
 const auto BuildProgression = [&](const FDnd5eClassRecord& Record)
 {
  WithReferenceLinks(Record.Header.RecordId.DatasetNamespace, [&](const Dnd5eBrowserContent::FLinks& Links)
  {
   Progressions(*Pages[EPage::Progression], Record, Links);
  });
 };
 BuildProgression(Model.GetClass());
 for (const auto& Subclass : Model.GetSelectedSubclasses()) { BuildProgression(Subclass); }
 AddRecordGrants(*Pages[EPage::Grants],Model.GetClass(),FText::FromString(TEXT("Class choices & grants")));
 for (const auto& Subclass : Model.GetSelectedSubclasses())
 {
  AddRecordGrants(*Pages[EPage::Grants], Subclass, FText::FromString(Subclass.Header.DisplayName));
 }
 for (const auto& F:Model.GetFeatures()) { if (F.bResolved) { AddRecordGrants(*Pages[EPage::Grants],F.Record,FText::FromString(FString::Printf(TEXT("Level %d - %s"),F.Level,*F.Record.Header.DisplayName))); } }
 const auto Lore=[&](const FDnd5eClassRecord& R)
 {
  RecordHeading(*Pages[EPage::Lore], R.Header);AddContent(*Pages[EPage::Lore], R.SupplementaryContent.Entries, R.Header);
  if (!R.bHasSupplementaryContent||R.SupplementaryContent.Entries.IsEmpty()) { Text(*Pages[EPage::Lore],FText::FromString(TEXT("No lore text is available for this record in the loaded dataset."))); }
  if (!R.SupplementaryContent.Images.IsEmpty()) { Pages[EPage::Lore]->AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("View artwork"))).OnClicked(this,&SDnd5eClassBrowser::ShowPage,EPage::Images)]; }
 };
 Lore(Model.GetClass());
 for (const auto& Subclass : Model.GetSelectedSubclasses()) { Lore(Subclass); }
 if (!bRefreshLinksOnly && GetActivePage()==EPage::Images) { RebuildArtwork(); }if (GetActivePage()==EPage::References) { RebuildReferenceInventory(); }

}

void SDnd5eClassBrowser::RebuildOptionChoices()
{
 TGuardValue<bool> Guard(bSyncing,true);
 OptionCombo.Reset();OptionBody.Reset();OptionRows.Reset();AllOptionRows.Reset();bCreationOnly=false;
 auto& Page=*Pages[EPage::Options];
 auto* Catalog=Session.IsValid()?Session->GetOptionCatalog():nullptr;
 if (!Catalog)
 {
  Text(Page,FText::FromString(TEXT("Enable Load Character Options in Dataset settings, then Load classes. Select the data directory as Option Dataset Root.")));
  return;
 }
 int32 CreationCount=0;
 for (const auto& Id:Catalog->QueryIds(TEXT(""),FGameplayTag{}))
 {
  FDnd5eCharacterOption R;
  if (!Catalog->TryGetRecord(Id,R)) { continue; }
  auto Row=MakeShared<FDnd5eClassBrowserRow>();
  Row->Id=Id;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;
  Row->Label=Row->Name+TEXT(" | ")+Row->Source+TEXT(" | ")+Dnd5eOptionBrowserDetails::KindLabel(R);
  AllOptionRows.Add(Row);
  if (Id.Category==Dnd5e::Category::CharacterOption) { ++CreationCount; }
 }
 AllOptionRows.Sort([](const auto& A,const auto& B){return A->Label.Compare(B->Label,ESearchCase::IgnoreCase)<0;});
 OptionRows=AllOptionRows;
 Text(Page,FText::FromString(FString::Printf(TEXT("%d definitions loaded. Prerequisites and grants are shown for inspection."),AllOptionRows.Num())));
 if (CreationCount>0&&CreationCount<AllOptionRows.Num())
 {
  Page.AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(SCheckBox)
   .IsChecked_Lambda([this](){ return bCreationOnly?ECheckBoxState::Checked:ECheckBoxState::Unchecked; })
   .OnCheckStateChanged_Lambda([this](ECheckBoxState State){ SetCreationOnly(State==ECheckBoxState::Checked); })
   [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("Character creation only (%d)"),CreationCount)))]];
 }
 Page.AddSlot().AutoHeight().Padding(0,0,0,12)[SAssignNew(OptionCombo,SComboBox<FDnd5eClassBrowserRowPtr>)
  .OptionsSource(&OptionRows).OnGenerateWidget_Lambda([](FDnd5eClassBrowserRowPtr R){return SNew(STextBlock).Text(FText::FromString(R->Label));})
  .OnSelectionChanged(this,&SDnd5eClassBrowser::OptionChanged)
  [SNew(STextBlock).Text_Lambda([this](){auto R=OptionCombo->GetSelectedItem();return FText::FromString(R.IsValid()?R->Label:TEXT("Choose a character creation option, optional feature or feat"));})]];
 Page.AddSlot().AutoHeight()[SAssignNew(OptionBody,SVerticalBox)];
}
void SDnd5eClassBrowser::SetCreationOnly(bool bEnabled)
{
 if (!OptionCombo.IsValid()||bCreationOnly==bEnabled) { return; }
 TGuardValue<bool> Guard(bSyncing,true);
 bCreationOnly=bEnabled;
 OptionRows.Reset();
 for (const auto& Row:AllOptionRows)
 {
  if (!bEnabled||Row->Id.Category==Dnd5e::Category::CharacterOption) { OptionRows.Add(Row); }
 }
 OptionCombo->RefreshOptions();
 if (bEnabled&&!OptionRows.IsEmpty()&&Selection->Option.Identity.Category!=Dnd5e::Category::CharacterOption)
 { SelectOptionById(OptionRows[0]->Id); }
}
void SDnd5eClassBrowser::OptionChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type)
{ if (!bSyncing&&Row.IsValid()) { const auto Id=Row->Id;SelectOptionById(Id); } }
bool SDnd5eClassBrowser::SelectOptionById(const FDnd5eRecordId& Id)
{
 auto* C=Session.IsValid()?Session->GetOptionCatalog():nullptr;FDnd5eCharacterOption R;if (!C||!OptionBody.IsValid()||!C->TryGetRecord(Id,R)) { return false; }
 if (Id.Category!=Dnd5e::Category::CharacterOption) { SetCreationOnly(false); }
 SetArtwork(R.Header.DisplayName,R.SupplementaryContent.Images);bOptionArtwork=true;
 Details->SetObject(nullptr);Selection->Option=R;Selection->Feature={};Details->SetObject(Selection.Get());Details->ForceRefresh();
 { TGuardValue<bool> Guard(bSyncing,true);for (const auto& Row:OptionRows) { if (Row->Id==Id) { OptionCombo->SetSelectedItem(Row);break; } } }
 RebuildOptionContent(R);
 ShowPage(EPage::Options);
 return true;
}

void SDnd5eClassBrowser::RebuildOptionContent(const FDnd5eCharacterOption& R)
{
 auto* C = Session.IsValid() ? Session->GetOptionCatalog() : nullptr;
 if (!OptionBody || !C) { return; }
 OptionBody->ClearChildren();
 auto& Box=*OptionBody;RecordHeading(Box, R.Header);Text(Box,Dnd5eOptionBrowserDetails::Summary(R));Text(Box,Dnd5eOptionBrowserDetails::Prerequisites(R));AddContent(Box, R.Description, R.Header);Text(Box,Dnd5eOptionBrowserDetails::Grants(R));
 if (!R.SupplementaryContent.Entries.IsEmpty())
 { Heading(Box,FText::FromString(TEXT("Lore")));AddContent(Box, R.SupplementaryContent.Entries, R.Header); }
 if (!R.SupplementaryContent.Images.IsEmpty())
 { Box.AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("View artwork"))).OnClicked(this,&SDnd5eClassBrowser::ShowPage,EPage::Images)]; }
 else if (R.SupplementaryImagesHint==EDnd5eDataAvailability::Present)
 { Text(Box,FText::FromString(TEXT("Artwork is listed for this option. Enable Include Supplementary and reload to attach the image data."))); }
 const auto Report=UDnd5eOptionLibrary::ReportOptionReferences(C,R);
 for (const auto& Link : Report.Resolutions)
 {
  const auto Label = FText::FromString(Link.Selector.Name + TEXT(" | ") + Link.Selector.SourceId);
  if (Link.Status == EDnd5eOptionMatchStatus::Matched && Link.Candidates.Num() == 1) { AddPreviewLink(Box, Label, Link.Candidates[0]); }
  else { Text(Box, FText::FromString(Link.Selector.Name + TEXT(" | ") + UEnum::GetValueAsString(Link.Status))); }
 }
 const auto Catalogs = Dnd5eBrowserReferences::GetEditorCatalogs();
 for (const auto& Selector : R.ReprintSelectors)
 {
  FDnd5eReferenceContent Reference;
  Reference.bHasTargetSelector = true;
  Reference.TargetSelector = Selector;
  AddPreviewLink(Box, FText::FromString(TEXT("Reprinted as: ") + Selector.Name + TEXT(" | ") + Selector.SourceId),
   Dnd5eBrowserReferences::Resolve(Catalogs, R.Header.RecordId.DatasetNamespace, Reference));
 }
 FDnd5eClassRecord Proxy;Proxy.Header=R.Header;Proxy.OtherSources=R.OtherSources;Proxy.OtherSources.Append(R.AdditionalSources);Text(Box,Dnd5eClassBrowserDetails::Citations(Proxy));Box.AddSlot().AutoHeight().Padding(0,8)[SNew(SButton).Text(FText::FromString(TEXT("Inspect full typed option"))).OnClicked(this,&SDnd5eClassBrowser::ShowPage,EPage::Typed)];
}
void SDnd5eClassBrowser::AddOptionLinks(SVerticalBox& Box,const FDnd5eClassRecord& R)
{
 auto* C=Session.IsValid()?Session->GetOptionCatalog():nullptr;if (!C) { return; }
 const auto Report=UDnd5eOptionLibrary::ReportClassReferences(C,R);
 for (const auto& Link : Report.Resolutions)
 {
  if (Link.Status == EDnd5eOptionMatchStatus::Matched && Link.Candidates.Num() == 1)
  {
   AddPreviewLink(Box, FText::FromString(Link.Selector.Name + TEXT(" | ") + Link.Selector.SourceId), Link.Candidates[0]);
  }
  else { Text(Box, FText::FromString(TEXT("Definition: ") + Link.Selector.Name + TEXT(" | ") + UEnum::GetValueAsString(Link.Status))); }
 }
 for (const auto& P:R.GrantProgressions)
 {
  if (!Dnd5e::Options::IsCategory(P.Category)) { continue; }const auto Ids=C->QueryProgression(R.Header.RecordId.DatasetNamespace,P);auto Choices=SNew(SVerticalBox);int32 Count=0;
  for (const auto& Id:Ids)
  { if (Count++>=1024) { break; }FDnd5eCharacterOption O;if (C->TryGetRecord(Id,O)) { AddPreviewLink(*Choices, FText::FromString(O.Header.DisplayName + TEXT(" | ") + O.Identity.SourceId), Id); } }
  Box.AddSlot().AutoHeight().Padding(0,4)[SNew(SExpandableArea).InitiallyCollapsed(true).HeaderContent()[SNew(STextBlock).Text(FText::FromString(P.Name+FString::Printf(TEXT(" - %d matching definitions (eligibility not evaluated)"),Ids.Num())))].BodyContent()[Choices]];
 }
}

void SDnd5eClassBrowser::SetClassArtwork()
{
 const auto& Base = Model.GetClass();
 auto Images = Base.SupplementaryContent.Images;
 FString Title = Base.Header.DisplayName;
 for (const auto& Subclass : Model.GetSelectedSubclasses())
 {
  Images.Append(Subclass.SupplementaryContent.Images);
  Title += TEXT(" / ") + Subclass.Header.DisplayName;
 }
 SetArtwork(Title, Images);
}

void SDnd5eClassBrowser::SetArtwork(const FString& Label,const TArray<FDnd5eContentBlock>& Images)
{ SelectedArtwork=Images;ArtworkLabel=Label;bArtworkBuilt=false;bOptionArtwork=false;Pages[EPage::Images]->ClearChildren();Text(*Pages[EPage::Images],FText::FromString(TEXT("Open Images to load artwork for this selection."))); }
void SDnd5eClassBrowser::RebuildArtwork()
{
 auto& Box=*Pages[EPage::Images];Box.ClearChildren();Heading(Box,FText::FromString(ArtworkLabel.IsEmpty()?TEXT("Artwork"):ArtworkLabel));
 Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(SelectedArtwork,GetDefault<UDnd5eEditorClassDatasetSettings>()->ArtworkRoot.Path)];bArtworkBuilt=true;
}

void SDnd5eClassBrowser::AddReferenceInventory(SVerticalBox& Box,const FDnd5eClassRecord& R)
{
 TArray<FDnd5eContentReferenceOccurrence> Refs;TArray<FDnd5eDiagnostic> Issues;
 if (!UDnd5eClassContentLibrary::CollectClassReferences(R,Refs,Issues)) { Text(Box,FText::FromString(TEXT("Reference collection failed for ")+R.Header.DisplayName));return; }
 if (Refs.IsEmpty()) { return; }Heading(Box,FText::FromString(R.Header.DisplayName+FString::Printf(TEXT(" - %d reference occurrences"),Refs.Num())));
 const auto Catalogs = Dnd5eBrowserReferences::GetEditorCatalogs();
 int32 Shown = 0;
 for (const auto& Occurrence : Refs)
 {
  if (Shown++ >= 1024)
  {
   Text(Box, FText::FromString(TEXT("Reference preview limited to 1024 occurrences for this record; the collector API returns the complete bounded result.")));
   break;
  }
  const auto& Reference = Occurrence.Reference;
  const auto& Selector = Reference.TargetSelector;
  const auto Target = Dnd5eBrowserReferences::Resolve(Catalogs, R.Header.RecordId.DatasetNamespace, Reference);
  const FText Label = FText::FromString(Selector.Name.IsEmpty() ? Reference.SourceReference :
   Selector.Name + (Selector.bHasSource ? TEXT(" | ") + Selector.SourceId : TEXT("")));
  const FString Status = Target.IsSet() ? TEXT("Available") : Selector.bHasSource ? TEXT("Target unavailable") : TEXT("Publication context required");
  AddPreviewLink(Box, Label, Target);
  Text(Box, FText::FromString(Status + TEXT("\n") + Occurrence.ContentPath));
 }
 for (const auto& D:Issues) { Text(Box,FText::FromString(D.Message)); }
}

void SDnd5eClassBrowser::RebuildReferenceInventory()
{
 auto& Box=*Pages[EPage::References];Box.ClearChildren();bReferencesBuilt=true;
 if (!Model.HasClass()) { Text(Box,FText::FromString(TEXT("Select a class to inspect its reference inventory.")));return; }
 AddReferenceInventory(Box,Model.GetClass());
 for (const auto& Subclass : Model.GetSelectedSubclasses()) { AddReferenceInventory(Box, Subclass); }
 for (const auto& F:Model.GetFeatures()) { if (F.bResolved) { AddReferenceInventory(Box,F.Record); } }
}
