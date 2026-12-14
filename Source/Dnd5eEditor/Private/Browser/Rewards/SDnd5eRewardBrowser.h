// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "Browser/Rewards/Dnd5eRewardBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class IDetailsView;
class SVerticalBox;
class SSearchBox;
class SWidgetSwitcher;
class UDnd5eEditorRewardDatasetSubsystem;
class UDnd5eRewardCatalogObject;

struct FDnd5eRewardBrowserRow
{
 FDnd5eRecordId Id;
 FString Name,Source,Kind;
};
using FDnd5eRewardRowPtr=TSharedPtr<FDnd5eRewardBrowserRow>;

class SDnd5eRewardBrowser : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SDnd5eRewardBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eRewardBrowser() override;
 bool SelectById(const FDnd5eRecordId& Id);
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eRewardBrowserTest;
#endif
 UDnd5eRewardCatalogObject* Catalog() const;
 void RefreshCatalog();
 void FilterChanged(const FText& Text);
 void FilterRows(bool bSelectFirst);
 void Selected(FDnd5eRewardRowPtr Row,ESelectInfo::Type Type);
 TSharedRef<ITableRow> GenerateRow(FDnd5eRewardRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 FReply ShowPage(int32 Index);
 void Rebuild();
 void AddRelations(SVerticalBox& Box);
 FText Summary() const;
 TWeakObjectPtr<UDnd5eEditorRewardDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TStrongObjectPtr<UDnd5eRewardBrowserSelection> Selection;
 TSharedPtr<IDetailsView> Details;
 TSharedPtr<SListView<FDnd5eRewardRowPtr>> List;
 TSharedPtr<SSearchBox> Search;
 TSharedPtr<SWidgetSwitcher> Switcher;
 TArray<TSharedPtr<SVerticalBox>> Pages;
 TArray<FDnd5eRewardRowPtr> AllRows,Rows;
 FString Filter;
 bool bSync=false,bImagesBuilt=false;
};
