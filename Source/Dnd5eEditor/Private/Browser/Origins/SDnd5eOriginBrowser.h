#pragma once
#include "CoreMinimal.h"
#include "Browser/Origins/Dnd5eOriginBrowserSelection.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

struct FDnd5eContentReferenceOccurrence;
class IDetailsView;
class SVerticalBox;
class SSearchBox;
class SWidgetSwitcher;
class UDnd5eEditorOriginDatasetSubsystem;
class UDnd5eOriginCatalogObject;
class IToolTip;
class SWindow;
namespace Dnd5eBrowserReferences { struct FCatalogs; }

struct FDnd5eOriginBrowserRow
{
 FDnd5eRecordId Id,Parent;
 FString Name,Source,Kind;
};
using FDnd5eOriginRowPtr=TSharedPtr<FDnd5eOriginBrowserRow>;

class SDnd5eOriginBrowser : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SDnd5eOriginBrowser) {} SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual ~SDnd5eOriginBrowser() override;
 bool SelectById(const FDnd5eRecordId& Id);
private:
#if WITH_DEV_AUTOMATION_TESTS
 friend class FDnd5eOriginBrowserTest;
#endif
 UDnd5eOriginCatalogObject* Catalog() const;
 void RefreshCatalog();
 void FilterChanged(const FText& Text);
 void FilterRows(bool bSelectFirst);
 void Selected(FDnd5eOriginRowPtr Row,ESelectInfo::Type Type);
 TSharedRef<ITableRow> GenerateRow(FDnd5eOriginRowPtr Row,const TSharedRef<STableViewBase>& Owner);
 FReply SetCategory(FGameplayTag Category);
 FReply ShowPage(int32 Index);
 void Rebuild(bool bRefreshLinksOnly = false);
 void RefreshReferenceContent();
 Dnd5eBrowserReferences::FCatalogs GetReferenceCatalogs() const;
 void AddRelations(SVerticalBox& Box, const Dnd5eBrowserReferences::FCatalogs& Catalogs,
  const TArray<FDnd5eContentReferenceOccurrence>& References, bool bCollected);
 void AddPreviewLink(SVerticalBox& Box, const FText& Label, const TOptional<FDnd5eRecordId>& Id);
 TSharedRef<IToolTip> MakeReferenceToolTip(const FDnd5eRecordId& Id);
 void OpenReferencePreview(const FDnd5eRecordId& Id);
 FText Summary() const;
 TWeakObjectPtr<UDnd5eEditorOriginDatasetSubsystem> Session;
 FDelegateHandle ChangedHandle;
 TArray<TFunction<void()>> RemoveCatalogSubscriptions;
 TWeakPtr<SWindow> ReferencePreviewWindow;
 TStrongObjectPtr<UDnd5eOriginBrowserSelection> Selection;
 TSharedPtr<IDetailsView> Details;
 TSharedPtr<SListView<FDnd5eOriginRowPtr>> List;
 TSharedPtr<SSearchBox> Search;
 TSharedPtr<SWidgetSwitcher> Switcher;
 TArray<TSharedPtr<SVerticalBox>> Pages;
 TArray<FDnd5eOriginRowPtr> AllRows,Rows;
 FGameplayTag CategoryFilter;
 FString Filter;
 bool bSync=false,bImagesBuilt=false;
};
