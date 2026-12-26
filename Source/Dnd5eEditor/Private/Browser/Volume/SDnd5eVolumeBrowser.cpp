// Developed by Neko Creative Technologies
#include "Browser/Volume/SDnd5eVolumeBrowser.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eEditor.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include "InputCoreTypes.h"
#include "Widgets/SOverlay.h"
#include "Misc/Paths.h"
#include "Readers/Volume/Dnd5eJsonVolumeReader.h"
#include "Settings/Volume/Dnd5eEditorVolumeDatasetSettings.h"
#include "Styling/CoreStyle.h"
#include "Subsystems/Volume/Dnd5eEditorVolumeDatasetSubsystem.h"
#include "Volume/Dnd5eVolumeLibrary.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

namespace
{
 class SVolumeMap : public SCompoundWidget
 {
 public:
  SLATE_BEGIN_ARGS(SVolumeMap) {}
  SLATE_END_ARGS()
  void Construct(const FArguments&,TSharedRef<Dnd5eBrowserArtwork::FArtwork> InArtwork,FDnd5eVolumeImage InMap,
    TFunction<void(const FString&)> InNavigate)
  {
   Artwork=InArtwork;
   Map=MoveTemp(InMap);
   Navigate=MoveTemp(InNavigate);
   ChildSlot[SNew(SImage).Image(&Artwork->Brush)];
  }
  virtual FReply OnMouseButtonDown(const FGeometry& Geometry,const FPointerEvent& Event) override
  {
   if (Event.GetEffectingButton()!=EKeys::LeftMouseButton) { return FReply::Unhandled(); }
   const FVector2D Size=Geometry.GetLocalSize();
   if (Size.X<=0||Size.Y<=0) { return FReply::Unhandled(); }
   const FVector2D Pos=Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
   FDnd5eVolumeRegion Region;
   if (!UDnd5eVolumeLibrary::HitTestVolumeMap(Map,FVector2D(Pos.X*Map.Width/Size.X,Pos.Y*Map.Height/Size.Y),Region))
   { return FReply::Unhandled(); }
   Navigate(Region.Area);
   return FReply::Handled();
  }
 private:
  TSharedPtr<Dnd5eBrowserArtwork::FArtwork> Artwork;
  FDnd5eVolumeImage Map;
  TFunction<void(const FString&)> Navigate;
 };

 FString RangeLabel(const FDnd5eVolumeNode& Node)
 {
  return Node.Title.IsEmpty()?Node.Text.Left(125):Node.Title;
 }

 FText DisplayPassage(const FString& Text,const FDnd5eVolumeRecord& R,const FDnd5eVolumeNode& N)
 {
  TArray<FDnd5eInlineContent> Inlines;
  if (Text.Contains(TEXT("{@"))&&FDnd5eJsonVolumeReader::ReadPassage(Text,R.Header.RecordId.DatasetNamespace,
       R.Identity.SourceId,R.BodyFile,N.JsonPointer,Inlines))
  { return FText::FromString(Dnd5eBrowserText::FormatInlines(Inlines)); }
  return FText::FromString(Text);
 }
}

void SDnd5eVolumeBrowser::Construct(const FArguments&)
{
 auto Tools=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,4));
 Tools->AddSlot()[SNew(SButton).Text(FText::FromString(TEXT("Load books and adventures"))).OnClicked(this,&SDnd5eVolumeBrowser::Load)];
 Tools->AddSlot()[SNew(SButton).Text(FText::FromString(TEXT("Dataset settings"))).OnClicked(this,&SDnd5eVolumeBrowser::Settings)];
 Tools->AddSlot()[SNew(STextBlock).Text(this,&SDnd5eVolumeBrowser::Summary)];
 auto Nav=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,4));
 Nav->AddSlot()[SNew(SButton).Text(FText::FromString(TEXT("Back"))).IsEnabled_Lambda([this](){return !History.IsEmpty();})
  .OnClicked_Lambda([this](){Back();return FReply::Handled();})];
 Nav->AddSlot()[SNew(SButton).Text(FText::FromString(TEXT("Previous chapter"))).IsEnabled_Lambda([this](){return Current.ChapterIndex>0;})
  .OnClicked_Lambda([this](){ChangeChapter(-1);return FReply::Handled();})];
 Nav->AddSlot()[SNew(SButton).Text(FText::FromString(TEXT("Next chapter")))
  .IsEnabled_Lambda([this](){const auto* R=Record();return R&&R->Chapters.IsValidIndex(Current.ChapterIndex+1);})
  .OnClicked_Lambda([this](){ChangeChapter(1);return FReply::Handled();})];
 const TCHAR* Pages[]={TEXT("Read"),TEXT("Images"),TEXT("Maps"),TEXT("Links")};
 for (int32 I=0;I<4;++I)
 { Nav->AddSlot()[SNew(SButton).Text(FText::FromString(Pages[I])).OnClicked(this,&SDnd5eVolumeBrowser::Show,I)]; }
 ChildSlot[SNew(SBorder).Padding(12)[SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[Tools]
  +SVerticalBox::Slot().FillHeight(1).Padding(0,8,0,0)[SNew(SSplitter).PhysicalSplitterHandleSize(6)
   +SSplitter::Slot().Value(0.21f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,8,8)[SNew(SSearchBox).HintText(FText::FromString(TEXT("Filter publications")))
      .OnTextChanged(this,&SDnd5eVolumeBrowser::FilterVolumes)]
    +SVerticalBox::Slot().FillHeight(1)[SAssignNew(VolumeList,FList).ListItemsSource(&Volumes).SelectionMode(ESelectionMode::Single)
      .OnGenerateRow(this,&SDnd5eVolumeBrowser::NavRow).OnSelectionChanged(this,&SDnd5eVolumeBrowser::SelectVolume)]]
   +SSplitter::Slot().Value(0.23f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(4,0,4,8)[SAssignNew(ChapterSearch,SSearchBox).HintText(FText::FromString(TEXT("Search this publication")))
      .OnTextChanged(this,&SDnd5eVolumeBrowser::UpdateSearch)]
    +SVerticalBox::Slot().FillHeight(1)[SAssignNew(NavigationList,FList).ListItemsSource(&Navigation).SelectionMode(ESelectionMode::Single)
      .OnGenerateRow(this,&SDnd5eVolumeBrowser::NavRow).OnSelectionChanged(this,&SDnd5eVolumeBrowser::SelectNavigation)]]
   +SSplitter::Slot().Value(0.56f)[SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(10,0,0,6)[SNew(STextBlock).Text(this,&SDnd5eVolumeBrowser::Title)
      .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),20)).AutoWrapText(true).ColorAndOpacity(Dnd5eBrowserContent::Gold)]
    +SVerticalBox::Slot().AutoHeight().Padding(10,0,0,4)[SNew(STextBlock).Text(this,&SDnd5eVolumeBrowser::ChapterTitle).AutoWrapText(true)]
    +SVerticalBox::Slot().AutoHeight().Padding(4,0,0,5)[Nav]
    +SVerticalBox::Slot().FillHeight(1).Padding(8,0,0,0)[SNew(SOverlay)
      +SOverlay::Slot()[SAssignNew(PassageList,FList).ListItemsSource(&Passages).SelectionMode(ESelectionMode::None)
       .Visibility_Lambda([this](){return Mode==0?EVisibility::Visible:EVisibility::Collapsed;})
       .OnGenerateRow(this,&SDnd5eVolumeBrowser::PassageRow)]
      +SOverlay::Slot()[SNew(SScrollBox).Visibility_Lambda([this](){return Mode==0?EVisibility::Collapsed:EVisibility::Visible;})
       +SScrollBox::Slot()[SAssignNew(MediaPanel,SBox)]]]]]]];
 if (GEditor) { Session=GEditor->GetEditorSubsystem<UDnd5eEditorVolumeDatasetSubsystem>(); }
 if (Session.IsValid()) { CatalogChanged=Session->OnCatalogChanged().AddSP(this,&SDnd5eVolumeBrowser::Refresh); }
 Refresh();
}

SDnd5eVolumeBrowser::~SDnd5eVolumeBrowser()
{
 if (Session.IsValid()) { Session->OnCatalogChanged().Remove(CatalogChanged); }
}

UDnd5eVolumeCatalogObject* SDnd5eVolumeBrowser::Catalog() const
{
 return Session.IsValid()?Session->GetCatalog():nullptr;
}

const FDnd5eVolumeRecord* SDnd5eVolumeBrowser::Record() const
{
 return Catalog()?Catalog()->FindRecord(Current.RecordId):nullptr;
}

const FDnd5eVolumeChapter* SDnd5eVolumeBrowser::Chapter() const
{
 const auto* R=Record();
 return R&&R->Chapters.IsValidIndex(Current.ChapterIndex)?&R->Chapters[Current.ChapterIndex]:nullptr;
}

void SDnd5eVolumeBrowser::Refresh()
{
 History.Reset();
 AllVolumes.Reset();
 Current={};
 if (const auto* C=Catalog())
 {
  for (const auto& Id:C->QueryIds(TEXT("")))
  {
   const auto* R=C->FindRecord(Id);
   if (!R) { continue; }
   auto Row=MakeShared<FRow>();
   Row->Location.RecordId=Id;
   Row->Location.ChapterIndex=0;
   Row->Location.NodeIndex=0;
   Row->Label=R->Header.DisplayName+TEXT("  |  ")+R->Identity.SourceId+
    (Id.Category==Dnd5e::Document::Kind::Book?TEXT("  |  Book"):TEXT("  |  Adventure"));
   AllVolumes.Add(Row);
  }
  AllVolumes.StableSort([](const FRowPtr& A,const FRowPtr& B){return A->Label<B->Label;});
 }
 FilterVolumes(FText::FromString(VolumeFilter));
 if (!Volumes.IsEmpty()) { Open(Volumes[0]->Location,false); }
 else { UpdateChapter(); }
}

void SDnd5eVolumeBrowser::FilterVolumes(const FText& Text)
{
 VolumeFilter=Text.ToString().TrimStartAndEnd();
 Volumes.Reset();
 for (const auto& Row:AllVolumes)
 {
  const auto* R=Catalog()?Catalog()->FindRecord(Row->Location.RecordId):nullptr;
  if (VolumeFilter.IsEmpty()||Row->Label.Contains(VolumeFilter)||
      (R&&R->Aliases.ContainsByPredicate([this](const FString& Alias){return Alias.Contains(VolumeFilter);})))
  { Volumes.Add(Row); }
 }
 VolumeList->RequestListRefresh();
}

void SDnd5eVolumeBrowser::Open(const FDnd5eVolumeLocation& Destination,bool bRemember)
{
 auto* C=Catalog();
 const auto* R=C?C->FindRecord(Destination.RecordId):nullptr;
 if (!R||!R->Chapters.IsValidIndex(Destination.ChapterIndex)||
     !R->Chapters[Destination.ChapterIndex].Nodes.IsValidIndex(Destination.NodeIndex)) { return; }
 const bool bNewVolume=Destination.RecordId!=Current.RecordId;
 if (bRemember&&Chapter()&&(bNewVolume||Current.ChapterIndex!=Destination.ChapterIndex||Current.NodeIndex!=Destination.NodeIndex))
 {
  if (History.Num()==100) { History.RemoveAt(0); }
  History.Add({Current,Mode});
 }
 Current=Destination;
 Mode=0;
 if (bNewVolume)
 {
  TGuardValue<bool> Guard(bSyncing,true);
  ChapterSearch->SetText(FText::GetEmpty());
 }
 if (const auto* Selected=Volumes.FindByPredicate([&](const FRowPtr& Row){return Row->Location.RecordId==Destination.RecordId;}))
 {
  TGuardValue<bool> Guard(bSyncing,true);
  VolumeList->SetSelection(*Selected);
 }
 UpdateChapter();
 if (Passages.IsValidIndex(Destination.NodeIndex)) { PassageList->RequestScrollIntoView(Passages[Destination.NodeIndex]); }
}

void SDnd5eVolumeBrowser::Back()
{
 if (History.IsEmpty()) { return; }
 const auto Previous=History.Pop();
 Open(Previous.Location,false);
 Show(Previous.Mode);
}

void SDnd5eVolumeBrowser::ChangeChapter(int32 Direction)
{
 auto Next=Current;
 Next.ChapterIndex+=Direction;
 Next.NodeIndex=0;
 Next.ImageIndex=INDEX_NONE;
 Open(Next);
}

void SDnd5eVolumeBrowser::UpdateChapter()
{
 UpdateSearch(ChapterSearch->GetText());
 UpdatePassages();
 MediaPanel->SetContent(SNullWidget::NullWidget);
}

void SDnd5eVolumeBrowser::UpdateSearch(const FText& Text)
{
 Navigation.Reset();
 const auto* R=Record();
 const auto Query=Text.ToString().TrimStartAndEnd();
 if (R&&!Query.IsEmpty())
 {
  for (const auto& Hit:Catalog()->SearchChapters(Current.RecordId,Query,200))
  {
   const auto& C=R->Chapters[Hit.ChapterIndex];
   auto Row=MakeShared<FRow>();
   Row->Location=Hit;
   const FString Snippet=RangeLabel(C.Nodes[Hit.NodeIndex]);
   Row->Label=C.Title+TEXT("  |  ")+Snippet;
   Navigation.Add(Row);
  }
 }
 else if (R)
 {
  for (int32 I=0;I<R->Chapters.Num();++I)
  {
   const auto& C=R->Chapters[I];
   auto Row=MakeShared<FRow>();
   Row->Label=FString::Printf(TEXT("%d. %s"),I+1,*C.Title);
   Row->Location={};
   Row->Location.RecordId=R->Header.RecordId;
   Row->Location.ChapterIndex=I;
   Row->Location.NodeIndex=0;
   Navigation.Add(Row);
   if (I!=Current.ChapterIndex) { continue; }
   for (int32 Heading=0;Heading<C.Headings.Num();++Heading)
   {
    const auto& H=C.Headings[Heading];
    auto Section=MakeShared<FRow>();
    Section->Label=FString::ChrN(2+2*FMath::Clamp(H.Depth,0,6),TEXT(' '))+H.Text;
    Catalog()->FindIndexHeading(R->Header.RecordId,I,Heading,Section->Location);
    Navigation.Add(Section);
   }
  }
 }
 NavigationList->RequestListRefresh();
}

void SDnd5eVolumeBrowser::UpdatePassages()
{
 Passages.Reset();
 PassageLinks.Reset();
 if (const auto* C=Chapter())
 {
  for (int32 I=0;I<C->Links.Num();++I) { PassageLinks.Add(C->Links[I].Node,I); }
  for (int32 I=0;I<C->Nodes.Num();++I)
  {
   auto Row=MakeShared<FRow>();
   Row->Location=Current;
   Row->Location.NodeIndex=I;
   Row->Location.ImageIndex=C->Nodes[I].ImageIndex;
   Passages.Add(Row);
  }
 }
 PassageList->RequestListRefresh();
}

void SDnd5eVolumeBrowser::SelectVolume(FRowPtr Row,ESelectInfo::Type)
{
 if (!bSyncing&&Row) { Open(Row->Location); }
}

void SDnd5eVolumeBrowser::SelectNavigation(FRowPtr Row,ESelectInfo::Type)
{
 if (Row) { Open(Row->Location); }
}

TSharedRef<ITableRow> SDnd5eVolumeBrowser::NavRow(FRowPtr Row,const TSharedRef<STableViewBase>& Owner)
{
 const bool bAvailable=Row->Location.NodeIndex>=0;
 return SNew(STableRow<FRowPtr>,Owner).Padding(5).IsEnabled(bAvailable)
 [SNew(STextBlock).Text(FText::FromString(Row->Label)).AutoWrapText(true)];
}

TSharedRef<ITableRow> SDnd5eVolumeBrowser::PassageRow(FRowPtr Row,const TSharedRef<STableViewBase>& Owner)
{
 const auto* R=Record();
 const auto* C=Chapter();
 if (!R||!C||!C->Nodes.IsValidIndex(Row->Location.NodeIndex))
 { return SNew(STableRow<FRowPtr>,Owner); }
 const auto& Node=C->Nodes[Row->Location.NodeIndex];
 auto Box=SNew(SVerticalBox);
 if (!Node.Title.IsEmpty()) { Dnd5eBrowserContent::Heading(*Box,DisplayPassage(Node.Title,*R,Node).ToString()); }
 if (Node.ImageIndex>=0&&C->Images.IsValidIndex(Node.ImageIndex))
 {
  Box->AddSlot().AutoHeight()[SNew(SButton).Text(FText::FromString(TEXT("View artwork")))
   .OnClicked_Lambda([this,At=Row->Location,N=Node.ImageIndex]()
   {
    const auto* Active=Chapter();
    if (At.RecordId!=Current.RecordId||At.ChapterIndex!=Current.ChapterIndex||!Active||!Active->Images.IsValidIndex(N)) { return FReply::Handled(); }
    Current.NodeIndex=At.NodeIndex;
    Current.ImageIndex=N;
    return Show(UDnd5eVolumeLibrary::IsVolumeMap(Active->Images[N])?2:1);
   })];
 }
 else if (!Node.Text.IsEmpty())
 {
  Box->AddSlot().AutoHeight()[SNew(STextBlock).Text(DisplayPassage(Node.Text,*R,Node)).AutoWrapText(true)
   .ColorAndOpacity(Node.Kind==TEXT("statblock")?Dnd5eBrowserContent::Blue:FLinearColor::White)];
 }
 TArray<int32> Links;
 PassageLinks.MultiFind(Row->Location.NodeIndex,Links,true);
 if (!Links.IsEmpty())
 {
  auto Buttons=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4,2));
  for (const int32 Index:Links)
  {
   const auto& Link=C->Links[Index];
   FDnd5eVolumeLocation Destination;
   if (!Catalog()->FollowLink(Current.RecordId,Link,Destination)) { continue; }
   Buttons->AddSlot()[SNew(SButton).Text(FText::FromString(Link.Label))
    .OnClicked_Lambda([this,Destination](){Open(Destination);return FReply::Handled();})];
  }
  Box->AddSlot().AutoHeight()[Buttons];
 }
 return SNew(STableRow<FRowPtr>,Owner).Padding(FMargin(6*FMath::Min(Node.Depth,8),2,8,2))[Box];
}

TSharedRef<SWidget> SDnd5eVolumeBrowser::MakeArtwork(const FDnd5eMediaReference& Media,const FDnd5eVolumeImage* Image)
{
 const auto& Root=GetDefault<UDnd5eEditorVolumeDatasetSettings>()->ArtworkRoot.Path;
 auto Art=Dnd5eBrowserArtwork::LoadLocal(Media,Root,1100);
 if (!Art) { return SNew(STextBlock).Text(FText::FromString(TEXT("Local artwork unavailable  |  ")+Media.RelativePath)).AutoWrapText(true); }
 FDnd5eVolumeImage Map;
 if (Image) { Map=*Image; }
 const auto Id=Current.RecordId;
 return SNew(SBox).WidthOverride(Art->Brush.ImageSize.X).HeightOverride(Art->Brush.ImageSize.Y)
 [SNew(SVolumeMap,Art.ToSharedRef(),MoveTemp(Map),[this,Id](const FString& Anchor)
 {
  FDnd5eVolumeLocation Destination;
  if (Catalog()&&Catalog()->FindArea(Id,Anchor,Destination)) { Open(Destination); }
 })];
}

FReply SDnd5eVolumeBrowser::Show(int32 PageMode)
{
 Mode=PageMode;
 const auto* R=Record();
 const auto* C=Chapter();
 if (!R||!C||Mode==0) { return FReply::Handled(); }
 auto Box=SNew(SVerticalBox);
 if (Mode==3)
 {
  for (const auto& Link:C->Links)
  {
   FDnd5eVolumeLocation Destination;
   if (Catalog()->FollowLink(Current.RecordId,Link,Destination))
   { Box->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,3)[SNew(SButton).Text(FText::FromString(Link.Label))
      .OnClicked_Lambda([this,Destination](){Open(Destination);return FReply::Handled();})]; }
   else { Dnd5eBrowserContent::Text(*Box,FText::FromString(Link.Label+TEXT("  |  Destination unavailable"))); }
  }
  if (C->Links.IsEmpty()) { Dnd5eBrowserContent::Text(*Box,FText::FromString(TEXT("This chapter has no document or area links."))); }
 }
 else
 {
  const bool bMaps=Mode==2;
  const auto* Selected=C->Images.IsValidIndex(Current.ImageIndex)?&C->Images[Current.ImageIndex]:nullptr;
  if (Selected&&UDnd5eVolumeLibrary::IsVolumeMap(*Selected)==bMaps)
  {
   Box->AddSlot().AutoHeight()[SNew(SScrollBox).Orientation(Orient_Horizontal)
    +SScrollBox::Slot()[MakeArtwork(Selected->Resource,Selected)]];
   if (!Selected->Credit.IsEmpty()) { Dnd5eBrowserContent::Fact(*Box,TEXT("Credit"),Selected->Credit); }
   if (bMaps)
   {
    if (!Selected->GridType.IsEmpty()) { Dnd5eBrowserContent::Fact(*Box,TEXT("Grid"),Selected->GridType); }
    FDnd5eVolumeLocation Parent;
    if (Catalog()->FindMapParent(Current.RecordId,Current.ChapterIndex,Current.ImageIndex,Parent))
    { Box->AddSlot().AutoHeight().HAlign(HAlign_Left)[SNew(SButton).Text(FText::FromString(TEXT("Open parent map")))
       .OnClicked_Lambda([this,Parent](){Open(Parent);return Show(2);})]; }
    for (const auto& Region:Selected->Regions)
    {
     FDnd5eVolumeLocation Destination;
     if (!Catalog()->FindArea(Current.RecordId,Region.Area,Destination))
     {
      Dnd5eBrowserContent::Text(*Box,FText::FromString(Region.Area+TEXT("  |  Destination unavailable")));
      continue;
     }
     const auto* AreaVolume=Catalog()->FindRecord(Destination.RecordId);
     const auto& Target=AreaVolume->Chapters[Destination.ChapterIndex].Nodes[Destination.NodeIndex];
     const FString Label=Target.Title.IsEmpty()?Region.Area:Target.Title;
     Box->AddSlot().AutoHeight().HAlign(HAlign_Left)[SNew(SButton).Text(FText::FromString(Label))
      .OnClicked_Lambda([this,Destination](){Open(Destination);return FReply::Handled();})];
    }
   }
  }
  else if (!bMaps)
  {
   Box->AddSlot().AutoHeight()[SNew(SScrollBox).Orientation(Orient_Horizontal)
    +SScrollBox::Slot()[MakeArtwork(R->Cover)]];
   if (!R->CoverCredit.IsEmpty()) { Dnd5eBrowserContent::Fact(*Box,TEXT("Cover credit"),R->CoverCredit); }
  }
  int32 Count=0;
  for (int32 I=0;I<C->Images.Num();++I)
  {
   const auto& Image=C->Images[I];
   if (UDnd5eVolumeLibrary::IsVolumeMap(Image)!=bMaps) { continue; }
   ++Count;
   FString Label=Image.Title.IsEmpty()?FPaths::GetBaseFilename(Image.Resource.RelativePath):Image.Title;
   if (bMaps) { Label+=Image.ImageType==TEXT("mapPlayer")?TEXT("  |  Player"):TEXT("  |  Map"); }
   Box->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,3)[SNew(SButton).Text(FText::FromString(Label))
    .OnClicked_Lambda([this,I,PageMode](){Current.ImageIndex=I;return Show(PageMode);})];
  }
  if (!Count) { Dnd5eBrowserContent::Text(*Box,FText::FromString(bMaps?TEXT("This chapter has no maps."):TEXT("This chapter has no illustrations."))); }
 }
 MediaPanel->SetContent(Box);
 return FReply::Handled();
}

FText SDnd5eVolumeBrowser::Title() const
{
 return FText::FromString(Record()?Record()->Header.DisplayName:TEXT("Choose a publication"));
}

FText SDnd5eVolumeBrowser::Summary() const
{
 if (!Session.IsValid()) { return FText::GetEmpty(); }
 const FString Status=Session->GetLastLoadResult().Status==EDnd5eJsonReadStatus::Failure?TEXT("Load failed.  "):FString();
 return FText::FromString(Status+FString::Printf(TEXT("%d of %d publications"),Volumes.Num(),AllVolumes.Num()));
}

FText SDnd5eVolumeBrowser::ChapterTitle() const
{
 const auto* R=Record();
 const auto* C=Chapter();
 if (!R||!C) { return FText::GetEmpty(); }
 FString Caption=R->Identity.SourceId+TEXT("  |  ")+C->Title;
 if (C->Nodes.Num()&&!C->Nodes[0].Page.IsEmpty()) { Caption+=TEXT("  |  p. ")+C->Nodes[0].Page; }
 if (R->StartLevel>=0) { Caption+=FString::Printf(TEXT("  |  Levels %d-%d"),R->StartLevel,R->EndLevel); }
 return FText::FromString(Caption);
}

FReply SDnd5eVolumeBrowser::Load()
{
 FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).LoadVolumeDataset();
 return FReply::Handled();
}

FReply SDnd5eVolumeBrowser::Settings()
{
 FModuleManager::GetModuleChecked<FDnd5eEditorModule>(TEXT("Dnd5eEditor")).OpenVolumeDatasetSettings();
 return FReply::Handled();
}
