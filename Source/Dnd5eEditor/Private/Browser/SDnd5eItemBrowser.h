// Developed by Neko Creative Technologies

#pragma once

#include "CoreMinimal.h"
#include "Browser/Dnd5eItemBrowserModel.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Browser/Dnd5eItemBrowserDetails.h"
#include "Browser/Dnd5eItemBrowserLinks.h"
#include "Widgets/Views/SListView.h"

class IDetailsView;
class UDnd5eEditorItemDatasetSubsystem;
class SScrollBox;
class SSearchBox;
class SVerticalBox;
class UDnd5eEditorDatasetSubsystem;
class UDnd5eEditorBestiaryDatasetSubsystem;
class UDnd5eEditorVariantRuleDatasetSubsystem;
class UDnd5eEditorDeckDatasetSubsystem;
class UDnd5eEditorVehicleDatasetSubsystem;
class UDnd5eEditorTableDatasetSubsystem;
class UDnd5eEditorClassDatasetSubsystem;
class UDnd5eEditorTrapHazardDatasetSubsystem;
class IToolTip;
class SWindow;

class SDnd5eItemBrowser : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDnd5eItemBrowser) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SDnd5eItemBrowser() override;

private:
	void RefreshCatalog();
	void HandleSearchChanged(const FText& Text);
	void HandleSelectionChanged(FDnd5eItemBrowserRowPtr Row, ESelectInfo::Type SelectInfo);
	TSharedRef<ITableRow> GenerateRow(FDnd5eItemBrowserRowPtr Row, const TSharedRef<STableViewBase>& OwnerTable);
	void ClearDetails();
	FText GetSummary() const;

	FDnd5eItemBrowserModel Model;
	TSharedPtr<SListView<FDnd5eItemBrowserRowPtr>> ListView;
	TSharedPtr<IDetailsView> DetailsView;
	TStrongObjectPtr<UObject> SelectedData;
	TWeakObjectPtr<UDnd5eEditorItemDatasetSubsystem> DatasetSubsystem;
	FDelegateHandle CatalogChangedHandle;

	FText GetDetailTitle() const;
	FText GetDetailSource() const { return Overview.Source; }
	FText GetDetailClassification() const { return Overview.Classification; }
	FText GetDetailEquipment() const { return Overview.Equipment; }
	FText GetDetailFacts() const { return Overview.Facts; }

	FDnd5eItemBrowserDetails Overview;
	TSharedPtr<SScrollBox> OverviewScroll;

	void RebuildReferences();
	Dnd5eBrowserReferences::FCatalogs GetReferenceCatalogs() const;
	TSharedRef<IToolTip> MakeReferenceToolTip(const FDnd5eRecordId& Id);
	void OpenReferencePreview(const FDnd5eRecordId& Id);

	TSharedPtr<SSearchBox> SearchBox;
	TSharedPtr<SVerticalBox> DescriptionBox;
	TSharedPtr<SVerticalBox> ReferenceBox;
	TWeakPtr<SWindow> ReferencePreviewWindow;
	TWeakObjectPtr<UDnd5eEditorDatasetSubsystem> SpellDatasetSubsystem;
	TWeakObjectPtr<UDnd5eEditorBestiaryDatasetSubsystem> BestiarySession;
	TWeakObjectPtr<UDnd5eEditorVariantRuleDatasetSubsystem> RuleSession;
	TWeakObjectPtr<UDnd5eEditorDeckDatasetSubsystem> DeckSession;
	TWeakObjectPtr<UDnd5eEditorVehicleDatasetSubsystem> VehicleSession;
	TWeakObjectPtr<UDnd5eEditorTableDatasetSubsystem> TableSession;
	FDelegateHandle TableCatalogChangedHandle;
	TWeakObjectPtr<UDnd5eEditorClassDatasetSubsystem> ClassSession;
	FDelegateHandle ClassCatalogChangedHandle;
	TWeakObjectPtr<UDnd5eEditorTrapHazardDatasetSubsystem> TrapHazardSession;
	FDelegateHandle TrapHazardCatalogChangedHandle;
	FDelegateHandle SpellCatalogChangedHandle;
	FDelegateHandle BestiaryCatalogChangedHandle;
	FDelegateHandle RuleCatalogChangedHandle;
	FDelegateHandle DeckCatalogChangedHandle;
	FDelegateHandle VehicleCatalogChangedHandle;
};
