// Developed by Neko Creative Technologies

#pragma once

#include "CoreMinimal.h"
#include "Browser/Bestiary/Dnd5eBestiaryReferences.h"
#include "Records/Dnd5eRecordId.h"
#include "Values/Dnd5eMediaReference.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Content/Dnd5eContentType.h"
#include "Records/Dnd5eRecordRelationship.h"
#include "Styling/SlateColor.h"

class UDnd5eEditorBestiaryDatasetSubsystem;
class UDnd5eEditorDatasetSubsystem;
class UDnd5eEditorItemDatasetSubsystem;
class UDnd5eEditorVariantRuleDatasetSubsystem;
class ITextDecorator;
class SWindow;
class SScrollBox;
class SVerticalBox;
class SWidgetSwitcher;
class SSearchBox;
class SBox;
struct FDnd5eMediaReference;
struct FDnd5eCreature;


namespace Dnd5eBestiaryStatBlockText { struct FStatBlock; }

class SDnd5eBestiaryBrowser : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDnd5eBestiaryBrowser) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SDnd5eBestiaryBrowser() override;

 void OpenEncounterTarget(const FDnd5eRecordId& Target) { NavigateToCreature(Target);ShowDetailsPage(0); }
private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FDnd5eBestiaryBrowserWidgetTest;
#endif

	struct FRow
	{
		FDnd5eRecordId Id;
		FString Name;
		FString Source;
		FString SourceId;
	};

	using FRowPtr = TSharedPtr<FRow>;

	void RefreshCatalog();
	void ApplyFilter();
	void RebuildVisibleRows();
	void HandleSearchChanged(const FText& Text);
	void HandleSearchCommitted(const FText& Text, ETextCommit::Type CommitType);
	void HandleSelectionChanged(FRowPtr Row, ESelectInfo::Type SelectInfo);
	TSharedRef<ITableRow> GenerateRow(FRowPtr Row, const TSharedRef<STableViewBase>& OwnerTable);
	FText GetSummary() const;
	FText GetEmptySelectionMessage(bool bCatalogLoaded) const;
	void ShowCreature(const FDnd5eCreature& Creature);
	TSharedRef<SWidget> MakeCreatureHeading();

	TWeakObjectPtr<UDnd5eEditorBestiaryDatasetSubsystem> Session;
	FDelegateHandle CatalogChangedHandle;
	TWeakObjectPtr<UDnd5eEditorDatasetSubsystem> SpellSession;
	FDelegateHandle SpellCatalogChangedHandle;
	TWeakObjectPtr<UDnd5eEditorItemDatasetSubsystem> ItemSession;
	FDelegateHandle ItemCatalogChangedHandle;
	TWeakObjectPtr<UDnd5eEditorVariantRuleDatasetSubsystem> RuleSession;
	FDelegateHandle RuleCatalogChangedHandle;
	TWeakPtr<SWindow> ReferencePreviewWindow;
	void RefreshReferenceLinks();
	Dnd5eBestiaryReferences::FCatalogs GetReferenceCatalogs() const;
	TArray<TSharedRef<ITextDecorator>> MakeReferenceDecorators(TSharedRef<const TArray<FDnd5eRecordId>> Links);
	TSharedRef<IToolTip> MakeReferenceToolTip(FDnd5eRecordId Id);
	bool OpenReferencePreview(const FDnd5eRecordId& Id);
	TArray<FRowPtr> AllRows;
	TArray<FRowPtr> VisibleRows;
	TSharedPtr<SListView<FRowPtr>> ListView;
	TSharedPtr<SSearchBox> SearchBox;
	FString Filter;
	FText CardTitle;
	FText CardSource;
	FSlateColor CardSourceColor = FSlateColor::UseForeground();
	TSharedPtr<SBox> OtherPageHeading;
	TSharedPtr<SVerticalBox> StatBlockIntro;
	TSharedPtr<SBox> TokenBox;
	TSharedPtr<SScrollBox> StatBlockScroll;
	TSharedPtr<SWidgetSwitcher> DetailsPages;
	TSharedPtr<SVerticalBox> InfoBody;
	TSharedPtr<SScrollBox> InfoScroll;
	TSharedPtr<SScrollBox> ImageScroll;
	TSharedPtr<SVerticalBox> ImageBody;
	TArray<FDnd5eContentBlock> SelectedImages;
	bool bImagesBuilt = false;

	void SetImagesMessage(const FText& Message);
	void RebuildImages();
	void RebuildToken(const FDnd5eMediaReference& Token);
	TArray<FDnd5eMediaReference> SelectedTokens;
	int32 SelectedTokenIndex = 0;

	FReply ShowDetailsPage(int32 PageIndex);
	void SetInfoText(const FText& Text);
	void RebuildInfo(const FDnd5eCreature& Creature);
	TSharedPtr<SVerticalBox> StatBlockBody;
	void RebuildStatBlock(const Dnd5eBestiaryStatBlockText::FStatBlock& Card, const TArray<FDnd5eRecordRelationship>& Relationships);
	void AddReprintLinks(const TArray<FDnd5eRecordRelationship>& Relationships);
	void NavigateToCreature(FDnd5eRecordId Id);
	void ShowStatBlockMessage(const FText& Message);
};