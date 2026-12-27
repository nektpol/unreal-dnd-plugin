// Developed by Neko Creative Technologies

#include "Browser/SDnd5eSpellBrowser.h"
#include "Browser/Dnd5eSpellBrowserSelection.h"
#include "Catalog/Dnd5eSpellCatalogObject.h"
#include "DetailsViewArgs.h"
#include "Editor.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "Spells/Dnd5eSpell.h"
#include "Subsystems/Dnd5eEditorDatasetSubsystem.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"
#include "Styling/CoreStyle.h"
#include "Readers/Spells/Dnd5eJsonSpellReferenceReporter.h"

#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserReferenceWidgets.h"
#include "Browser/Dnd5eBrowserStyles.h"
#include "Classes/Dnd5eClassTypes.h"
#include "Dnd5eTags.h"
#include "Subsystems/Classes/Dnd5eEditorClassDatasetSubsystem.h"
#include "Subsystems/Decks/Dnd5eEditorDeckDatasetSubsystem.h"
#include "Subsystems/Origins/Dnd5eEditorOriginDatasetSubsystem.h"
#include "Subsystems/Rewards/Dnd5eEditorRewardDatasetSubsystem.h"
#include "Subsystems/Tables/Dnd5eEditorTableDatasetSubsystem.h"
#include "Subsystems/TrapsHazards/Dnd5eEditorTrapHazardDatasetSubsystem.h"
#include "Subsystems/VariantRules/Dnd5eEditorVariantRuleDatasetSubsystem.h"
#include "Subsystems/Vehicles/Dnd5eEditorVehicleDatasetSubsystem.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
#include "Subsystems/Dnd5eEditorItemDatasetSubsystem.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateStyle.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/Layout/SWrapBox.h"

#define LOCTEXT_NAMESPACE "Dnd5eSpellBrowser"

namespace
{
	template<typename T>
	T* EditorSession()
	{
		return GEditor ? GEditor->GetEditorSubsystem<T>() : nullptr;
	}

	Dnd5eBrowserReferences::FCatalogs GetReferenceCatalogs(const UDnd5eEditorDatasetSubsystem* Spells)
	{
		const auto* Items = EditorSession<UDnd5eEditorItemDatasetSubsystem>();
		const auto* Bestiary = EditorSession<UDnd5eEditorBestiaryDatasetSubsystem>();
		const auto* Rules = EditorSession<UDnd5eEditorVariantRuleDatasetSubsystem>();
		const auto* Decks = EditorSession<UDnd5eEditorDeckDatasetSubsystem>();
		const auto* Vehicles = EditorSession<UDnd5eEditorVehicleDatasetSubsystem>();
		const auto* Tables = EditorSession<UDnd5eEditorTableDatasetSubsystem>();
		const auto* Classes = EditorSession<UDnd5eEditorClassDatasetSubsystem>();
		const auto* Hazards = EditorSession<UDnd5eEditorTrapHazardDatasetSubsystem>();
		const auto* Origins = EditorSession<UDnd5eEditorOriginDatasetSubsystem>();
		const auto* Rewards = EditorSession<UDnd5eEditorRewardDatasetSubsystem>();
		return {
			.Spells = Spells ? Spells->GetCatalog() : nullptr,
			.Items = Items ? Items->GetItemCatalog() : nullptr,
			.Creatures = Bestiary ? Bestiary->GetCatalog() : nullptr,
			.Rules = Rules ? Rules->GetCatalog() : nullptr,
			.ItemDefinitions = Items ? Items->GetDefinitionCatalog() : nullptr,
			.Decks = Decks ? Decks->GetCatalog() : nullptr,
			.Vehicles = Vehicles ? Vehicles->GetCatalog() : nullptr,
			.Tables = Tables ? Tables->GetCatalog() : nullptr,
			.Classes = Classes ? Classes->GetCatalog() : nullptr,
			.Options = Classes ? Classes->GetOptionCatalog() : nullptr,
			.Hazards = Hazards ? Hazards->GetCatalog() : nullptr,
			.Origins = Origins ? Origins->GetCatalog() : nullptr,
			.Rewards = Rewards ? Rewards->GetCatalog() : nullptr
		};
	}

	FDnd5eReferenceContent MakeAvailabilityReference(const FDnd5eSpellAvailabilityProvider& Provider)
	{
		FDnd5eReferenceContent Reference;
		Reference.bHasTargetSelector = true;
		auto& Selector = Reference.TargetSelector;
		Selector.Category = Provider.Category;
		Selector.Name = Provider.Name;
		Selector.SourceId = Provider.SourceId;
		Selector.bHasSource = !Provider.SourceId.IsEmpty();
		if (Provider.Category == Dnd5e::Category::Subclass)
		{
			if (!Provider.ShortName.IsEmpty()) { Selector.Name = Provider.ShortName; }
			FDnd5eSubclassSelector Class;
			Class.ClassName = Provider.ClassName;
			Class.ClassSourceId = Provider.ClassSourceId;
			Class.bHasClassSource = !Provider.ClassSourceId.IsEmpty();
			Selector.Qualifier.InitializeAs<FDnd5eSubclassSelector>(MoveTemp(Class));
		}
		return Reference;
	}

	FText MakeReferenceSummary(const FDnd5eJsonSpellReferenceReport& Report)
	{
		if (!Report.bCollected)
		{
			return LOCTEXT("ReferenceCollectionFailed", "Reference collection failed. Expand Reference Report → Diagnostics for details.");
		}
		int32 OriginalResolved = 0;
		int32 Normalized = 0;
		int32 NormalizedResolved = 0;
		for (const auto& Entry : Report.Entries)
		{
			OriginalResolved += Entry.OriginalResolutionStatus == EDnd5eReferenceResolveStatus::Resolved;
			Normalized += Entry.NormalizationStatus == EDnd5eJsonSpellReferenceNormalizeStatus::Normalized;
			NormalizedResolved += Entry.NormalizedResolutionStatus == EDnd5eReferenceResolveStatus::Resolved;
		}
		return FText::Format(
			LOCTEXT("ReferenceReportSummary", "Typed references: {0} | Original targets found: {1} | Selectors normalized: {2} | Normalized targets found: {3} | Collection diagnostics: {4}. Expand Reference Report to inspect each stage."),
			FText::AsNumber(Report.Entries.Num()), FText::AsNumber(OriginalResolved), FText::AsNumber(Normalized),
			FText::AsNumber(NormalizedResolved), FText::AsNumber(Report.Diagnostics.Num()));
	}
}

void SDnd5eSpellBrowser::Construct(const FArguments& InArgs)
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
				SNew(STextBlock).Text(this, &SDnd5eSpellBrowser::GetSummary)
			]
			+ SVerticalBox::Slot().FillHeight(1)
			[
				SNew(SSplitter)
				+ SSplitter::Slot().Value(0.35f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 8, 8)
					[
						SAssignNew(SearchBox, SSearchBox)
						.HintText(LOCTEXT("SearchHint", "Search spell names"))
						.OnTextChanged(this, &SDnd5eSpellBrowser::HandleSearchChanged)
					]
					+ SVerticalBox::Slot().FillHeight(1).Padding(0, 0, 8, 0)
					[
						SAssignNew(ListView, SListView<FDnd5eSpellBrowserRowPtr>)
						.ListItemsSource(&Model.GetRows())
						.SelectionMode(ESelectionMode::Single)
						.OnGenerateRow(this, &SDnd5eSpellBrowser::GenerateRow)
						.OnSelectionChanged(this, &SDnd5eSpellBrowser::HandleSelectionChanged)
					]
				]
				+ SSplitter::Slot().Value(0.65f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().FillHeight(1).Padding(8, 0, 0, 8)
					[
						SAssignNew(OverviewScroll, SScrollBox)
						+ SScrollBox::Slot().Padding(0, 0, 0, 4)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 12, 0)
							[
								SNew(STextBlock).Text(this, &SDnd5eSpellBrowser::GetDetailTitle)
								.ColorAndOpacity_Lambda([this]() { return Overview.Title.IsEmpty() ? FSlateColor::UseForeground() : Dnd5eBrowserStyles::GetTitleColor(); })
								.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 18)).AutoWrapText(true)
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								SNew(STextBlock).Text(this, &SDnd5eSpellBrowser::GetDetailSource)
								.ColorAndOpacity_Lambda([this]() { return Dnd5eBrowserStyles::GetSourceColor(Overview.SourceId); })
							]
						]
						+ SScrollBox::Slot().Padding(0, 0, 0, 8)
						[
							SNew(STextBlock).Text(this, &SDnd5eSpellBrowser::GetDetailClassification).AutoWrapText(true)
						]
						+ SScrollBox::Slot().Padding(0, 0, 0, 8)
						[
							SAssignNew(MechanicsBox, SVerticalBox)
						]
						+ SScrollBox::Slot().Padding(0, 0, 0, 8)
						[
							SNew(SSeparator).SeparatorImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
							.Thickness(1).ColorAndOpacity(FLinearColor(FColor(204, 158, 76))).Visibility_Lambda([this]()
							{
								return Overview.Title.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
							})
						]
						+ SScrollBox::Slot()
						[
							SAssignNew(DescriptionBox, SVerticalBox).Tag(TEXT("Dnd5eSpellDescription"))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8, 0, 0, 8)
					[
						SNew(STextBlock).Text(this, &SDnd5eSpellBrowser::GetReferenceSummary).AutoWrapText(true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8, 0, 0, 0)
					[
						SNew(SExpandableArea).InitiallyCollapsed(true)
						.HeaderContent()[SNew(STextBlock).Text(LOCTEXT("TypedDetails", "Typed details"))]
						.BodyContent()[SNew(SBox).MaxDesiredHeight(280)[DetailsView.ToSharedRef()]]
					]
				]
			]
		]
	];

	DatasetSubsystem = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorDatasetSubsystem>() : nullptr;
	if (auto* Subsystem = DatasetSubsystem.Get())
	{
		CatalogChangedHandle = Subsystem->OnCatalogChanged().AddSP(this, &SDnd5eSpellBrowser::RefreshCatalog);
	}
	const auto Subscribe = [this]<typename T>(T* Session)
	{
		if (!Session) { return; }
		const FDelegateHandle Handle = Session->OnCatalogChanged().AddSP(this, &SDnd5eSpellBrowser::RebuildReferenceContent);
		RemoveCatalogSubscriptions.Add([Weak = TWeakObjectPtr<T>(Session), Handle]()
		{
			if (auto* Active = Weak.Get()) { Active->OnCatalogChanged().Remove(Handle); }
		});
	};
	Subscribe(EditorSession<UDnd5eEditorItemDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorBestiaryDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorVariantRuleDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorDeckDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorVehicleDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorTableDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorClassDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorTrapHazardDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorOriginDatasetSubsystem>());
	Subscribe(EditorSession<UDnd5eEditorRewardDatasetSubsystem>());
	RefreshCatalog();
}

SDnd5eSpellBrowser::~SDnd5eSpellBrowser()
{
	if (auto* Subsystem = DatasetSubsystem.Get()) { Subsystem->OnCatalogChanged().Remove(CatalogChangedHandle); }
	for (const auto& Remove : RemoveCatalogSubscriptions) { Remove(); }
	Dnd5eBrowserReferenceWidgets::CloseWindow(ReferencePreviewWindow);
}

void SDnd5eSpellBrowser::RefreshCatalog()
{
	ListView->ClearSelection();
	ClearDetails();
	const auto* Subsystem = DatasetSubsystem.Get();
	Model.Rebuild(Subsystem ? Subsystem->GetCatalog() : nullptr);
	ListView->RequestListRefresh();
}

void SDnd5eSpellBrowser::HandleSearchChanged(const FText& Text)
{
	ListView->ClearSelection();
	ClearDetails();
	Model.SetSearchText(Text.ToString());
	ListView->RequestListRefresh();
}

TSharedRef<ITableRow> SDnd5eSpellBrowser::GenerateRow(FDnd5eSpellBrowserRowPtr Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	const FText Source = Item->SourceId.IsEmpty() ? LOCTEXT("NoSource", "Source unspecified") : FText::FromString(Item->SourceId);
	const FText Label = FText::Format(LOCTEXT("Row", "{0} | Level {1} | {2}"), FText::FromString(Item->Name), FText::AsNumber(Item->Level), Source);
	return SNew(STableRow<FDnd5eSpellBrowserRowPtr>, OwnerTable).Padding(4)
	[
		SNew(STextBlock).Text(Label).ToolTipText(Label)
	];
}

void SDnd5eSpellBrowser::HandleSelectionChanged(FDnd5eSpellBrowserRowPtr Item, ESelectInfo::Type SelectInfo)
{
	ClearDetails();
	const auto* Subsystem = DatasetSubsystem.Get();
	auto* Catalog = Subsystem ? Subsystem->GetCatalog() : nullptr;
	if (!Item.IsValid() || !IsValid(Catalog)) { return; }
	FDnd5eSpell Spell;
	if (!Catalog->TryGetSpell(Item->Id, Spell)) { return; }
	SelectedData.Reset(NewObject<UDnd5eSpellBrowserSelection>());
	SelectedData->Spell = MoveTemp(Spell);
	Overview = Dnd5eSpellBrowserDetails::Build(SelectedData->Spell);
	SelectedData->ReferenceReport = FDnd5eJsonSpellReferenceReporter::BuildReport(Catalog->GetMutableCatalog(), SelectedData->Spell);
	ReferenceSummary = MakeReferenceSummary(SelectedData->ReferenceReport);
	DetailsView->SetObject(SelectedData.Get());
	RebuildReferenceContent();
}

void SDnd5eSpellBrowser::ClearDetails()
{
	DetailsView->SetObject(nullptr);
	SelectedData.Reset();
	Overview = {};
	if (MechanicsBox) { MechanicsBox->ClearChildren(); }
	if (DescriptionBox) { DescriptionBox->ClearChildren(); }
	if (OverviewScroll.IsValid()) { OverviewScroll->ScrollToStart(); }
	ReferenceSummary = LOCTEXT("NoReferenceSelection", "Select a spell to inspect its reference report.");
}

void SDnd5eSpellBrowser::RebuildReferenceContent()
{
	if (!SelectedData.IsValid()) { return; }
	MechanicsBox->ClearChildren();
	DescriptionBox->ClearChildren();

	using namespace Dnd5eBrowserReferenceWidgets;
	const auto& Spell = SelectedData->Spell;
	const auto Catalogs = GetReferenceCatalogs(DatasetSubsystem.Get());
	const auto InlineIds = MakeShared<TArray<FDnd5eRecordId>>();
	const auto ResolveReference = [&](const FDnd5eReferenceContent& Reference)
	{
		return Dnd5eBrowserReferences::Resolve(Catalogs, Spell.Header.RecordId.DatasetNamespace, Reference);
	};
	const Dnd5eBrowserText::FReferenceLink ResolveInline = [&](const FDnd5eReferenceContent& Reference) -> TOptional<int32>
	{
		const auto Id = ResolveReference(Reference);
		return Id.IsSet() ? TOptional<int32>(InlineIds->AddUnique(Id.GetValue())) : TOptional<int32>{};
	};
	const auto Open = FOpenPreview::CreateSP(this, &SDnd5eSpellBrowser::OpenReferencePreview);
	const auto Decorators = MakeDecorators(InlineIds, Open, FMakeTooltip::CreateSP(this, &SDnd5eSpellBrowser::MakeReferenceToolTip));
	const auto& Styles = Dnd5eBrowserStyles::GetContentTextStyles();
	const FText Mechanics = Dnd5eSpellBrowserDetails::FormatMechanics(Spell, &ResolveInline);
	if (!Mechanics.IsEmpty())
	{
		MechanicsBox->AddSlot().AutoHeight()
		[
			SNew(SRichTextBlock).Text(Mechanics).AutoWrapText(true).Decorators(Decorators).DecoratorStyleSet(&Styles)
			.TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>(TEXT("NormalText")))
		];
	}
	const Dnd5eBrowserContent::FLinks ContentLinks{ResolveInline, Decorators};
	if (Overview.DescriptionBlocks.IsEmpty()) { Dnd5eBrowserContent::Text(*DescriptionBox, Overview.Description); }
	else { Dnd5eBrowserContent::Content(*DescriptionBox, Overview.DescriptionBlocks, 0, &ContentLinks); }

	const auto AddRelated = [&](SWrapBox& Row, const FText& Label, const FDnd5eReferenceContent& Reference)
	{
		const auto Id = ResolveReference(Reference);
		if (Id.IsSet())
		{
			Row.AddSlot().Padding(0, 0, 8, 3)
			[
				SNew(SHyperlink).Tag(TEXT("Dnd5eSpellReference")).Text(Label)
				.Style(&Styles.GetWidgetStyle<FHyperlinkStyle>(TEXT("Hyperlink"))).ToolTip(MakeReferenceToolTip(Id.GetValue()))
				.OnNavigate_Lambda([Open, Target = Id.GetValue()]() { Open.ExecuteIfBound(Target); })
			];
		}
		else
		{
			Row.AddSlot().Padding(0, 0, 8, 3)[SNew(STextBlock).Text(Label)];
		}
	};

	auto Availability = SNew(SWrapBox).UseAllottedSize(true);
	TSet<FString> Providers;
	for (const auto& Entry : Spell.Availability)
	{
		const auto& Provider = Entry.Provider;
		if (Provider.Name.IsEmpty()) { continue; }
		const FString Parts[] = { Provider.Category.ToString(), Provider.Name, Provider.SourceId,
			Provider.ClassName, Provider.ClassSourceId, Provider.BaseName, Provider.BaseSourceId };
		const FString Key = FString::Join(Parts, TEXT("|")).ToLower();
		if (Providers.Contains(Key)) { continue; }
		Providers.Add(Key);
		const FString Label = FName::NameToDisplayString(Provider.Name, false);
		AddRelated(*Availability, FText::FromString(Label), MakeAvailabilityReference(Provider));
	}
	if (!Providers.IsEmpty())
	{
		Dnd5eBrowserContent::Text(*DescriptionBox, LOCTEXT("AvailableTo", "Available to"));
		DescriptionBox->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[Availability];
	}

	auto Reprints = SNew(SWrapBox).UseAllottedSize(true);
	for (const auto& Relationship : Spell.Relationships)
	{
		if (Relationship.Kind != Dnd5e::Record::Relationship::ReprintedAs) { continue; }
		FDnd5eReferenceContent Reference;
		Reference.TargetRecordId = Relationship.TargetRecordId;
		Reference.bHasTargetRecordId = Relationship.bHasTargetRecord;
		auto& Selector = Reference.TargetSelector;
		Selector.Category = Dnd5e::Category::Spell;
		Reference.bHasTargetSelector = Relationship.SourceReference.Split(TEXT("|"), &Selector.Name, &Selector.SourceId)
			&& !Selector.Name.IsEmpty() && !Selector.SourceId.IsEmpty() && !Selector.SourceId.Contains(TEXT("|"));
		Selector.bHasSource = Reference.bHasTargetSelector;
		const FString Label = Reference.bHasTargetSelector
			? FName::NameToDisplayString(Selector.Name, false) + TEXT(" (") + Selector.SourceId.ToUpper() + TEXT(")")
			: Relationship.SourceReference;
		if (!Label.IsEmpty()) { AddRelated(*Reprints, FText::FromString(Label), Reference); }
	}
	if (Reprints->GetChildren()->Num() > 0)
	{
		Dnd5eBrowserContent::Text(*DescriptionBox, LOCTEXT("ReprintedAs", "Reprinted as"));
		DescriptionBox->AddSlot().AutoHeight()[Reprints];
	}
}

TSharedRef<IToolTip> SDnd5eSpellBrowser::MakeReferenceToolTip(const FDnd5eRecordId& Id)
{
	using namespace Dnd5eBrowserReferenceWidgets;
	return MakeTooltip(FReadPreview::CreateSPLambda(this, [this, Id](Dnd5eBrowserReferences::FPreview& Preview)
	{
		return Dnd5eBrowserReferences::ReadPreview(GetReferenceCatalogs(DatasetSubsystem.Get()), Id, Preview);
	}));
}

void SDnd5eSpellBrowser::OpenReferencePreview(const FDnd5eRecordId& Id)
{
	Dnd5eBrowserReferences::FPreview Preview;
	if (Dnd5eBrowserReferences::ReadPreview(GetReferenceCatalogs(DatasetSubsystem.Get()), Id, Preview))
	{
		Dnd5eBrowserReferenceWidgets::OpenWindow(SharedThis(this), Preview, ReferencePreviewWindow);
	}
}

FText SDnd5eSpellBrowser::GetDetailTitle() const
{
	return Overview.Title.IsEmpty() ? LOCTEXT("SelectSpell", "Select a spell.") : Overview.Title;
}

FText SDnd5eSpellBrowser::GetSummary() const
{
	if (!DatasetSubsystem.IsValid()) { return LOCTEXT("Unavailable", "The editor dataset service is unavailable."); }
	if (Model.GetTotalCount() == 0) { return LOCTEXT("Empty", "No spells loaded. Use Tools → Load Dnd5e Dataset to load your selection."); }
	return FText::Format(LOCTEXT("Count", "Showing {0} of {1} spell records."), FText::AsNumber(Model.GetRows().Num()), FText::AsNumber(Model.GetTotalCount()));
}

FText SDnd5eSpellBrowser::GetReferenceSummary() const
{
	return ReferenceSummary;
}

bool SDnd5eSpellBrowser::SelectSpellById(const FDnd5eRecordId& Id)
{
	const auto* Session = DatasetSubsystem.Get();
	const auto* Catalog = Session ? Session->GetCatalog() : nullptr;
	FDnd5eSpell Record;
	if (!Catalog || !Catalog->TryGetSpell(Id, Record)) { return false; }
	auto FindRow = [&]() { return Model.GetRows().FindByPredicate([&Id](const auto& Row) { return Row->Id == Id; }); };
	const auto* Found = FindRow();
	if (!Found)
	{
		SearchBox->SetText(FText::GetEmpty());
		Found = FindRow();
	}
	if (!Found) { return false; }
	const FDnd5eSpellBrowserRowPtr Row = *Found;
	ListView->SetSelection(Row);
	ListView->RequestScrollIntoView(Row);
	return true;
}

#undef LOCTEXT_NAMESPACE
