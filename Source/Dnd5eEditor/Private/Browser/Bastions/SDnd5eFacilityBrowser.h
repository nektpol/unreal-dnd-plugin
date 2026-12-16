// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Bastions/Dnd5eFacilityBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class IDetailsView;
class SVerticalBox;
class SSearchBox;
class SWidgetSwitcher;
class UDnd5eEditorFacilityDatasetSubsystem;
class UDnd5eFacilityCatalogObject;

struct FDnd5eFacilityBrowserRow
{
 FDnd5eRecordId Id;
 FString Name,Source,Kind;
};
using FDnd5eFacilityRowPtr=TSharedPtr<FDnd5eFacilityBrowserRow>;

class SDnd5eFacilityBrowser : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SDnd5eFacilityBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eFacilityBrowser() override;
 bool SelectById(const FDnd5eRecordId& Id);
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eFacilityBrowserTest;
#endif
 UDnd5eFacilityCatalogObject* Catalog() const;
 void RefreshCatalog();
 void FilterChanged(const FText& Text);
 void FilterRows(bool bSelectFirst);
 void Selected(FDnd5eFacilityRowPtr Row,ESelectInfo::Type Type);
 TSharedRef<ITableRow> GenerateRow(FDnd5eFacilityRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 FReply ShowPage(int32 Index);
 void Rebuild();
 void AddRelations(SVerticalBox& Box);
 FText Summary() const;
 TWeakObjectPtr<UDnd5eEditorFacilityDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eFacilityBrowserSelection> Selection;
 TSharedPtr<IDetailsView> Details;
 TSharedPtr<SListView<FDnd5eFacilityRowPtr>> List;
 TSharedPtr<SSearchBox> Search;
 TSharedPtr<SWidgetSwitcher> Switcher;
 TArray<TSharedPtr<SVerticalBox>> Pages;
 TArray<FDnd5eFacilityRowPtr> AllRows,Rows;
 FString Filter;
 bool bSync=false,bImagesBuilt=false;
};
