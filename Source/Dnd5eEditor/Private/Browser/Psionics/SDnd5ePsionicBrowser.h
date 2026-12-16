// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Psionics/Dnd5ePsionicBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class IDetailsView;
class SVerticalBox;
class SSearchBox;
class SWidgetSwitcher;
class UDnd5eEditorPsionicDatasetSubsystem;
class UDnd5ePsionicCatalogObject;

struct FDnd5ePsionicBrowserRow
{
 FDnd5eRecordId Id;
 FString Name,Source,Kind;
};
using FDnd5ePsionicRowPtr=TSharedPtr<FDnd5ePsionicBrowserRow>;

class SDnd5ePsionicBrowser : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SDnd5ePsionicBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5ePsionicBrowser() override;
 bool SelectById(const FDnd5eRecordId& Id);
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5ePsionicBrowserTest;
#endif
 UDnd5ePsionicCatalogObject* Catalog() const;
 void RefreshCatalog();
 void FilterChanged(const FText& Text);
 void FilterRows(bool bSelectFirst);
 void Selected(FDnd5ePsionicRowPtr Row,ESelectInfo::Type Type);
 TSharedRef<ITableRow> GenerateRow(FDnd5ePsionicRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 FReply ShowPage(int32 Index);
 void Rebuild();
 void AddRelations(SVerticalBox& Box);
 FText Summary() const;
 TWeakObjectPtr<UDnd5eEditorPsionicDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5ePsionicBrowserSelection> Selection;
 TSharedPtr<IDetailsView> Details;
 TSharedPtr<SListView<FDnd5ePsionicRowPtr>> List;
 TSharedPtr<SSearchBox> Search;
 TSharedPtr<SWidgetSwitcher> Switcher;
 TArray<TSharedPtr<SVerticalBox>> Pages;
 TArray<FDnd5ePsionicRowPtr> AllRows,Rows;
 FString Filter;
 bool bSync=false;
};
