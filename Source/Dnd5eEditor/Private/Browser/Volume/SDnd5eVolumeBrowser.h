// Developed by Neko Creative Technologies
#pragma once

#include "Volume/Dnd5eVolumeRecord.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class UDnd5eEditorVolumeDatasetSubsystem;
class UDnd5eVolumeCatalogObject;
class SBox;
class SSearchBox;

class SDnd5eVolumeBrowser : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SDnd5eVolumeBrowser) {}
 SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 ~SDnd5eVolumeBrowser();

private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eVolumeBrowserTest;
#endif
 struct FRow
 {
  FString Label;
  FDnd5eVolumeLocation Location;
 };
 using FRowPtr=TSharedPtr<FRow>;
 using FList=SListView<FRowPtr>;

 UDnd5eVolumeCatalogObject* Catalog() const;
 const FDnd5eVolumeRecord* Record() const;
 const FDnd5eVolumeChapter* Chapter() const;
 void Refresh();
 void FilterVolumes(const FText& Text);
 void Open(const FDnd5eVolumeLocation& Destination,bool bRemember=true);
 void Back();
 void ChangeChapter(int32 Direction);
 void UpdateChapter();
 void UpdatePassages();
 void UpdateSearch(const FText& Text);
 void SelectVolume(FRowPtr Row,ESelectInfo::Type Type);
 void SelectNavigation(FRowPtr Row,ESelectInfo::Type Type);
 TSharedRef<ITableRow> NavRow(FRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 TSharedRef<ITableRow> PassageRow(FRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 TSharedRef<SWidget> MakeArtwork(const FDnd5eMediaReference& Media,const FDnd5eVolumeImage* Image=nullptr);
 FText Summary() const;
 FText Title() const;
 FText ChapterTitle() const;
 FReply Load();
 FReply Settings();
 FReply Show(int32 Mode);

 TWeakObjectPtr<UDnd5eEditorVolumeDatasetSubsystem> Session;
 FDelegateHandle CatalogChanged;
 FDnd5eVolumeLocation Current;
 struct FHistoryEntry { FDnd5eVolumeLocation Location; int32 Mode=0; };
 TArray<FHistoryEntry> History;
 TArray<FRowPtr> AllVolumes,Volumes,Navigation,Passages;
 TMultiMap<int32,int32> PassageLinks;
 TSharedPtr<FList> VolumeList,NavigationList,PassageList;
 TSharedPtr<SSearchBox> ChapterSearch;
 TSharedPtr<SBox> MediaPanel;
 FString VolumeFilter;
 int32 Mode=0;
 bool bSyncing=false;
};
