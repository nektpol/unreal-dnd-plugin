// Developed by Neko Creative Technologies

#if WITH_DEV_AUTOMATION_TESTS

#include "Browser/Bestiary/SDnd5eBestiaryBrowser.h"
#include "Browser/Bestiary/Dnd5eBestiaryArtwork.h"
#include "Engine/Texture2D.h"
#include "Dnd5eTags.h"
#include "Editor.h"
#include <type_traits>
#include "Framework/Docking/TabManager.h"
#include "Input/Events.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Settings/Dnd5eEditorBestiaryDatasetSettings.h"
#include "Subsystems/Dnd5eEditorBestiaryDatasetSubsystem.h"
#include "ToolMenu.h"
#include "ToolMenus.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"

namespace
{
	SWidget* FindWidgetByType(SWidget& Widget, FName Type)
	{
		if (Widget.GetType() == Type) { return &Widget; }
		FChildren* Children = Widget.GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			if (SWidget* Found = FindWidgetByType(*Children->GetChildAt(Index), Type)) { return Found; }
		}
		return nullptr;
	}

	bool ContainsText(SWidget& Widget, const TCHAR* Expected)
	{
		if (Widget.GetType() == TEXT("STextBlock") &&
			static_cast<const STextBlock&>(Widget).GetText().ToString().Contains(Expected))
		{
			return true;
		}

		if (Widget.GetType() == TEXT("SRichTextBlock") &&
			static_cast<const SRichTextBlock&>(Widget).GetText().ToString().Contains(Expected))
		{
			return true;
		}

		FChildren* Children = Widget.GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			if (ContainsText(*Children->GetChildAt(Index), Expected)) { return true; }
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryBrowserWidgetTest, "Dnd5e.Bestiary.Editor.BrowserSelectionAndRefresh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryBrowserWidgetTest::RunTest(const FString& Parameters)
{
	const FName BrowserId(TEXT("Dnd5eBestiaryBrowser"));
	TestTrue(TEXT("Bestiary tab spawner is registered"), FGlobalTabmanager::Get()->HasTabSpawner(BrowserId));
	auto* Menu = UToolMenus::Get()->FindMenu(TEXT("LevelEditor.MainMenu.Tools.Dnd5e.Encounters"));
	auto* Section = Menu ? Menu->FindSection(TEXT("Datasets")) : nullptr;
	TestTrue(TEXT("Bestiary is in the Creatures and Encounters menu"), Section && Section->FindEntry(BrowserId));

	auto* Session = GEditor ? GEditor->GetEditorSubsystem<UDnd5eEditorBestiaryDatasetSubsystem>() : nullptr;
	if (!TestNotNull(TEXT("The editor Bestiary session exists"), Session)) { return false; }
	auto* CatalogProperty = FindFProperty<FObjectPropertyBase>(Session->GetClass(), TEXT("Catalog"));
	if (!TestNotNull(TEXT("The transient catalog property exists"), CatalogProperty)) { return false; }

	const TStrongObjectPtr<UDnd5eCreatureCatalogObject> Original(Session->GetCatalog());
	const TStrongObjectPtr<UDnd5eCreatureCatalogObject> Fixture(NewObject<UDnd5eCreatureCatalogObject>());
	ON_SCOPE_EXIT
	{
		CatalogProperty->SetObjectPropertyValue_InContainer(Session, Original.Get());
		Session->OnCatalogChanged().Broadcast();
	};
	CatalogProperty->SetObjectPropertyValue_InContainer(Session, Fixture.Get());

	FDnd5eCreature First;
	First.Header.DisplayName = TEXT("Invented Scout");
	First.Header.RecordId.DatasetNamespace = TEXT("browser-test");
	First.Header.RecordId.Category = Dnd5e::Category::Creature;
	First.Header.RecordId.SourceKey = TEXT("scout-first");
	First.Header.Provenance.AddDefaulted_GetRef().SourceId = TEXT("SYN-FIRST");
	First.HitPoints.bHasAverage = true;
	First.HitPoints.Average = 7;

	FDnd5eCreature Second = First;
	Second.Header.RecordId.SourceKey = TEXT("scout-second");
	Second.Header.Provenance[0].SourceId = TEXT("SYN-SECOND");
	Second.HitPoints.Average = 15;
	First.ChallengeRating.Base = TEXT("1/4");
	First.ProficiencyNote = TEXT("Varies by selected form");
	FString ArtworkRoot;
	const bool bVerifyArtwork = FParse::Value(FCommandLine::Get(), TEXT("Dnd5eBestiaryArtworkRoot="), ArtworkRoot);
	auto* Settings = GetMutableDefault<UDnd5eEditorBestiaryDatasetSettings>();
	const FString PreviousArtworkRoot = Settings->ArtworkRoot.Path;
	ON_SCOPE_EXIT { Settings->ArtworkRoot.Path = PreviousArtworkRoot; };
	if (bVerifyArtwork)
	{
		Settings->ArtworkRoot.Path = ArtworkRoot;
		First.Token.Kind = EDnd5eMediaReferenceKind::DatasetRelative;
		First.Token.RelativePath = TEXT("bestiary/tokens/MM/Goblin.webp");

		FDnd5eImageContent Illustration;
		Illustration.Resource.Kind = EDnd5eMediaReferenceKind::DatasetRelative;
		Illustration.Resource.RelativePath = TEXT("bestiary/MM/Goblin.webp");
		Illustration.Presentation.AddTag(Dnd5e::Content::Presentation::ExpectsLightBackground);
		Illustration.AltText = TEXT("An invented artwork label");
		FDnd5eTextContent Caption;
		Caption.Text = TEXT("Invented illustration");
		FDnd5eInlineContent Title;
		Title.Kind = Dnd5e::Content::Inline::Text;
		Title.Payload = FInstancedStruct::Make<FDnd5eTextContent>(Caption);
		Illustration.Title.Add(Title);
		Caption.Text = TEXT("Invented artist");
		Title.Payload = FInstancedStruct::Make<FDnd5eTextContent>(Caption);
		Illustration.Credit.Add(Title);
		auto& Block = Second.SupplementaryContent.Images.AddDefaulted_GetRef();
		Block.Kind = Dnd5e::Content::Block::Image;
		Block.Payload = FInstancedStruct::Make<FDnd5eImageContent>(Illustration);
	}

	FDnd5eRecordRelationship Reprint;
	Reprint.Kind = Dnd5e::Record::Relationship::ReprintedAs;
	Reprint.bHasTargetRecord = true;
	Reprint.TargetRecordId = Second.Header.RecordId;
	Reprint.SourceReference = TEXT("Invented Scout|SYN-SECOND");
	First.Relationships.Add(Reprint);

	Reprint.TargetRecordId.SourceKey = TEXT("scout-unavailable");
	Reprint.SourceReference = TEXT("Invented Scout|SYN-MISSING");
	First.Relationships.Add(Reprint);

	Reprint.bHasTargetRecord = false;
	Reprint.TargetRecordId = {};
	Reprint.SourceReference = TEXT("Invented Scout");
	First.Relationships.Add(Reprint);
	First.AbilityScores.bHasScores = true;
	First.AbilityScores.Strength = 7;
	First.Actions.AddDefaulted_GetRef().Name = TEXT("Invented Lunge");
	FDnd5eTextContent LoreText;
	LoreText.Text = TEXT("The first scout watches the ridge.");
	FDnd5eParagraphContent LoreParagraph;
	auto& Inline = LoreParagraph.Inlines.AddDefaulted_GetRef();
	Inline.Kind = Dnd5e::Content::Inline::Text;
	Inline.Payload = FInstancedStruct::Make<FDnd5eTextContent>(LoreText);

	FDnd5eFormattedContent EmphasizedLore;
	EmphasizedLore.Formatting.AddTag(Dnd5e::Content::Formatting::Italic);
	EmphasizedLore.Inlines.Add(Inline);
	Inline.Kind = Dnd5e::Content::Inline::Formatted;
	Inline.Payload = FInstancedStruct::Make<FDnd5eFormattedContent>(EmphasizedLore);
	auto& Lore = First.SupplementaryContent.Entries.AddDefaulted_GetRef();
	Lore.Kind = Dnd5e::Content::Block::Paragraph;
	Lore.Payload = FInstancedStruct::Make<FDnd5eParagraphContent>(LoreParagraph);

	const auto MakeText = [](const TCHAR* Value)
	{
		FDnd5eTextContent Text;
		Text.Text = Value;
		FDnd5eInlineContent Result;
		Result.Kind = Dnd5e::Content::Inline::Text;
		Result.Payload = FInstancedStruct::Make<FDnd5eTextContent>(Text);
		return Result;
	};
	const auto MakeBlock = [](FGameplayTag Kind, const auto& Payload)
	{
		FDnd5eContentBlock Result;
		Result.Kind = Kind;
		using FPayload = std::decay_t<decltype(Payload)>;
		Result.Payload = FInstancedStruct::Make<FPayload>(Payload);
		return Result;
	};
	const auto MakeParagraph = [&MakeBlock](const FDnd5eInlineContent& Value)
	{
		FDnd5eParagraphContent Paragraph;
		Paragraph.Inlines.Add(Value);
		return MakeBlock(Dnd5e::Content::Block::Paragraph, Paragraph);
	};
	FDnd5eFormattedContent BoldQuote;
	BoldQuote.Formatting.AddTag(Dnd5e::Content::Formatting::Bold);
	BoldQuote.Inlines.Add(MakeText(TEXT("Watch the ridge.")));
	FDnd5eInlineContent BoldQuoteInline;
	BoldQuoteInline.Kind = Dnd5e::Content::Inline::Formatted;
	BoldQuoteInline.Payload = FInstancedStruct::Make<FDnd5eFormattedContent>(BoldQuote);
	FDnd5eQuoteContent Quote;
	Quote.Blocks.Add(MakeParagraph(BoldQuoteInline));
	Quote.Attribution.Add(MakeParagraph(MakeText(TEXT("Invented author"))));

	FDnd5eQuoteContent Unmarked;
	Unmarked.bShowQuotationMarks = false;
	Unmarked.bItalicize = false;
	Unmarked.Blocks.Add(MakeParagraph(MakeText(TEXT("Plain field note."))));

	FDnd5eInsetContent Inset;
	Inset.Blocks.Add(MakeBlock(Dnd5e::Content::Block::Quote, Quote));
	Inset.Blocks.Add(MakeBlock(Dnd5e::Content::Block::Quote, Unmarked));
	FDnd5eSectionContent LoreSection;
	LoreSection.Heading.Add(MakeText(TEXT("Field accounts")));
	LoreSection.Blocks.Add(MakeBlock(Dnd5e::Content::Block::Inset, Inset));
	First.SupplementaryContent.Entries.Add(MakeBlock(Dnd5e::Content::Block::Section, LoreSection));

	FDnd5eTableContent Table;
	Table.Caption.Add(MakeText(TEXT("Field observations")));
	Table.Columns.SetNum(2);
	Table.Columns[0].bHasWidthWeight = true;
	Table.Columns[0].WidthWeight = 2.0f;
	Table.Columns[1].bHasWidthWeight = true;
	Table.Columns[1].WidthWeight = 10.0f;
	FDnd5eTableCellContent& Header = Table.HeaderRows.AddDefaulted_GetRef().Cells.AddDefaulted_GetRef();
	Header.ColumnSpan = 2;
	Header.Blocks.Add(MakeParagraph(MakeText(TEXT("Roll and outcome"))));

	FDnd5eTableRowContent& FirstRow = Table.Rows.AddDefaulted_GetRef();
	FDnd5eTableCellContent& Roll = FirstRow.Cells.AddDefaulted_GetRef();
	Roll.bHasRollRange = true;
	Roll.RollRange.Minimum = 1;
	Roll.RollRange.Maximum = 3;
	Roll.RollRange.PadToDigits = 2;
	Roll.Alignment = EDnd5eContentAlignment::Right;
	FirstRow.Cells.AddDefaulted_GetRef().Blocks.Add(MakeParagraph(BoldQuoteInline));

	for (int32 Index = 1; Index < 65; ++Index)
	{
		auto& RowCell = Table.Rows.AddDefaulted_GetRef().Cells.AddDefaulted_GetRef();
		RowCell.Blocks.Add(MakeParagraph(MakeText(*FString::Printf(TEXT("Unique observation %02d."), Index))));
	}

	Table.Footnotes.Add(MakeParagraph(MakeText(TEXT("Table footnote."))));
	LoreSection.Blocks.Reset();
	LoreSection.Heading.Reset();
	LoreSection.Blocks.Add(MakeBlock(Dnd5e::Content::Block::Table, Table));
	First.SupplementaryContent.Entries.Add(MakeBlock(Dnd5e::Content::Block::Section, LoreSection));


	TArray<FDnd5eDiagnostic> Diagnostics;
	if (!TestTrue(TEXT("Install two same-name records with distinct sources"), Fixture->GetMutableCatalog().ReplaceCreatures({First, Second}, Diagnostics)))
	{
		return false;
	}

	const TSharedRef<SDnd5eBestiaryBrowser> Browser = SNew(SDnd5eBestiaryBrowser);
	if (!TestEqual(TEXT("Both same-name rows appear"), Browser->ListView->GetItems().Num(), 2)) { return false; }

	Browser->ListView->SetSelection(Browser->ListView->GetItems()[0]);
	TestTrue(TEXT("First row shows the matching source and HP"), Browser->CardSource.ToString() == TEXT("SYN-FIRST") &&
		ContainsText(*Browser, TEXT("<StatLabel>Hit Points</>  7")));
	SWidget* Grid = FindWidgetByType(*Browser, TEXT("SUniformGridPanel"));
	TestTrue(TEXT("Selected creature has six ability cells and a separate action section"),
		Grid && Grid->GetChildren()->Num() == 6 && ContainsText(*Grid, TEXT("7 (-2)")) &&
		ContainsText(*Browser, TEXT("Actions")) && ContainsText(*Browser, TEXT("<EntryName>Invented Lunge</>")));

	bool bAbilitiesInOneRow = Grid && Grid->GetChildren()->Num() == 6;
	if (bAbilitiesInOneRow)
	{
		const FChildren& Slots = *Grid->GetChildren();
		for (int32 Column = 0; Column < Slots.Num(); ++Column)
		{
			const auto& Slot = static_cast<const SUniformGridPanel::FSlot&>(Slots.GetSlotAt(Column));
			bAbilitiesInOneRow &= Slot.GetColumn() == Column && Slot.GetRow() == 0;
		}
	}
	TestTrue(TEXT("All six abilities use distinct columns on the first row"), bAbilitiesInOneRow);
	SWidget* AbilityScroller = FindWidgetByType(*Browser->StatBlockBody, TEXT("SScrollBox"));
	if (TestNotNull(TEXT("The ability row has its own scroller"), AbilityScroller))
	{
		auto& Scroll = static_cast<SScrollBox&>(*AbilityScroller);
		Scroll.SlatePrepass(1.0f);
		TestTrue(TEXT("The scroller is horizontal and keeps the six-cell width floor"),
			Scroll.GetOrientation() == Orient_Horizontal && Scroll.GetDesiredSize().X >= 288 &&
			FindWidgetByType(Scroll, TEXT("SUniformGridPanel")) == Grid);
	}
	SWidget* ChallengeRow = FindWidgetByType(*Browser->StatBlockBody, TEXT("SHorizontalBox"));
	TestTrue(TEXT("Challenge and a custom proficiency note share a row"),
		ChallengeRow && ContainsText(*ChallengeRow, TEXT("<StatLabel>Challenge</>  1/4")) &&
		ContainsText(*ChallengeRow, TEXT("<StatLabel>Proficiency Bonus</>  Varies by selected form")));

	TestEqual(TEXT("Stat Block opens first"), Browser->DetailsPages->GetActiveWidgetIndex(), 0);
	if (bVerifyArtwork)
	{
		TestTrue(TEXT("The token appears in the Stat Block header"),
			Browser->TokenBox->GetVisibility().IsVisible() && FindWidgetByType(*Browser->TokenBox, TEXT("SImage")));
		Browser->ShowDetailsPage(1);
		TestTrue(TEXT("Info collapses the token slot"), Browser->TokenBox->GetVisibility() == EVisibility::Collapsed);
		Browser->ShowDetailsPage(2);
		TestTrue(TEXT("A token-only record leaves the Images gallery empty"),
			Browser->TokenBox->GetVisibility() == EVisibility::Collapsed &&
			!FindWidgetByType(*Browser->ImageBody, TEXT("SImage")) && ContainsText(*Browser->ImageBody, TEXT("No local artwork")));
		Browser->ShowDetailsPage(0);
		TestTrue(TEXT("Returning to the Stat Block restores the token"),
			Browser->TokenBox->GetVisibility().IsVisible() && FindWidgetByType(*Browser->TokenBox, TEXT("SImage")));
	}

	Browser->ShowDetailsPage(1);
	TestTrue(TEXT("Info displays the selected creature's lore"), Browser->DetailsPages->GetActiveWidgetIndex() == 1 &&
		ContainsText(*Browser, TEXT("<ContentItalic>The first scout watches the ridge.</>")));
	FChildren* InfoChildren = Browser->InfoBody->GetChildren();
	if (TestEqual(TEXT("Paragraph, heading, nested quote cards, and table are in authored order"), InfoChildren->Num(), 5))
	{
		TestTrue(TEXT("Section heading is bold before its quotes"),
			ContainsText(*InfoChildren->GetChildAt(1), TEXT("<ContentBold>Field accounts</>")));
		SWidget& Card = *InfoChildren->GetChildAt(2);
		TestTrue(TEXT("Quote card combines default italics with authored bold and shows attribution"),
			Card.GetType() == TEXT("SBorder") &&
			ContainsText(Card, TEXT("\u201C<ContentBoldItalic>Watch the ridge.</>\u201D")) &&
			ContainsText(Card, TEXT("\u2014 Invented author")));
		SWidget& PlainCard = *InfoChildren->GetChildAt(3);
		TestTrue(TEXT("Quote flags can disable marks and default italics"),
			PlainCard.GetType() == TEXT("SBorder") && ContainsText(PlainCard, TEXT("Plain field note.")) &&
			!ContainsText(PlainCard, TEXT("\u201C")) && !ContainsText(PlainCard, TEXT("<ContentItalic>")));
	}

	SWidget* TableViewport = FindWidgetByType(*Browser->InfoBody, TEXT("SScrollBox"));
	SWidget* HorizontalViewport = nullptr;
	if (TableViewport)
	{
		auto* TableChildren = TableViewport->GetChildren();
		for (int32 Index = 0; Index < TableChildren->Num() && !HorizontalViewport; ++Index)
		{
			HorizontalViewport = FindWidgetByType(*TableChildren->GetChildAt(Index), TEXT("SScrollBox"));
		}
	}
	if (TestNotNull(TEXT("The table has a nested horizontal viewport"), HorizontalViewport))
	{
		auto& Scroll = static_cast<SScrollBox&>(*HorizontalViewport);
		const FGeometry NarrowViewport = FGeometry::MakeRoot(FVector2D(120, 200), FSlateLayoutTransform());
		Scroll.SlatePrepass(1.0f);
		Scroll.Tick(NarrowViewport, 0.0, 0.0f);
		TestTrue(TEXT("The table overflows a narrow horizontal viewport"),
			Scroll.GetOrientation() == Orient_Horizontal && Scroll.GetViewFraction() < 1.0f);
		const float Offset = Scroll.GetScrollOffset();
		const FPointerEvent Wheel(0, FVector2D::ZeroVector, FVector2D::ZeroVector, TSet<FKey>{},
			EKeys::Invalid, -1.0f, FModifierKeysState());
		TestFalse(TEXT("A wheel event is available to the vertical scroller"),
			Scroll.OnMouseWheel(NarrowViewport, Wheel).IsEventHandled());
		TestEqual(TEXT("The wheel does not move the table sideways"), Scroll.GetScrollOffset(), Offset);
	}

	SWidget* TableGrid = FindWidgetByType(*Browser->InfoBody, TEXT("SGridPanel"));
	TestTrue(TEXT("The Info table renders caption, headers, padded roll bounds, rich cells and footnotes"),
		TableGrid && ContainsText(*Browser->InfoBody, TEXT("<ContentBold>Field observations</>")) &&
		ContainsText(*TableGrid, TEXT("Roll and outcome")) && ContainsText(*TableGrid, TEXT("01\u201303")) &&
		ContainsText(*TableGrid, TEXT("<ContentBold>Watch the ridge.</>")) &&
		ContainsText(*Browser->InfoBody, TEXT("Table footnote.")));
	if (TableGrid)
	{
		TableGrid->SlatePrepass(1.0f);
		auto* Slots = TableGrid->GetChildren();
		float SizingWidths[2] = {};
		bool bFoundSpanningHeader = false;
		for (int32 Index = 0; Index < Slots->Num(); ++Index)
		{
			const auto& Slot = static_cast<const SGridPanel::FSlot&>(Slots->GetSlotAt(Index));
			if (Slot.GetRow() == 0 && Slot.GetColumn() < UE_ARRAY_COUNT(SizingWidths))
			{
				SizingWidths[Slot.GetColumn()] = Slots->GetChildAt(Index)->GetDesiredSize().X;
			}
			if (ContainsText(*Slots->GetChildAt(Index), TEXT("Roll and outcome")))
			{
				bFoundSpanningHeader = Slot.GetColumn() == 0 && Slot.GetColumnSpan() == 2;
			}
		}
		TestTrue(TEXT("The header spans two typed columns"), bFoundSpanningHeader);
		TestTrue(TEXT("Relative 2:10 weights reserve more width for the second column"),
			SizingWidths[0] > 0.0f && SizingWidths[1] > SizingWidths[0] * 2.0f);
		TestTrue(TEXT("The spanning header does not widen the authored columns"),
			FMath::IsNearlyEqual(TableGrid->GetDesiredSize().X, static_cast<double>(SizingWidths[0] + SizingWidths[1]), 0.1));
		TestTrue(TEXT("The table reports its row limit and omits the overflow row"),
			ContainsText(*TableGrid, TEXT("Unique observation 63.")) &&
			!ContainsText(*TableGrid, TEXT("Unique observation 64.")) &&
			ContainsText(*Browser->InfoBody, TEXT("Table preview shortened.")));
	}

	Browser->ListView->SetSelection(Browser->ListView->GetItems()[1]);
	TestTrue(TEXT("Selecting a creature without lore keeps Info open and clears the old lore"),
		Browser->DetailsPages->GetActiveWidgetIndex() == 1 &&
		ContainsText(*Browser, TEXT("No lore is available")) &&
		!ContainsText(*Browser, TEXT("The first scout watches the ridge.")) &&
		!ContainsText(*Browser, TEXT("Watch the ridge.")) &&
		!FindWidgetByType(*Browser->InfoBody, TEXT("SGridPanel")));
	if (bVerifyArtwork)
	{
		TestTrue(TEXT("Changing selection clears the previous token"), !FindWidgetByType(*Browser->TokenBox, TEXT("SImage")));
		Browser->ShowDetailsPage(2);
		TestTrue(TEXT("Supplementary artwork still appears in Images"),
			Browser->TokenBox->GetVisibility() == EVisibility::Collapsed && FindWidgetByType(*Browser->ImageBody, TEXT("SImage")));
		TestTrue(TEXT("Artwork title and credit are visible"), ContainsText(*Browser->ImageBody, TEXT("Invented illustration")) &&
			ContainsText(*Browser->ImageBody, TEXT("Invented artist")));
		const auto CheckBackground = [this, &Browser](const FLinearColor& Expected)
		{
			auto* Border = static_cast<SBorder*>(FindWidgetByType(*Browser->ImageBody, TEXT("SBorder")));
			TestTrue(TEXT("The artwork background follows its hints"), Border && Border->GetBorderBackgroundColor().GetSpecifiedColor().Equals(Expected));
		};
		CheckBackground(FLinearColor(FColor(240, 240, 240)));
		auto& Image = Browser->SelectedImages[0].Payload.GetMutable<FDnd5eImageContent>();
		Image.Presentation.Reset();
		Image.Presentation.AddTag(Dnd5e::Content::Presentation::ExpectsDarkBackground);
		Browser->RebuildImages();
		CheckBackground(FLinearColor(FColor(24, 24, 24)));
		Image.Presentation.AddTag(Dnd5e::Content::Presentation::ExpectsLightBackground);
		Browser->RebuildImages();
		CheckBackground(FLinearColor::Transparent);
		Image.Presentation.Reset();
		Browser->RebuildImages();
		CheckBackground(FLinearColor::Transparent);
	}
	Browser->ShowDetailsPage(0);
	TestTrue(TEXT("Second row retrieves its own record by exact ID"), Browser->CardSource.ToString() == TEXT("SYN-SECOND") &&
		ContainsText(*Browser, TEXT("<StatLabel>Hit Points</>  15")));
	TestTrue(TEXT("Changing selection removes the former ability grid and action section"),
		!FindWidgetByType(*Browser, TEXT("SUniformGridPanel")) && !ContainsText(*Browser, TEXT("Invented Lunge")));

	Browser->SearchBox->SetText(FText::FromString(TEXT("  SCOUT   invented  SOURCE:syn-second  ")));
	TestTrue(TEXT("Mixed search matches all bare terms and the exact case-insensitive source"),
		Browser->VisibleRows.Num() == 1 && Browser->VisibleRows[0]->Id == Second.Header.RecordId);

	Browser->SearchBox->SetText(FText::FromString(TEXT("scout source:syn")));
	TestTrue(TEXT("An exact source term does not match a source ID prefix"), Browser->VisibleRows.IsEmpty());
	Browser->SearchBox->SetText(FText::FromString(TEXT("scout source:")));
	TestTrue(TEXT("An empty source term does not match a source"), Browser->VisibleRows.IsEmpty());
	Browser->SearchBox->SetText(FText::FromString(TEXT("source:syn-first source:syn-second")));
	TestTrue(TEXT("Conflicting source terms do not match any row"), Browser->VisibleRows.IsEmpty());

	Browser->SearchBox->SetText(FText::FromString(TEXT("invented source:syn-first")));
	if (!TestEqual(TEXT("The search hides the reprint target"), Browser->VisibleRows.Num(), 1)) { return false; }
	Browser->ListView->SetSelection(Browser->VisibleRows[0]);
	TestTrue(TEXT("Missing and unresolved references remain readable"),
		ContainsText(*Browser, TEXT("Invented Scout|SYN-MISSING (not loaded)")) &&
		ContainsText(*Browser, TEXT("Invented Scout (unresolved reference)")));

	TArray<TSharedRef<SWidget>> Links;
	FChildren* CardChildren = Browser->StatBlockBody->GetChildren();
	for (int32 Index = 0; Index < CardChildren->Num(); ++Index)
	{
		const TSharedRef<SWidget> Child = CardChildren->GetChildAt(Index);
		if (Child->GetType() == TEXT("SHyperlink")) { Links.Add(Child); }
	}
	if (!TestEqual(TEXT("Only the loaded reprint is a link"), Links.Num(), 1)) { return false; }
	static_cast<SHyperlink&>(*Links[0]).SimulateClick();
	const auto Selected = Browser->ListView->GetSelectedItems();
	TestTrue(TEXT("Activating the link clears the search and selects the exact publication"),
		Browser->SearchBox->GetText().IsEmpty() && Browser->Filter.IsEmpty() && Selected.Num() == 1 &&
		Selected[0]->Id == Second.Header.RecordId && Browser->CardSource.ToString() == TEXT("SYN-SECOND"));
	TestTrue(TEXT("The target card drops the origin's link and unavailable reference"),
		!FindWidgetByType(*Browser->StatBlockBody, TEXT("SHyperlink")) &&
		!ContainsText(*Browser, TEXT("SYN-MISSING")));

	Browser->SearchBox->SetText(FText::FromString(TEXT("  syn-first  ")));
	TestTrue(TEXT("Source search trims and ignores case, and clears the old selection"),
		Browser->VisibleRows.Num() == 1 && Browser->VisibleRows[0]->Id == First.Header.RecordId &&
		Browser->ListView->GetSelectedItems().IsEmpty() && Browser->CardTitle.IsEmpty());

	if (!TestTrue(TEXT("Replace the active catalog with the other source"), Fixture->GetMutableCatalog().ReplaceCreatures({Second}, Diagnostics)))
	{
		return false;
	}
	Session->OnCatalogChanged().Broadcast();
	TestTrue(TEXT("A publication refreshes the rows while preserving the filter"),
		Browser->AllRows.Num() == 1 && Browser->VisibleRows.IsEmpty() && Browser->Filter == TEXT("syn-first"));

	Browser->SearchBox->SetText(FText::GetEmpty());
	if (!TestTrue(TEXT("Clearing the filter exposes the replacement row"),
		Browser->VisibleRows.Num() == 1 && Browser->VisibleRows[0]->Id == Second.Header.RecordId))
	{
		return false;
	}

	const auto OriginalRow = Browser->VisibleRows[0];
	Browser->ListView->SetSelection(OriginalRow);
	Browser->ShowDetailsPage(1);
	auto* InfoChildrenBeforeFilter = Browser->InfoBody->GetChildren();
	if (!TestEqual(TEXT("The selected creature has one empty-state widget in Info"), InfoChildrenBeforeFilter->Num(), 1)) { return false; }
	const auto InfoWidgetBeforeFilter = InfoChildrenBeforeFilter->GetChildAt(0);

	Browser->SearchBox->SetText(FText::FromString(TEXT("invented source:syn-second")));
	const auto SelectedAfterFilter = Browser->ListView->GetSelectedItems();
	TestTrue(TEXT("A matching search retains the same row and Info widget"),
		SelectedAfterFilter.Num() == 1 && SelectedAfterFilter[0] == OriginalRow &&
		Browser->DetailsPages->GetActiveWidgetIndex() == 1 &&
		Browser->InfoBody->GetChildren()->Num() == 1 &&
		Browser->InfoBody->GetChildren()->GetChildAt(0) == InfoWidgetBeforeFilter);

	FDnd5eCreature Updated = Second;
	Updated.HitPoints.Average = 21;
	if (!TestTrue(TEXT("Publish updated content under the same record ID"), Fixture->GetMutableCatalog().ReplaceCreatures({Updated}, Diagnostics))) { return false; }
	Session->OnCatalogChanged().Broadcast();
	const auto SelectedAfterReload = Browser->ListView->GetSelectedItems();
	TestTrue(TEXT("Reload selects the new row by exact ID and refreshes its card"),
		SelectedAfterReload.Num() == 1 && SelectedAfterReload[0] != OriginalRow &&
		SelectedAfterReload[0]->Id == Second.Header.RecordId && Browser->DetailsPages->GetActiveWidgetIndex() == 1 &&
		ContainsText(*Browser->StatBlockIntro, TEXT("<StatLabel>Hit Points</>  21")));

	Browser->SearchBox->SetText(FText::FromString(TEXT("invented")));
	if (!TestTrue(TEXT("Publish a same-name creature from another source"), Fixture->GetMutableCatalog().ReplaceCreatures({First}, Diagnostics))) { return false; }
	Session->OnCatalogChanged().Broadcast();
	TestTrue(TEXT("Reload clears selection when the exact ID is gone, even when a same-name row matches"),
		Browser->VisibleRows.Num() == 1 && Browser->VisibleRows[0]->Id == First.Header.RecordId &&
		Browser->ListView->GetSelectedItems().IsEmpty() && Browser->CardTitle.IsEmpty());

	const auto CheckEmptyState = [this, &Browser](const TCHAR* Summary, const TCHAR* Prompt)
	{
		TestEqual(TEXT("The result summary explains the empty state"), Browser->GetSummary().ToString(), FString(Summary));
		TestTrue(TEXT("The existing Info tab stays active and all three tabs use the same prompt"),
			Browser->DetailsPages->GetActiveWidgetIndex() == 1 &&
			ContainsText(*Browser->StatBlockBody, Prompt) && ContainsText(*Browser->InfoBody, Prompt) &&
			ContainsText(*Browser->ImageBody, Prompt));
	};

	CheckEmptyState(TEXT("Showing 1 of 1 creature"), TEXT("Select a creature to view its details."));
	Browser->SearchBox->SetText(FText::FromString(TEXT("source:missing")));
	CheckEmptyState(TEXT("No matches among 1 creature"), TEXT("No creatures match this search."));

	if (!TestTrue(TEXT("Publish a valid empty catalog"), Fixture->GetMutableCatalog().ReplaceCreatures({}, Diagnostics))) { return false; }
	Session->OnCatalogChanged().Broadcast();
	CheckEmptyState(TEXT("The loaded dataset contains no creatures"), TEXT("This Bestiary dataset contains no creatures."));

	CatalogProperty->SetObjectPropertyValue_InContainer(Session, nullptr);
	Session->OnCatalogChanged().Broadcast();
	CheckEmptyState(TEXT("No Bestiary dataset loaded"), TEXT("Load a Bestiary dataset from the Tools menu."));

	if (!TestTrue(TEXT("Restore a populated fixture"), Fixture->GetMutableCatalog().ReplaceCreatures({First}, Diagnostics))) { return false; }
	CatalogProperty->SetObjectPropertyValue_InContainer(Session, Fixture.Get());
	Session->OnCatalogChanged().Broadcast();
	CheckEmptyState(TEXT("No matches among 1 creature"), TEXT("No creatures match this search."));
	Browser->SearchBox->SetText(FText::GetEmpty());
	if (!TestEqual(TEXT("Clearing the search restores the fixture row"), Browser->VisibleRows.Num(), 1)) { return false; }
	Browser->HandleSearchCommitted(FText::GetEmpty(), ETextCommit::OnEnter);
	TestTrue(TEXT("Enter on an empty filter leaves selection empty"), Browser->ListView->GetSelectedItems().IsEmpty());
	const FText ExactSearch = FText::FromString(TEXT("invented source:syn-first"));
	Browser->SearchBox->SetText(ExactSearch);
	Browser->HandleSearchCommitted(ExactSearch, ETextCommit::OnUserMovedFocus);
	TestTrue(TEXT("Focus loss does not select the single result"), Browser->ListView->GetSelectedItems().IsEmpty());
	Browser->HandleSearchCommitted(ExactSearch, ETextCommit::OnEnter);
	const auto EnterSelection = Browser->ListView->GetSelectedItems();
	TestTrue(TEXT("Enter selects the exact result on the current tab"),
		EnterSelection.Num() == 1 && EnterSelection[0]->Id == First.Header.RecordId &&
		Browser->DetailsPages->GetActiveWidgetIndex() == 1);
	TestTrue(TEXT("Selecting a creature replaces the empty-state prompt with its lore"),
		Browser->CardTitle.ToString() == First.Header.DisplayName &&
		ContainsText(*Browser->InfoBody, TEXT("The first scout watches the ridge.")) &&
		!ContainsText(*Browser->InfoBody, TEXT("Select a creature to view its details.")));
	const auto InfoWidget = Browser->InfoBody->GetChildren()->GetChildAt(0);
	Browser->HandleSearchCommitted(ExactSearch, ETextCommit::OnEnter);
	TestTrue(TEXT("Repeating Enter keeps the current Info widget"),
		Browser->InfoBody->GetChildren()->GetChildAt(0) == InfoWidget);

	if (!TestTrue(TEXT("Publish both same-name records"), Fixture->GetMutableCatalog().ReplaceCreatures({First, Second}, Diagnostics))) { return false; }
	Session->OnCatalogChanged().Broadcast();
	const FText AmbiguousSearch = FText::FromString(TEXT("invented"));
	Browser->SearchBox->SetText(AmbiguousSearch);
	Browser->ListView->ClearSelection();
	Browser->HandleSearchCommitted(AmbiguousSearch, ETextCommit::OnEnter);
	TestTrue(TEXT("Enter does not choose between multiple matches"),
		Browser->VisibleRows.Num() == 2 && Browser->ListView->GetSelectedItems().IsEmpty());

	const FText NoMatches = FText::FromString(TEXT("source:missing"));
	Browser->SearchBox->SetText(NoMatches);
	Browser->HandleSearchCommitted(NoMatches, ETextCommit::OnEnter);
	TestTrue(TEXT("Enter with no matches leaves the empty result visible"),
		Browser->ListView->GetSelectedItems().IsEmpty() && ContainsText(*Browser->InfoBody, TEXT("No creatures match this search.")));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiarySrdPreviewTest, "Dnd5e.Bestiary.Local.SrdPreview",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiarySrdPreviewTest::RunTest(const FString& Parameters)
{
	FString Root;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eSrdBestiaryRoot="), Root))
	{
		AddInfo(TEXT("Supply -Dnd5eSrdBestiaryRoot to verify the local SRD preview exports."));
		return true;
	}

	FDnd5eJsonCreatureCatalogLoadRequest Selected;
	Selected.DatasetRoot = FPaths::Combine(Root, TEXT("srd51"));
	Selected.DatasetNamespace = TEXT("srd51-local");
	Selected.bIncludeVersions = false;
	if (FPaths::FileExists(FPaths::Combine(Selected.DatasetRoot, TEXT("preview-lore.json"))))
	{
		Selected.LoreFile = TEXT("preview-lore.json");
	}
	const TStrongObjectPtr<UDnd5eEditorBestiaryDatasetSubsystem> Session(NewObject<UDnd5eEditorBestiaryDatasetSubsystem>());

	const auto Verify = [this, &Session](const FDnd5eJsonCreatureCatalogLoadRequest& Request, int32 ExpectedCount,
		const TCHAR* Name, const TCHAR* Source)
	{
		const auto& Result = Session->LoadSelection(Request);
		if (!TestTrue(FString::Printf(TEXT("%s publishes all %d creatures"), *Request.DatasetNamespace, ExpectedCount),
			Result.Status == EDnd5eJsonReadStatus::Success && Session->GetCreatureCount() == ExpectedCount))
		{
			for (const auto& Diagnostic : Result.Diagnostics)
			{
				if (Diagnostic.Severity == EDnd5eDiagnosticSeverity::Error)
				{
					AddError(Diagnostic.RelativeFilePath + TEXT(" ") + Diagnostic.JsonPointer + TEXT(" ") + Diagnostic.Message);
				}
			}
			return;
		}

		FDnd5eCreatureQuery Query;
		Query.Name = Name;
		Query.SourceId = Source;
		const auto* Catalog = Session->GetCatalog();
		const auto Ids = Catalog->QueryCreatureIds(Query);
		FDnd5eCreature Creature;
		TestTrue(FString::Printf(TEXT("%s can be retrieved with its stat block"), Name), Ids.Num() == 1 &&
			Catalog->TryGetCreature(Ids[0], Creature) && Creature.AbilityScores.bHasScores && !Creature.Actions.IsEmpty());
	};

	Verify(Selected, 323, TEXT("Goblin"), TEXT("MM"));
	if (Selected.LoreFile == TEXT("preview-lore.json") && Session->GetCatalog())
	{
		FDnd5eCreatureQuery Query;
		Query.Name = TEXT("Goblin");
		Query.SourceId = TEXT("MM");
		const auto Ids = Session->GetCatalog()->QueryCreatureIds(Query);
		FDnd5eCreature Goblin;
		TestTrue(TEXT("Goblin has the local preview lore"), Ids.Num() == 1 &&
			Session->GetCatalog()->TryGetCreature(Ids[0], Goblin) && !Goblin.SupplementaryContent.Entries.IsEmpty());
	}
	FDnd5eJsonCreatureCatalogLoadRequest Revised;
	Revised.DatasetRoot = FPaths::Combine(Root, TEXT("srd52"));
	Revised.DatasetNamespace = TEXT("srd52-local");
	Revised.bIncludeVersions = false;
	Verify(Revised, 336, TEXT("Goblin Warrior"), TEXT("XMM"));
	return !HasAnyErrors();
}


#if PLATFORM_WINDOWS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eBestiaryLocalWebPTest, "Dnd5e.Bestiary.Local.WebP",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eBestiaryLocalWebPTest::RunTest(const FString& Parameters)
{
	FString Root;
	if (!FParse::Value(FCommandLine::Get(), TEXT("Dnd5eBestiaryArtworkRoot="), Root))
	{
		AddInfo(TEXT("Supply -Dnd5eBestiaryArtworkRoot to verify the local WebP image pack."));
		return true;
	}

	for (const TCHAR* RelativePath : {TEXT("bestiary/MM/Goblin.webp"), TEXT("bestiary/tokens/MM/Goblin.webp"),
		TEXT("bestiary/XMM/Allosaurus.webp")})
	{
		const FString Path = FPaths::Combine(Root, RelativePath);
		if (!TestTrue(FString::Printf(TEXT("Original WebP exists with no PNG fallback: %s"), RelativePath),
			FPaths::FileExists(Path) && !FPaths::FileExists(FPaths::ChangeExtension(Path, TEXT("png")))))
		{
			continue;
		}
		const TStrongObjectPtr<UTexture2D> Texture(Dnd5eBestiaryArtwork::LoadTexture(Path));
		TestTrue(FString::Printf(TEXT("Original WebP decodes to a BGRA texture: %s"), RelativePath),
			Texture.IsValid() && Texture->GetSizeX() > 0 && Texture->GetSizeY() > 0 &&
			Texture->GetPixelFormat() == PF_B8G8R8A8);
	}
	return !HasAnyErrors();
}
#endif

#endif
