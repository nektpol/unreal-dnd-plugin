// Developed by Neko Creative Technologies

#include "Browser/SDnd5eItemBrowser.h"
#include "Browser/Dnd5eItemBrowserSelection.h"
#include "Browser/Dnd5eBrowserReferenceWidgets.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "DetailsViewArgs.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "Subsystems/Dnd5eEditorItemDatasetSubsystem.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Subsystems/Dnd5eEditorDatasetSubsystem.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Subsystems/Decks/Dnd5eEditorDeckDatasetSubsystem.h"
#include "Subsystems/Vehicles/Dnd5eEditorVehicleDatasetSubsystem.h"
#include "Subsystems/Tables/Dnd5eEditorTableDatasetSubsystem.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Subsystems/TrapsHazards/Dnd5eEditorTrapHazardDatasetSubsystem.h"
#include "Widgets/Input/SHyperlink.h"
#include "Styling/SlateStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SSeparator.h"

#define LOCTEXT_NAMESPACE "Dnd5eItemBrowser"

void SDnd5eItemBrowser::Construct(const FArguments& InArgs)
{
	FDetailsViewArgs DetailsArgs;
	DetailsArgs.bUpdatesFromSelection = false;
	DetailsArgs.bLockable = false;
	DetailsArgs.bAllowSearch = true;
	DetailsArgs.bHideSelectionTip = true;
	DetailsArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	auto& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	DetailsView = PropertyEditor.CreateDetailView(DetailsArgs);
	DetailsView->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([]() { return false; }));

	ChildSlot
	[
		SNew(SBorder).Padding(8)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
			[
				SNew(STextBlock).Text(this, &SDnd5eItemBrowser::GetSummary)
			]
			+ SVerticalBox::Slot().FillHeight(1)
			[
				SNew(SSplitter)
				+ SSplitter::Slot().Value(0.4f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 8, 8)
					[
						SAssignNew(SearchBox, SSearchBox).HintText(LOCTEXT("Search", "Search item and group names"))
						.OnTextChanged(this, &SDnd5eItemBrowser::HandleSearchChanged)
					]
					+ SVerticalBox::Slot().FillHeight(1).Padding(0, 0, 8, 0)
					[
						SAssignNew(ListView, SListView<FDnd5eItemBrowserRowPtr>)
						.ListItemsSource(&Model.GetRows())
						.SelectionMode(ESelectionMode::Single)
						.OnGenerateRow(this, &SDnd5eItemBrowser::GenerateRow)
						.OnSelectionChanged(this, &SDnd5eItemBrowser::HandleSelectionChanged)
					]
				]
				+ SSplitter::Slot().Value(0.6f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().FillHeight(1).Padding(8, 0, 0, 8)
					[
						SAssignNew(OverviewScroll, SScrollBox)
						+ SScrollBox::Slot().Padding(0, 0, 0, 8)
						+ SScrollBox::Slot().Padding(0, 0, 0, 4)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 12, 0)
							[
								SNew(STextBlock)
								.Text(this, &SDnd5eItemBrowser::GetDetailTitle)
								.ColorAndOpacity_Lambda([this]()
								{
									return Overview.Title.IsEmpty() ? FSlateColor::UseForeground() : Dnd5eBrowserStyles::GetTitleColor();
								})
								.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 18))
								.AutoWrapText(true)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(this, &SDnd5eItemBrowser::GetDetailSource)
								.ColorAndOpacity_Lambda([this]() { return Dnd5eBrowserStyles::GetSourceColor(Overview.SourceId); })
								.Visibility_Lambda([this]() { return Overview.Source.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
							]
						]
						+ SScrollBox::Slot().Padding(0, 0, 0, 8)
						[
							SNew(STextBlock)
							.Text(this, &SDnd5eItemBrowser::GetDetailClassification)
							.AutoWrapText(true)
							.Visibility_Lambda([this]() { return Overview.Classification.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
						]
						+ SScrollBox::Slot().Padding(0, 0, 0, 8)
						[
							SNew(SHorizontalBox)
							.Visibility_Lambda([this]()
							{
								return Overview.Facts.IsEmpty() && Overview.Equipment.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
							})
							+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 12, 0)
							[
								SNew(STextBlock)
								.Text(this, &SDnd5eItemBrowser::GetDetailFacts)
								.AutoWrapText(true)
							]
							+ SHorizontalBox::Slot().FillWidth(1)
							[
								SNew(STextBlock)
								.Text(this, &SDnd5eItemBrowser::GetDetailEquipment)
								.Justification(ETextJustify::Right)
								.AutoWrapText(true)
							]
						]
						+ SScrollBox::Slot().Padding(0, 0, 0, 8)
						[
							SNew(SSeparator).SeparatorImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.Thickness(1).ColorAndOpacity(FLinearColor(FColor(204, 158, 76)))
							.Visibility_Lambda([this]() { return Overview.Title.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
						]
						+ SScrollBox::Slot()
						[
							SAssignNew(DescriptionBox, SVerticalBox).Tag(TEXT("Dnd5eItemDescription"))
						]
						+ SScrollBox::Slot().Padding(0, 12, 0, 0)
						[
							SAssignNew(ReferenceBox, SVerticalBox)
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8, 0, 0, 0)
					[
						SNew(SExpandableArea).InitiallyCollapsed(true)
						.HeaderContent()
						[
							SNew(STextBlock).Text(LOCTEXT("TypedDetails", "Typed details"))
						]
						.BodyContent()
						[
							SNew(SBox).MaxDesiredHeight(280)
							[
								DetailsView.ToSharedRef()
							]
						]
					]
				]
			]
		]
	];

	DatasetSubsystem = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorItemDatasetSubsystem>() : nullptr;
	if (auto* Subsystem = DatasetSubsystem.Get())
	{
		CatalogChangedHandle = Subsystem->OnCatalogChanged().AddSP(this, &SDnd5eItemBrowser::RefreshCatalog);
	}
	const auto Subscribe = [this]<typename T>(TWeakObjectPtr<T>& Session, FDelegateHandle& Handle)
	{
		Session = GEditor ? GEditor->GetEditorSubsystem<T>() : nullptr;
		if (auto* Subsystem = Session.Get())
		{
			Handle = Subsystem->OnCatalogChanged().AddSP(this, &SDnd5eItemBrowser::RebuildReferences);
		}
	};
	Subscribe(SpellDatasetSubsystem, SpellCatalogChangedHandle);
	Subscribe(BestiarySession, BestiaryCatalogChangedHandle);
	Subscribe(RuleSession, RuleCatalogChangedHandle);
	Subscribe(DeckSession, DeckCatalogChangedHandle);
	Subscribe(VehicleSession, VehicleCatalogChangedHandle);
	Subscribe(TrapHazardSession, TrapHazardCatalogChangedHandle);
	Subscribe(ClassSession, ClassCatalogChangedHandle);
	Subscribe(TableSession, TableCatalogChangedHandle);
	RefreshCatalog();
}

SDnd5eItemBrowser::~SDnd5eItemBrowser()
{
	if (auto* Subsystem = DatasetSubsystem.Get()) { Subsystem->OnCatalogChanged().Remove(CatalogChangedHandle); }
	const auto Unsubscribe = [](const auto& Session, FDelegateHandle Handle)
	{
		if (auto* Subsystem = Session.Get()) { Subsystem->OnCatalogChanged().Remove(Handle); }
	};
	Unsubscribe(SpellDatasetSubsystem, SpellCatalogChangedHandle);
	Unsubscribe(BestiarySession, BestiaryCatalogChangedHandle);
	Unsubscribe(RuleSession, RuleCatalogChangedHandle);
	Unsubscribe(DeckSession, DeckCatalogChangedHandle);
	Unsubscribe(VehicleSession, VehicleCatalogChangedHandle);
	Unsubscribe(TrapHazardSession, TrapHazardCatalogChangedHandle);
	Unsubscribe(ClassSession, ClassCatalogChangedHandle);
	Unsubscribe(TableSession, TableCatalogChangedHandle);
	Dnd5eBrowserReferenceWidgets::CloseWindow(ReferencePreviewWindow);
}

void SDnd5eItemBrowser::RefreshCatalog()
{
	ListView->ClearSelection();
	ClearDetails();
	const auto* Subsystem = DatasetSubsystem.Get();
	Model.Rebuild(Subsystem ? Subsystem->GetItemCatalog() : nullptr);
	ListView->RequestListRefresh();
}

void SDnd5eItemBrowser::HandleSearchChanged(const FText& Text)
{
	ListView->ClearSelection();
	ClearDetails();
	Model.SetSearchText(Text.ToString());
	ListView->RequestListRefresh();
}

TSharedRef<ITableRow> SDnd5eItemBrowser::GenerateRow(FDnd5eItemBrowserRowPtr Row, const TSharedRef<STableViewBase>& OwnerTable)
{
	const FText Source = Row->SourceId.IsEmpty() ? LOCTEXT("NoSource", "Source unspecified") : FText::FromString(Row->SourceId);
	const FText Rarity = Dnd5eItemBrowserDetails::FormatRarity(Row->Rarity);
	const FText Kind = Row->Id.Category == Dnd5e::Category::ItemGroup.GetTag() ? LOCTEXT("Group", "Group") : LOCTEXT("Item", "Item");
	const FText Label = FText::Format(LOCTEXT("Row", "{0} | {1} | {2} | {3}"), FText::FromString(Row->Name), Kind, Source, Rarity);
	return SNew(STableRow<FDnd5eItemBrowserRowPtr>, OwnerTable).Padding(4)
	[
		SNew(STextBlock).Text(Label).ToolTipText(Label)
	];
}

void SDnd5eItemBrowser::HandleSelectionChanged(FDnd5eItemBrowserRowPtr Row, ESelectInfo::Type SelectInfo)
{
	ClearDetails();
	const auto* Subsystem = DatasetSubsystem.Get();
	const auto* Catalog = Subsystem ? Subsystem->GetItemCatalog() : nullptr;
	if (!Row.IsValid() || !IsValid(Catalog)) { return; }
	if (Row->Id.Category == Dnd5e::Category::ItemGroup.GetTag())
	{
		FDnd5eItemGroup Group;
		if (!Catalog->TryGetGroup(Row->Id, Group)) { return; }
		auto* Selection = NewObject<UDnd5eItemGroupBrowserSelection>();
		Selection->Group = MoveTemp(Group);
		SelectedData.Reset(Selection);
	}
	else
	{
		FDnd5eItem Item;
		if (!Catalog->TryGetItem(Row->Id, Item)) { return; }
		auto* Selection = NewObject<UDnd5eItemBrowserSelection>();
		Selection->Item = MoveTemp(Item);
		SelectedData.Reset(Selection);
	}
	DetailsView->SetObject(SelectedData.Get());
	RebuildReferences();
}

void SDnd5eItemBrowser::ClearDetails()
{
	DetailsView->SetObject(nullptr);
	SelectedData.Reset();
	if (DescriptionBox.IsValid()) { DescriptionBox->ClearChildren(); }
	if (ReferenceBox.IsValid()) { ReferenceBox->ClearChildren(); }
	Overview = {};
	if (OverviewScroll.IsValid()) { OverviewScroll->ScrollToStart(); }
}

FText SDnd5eItemBrowser::GetSummary() const
{
	if (!DatasetSubsystem.IsValid()) { return LOCTEXT("Unavailable", "The editor item dataset service is unavailable."); }
	if (Model.GetTotalCount() == 0) { return LOCTEXT("Empty", "No items loaded. Use Tools → Load Dnd5e Item Dataset."); }
	return FText::Format(LOCTEXT("Count", "Showing {0} of {1} item and group records."),
		FText::AsNumber(Model.GetRows().Num()), FText::AsNumber(Model.GetTotalCount()));
}

FText SDnd5eItemBrowser::GetDetailTitle() const
{
	return Overview.Title.IsEmpty() ? LOCTEXT("SelectItem", "Select an item or group.") : Overview.Title;
}

Dnd5eBrowserReferences::FCatalogs SDnd5eItemBrowser::GetReferenceCatalogs() const
{
	const auto* Items = DatasetSubsystem.Get();
	return {
		SpellDatasetSubsystem.IsValid() ? SpellDatasetSubsystem->GetCatalog() : nullptr,
		Items ? Items->GetItemCatalog() : nullptr,
		BestiarySession.IsValid() ? BestiarySession->GetCatalog() : nullptr,
		RuleSession.IsValid() ? RuleSession->GetCatalog() : nullptr,
		Items ? Items->GetDefinitionCatalog() : nullptr,
		DeckSession.IsValid() ? DeckSession->GetCatalog() : nullptr,
		VehicleSession.IsValid() ? VehicleSession->GetCatalog() : nullptr,
		TableSession.IsValid() ? TableSession->GetCatalog() : nullptr,
		ClassSession.IsValid() ? ClassSession->GetCatalog() : nullptr,
		ClassSession.IsValid() ? ClassSession->GetOptionCatalog() : nullptr,
		TrapHazardSession.IsValid() ? TrapHazardSession->GetCatalog() : nullptr
	};
}

void SDnd5eItemBrowser::RebuildReferences()
{
	DescriptionBox->ClearChildren();
	ReferenceBox->ClearChildren();
	const auto* Group = Cast<UDnd5eItemGroupBrowserSelection>(SelectedData.Get());
	const auto* Item = Cast<UDnd5eItemBrowserSelection>(SelectedData.Get());
	const FDnd5eItem* Record = Group ? &Group->Group.Details : (Item ? &Item->Item : nullptr);
	if (!Record) { return; }

	using namespace Dnd5eBrowserReferenceWidgets;
	const auto Catalogs = GetReferenceCatalogs();
	const auto InlineIds = MakeShared<TArray<FDnd5eRecordId>>();
	const Dnd5eBrowserText::FReferenceLink Resolve = [&](const FDnd5eReferenceContent& Reference) -> TOptional<int32>
	{
		const auto Id = Dnd5eBrowserReferences::Resolve(Catalogs, Record->Header.RecordId.DatasetNamespace, Reference);
		return Id.IsSet() ? TOptional<int32>(InlineIds->AddUnique(Id.GetValue())) : TOptional<int32>{};
	};
	Overview = Dnd5eItemBrowserDetails::Build(*Record, Catalogs.ItemDefinitions);
	const auto& Styles = Dnd5eBrowserStyles::GetContentTextStyles();
	const auto Decorators = MakeDecorators(InlineIds,
		FOpenPreview::CreateSP(this, &SDnd5eItemBrowser::OpenReferencePreview),
		FMakeTooltip::CreateSP(this, &SDnd5eItemBrowser::MakeReferenceToolTip));
	const Dnd5eBrowserContent::FLinks ContentLinks{Resolve, Decorators};
	if (Overview.DescriptionBlocks.IsEmpty()) { Dnd5eBrowserContent::Text(*DescriptionBox, Overview.Description); }
	else { Dnd5eBrowserContent::Content(*DescriptionBox, Overview.DescriptionBlocks, 0, &ContentLinks); }

	const auto Links = Dnd5eItemBrowserLinks::Build(*Record, Group ? &Group->Group : nullptr, Catalogs);
	for (const auto& Link : Links)
	{
		if (Link.Target.IsSet())
		{
			const auto Id = Link.Target.GetValue();
			ReferenceBox->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 4)
			[
				SNew(SHyperlink).Tag(TEXT("Dnd5eItemReference")).Text(Link.Label).Style(&Styles.GetWidgetStyle<FHyperlinkStyle>(TEXT("Hyperlink")))
				.ToolTip(MakeReferenceToolTip(Id))
				.OnNavigate_Lambda([Open = FOpenPreview::CreateSP(this, &SDnd5eItemBrowser::OpenReferencePreview), Id]() { Open.ExecuteIfBound(Id); })
			];
		}
		else
		{
			ReferenceBox->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 4)
			[
				SNew(STextBlock).AutoWrapText(true)
				.Text(FText::Format(LOCTEXT("LinkCaption", "{0} — {1}"), Link.Label, Link.Status))
			];
		}
	}
}

TSharedRef<IToolTip> SDnd5eItemBrowser::MakeReferenceToolTip(const FDnd5eRecordId& Id)
{
	using namespace Dnd5eBrowserReferenceWidgets;
	return MakeTooltip(FReadPreview::CreateSPLambda(this, [this, Id](Dnd5eBrowserReferences::FPreview& Preview)
	{
		return Dnd5eBrowserReferences::ReadPreview(GetReferenceCatalogs(), Id, Preview);
	}));
}

void SDnd5eItemBrowser::OpenReferencePreview(const FDnd5eRecordId& Id)
{
	Dnd5eBrowserReferences::FPreview Preview;
	if (Dnd5eBrowserReferences::ReadPreview(GetReferenceCatalogs(), Id, Preview))
	{
		Dnd5eBrowserReferenceWidgets::OpenWindow(SharedThis(this), Preview, ReferencePreviewWindow);
	}
}

#undef LOCTEXT_NAMESPACE
