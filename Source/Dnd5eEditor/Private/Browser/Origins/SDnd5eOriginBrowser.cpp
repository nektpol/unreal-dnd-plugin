#include "Browser/Origins/SDnd5eOriginBrowser.h"
#include "Browser/Classes/Dnd5eClassBrowserDetails.h"
#include "Browser/Options/Dnd5eOptionBrowserDetails.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserReferenceWidgets.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Dnd5eBrowserLabels.h"
#include "Settings/Origins/Dnd5eEditorOriginDatasetSettings.h"
#include "Subsystems/Origins/Dnd5eEditorOriginDatasetSubsystem.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Origins/Dnd5eOriginContentLibrary.h"
#include "Dnd5eEditor.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include "DetailsViewArgs.h"
#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SHyperlink.h"
#include "Styling/SlateStyle.h"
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

namespace Dnd5eOriginView
{
 FString Kind(const FDnd5eOriginRecord& R)
 {
  if (R.Identity.Category==Dnd5e::Category::Background) { return TEXT("Background"); }
  if (R.bIsGeneratedVersion) { return TEXT("Version"); }
  return R.bIsSubspecies?TEXT("Subspecies"):TEXT("Species");
 }
 FText Profile(const FDnd5eOriginRecord& R)
 {
  const auto& T=R.Species;TArray<FString> Labels,Sizes,Speeds;
  FString Label=Kind(R);if (!R.Edition.IsEmpty()) { Label+=R.Edition==TEXT("one")?TEXT("  •  2024"):TEXT("  •  ")+R.Edition; }
  if (!R.Header.Aliases.IsEmpty()) { Label+=TEXT("  •  Also known as ")+FString::Join(R.Header.Aliases,TEXT(", ")); }
  if (T.bIsLineage) { Label+=T.Lineage.IsEmpty()?TEXT("  •  Lineage"):TEXT("  •  Lineage ")+T.Lineage; }
  Labels.Add(Label);
  if (!T.CreatureTypes.IsEmpty()) { Labels.Add(TEXT("Creature type: ")+FString::Join(T.CreatureTypes,TEXT(", "))); }
  if (!T.CreatureTypeTags.IsEmpty()) { Labels.Add(TEXT("Type tags: ")+FString::Join(T.CreatureTypeTags,TEXT(", "))); }
  for (auto Size:T.Sizes) { Sizes.Add(StaticEnum<EDnd5eSize>()->GetNameStringByValue(static_cast<int64>(Size))); }
  if (T.bVariableSize) { Sizes.Add(TEXT("Variable")); }
  if (!Sizes.IsEmpty()) { Labels.Add(TEXT("Size: ")+FString::Join(Sizes,TEXT(" or "))); }
  for (const auto& M:T.Speeds) { Speeds.Add(M.Mode+TEXT(" ")+(M.bEqualsWalk?TEXT("equal to walking speed"):Dnd5eBrowserText::FormatNumber(M.Distance.Amount)+TEXT(" ft"))); }
  if (!Speeds.IsEmpty()) { Labels.Add(TEXT("Speed: ")+FString::Join(Speeds,TEXT(", "))); }
  if (T.MatureYears>=0) { Labels.Add(FString::Printf(TEXT("Maturity: %d years"),T.MatureYears)); }
  if (T.MaximumYears>=0) { Labels.Add(FString::Printf(TEXT("Maximum age: %d years"),T.MaximumYears)); }
  if (T.BaseHeightInches>=0) { Labels.Add(FString::Printf(TEXT("Base height: %d in  •  Height modifier: %s"),T.BaseHeightInches,*T.HeightModifier)); }
  if (T.BaseWeightPounds>=0) { Labels.Add(FString::Printf(TEXT("Base weight: %d lb"),T.BaseWeightPounds)+(T.WeightModifier.IsEmpty()?FString{}:TEXT("  •  Weight modifier: ")+T.WeightModifier)); }
  if (!R.TraitLabels.IsEmpty()) { Labels.Add(TEXT("Traits: ")+FString::Join(R.TraitLabels,TEXT(", "))); }
  return FText::FromString(FString::Join(Labels,TEXT("\n")));
 }
}
using namespace Dnd5eBrowserContent;
using namespace Dnd5eOriginView;
void SDnd5eOriginBrowser::Construct(const FArguments& Args)
{
 Selection.Reset(NewObject<UDnd5eOriginBrowserSelection>());
 FDetailsViewArgs DA;DA.bUpdatesFromSelection=false;DA.bLockable=false;DA.bHideSelectionTip=true;DA.NameAreaSettings=FDetailsViewArgs::HideNameArea;
 Details=FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(DA);
 Details->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([](){return false;}));
 auto Buttons=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4));
 SAssignNew(Switcher,SWidgetSwitcher);
 const TCHAR* Labels[]={TEXT("Overview"),TEXT("Choices & grants"),TEXT("Lore"),TEXT("Images"),TEXT("References"),TEXT("Typed details")};
 for (int32 I=0;I<6;++I)
 {
  Buttons->AddSlot()[SNew(SButton).Text(FText::FromString(Labels[I])).OnClicked(this,&SDnd5eOriginBrowser::ShowPage,I)];
  if (I==5) { Switcher->AddSlot()[Details.ToSharedRef()]; }
  else
  {
   auto Box=SNew(SVerticalBox);Pages.Add(Box);
   Switcher->AddSlot()[SNew(SScrollBox)+SScrollBox::Slot().Padding(0,0,10,8)[Box]];
  }
 }
 auto Filters=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4));
 for (const FGameplayTag FilterTag:TArray<FGameplayTag>{FGameplayTag{},Dnd5e::Category::Species,Dnd5e::Category::Background})
 {
  Filters->AddSlot()[SNew(SButton).Text(FText::FromString(!FilterTag.IsValid()?TEXT("All"):FilterTag==Dnd5e::Category::Species?TEXT("Species"):TEXT("Backgrounds"))).OnClicked(this,&SDnd5eOriginBrowser::SetCategory,FilterTag)];
 }
 ChildSlot[SNew(SBorder).Padding(10)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[SNew(SButton).Text(FText::FromString(TEXT("Load origins"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadOriginDataset();return FReply::Handled();})]
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[SNew(SButton).Text(FText::FromString(TEXT("Dataset settings"))).OnClicked_Lambda([](){FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenOriginDatasetSettings();return FReply::Handled();})]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(this,&SDnd5eOriginBrowser::Summary).AutoWrapText(true)]]
  +SVerticalBox::Slot().FillHeight(1)[SNew(SSplitter)
   +SSplitter::Slot().Value(0.31f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,8,6)[Filters]
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,8,8)[SAssignNew(Search,SSearchBox).HintText(FText::FromString(TEXT("Filter by name"))).OnTextChanged(this,&SDnd5eOriginBrowser::FilterChanged)]
    +SVerticalBox::Slot().FillHeight(1).Padding(0,0,8,0)[SAssignNew(List,SListView<FDnd5eOriginRowPtr>).ListItemsSource(&Rows).SelectionMode(ESelectionMode::Single).OnGenerateRow(this,&SDnd5eOriginBrowser::GenerateRow).OnSelectionChanged(this,&SDnd5eOriginBrowser::Selected)]]
   +SSplitter::Slot().Value(0.69f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,8)[SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text_Lambda([this](){const auto& Name=Selection->Record.Header.DisplayName;return FText::FromString(Name.IsEmpty()?TEXT("Choose an origin"):Name);}).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),20)).AutoWrapText(true).ColorAndOpacity(Dnd5eBrowserStyles::GetTitleColor())]
     +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text_Lambda([this](){return Selection->Record.Identity.Category.IsValid()?Dnd5eBrowserText::FormatSource(Selection->Record.Header):FText{};}).ColorAndOpacity_Lambda([this]()
     {
      const auto& R = Selection->Record;
      return Dnd5eBrowserStyles::GetSourceColor(R.Header.Provenance.IsEmpty() ? R.Identity.SourceId : R.Header.Provenance[0].SourceId);
     })]]
    +SVerticalBox::Slot().AutoHeight().Padding(8,0,0,10)[Buttons]
    +SVerticalBox::Slot().FillHeight(1).Padding(8,0,0,0)[Switcher.ToSharedRef()]]]]];
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorOriginDatasetSubsystem>(); }
 if (Session.IsValid()) { ChangedHandle=Session->OnCatalogChanged().AddSP(this,&SDnd5eOriginBrowser::RefreshCatalog); }
 Dnd5eBrowserReferences::WatchEditorCatalogs(Session.Get(),
  FSimpleDelegate::CreateSP(this, &SDnd5eOriginBrowser::RefreshReferenceContent), RemoveCatalogSubscriptions);
 RefreshCatalog();
}
SDnd5eOriginBrowser::~SDnd5eOriginBrowser()
{
 if (Session.IsValid()) { Session->OnCatalogChanged().Remove(ChangedHandle); }
 for (const auto& Remove : RemoveCatalogSubscriptions) { Remove(); }
 Dnd5eBrowserReferenceWidgets::CloseWindow(ReferencePreviewWindow);
}
UDnd5eOriginCatalogObject* SDnd5eOriginBrowser::Catalog() const { return Session.IsValid()?Session->GetCatalog():nullptr; }
FText SDnd5eOriginBrowser::Summary() const
{
 if (!Catalog()) { return FText::FromString(TEXT("Load the dataset to inspect species and backgrounds.")); }
 const FString Prefix=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed. Previous data retained. "):TEXT("");
 return FText::FromString(Prefix+FString::Printf(TEXT("Showing %d of %d origins"),Rows.Num(),AllRows.Num()));
}
TSharedRef<ITableRow> SDnd5eOriginBrowser::GenerateRow(FDnd5eOriginRowPtr Row,const TSharedRef<STableViewBase>& Owner)
{
 return SNew(STableRow<FDnd5eOriginRowPtr>, Owner).Padding(4)
 [
  SNew(SVerticalBox)
  + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Row->Name)).AutoWrapText(true)]
  + SVerticalBox::Slot().AutoHeight()
  [
   SNew(SHorizontalBox)
   + SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(Row->Kind))]
   + SHorizontalBox::Slot().AutoWidth()
   [
    SNew(STextBlock).Text(FText::FromString(Row->Source)).ColorAndOpacity(Dnd5eBrowserStyles::GetSourceColor(Row->Source))
   ]
  ]
 ];
}
void SDnd5eOriginBrowser::RefreshCatalog()
{
 AllRows.Reset();
 if (auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT(""),FGameplayTag{}))
  {
   FDnd5eOriginRecord R;if (!C->TryGetRecord(Id,R)) { continue; }
   auto Row=MakeShared<FDnd5eOriginBrowserRow>();Row->Id=Id;Row->Parent=R.bIsGeneratedVersion?R.VersionParent:R.ParentSpecies;Row->Name=R.Header.DisplayName;Row->Source=R.Identity.SourceId;Row->Kind=Kind(R);AllRows.Add(Row);
  }
  AllRows.StableSort([](const auto& A,const auto& B){return A->Name==B->Name?A->Source<B->Source:A->Name<B->Name;});
 }
 FilterRows(!Selection->Record.Identity.Category.IsValid());
}
void SDnd5eOriginBrowser::FilterChanged(const FText& TextValue)
{ if (!bSync) { Filter=TextValue.ToString().TrimStartAndEnd();FilterRows(false); } }
FReply SDnd5eOriginBrowser::SetCategory(FGameplayTag Category)
{ CategoryFilter=Category;FilterRows(true);return FReply::Handled(); }
void SDnd5eOriginBrowser::FilterRows(bool bSelectFirst)
{
 FDnd5eOriginRowPtr Match;
 {
  TGuardValue<bool> Sync(bSync,true);List->ClearSelection();Rows.Reset();
  for (const auto& Row:AllRows)
  {
   if ((CategoryFilter.IsValid()&&CategoryFilter!=Row->Id.Category)||(!Filter.IsEmpty()&&!Row->Name.Contains(Filter))) { continue; }
   Rows.Add(Row);if (Row->Id==Selection->Record.Header.RecordId) { Match=Row; }
  }
  if (!Match&&bSelectFirst&&!Rows.IsEmpty()) { Match=Rows[0]; }
  List->RequestListRefresh();if (Match) { List->SetSelection(Match);List->RequestScrollIntoView(Match); }
 }
 Selected(Match,ESelectInfo::Direct);
}
void SDnd5eOriginBrowser::Selected(FDnd5eOriginRowPtr Row,ESelectInfo::Type Type)
{
 if (bSync) { return; }
 Details->SetObject(nullptr);Selection->Record={};
 if (Row&&Catalog()) { Catalog()->TryGetRecord(Row->Id,Selection->Record); }
 Rebuild();
}
bool SDnd5eOriginBrowser::SelectById(const FDnd5eRecordId& Id)
{
 const auto* Found=AllRows.FindByPredicate([&](const auto& Row){return Row->Id==Id;});if (!Found) { return false; }
 const auto Target=*Found;
 { TGuardValue<bool> Sync(bSync,true);CategoryFilter={};Filter.Reset();Search->SetText(FText{});Rows=AllRows;List->RequestListRefresh();List->SetSelection(Target);List->RequestScrollIntoView(Target); }
 Switcher->SetActiveWidgetIndex(0);Selected(Target,ESelectInfo::Direct);return true;
}
FReply SDnd5eOriginBrowser::ShowPage(int32 Index)
{
 Switcher->SetActiveWidgetIndex(Index);
 const auto& R=Selection->Record;
 if (Index==3&&!bImagesBuilt&&R.Identity.Category.IsValid())
 {
  bImagesBuilt=true;
  Pages[3]->AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(R.SupplementaryContent.Images,GetDefault<UDnd5eEditorOriginDatasetSettings>()->ArtworkRoot.Path)];
 }
 if (Index==5&&R.Identity.Category.IsValid()) { Details->SetObject(Selection.Get(),true); }
 return FReply::Handled();
}
Dnd5eBrowserReferences::FCatalogs SDnd5eOriginBrowser::GetReferenceCatalogs() const
{
 auto Catalogs = Dnd5eBrowserReferences::GetEditorCatalogs();
 if (Session.IsValid() && Session->GetOptionCatalog()) { Catalogs.Options = Session->GetOptionCatalog(); }
 return Catalogs;
}

void SDnd5eOriginBrowser::RefreshReferenceContent()
{
 if (Selection->Record.Identity.Category.IsValid()) { Rebuild(true); }
}

TSharedRef<IToolTip> SDnd5eOriginBrowser::MakeReferenceToolTip(const FDnd5eRecordId& Id)
{
 using namespace Dnd5eBrowserReferenceWidgets;
 return MakeTooltip(FReadPreview::CreateSPLambda(this, [this, Id](Dnd5eBrowserReferences::FPreview& Preview)
 {
  return Dnd5eBrowserReferences::ReadPreview(GetReferenceCatalogs(), Id, Preview);
 }));
}

void SDnd5eOriginBrowser::OpenReferencePreview(const FDnd5eRecordId& Id)
{
 Dnd5eBrowserReferences::FPreview Preview;
 if (Dnd5eBrowserReferences::ReadPreview(GetReferenceCatalogs(), Id, Preview))
 {
  Dnd5eBrowserReferenceWidgets::OpenWindow(SharedThis(this), Preview, ReferencePreviewWindow);
 }
}

void SDnd5eOriginBrowser::AddPreviewLink(SVerticalBox& Box, const FText& Label, const TOptional<FDnd5eRecordId>& Id)
{
 if (!Id.IsSet()) { Text(Box, Label); return; }
 const auto Target = Id.GetValue();
 const auto Open = Dnd5eBrowserReferenceWidgets::FOpenPreview::CreateSP(this, &SDnd5eOriginBrowser::OpenReferencePreview);
 const auto& Styles = Dnd5eBrowserStyles::GetContentTextStyles();
 Box.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 6)
 [
  SNew(SHyperlink).Tag(TEXT("Dnd5eOriginReference")).Text(Label).Style(&Styles.GetWidgetStyle<FHyperlinkStyle>(TEXT("Hyperlink")))
  .ToolTip(MakeReferenceToolTip(Target)).OnNavigate_Lambda([Open, Target]() { Open.ExecuteIfBound(Target); })
 ];
}

void SDnd5eOriginBrowser::Rebuild(bool bRefreshLinksOnly)
{
 for (int32 Index = 0; Index < Pages.Num(); ++Index)
 {
  if (!bRefreshLinksOnly || Index != 3) { Pages[Index]->ClearChildren(); }
 }
 if (!bRefreshLinksOnly) { bImagesBuilt = false; }
 const auto& R = Selection->Record;
 if (!R.Identity.Category.IsValid()) { return; }
 using namespace Dnd5eBrowserReferenceWidgets;
 const auto Catalogs = GetReferenceCatalogs();
 const FString& Namespace = R.Header.RecordId.DatasetNamespace;
 const auto Ids = MakeShared<TArray<FDnd5eRecordId>>();
 const Dnd5eBrowserText::FReferenceLink Resolve = [&](const FDnd5eReferenceContent& Reference) -> TOptional<int32>
 {
  const auto Id = Dnd5eBrowserReferences::Resolve(Catalogs, Namespace, Reference);
  return Id.IsSet() ? TOptional<int32>(Ids->AddUnique(Id.GetValue())) : TOptional<int32>{};
 };
 const auto Decorators = MakeDecorators(Ids, FOpenPreview::CreateSP(this, &SDnd5eOriginBrowser::OpenReferencePreview),
  FMakeTooltip::CreateSP(this, &SDnd5eOriginBrowser::MakeReferenceToolTip));
 const FLinks Links{Resolve, Decorators};
 TArray<FDnd5eContentReferenceOccurrence> References;
 TArray<FDnd5eDiagnostic> Issues;
 const bool bCollected = UDnd5eOriginContentLibrary::CollectOriginReferences(R, References, Issues);

 auto& Overview=*Pages[0];auto& Grants=*Pages[1];auto& Lore=*Pages[2];
 Fact(Overview, TEXT("Ability Scores"), Dnd5eOptionBrowserDetails::AbilityScores(R.AbilityIncreases));
 Text(Overview,Profile(R));Content(Overview, R.Species.SizeDescription, 0, &Links);
 if (!R.Prerequisites.IsEmpty()) { Text(Overview,Dnd5eOptionBrowserDetails::Prerequisites(R.Prerequisites)); }
 Content(Overview, R.Description, 0, &Links);
 if (!R.FeatureBlockIndices.IsEmpty())
 {
  Heading(Grants,TEXT("Background features"));
  for (int32 Index:R.FeatureBlockIndices) { if (R.Description.IsValidIndex(Index)) { Content(Grants, {R.Description[Index]}, 0, &Links); } }
 }
 if (!R.FromFeature.IsEmpty()) { Text(Grants,FText::FromString(TEXT("Granted by a feature: ")+FString::Join(R.FromFeature,TEXT(", ")))); }
 const auto Choices=Dnd5eOptionBrowserDetails::Declarations(R.AbilityIncreases,R.Grants,R.Senses);
 if (!Choices.IsEmpty()) { Heading(Grants,TEXT("Abilities, training and traits"));Text(Grants,Choices); }
 if (!R.FeatAlternatives.IsEmpty())
 {
  Heading(Grants,R.FeatAlternatives.Num()>1?TEXT("Feats — choose one alternative"):TEXT("Feats"));
  for (const auto& F:R.FeatAlternatives)
  {
   if (F.Fixed.Category.IsValid())
   {
    const auto* Options=Catalogs.Options;TArray<FDnd5eRecordId> Matches;FDnd5eCharacterOption Definition;
    const auto Label=F.Fixed.Name+TEXT("  •  ")+F.Fixed.SourceId;
    if (Options&&Options->MatchSelector(R.Header.RecordId.DatasetNamespace,F.Fixed,Matches)==EDnd5eOptionMatchStatus::Matched&&Matches.Num()==1&&Options->TryGetRecord(Matches[0],Definition))
    {
     AddPreviewLink(Grants, FText::FromString(Definition.Header.DisplayName + TEXT("  •  ") + Definition.Identity.SourceId), Matches[0]);
     auto Detail=SNew(SVerticalBox);Text(*Detail,Dnd5eOptionBrowserDetails::Summary(Definition));Text(*Detail,Dnd5eOptionBrowserDetails::Prerequisites(Definition));
     Content(*Detail, Definition.Description, 0, &Links);Text(*Detail,Dnd5eOptionBrowserDetails::Grants(Definition));
     Grants.AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(SExpandableArea).InitiallyCollapsed(true).HeaderContent()[SNew(STextBlock).Text(FText::FromString(TEXT("Feat details")))].BodyContent()[Detail]];
    }
    else { Text(Grants,FText::FromString(Label+(Options?TEXT(" (no exact match)"):TEXT(" (definitions not loaded)")))); }
   }
   else
   {
    TArray<FString> Types;for (const auto& Code:F.Categories) { Types.Add(Dnd5eBrowserLabels::OptionType(Code,true)); }
    Text(Grants,FText::FromString(FString::Printf(TEXT("Choose %d from "),F.Count)+(Types.IsEmpty()?TEXT("all feats"):FString::Join(Types,TEXT(" or ")))));
   }
  }
 }
 if (!R.StartingEquipment.Choices.IsEmpty()) { Heading(Grants,TEXT("Starting equipment"));Text(Grants,Dnd5eClassBrowserDetails::Equipment(R.StartingEquipment)); }
 if (!R.AdditionalSpells.IsEmpty()) { Heading(Grants,TEXT("Additional spells"));Text(Grants,Dnd5eClassBrowserDetails::SpellGrants(R.AdditionalSpells)); }
 TSet<FDnd5eRecordId> GrantTargets;
 for (const auto& Occurrence : References)
 {
  if (!Occurrence.ContentPath.StartsWith(TEXT("/StartingEquipment/Choices/")) &&
   !Occurrence.ContentPath.StartsWith(TEXT("/AdditionalSpells/"))) { continue; }
  const auto& Reference = Occurrence.Reference;
  const auto Target = Dnd5eBrowserReferences::Resolve(Catalogs, Namespace, Reference);
  if (!Target.IsSet() || GrantTargets.Contains(Target.GetValue())) { continue; }
  GrantTargets.Add(Target.GetValue());
  AddPreviewLink(Grants, FText::FromString(Reference.TargetSelector.Name + TEXT("  •  ") + Reference.TargetSelector.SourceId), Target);
 }
 if (Grants.GetChildren()->Num()==0) { Text(Grants,FText::FromString(TEXT("No separate grant declarations."))); }
 if (R.SupplementaryContent.Entries.IsEmpty())
 { Text(Lore,FText::FromString(R.SupplementaryTextHint==EDnd5eDataAvailability::Present?TEXT("This record advertises lore. Include supplementary files and reload the dataset."):TEXT("No lore supplied for this origin."))); }
 else { Content(Lore, R.SupplementaryContent.Entries, 0, &Links); }
 AddRelations(*Pages[4], Catalogs, References, bCollected);
 if (!bRefreshLinksOnly) { ShowPage(Switcher->GetActiveWidgetIndex()); }
}
void SDnd5eOriginBrowser::AddRelations(SVerticalBox& Box, const Dnd5eBrowserReferences::FCatalogs& Catalogs,
 const TArray<FDnd5eContentReferenceOccurrence>& References, bool bCollected)
{
 const auto& Record = Selection->Record;
 const FString& Namespace = Record.Header.RecordId.DatasetNamespace;
 const auto AddRelated = [&](const FString& Label, const FDnd5eRecordId& Id)
 {
  const auto* Target = AllRows.FindByPredicate([&Id](const auto& Row) { return Row->Id == Id; });
  if (Target)
  {
   AddPreviewLink(Box, FText::FromString(Label + TEXT("  •  ") + (*Target)->Name + TEXT("  •  ") + (*Target)->Source), Id);
  }
  else { Text(Box, FText::FromString(Label + TEXT("  •  Target unavailable"))); }
 };
 if (Record.bIsSubspecies) { AddRelated(TEXT("Base species"), Record.ParentSpecies); }
 if (Record.bIsGeneratedVersion) { AddRelated(TEXT("Original version"), Record.VersionParent); }
 for (const auto& Row : AllRows)
 {
  if (Row->Parent == Record.Header.RecordId) { AddRelated(Row->Kind, Row->Id); }
 }
 for (const auto& Selector : Record.ReprintSelectors)
 {
  FDnd5eReferenceContent Reference;
  Reference.bHasTargetSelector = true;
  Reference.TargetSelector = Selector;
  AddPreviewLink(Box, FText::FromString(TEXT("Reprint  •  ") + Selector.Name + TEXT("  •  ") + Selector.SourceId),
   Dnd5eBrowserReferences::Resolve(Catalogs, Namespace, Reference));
 }

 if (bCollected)
 {
  if (!References.IsEmpty()) { Heading(Box, FString::Printf(TEXT("References (%d)"), References.Num())); }
  int32 Remaining = 1024;
  for (const auto& Occurrence : References)
  {
   const auto& Reference = Occurrence.Reference;
   if (--Remaining < 0) { Text(Box, FText::FromString(TEXT("Reference preview limited to 1024 rows."))); break; }
   if (!Reference.bHasTargetSelector)
   {
    if (Occurrence.ContentPath == TEXT("/ParentSpecies") || Occurrence.ContentPath == TEXT("/VersionParent")) { continue; }
    if (Reference.bHasTargetRecordId) { AddRelated(Occurrence.ContentPath, Reference.TargetRecordId); }
    continue;
   }
   const auto& Selector = Reference.TargetSelector;
   const FString Publication = Selector.bHasSource ? Selector.SourceId : TEXT("Source omitted");
   const auto Target = Dnd5eBrowserReferences::Resolve(Catalogs, Namespace, Reference);
   AddPreviewLink(Box, FText::FromString(Selector.Name + TEXT("  •  ") + Publication), Target);
   Text(Box, FText::FromString(Occurrence.ContentPath));
  }
 }
 else { Text(Box, FText::FromString(TEXT("Unable to collect references."))); }

 Heading(Box, TEXT("Sources"));
 const auto AddCitation = [&](const FText& Label, const FString& Source)
 {
  Box.AddSlot().AutoHeight().Padding(0, 0, 0, 6)
  [
   SNew(STextBlock).Text(Label).ColorAndOpacity(Dnd5eBrowserStyles::GetSourceColor(Source)).AutoWrapText(true)
  ];
 };
 for (const auto& Origin : Record.Header.Provenance)
 {
  AddCitation(FText::FromString(Origin.SourceId + TEXT("  •  ") + Origin.RelativeFilePath + TEXT("  ") + Origin.JsonPointer), Origin.SourceId);
 }
 for (const auto* Sources : {&Record.OtherSources, &Record.AdditionalSources})
 {
  for (const auto& Source : *Sources)
  {
   FDnd5eRecordHeader Header;
   Header.Provenance.Add(Source);
   AddCitation(Dnd5eBrowserText::FormatSource(Header), Source.SourceId);
  }
 }
}
