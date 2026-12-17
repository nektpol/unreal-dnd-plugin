// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Objects/Dnd5eObjectBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class IDetailsView;
class SVerticalBox;
class SSearchBox;
class SWidgetSwitcher;
class UDnd5eEditorObjectDatasetSubsystem;
class UDnd5eObjectCatalogObject;

struct FDnd5eObjectBrowserRow
{
 FDnd5eRecordId Id;
 FString Name,Source,Kind;
};
using FDnd5eObjectRowPtr=TSharedPtr<FDnd5eObjectBrowserRow>;

class SDnd5eObjectBrowser : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SDnd5eObjectBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eObjectBrowser() override;
 bool SelectById(const FDnd5eRecordId& Id);
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eObjectBrowserTest;
#endif
 UDnd5eObjectCatalogObject* Catalog() const;
 void RefreshCatalog();
 void FilterChanged(const FText& Text);
 void FilterRows(bool bSelectFirst);
 void Selected(FDnd5eObjectRowPtr Row,ESelectInfo::Type Type);
 TSharedRef<ITableRow> GenerateRow(FDnd5eObjectRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 FReply ShowPage(int32 Index);
 void Rebuild();
 void AddRelations(SVerticalBox& Box);
 FText Summary() const;
 TWeakObjectPtr<UDnd5eEditorObjectDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eObjectBrowserSelection> Selection;
 TSharedPtr<IDetailsView> Details;
 TSharedPtr<SListView<FDnd5eObjectRowPtr>> List;
 TSharedPtr<SSearchBox> Search;
 TSharedPtr<SWidgetSwitcher> Switcher;
 TArray<TSharedPtr<SVerticalBox>> Pages;
 TArray<FDnd5eObjectRowPtr> AllRows,Rows;
 FString Filter;
 bool bSync=false,bImagesBuilt=false;
};
