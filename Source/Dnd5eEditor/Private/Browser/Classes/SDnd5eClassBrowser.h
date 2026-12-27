// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Classes/Dnd5eClassBrowserModel.h"
#include "Browser/Classes/Dnd5eClassBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Input/SComboBox.h"
class IDetailsView;
class SVerticalBox;
class SWidgetSwitcher;
class SSearchBox;
class SScrollBox;
enum class ECheckBoxState : uint8;
class UDnd5eEditorClassDatasetSubsystem;
class UDnd5eClassBrowserSelection;
class IToolTip;
class SWindow;
namespace Dnd5eBrowserContent { struct FLinks; }

class SDnd5eClassBrowser : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SDnd5eClassBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eClassBrowser() override;
 bool SelectOptionById(const FDnd5eRecordId& Id);
 bool SelectClassById(const FDnd5eRecordId& Id);
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eClassBrowserWidgetTest;
 friend class FDnd5eClassArtworkTest;
 friend class FDnd5eOptionBrowserTest;
#endif
 enum class EPage : uint8 { Overview, Progression, Grants, Lore, Typed, Options, Images, References, Count };

 void RefreshCatalog();
 void SyncControls();
 void RebuildPages(bool bRefreshLinksOnly = false);
 void ScheduleReferenceRefresh();
 EActiveTimerReturnType RefreshReferencePages(double Time, float DeltaTime);
 void WithReferenceLinks(const FString& DatasetNamespace, TFunctionRef<void(const Dnd5eBrowserContent::FLinks&)> Render);
 void AddContent(SVerticalBox& Box, const TArray<FDnd5eContentBlock>& Blocks, const FDnd5eRecordHeader& Owner);
 void AddPreviewLink(SVerticalBox& Box, const FText& Label, const TOptional<FDnd5eRecordId>& Target);
 TSharedRef<IToolTip> MakeReferenceToolTip(const FDnd5eRecordId& Id);
 void OpenReferencePreview(const FDnd5eRecordId& Id);
 void SearchChanged(const FText& Text);
 void ClassChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type);
 void AddSubclassPicker(SVerticalBox& Box);
 void SubclassChanged(ECheckBoxState State, FDnd5eRecordId Id);
 TSharedRef<ITableRow> GenerateRow(FDnd5eClassBrowserRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 FText Summary() const;
 FReply ShowPage(EPage Page);
 EPage GetActivePage() const;
 void SetClassArtwork();
 void AddRecordGrants(SVerticalBox& Box,const FDnd5eClassRecord& R,const FText& Label);
 void AddFeatures();
 void RebuildFeatureOutline();
 void AddAdvancementTable(SVerticalBox& Box);
 void JumpToFeature(int32 Index);
 void RebuildReferenceInventory();
 void AddReferenceInventory(SVerticalBox& Box,const FDnd5eClassRecord& R);
 void SetArtwork(const FString& Label,const TArray<FDnd5eContentBlock>& Images);
 void RebuildArtwork();
 void RebuildOptionChoices();
 void SetCreationOnly(bool bEnabled);
 void AddOptionLinks(SVerticalBox& Box,const FDnd5eClassRecord& R);
 void RebuildOptionContent(const FDnd5eCharacterOption& Record);
 void OptionChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type);
 void AddReferencedFeatures(SVerticalBox& Box,const FDnd5eClassRecord& R,TSet<FDnd5eRecordId> Active,int32 Depth,int32& Remaining);
 FReply InspectFeature(FDnd5eRecordId Id);
 FDnd5eClassBrowserModel Model;
 TWeakObjectPtr<UDnd5eEditorClassDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TSharedPtr<SListView<FDnd5eClassBrowserRowPtr>> ClassList;
 TSharedPtr<SSearchBox> SearchBox;
 TMap<EPage,TSharedPtr<SVerticalBox>> Pages;
 TSharedPtr<SWidgetSwitcher> Switcher;
 TSharedPtr<SScrollBox> OverviewScroll;
 TSharedPtr<SVerticalBox> FeatureOutline;
 TArray<TWeakPtr<SWidget>> FeatureAnchors;
 TSharedPtr<IDetailsView> Details;
 TStrongObjectPtr<UDnd5eClassBrowserSelection> Selection;
 TSharedPtr<SComboBox<FDnd5eClassBrowserRowPtr>> OptionCombo;
 TSharedPtr<SVerticalBox> OptionBody;
 TArray<FDnd5eClassBrowserRowPtr> AllOptionRows;
 TArray<FDnd5eClassBrowserRowPtr> OptionRows;
 bool bCreationOnly=false;
 TArray<FDnd5eContentBlock> SelectedArtwork;
 FString ArtworkLabel;
 bool bArtworkBuilt=false;
 bool bOptionArtwork=false;
 bool bReferencesBuilt=false;
 bool bSyncing=false;
 bool bReferenceRefreshPending=false;
 TWeakPtr<SWindow> ReferencePreviewWindow;
 TArray<TFunction<void()>> RemoveCatalogSubscriptions;
};
