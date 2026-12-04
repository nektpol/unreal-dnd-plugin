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
class UDnd5eEditorClassDatasetSubsystem;
class UDnd5eClassBrowserSelection;

class SDnd5eClassBrowser : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SDnd5eClassBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eClassBrowser() override;
 bool SelectClassById(const FDnd5eRecordId& Id);
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eClassBrowserWidgetTest;
#endif
 void RefreshCatalog();
 void SyncControls();
 void RebuildPages();
 void SearchChanged(const FText& Text);
 void ClassChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type);
 void SubclassChanged(FDnd5eClassBrowserRowPtr Row,ESelectInfo::Type Type);
 TSharedRef<ITableRow> GenerateRow(FDnd5eClassBrowserRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 FText Summary() const;
 FReply ShowPage(int32 Index);
 void AddRecordGrants(SVerticalBox& Box,const FDnd5eClassRecord& R,const FText& Label);
 void AddFeatures();
 void AddReferencedFeatures(SVerticalBox& Box,const FDnd5eClassRecord& R,TSet<FDnd5eRecordId> Active,int32 Depth,int32& Remaining);
 FReply InspectFeature(FDnd5eRecordId Id);
 FDnd5eClassBrowserModel Model;
 TWeakObjectPtr<UDnd5eEditorClassDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TSharedPtr<SListView<FDnd5eClassBrowserRowPtr>> ClassList;
 TSharedPtr<SComboBox<FDnd5eClassBrowserRowPtr>> SubclassCombo;
 TSharedPtr<SSearchBox> SearchBox;
 TArray<FDnd5eClassBrowserRowPtr> SubclassOptions;
 TArray<TSharedPtr<SVerticalBox>> Pages;
 TSharedPtr<SWidgetSwitcher> Switcher;
 TSharedPtr<IDetailsView> Details;
 TStrongObjectPtr<UDnd5eClassBrowserSelection> Selection;
 bool bSyncing=false;
};
