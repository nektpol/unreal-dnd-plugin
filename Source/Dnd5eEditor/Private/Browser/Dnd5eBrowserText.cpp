#include "Browser/Dnd5eBrowserText.h"
#include "Content/Dnd5eContentLibrary.h"
#include "Records/Dnd5eRecordHeader.h"
#include "Values/Dnd5eDistance.h"
#include "Values/Dnd5eMoney.h"
#include "Dnd5eTags.h"

#define LOCTEXT_NAMESPACE "Dnd5eBrowserText"

namespace Dnd5eBrowserText
{
	namespace
	{
		constexpr int32 MaxPreviewDepth = 24;
	}

	FString FormatNumber(const FDnd5eNumber& Number)
	{
		switch (Number.Kind)
		{
		case EDnd5eNumberKind::Integer: return FText::AsNumber(Number.Integer).ToString();
		case EDnd5eNumberKind::Decimal:
			return Number.SourceLiteral.IsEmpty() ? FText::AsNumber(Number.Decimal).ToString() : Number.SourceLiteral;
		case EDnd5eNumberKind::Literal: return Number.SourceLiteral;
		default: return {};
		}
	}

    FString FormatTableRoll(const FDnd5eTableRollRange& Range)
    {
        const auto FormatBound = [&Range](int32 Value)
        {
            const FString Raw = FString::FromInt(Value);
            const bool bNegative = Value < 0;
            const FString Digits = bNegative ? Raw.Mid(1) : Raw;
            const int32 Pad = FMath::Max(0, FMath::Clamp(Range.PadToDigits, 0, 8) - Digits.Len());
            return (bNegative ? FString(TEXT("-")) : FString()) + FString::ChrN(Pad, TCHAR('0')) + Digits;
        };
        if (Range.bMinimumUnbounded && Range.bMaximumUnbounded)
        {
            return LOCTEXT("AnyTableRoll", "Any").ToString();
        }

        const FString Minimum = FormatBound(Range.bHasDisplayMinimum ? Range.DisplayMinimum : Range.Minimum);
        const FString Maximum = FormatBound(Range.bHasDisplayMaximum ? Range.DisplayMaximum : Range.Maximum);
        if (Range.bMinimumUnbounded) { return FText::Format(LOCTEXT("TableRollAtMost", "Up to {0}"), FText::FromString(Maximum)).ToString(); }
        if (Range.bMaximumUnbounded) { return Minimum + TEXT("+"); }
        return Minimum == Maximum ? Minimum : Minimum + TEXT("\u2013") + Maximum;
    }

	FString FormatCurrency(EDnd5eCurrency Currency)
	{
		switch (Currency)
		{
		case EDnd5eCurrency::Copper: return TEXT("cp");
		case EDnd5eCurrency::Silver: return TEXT("sp");
		case EDnd5eCurrency::Electrum: return TEXT("ep");
		case EDnd5eCurrency::Gold: return TEXT("gp");
		case EDnd5eCurrency::Platinum: return TEXT("pp");
		default: return {};
		}
	}

	FString FormatDistance(const FDnd5eDistance& Distance)
	{
		const FString Amount = FormatNumber(Distance.Amount);
		if (Amount.IsEmpty()) { return {}; }
		switch (Distance.Unit)
		{
		case EDnd5eDistanceUnit::Inches: return Amount + TEXT(" in");
		case EDnd5eDistanceUnit::Feet: return Amount + TEXT(" ft");
		case EDnd5eDistanceUnit::Yards: return Amount + TEXT(" yd");
		case EDnd5eDistanceUnit::Miles: return Amount + TEXT(" mi");
		default: return Amount;
		}
	}

	FText FormatSource(const FDnd5eRecordHeader& Header)
	{
		if (Header.Provenance.IsEmpty()) { return FText::GetEmpty(); }
		const auto& Origin = Header.Provenance[0];
		const FText Source = FText::FromString(Origin.SourceId);
		FText Page;
		switch (Origin.Page.Kind)
		{
		case EDnd5ePageReferenceKind::Number: Page = FText::AsNumber(Origin.Page.Number); break;
		case EDnd5ePageReferenceKind::Text: Page = FText::FromString(Origin.Page.Text); break;
		default: break;
		}
		if (Page.IsEmpty()) { return Source; }
		if (Source.IsEmpty()) { return FText::Format(LOCTEXT("PageOnly", "p. {0}"), Page); }
		return FText::Format(LOCTEXT("SourcePage", "{0} p. {1}"), Source, Page);
	}

	void AppendPreview(FString& Out, const FString& Text)
	{
		const int32 Remaining = MaxPreviewChars - Out.Len();
		if (Remaining > 0) { Out += Text.Left(Remaining); }
	}

	FString EscapeRichText(FString Text)
	{
		Text.ReplaceInline(TEXT("&"), TEXT("&amp;"), ESearchCase::CaseSensitive);
		Text.ReplaceInline(TEXT("<"), TEXT("&lt;"), ESearchCase::CaseSensitive);
		Text.ReplaceInline(TEXT(">"), TEXT("&gt;"), ESearchCase::CaseSensitive);
		return Text;
	}

	namespace
	{
		struct FInlineEmphasis
		{
			bool bBold = false;
			bool bItalic = false;
			bool bSmallCaps = false;
			bool bRed = false;
			bool bAccent = false;

			const TCHAR* GetStyle(bool bReduced = false) const
			{
				if (bRed) { return TEXT("ContentRed"); }
				if (bAccent) { return TEXT("StatValue"); }
				if (bReduced)
				{
					if (bBold && bItalic) { return TEXT("ContentSmallCapsBoldItalic"); }
					if (bBold) { return TEXT("ContentSmallCapsBold"); }
					if (bItalic) { return TEXT("ContentSmallCapsItalic"); }
					return TEXT("ContentSmallCaps");
				}
				if (bBold && bItalic) { return TEXT("ContentBoldItalic"); }
				if (bBold) { return TEXT("ContentBold"); }
				if (bItalic) { return TEXT("ContentItalic"); }
				return nullptr;
			}
		};

		struct FPreviewWriter
		{
			FString& Plain;
			FString* Markup = nullptr;
			const FReferenceLink* LinkReference = nullptr;

			bool TryAppendLink(const FDnd5eReferenceContent& Reference)
			{
				if (!Markup || !LinkReference) { return false; }
				const FString Label = Reference.Display.IsEmpty() ? Reference.TargetSelector.Name : FormatInlines(Reference.Display);
				if (Label.IsEmpty() || Label.Contains(TEXT("\n")) || Label.Contains(TEXT("\r"))) { return false; }
				const TOptional<int32> Link = (*LinkReference)(Reference);
				if (!Link.IsSet()) { return false; }

				const FString Part = Label.Left(MaxPreviewChars - Plain.Len());
				Plain += Part;
				*Markup += FString::Printf(TEXT("<a id=\"dnd5e-reference\" target=\"%d\">%s</>"), Link.GetValue(), *EscapeRichText(Part));
				return true;
			}

			bool IsFull() const { return Plain.Len() >= MaxPreviewChars; }

			void Append(FInlineEmphasis Emphasis, const FString& Text)
			{
				const int32 Remaining = MaxPreviewChars - Plain.Len();
				if (Remaining <= 0 || Text.IsEmpty()) { return; }

				const FString Part = Text.Left(Remaining);
				Plain += Part;
				if (!Markup) { return; }

				if (Emphasis.bSmallCaps)
				{
					for (int32 Start = 0; Start < Part.Len();)
					{
						if (Part[Start] == TEXT('\r') || Part[Start] == TEXT('\n')) { Markup->AppendChar(Part[Start++]); continue; }
						const bool bReduced = FChar::IsLower(Part[Start]);
						int32 End = Start + 1;
						while (End < Part.Len() && Part[End] != TEXT('\r') && Part[End] != TEXT('\n') && FChar::IsLower(Part[End]) == bReduced) { ++End; }
						const TCHAR* Style = Emphasis.GetStyle(bReduced);
						const FString Run = EscapeRichText(Part.Mid(Start, End - Start).ToUpper());
						*Markup += Style ? FString(TEXT("<")) + Style + TEXT(">") + Run + TEXT("</>") : Run;
						Start = End;
					}
					return;
				}
				const TCHAR* Style = Emphasis.GetStyle();
				if (!Style)
				{
					*Markup += EscapeRichText(Part);
					return;
				}

				for (int32 Start = 0; Start < Part.Len();)
				{
					int32 End = Start;
					while (End < Part.Len() && Part[End] != TEXT('\r') && Part[End] != TEXT('\n')) { ++End; }
					if (End > Start)
					{
						*Markup += FString(TEXT("<")) + Style + TEXT(">") +
							EscapeRichText(Part.Mid(Start, End - Start)) + TEXT("</>");
					}
					if (End < Part.Len()) { Markup->AppendChar(Part[End++]); }
					Start = End;
				}
			}
		};

		void AppendPreviewInlines(const TArray<FDnd5eInlineContent>& Inlines, FPreviewWriter& Writer,
			int32 Depth, FInlineEmphasis Emphasis = {})
		{
			if (Depth >= MaxPreviewDepth)
			{
				Writer.Append(Emphasis, LOCTEXT("InlineDepth", "[Preview nesting limit reached]").ToString());
				return;
			}
			for (const auto& Inline : Inlines)
			{
				if (Writer.IsFull()) { return; }
				FDnd5eTextContent Text;
				FDnd5eFormattedContent Formatted;
                FDnd5eTooltipContent Tooltip; FDnd5ePageLinkContent PageLink;
				FDnd5eDocumentLinkContent DocumentLink;
				FDnd5eQuickReferenceContent QuickReference;
				FDnd5eQueryLinkContent QueryLink;
				FDnd5eReferenceContent Reference;
				FDnd5eAnnotationContent Annotation;
				FDnd5eNumberContent Number;
				FDnd5eExternalLinkContent Link;
				FDnd5eUnsupportedContent Unsupported;
				if (UDnd5eContentLibrary::TryGetInlineText(Inline, Text)) { Writer.Append(Emphasis, Text.Text); }
				else if (UDnd5eContentLibrary::TryGetFormatted(Inline, Formatted))
				{
					FInlineEmphasis Nested = Emphasis;
					Nested.bBold |= Formatted.Formatting.HasTagExact(Dnd5e::Content::Formatting::Bold);
					Nested.bItalic |= Formatted.Formatting.HasTagExact(Dnd5e::Content::Formatting::Italic);
					Nested.bSmallCaps |= Formatted.Formatting.HasTagExact(Dnd5e::Content::Formatting::SmallCaps);
					Nested.bBold |= Formatted.Formatting.HasTagExact(Dnd5e::Content::Formatting::DisplayFont);
					Nested.bRed |= Formatted.Formatting.HasTagExact(Dnd5e::Content::Formatting::Color) && Formatted.SourceReference.EndsWith(TEXT("|#ff0000}"));
					AppendPreviewInlines(Formatted.Inlines, Writer, Depth + 1, Nested);
				}
				else if (UDnd5eContentLibrary::TryGetTooltip(Inline,Tooltip)) { AppendPreviewInlines(Tooltip.Display,Writer,Depth+1,Emphasis); }
				else if (const auto* Anchor=Inline.Payload.GetPtr<FDnd5eAnchorLinkContent>(); Inline.Kind==Dnd5e::Content::Inline::AnchorLink&&Anchor)
				{ AppendPreviewInlines(Anchor->Display,Writer,Depth+1,Emphasis); }
				else if (UDnd5eContentLibrary::TryGetPageLink(Inline,PageLink)) { AppendPreviewInlines(PageLink.Display,Writer,Depth+1,Emphasis); }
				else if (UDnd5eContentLibrary::TryGetDocumentLink(Inline, DocumentLink))
				{
					AppendPreviewInlines(DocumentLink.Display, Writer, Depth + 1, Emphasis);
				}
				else if (UDnd5eContentLibrary::TryGetQuickReference(Inline, QuickReference))
				{
					AppendPreviewInlines(QuickReference.Display, Writer, Depth + 1, Emphasis);
				}
				else if (UDnd5eContentLibrary::TryGetQueryLink(Inline, QueryLink))
				{
					AppendPreviewInlines(QueryLink.Display, Writer, Depth + 1, Emphasis);
				}
				else if (UDnd5eContentLibrary::TryGetReference(Inline, Reference))
				{
					if (Writer.TryAppendLink(Reference)) { continue; }
					if (!Reference.Display.IsEmpty()) { AppendPreviewInlines(Reference.Display, Writer, Depth + 1, Emphasis); }
					else if (Reference.bHasTargetSelector) { Writer.Append(Emphasis, Reference.TargetSelector.Name); }
					else { Writer.Append(Emphasis, LOCTEXT("Reference", "[Reference]").ToString()); }
				}
				else if (UDnd5eContentLibrary::TryGetAnnotation(Inline, Annotation))
				{
					FInlineEmphasis AnnotationStyle = Emphasis;
					if (Writer.LinkReference && (Annotation.SourceAnnotation.StartsWith(TEXT("{@hit ")) ||
						Annotation.SourceAnnotation.StartsWith(TEXT("{@dice ")) || Annotation.SourceAnnotation.StartsWith(TEXT("{@damage "))))
					{
						AnnotationStyle.bAccent = true;
					}
					if (!Annotation.Display.IsEmpty()) { AppendPreviewInlines(Annotation.Display, Writer, Depth + 1, AnnotationStyle); }
					else
					{
						FDnd5eDiceExpression Dice;
						if (UDnd5eContentLibrary::TryGetAnnotationDiceExpression(Annotation, Dice)) { Writer.Append(AnnotationStyle, Dice.Expression); }
						else { Writer.Append(Emphasis, LOCTEXT("Annotation", "[Annotation]").ToString()); }
					}
				}
				else if (UDnd5eContentLibrary::TryGetNumber(Inline, Number))
				{
					if (!Number.Display.IsEmpty()) { AppendPreviewInlines(Number.Display, Writer, Depth + 1, Emphasis); }
					else { Writer.Append(Emphasis, FormatNumber(Number.Value)); }
				}
				else if (UDnd5eContentLibrary::TryGetExternalLink(Inline, Link))
				{
					if (!Link.Display.IsEmpty()) { AppendPreviewInlines(Link.Display, Writer, Depth + 1, Emphasis); }
					else { Writer.Append(Emphasis, Link.Url); }
				}
				else if (UDnd5eContentLibrary::TryGetUnsupportedInline(Inline, Unsupported))
				{
					if (!Unsupported.DisplayText.IsEmpty()) { Writer.Append(Emphasis, Unsupported.DisplayText); }
					else if (Unsupported.FragmentKind == EDnd5eSourceFragmentKind::Text && !Unsupported.SourceFragment.IsEmpty())
					{
						Writer.Append(Emphasis, Unsupported.SourceFragment);
					}
					else { Writer.Append(Emphasis, LOCTEXT("InlineFallback", "[Unsupported inline content]").ToString()); }
				}
				else { Writer.Append(Emphasis, LOCTEXT("InvalidInline", "[Unsupported inline content]").ToString()); }
			}
		}

		FString FormatListMarker(EDnd5eListMarkerStyle Style, int64 Number)
		{
			if (Style == EDnd5eListMarkerStyle::None) { return {}; }
			if (Style == EDnd5eListMarkerStyle::Decimal) { return FString::Printf(TEXT("%lld. "), Number); }
			if (Style == EDnd5eListMarkerStyle::LowerRoman || Style == EDnd5eListMarkerStyle::UpperRoman)
			{
				// Use decimal outside the conventional Roman range; never expand unbounded values.
				if (Number < 1 || Number > 3999) { return FString::Printf(TEXT("%lld. "), Number); }
				const int32 Values[] = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
				const TCHAR* Digits[] = {TEXT("M"), TEXT("CM"), TEXT("D"), TEXT("CD"), TEXT("C"), TEXT("XC"), TEXT("L"), TEXT("XL"), TEXT("X"), TEXT("IX"), TEXT("V"), TEXT("IV"), TEXT("I")};
				FString Roman;
				for (int32 Index = 0; Index < UE_ARRAY_COUNT(Values); ++Index)
				{
					while (Number >= Values[Index]) { Roman += Digits[Index]; Number -= Values[Index]; }
				}
				return (Style == EDnd5eListMarkerStyle::LowerRoman ? Roman.ToLower() : Roman) + TEXT(". ");
			}
			return TEXT("\u2022 ");
		}

		void AppendPreviewBlocks(TConstArrayView<FDnd5eContentBlock> Blocks, FPreviewWriter& Writer,
			int32 Depth, FInlineEmphasis Emphasis = {}, bool bTrailingNewline = true)
		{
			if (Depth >= MaxPreviewDepth)
			{
				Writer.Append({}, LOCTEXT("BlockDepth", "[More in typed details]").ToString());
				return;
			}
			for (const auto& Block : Blocks)
			{
				if (Writer.IsFull()) { return; }
				FDnd5eParagraphContent Paragraph;
				FDnd5eInlineObjectContent Object;
				FDnd5eChoiceContent Choice; FDnd5eReferenceContent BlockReference;
				FDnd5eSectionContent Section;
				FDnd5eListContent List;
				FDnd5eInsetContent Inset;
				FDnd5eQuoteContent Quote;
				FDnd5eTableContent Table;
				FDnd5eUnsupportedContent Unsupported;
				if (Block.Metadata.SourceType==TEXT("hr")&&Block.Kind==Dnd5e::Content::Block::Paragraph) { Writer.Append({},TEXT("────────────")); }
				else if (UDnd5eContentLibrary::TryGetParagraph(Block, Paragraph)) { AppendPreviewInlines(Paragraph.Inlines, Writer, Depth + 1, Emphasis); }
				else if (UDnd5eContentLibrary::TryGetBlockReference(Block,BlockReference)) { AppendPreviewInlines(BlockReference.Display,Writer,Depth+1,Emphasis); }
				else if (UDnd5eContentLibrary::TryGetInlineObject(Block, Object))
				{
					TArray<FString> Sizes;
					for (const auto Size : Object.Sizes) { Sizes.Add(StaticEnum<EDnd5eSize>()->GetNameStringByValue(static_cast<int64>(Size))); }
					FInlineEmphasis Heading=Emphasis;Heading.bBold=true;
					Writer.Append(Heading, Object.Name+TEXT("\n"));
					Writer.Append(Emphasis, FString::Join(Sizes,TEXT(" or "))+TEXT(" ")+Object.CreatureType+(Object.bIsNpc?TEXT(" (NPC)"):TEXT("")));
					Writer.Append(Emphasis, FString::Printf(TEXT("\nHit Points %d   Speed %s ft."),Object.HitPoints,*FormatNumber(Object.WalkingSpeed.Amount)));
					if (!Object.DamageImmunities.IsEmpty()) { Writer.Append(Emphasis,TEXT("\nDamage Immunities ")+FString::Join(Object.DamageImmunities,TEXT(", "))); }
					if (!Object.ConditionImmunities.IsEmpty()) { Writer.Append(Emphasis,TEXT("\nCondition Immunities ")+FString::Join(Object.ConditionImmunities,TEXT(", "))); }
					Writer.Append(Emphasis,TEXT("\n")+Object.SourceId);
					if (Object.Page.Kind==EDnd5ePageReferenceKind::Number) { Writer.Append(Emphasis,FString::Printf(TEXT(" p. %d"),Object.Page.Number)); }
					else if (Object.Page.Kind==EDnd5ePageReferenceKind::Text) { Writer.Append(Emphasis,TEXT(" ")+Object.Page.Text); }
				}
				else if (UDnd5eContentLibrary::TryGetChoice(Block, Choice))
				{
					if (Choice.bHasCount) { Writer.Append({}, FString::Printf(TEXT("Choose %d:\n"), Choice.Count)); }
					AppendPreviewBlocks(Choice.Options, Writer, Depth + 1, Emphasis);
				}
				else if (UDnd5eContentLibrary::TryGetSection(Block, Section))
				{
					AppendPreviewInlines(Section.Heading, Writer, Depth + 1, Emphasis);
					if (!Section.Heading.IsEmpty()) { Writer.Append({}, TEXT("\n")); }
					AppendPreviewBlocks(Section.Blocks, Writer, Depth + 1, Emphasis);
				}
				else if (UDnd5eContentLibrary::TryGetList(Block, List))
				{
					AppendPreviewInlines(List.Heading, Writer, Depth + 1, Emphasis);
					if (!List.Heading.IsEmpty()) { Writer.Append({}, TEXT("\n")); }
					int64 ItemNumber = List.StartIndex;
					for (const auto& Entry : List.Items)
					{
						if (Writer.IsFull()) { break; }
						Writer.Append({}, FormatListMarker(List.MarkerStyle, ItemNumber++));
						FInlineEmphasis LabelEmphasis = Emphasis;
						LabelEmphasis.bBold |= List.Presentation.HasTagExact(Dnd5e::Content::Presentation::HangingList);
						AppendPreviewInlines(Entry.Label, Writer, Depth + 1, LabelEmphasis);
						if (!Entry.Label.IsEmpty() && !Entry.Blocks.IsEmpty()) { Writer.Append({}, TEXT(" ")); }
						AppendPreviewBlocks(Entry.Blocks, Writer, Depth + 1, Emphasis);
						if (Entry.Blocks.IsEmpty()) { Writer.Append({}, TEXT("\n")); }
					}
				}
				else if (UDnd5eContentLibrary::TryGetTable(Block, Table))
				{
					FInlineEmphasis Heading = Emphasis;
					Heading.bBold = true;
					AppendPreviewInlines(Table.Caption, Writer, Depth + 1, Heading);
					if (!Table.Caption.IsEmpty()) { Writer.Append({}, TEXT("\n")); }
					AppendPreviewBlocks(Table.Intro, Writer, Depth + 1, Emphasis);
					int32 RemainingRows = 256;
					bool bShortened = false;
					const auto AppendRows = [&](const TArray<FDnd5eTableRowContent>& Rows, FInlineEmphasis CellEmphasis)
					{
						for (const auto& Row : Rows)
						{
							if (Writer.IsFull()) { return; }
							if (RemainingRows-- <= 0) { bShortened = true; return; }
							for (int32 Index = 0; Index < FMath::Min(Row.Cells.Num(), 32); ++Index)
							{
								if (Index) { Writer.Append({}, TEXT(" | ")); }
								const auto& Cell = Row.Cells[Index];
								if (!Cell.Blocks.IsEmpty()) { AppendPreviewBlocks(Cell.Blocks, Writer, Depth + 1, CellEmphasis, false); }
								else if (Cell.bHasRollRange) { Writer.Append(CellEmphasis, FormatTableRoll(Cell.RollRange)); }
							}
							bShortened |= Row.Cells.Num() > 32;
							Writer.Append({}, TEXT("\n"));
						}
					};
					AppendRows(Table.HeaderRows, Heading);
					AppendRows(Table.Rows, Emphasis);
					if (bShortened) { Writer.Append({}, TEXT("[Table preview shortened. See typed details.]\n")); }
					AppendPreviewBlocks(Table.Footnotes, Writer, Depth + 1, Emphasis);
					AppendPreviewBlocks(Table.Outro, Writer, Depth + 1, Emphasis);
				}
				else if (UDnd5eContentLibrary::TryGetInset(Block, Inset))
				{
					AppendPreviewInlines(Inset.Heading, Writer, Depth + 1, Emphasis);
					if (!Inset.Heading.IsEmpty()) { Writer.Append({}, TEXT("\n")); }
					AppendPreviewBlocks(Inset.Blocks, Writer, Depth + 1, Emphasis);
				}
				else if (const auto* Image=Block.Payload.GetPtr<FDnd5eImageContent>(); Image && Block.Kind==Dnd5e::Content::Block::Image)
				{
					if (!Image->Title.IsEmpty()) { AppendPreviewInlines(Image->Title,Writer,Depth+1,Emphasis); }
					else { Writer.Append(Emphasis,Image->AltText.IsEmpty()?FString(TEXT("[Illustration]")):Image->AltText); }
				}
				else if (UDnd5eContentLibrary::TryGetQuote(Block, Quote))
				{
					AppendPreviewBlocks(Quote.Blocks, Writer, Depth + 1, Emphasis);
					AppendPreviewBlocks(Quote.Attribution, Writer, Depth + 1, Emphasis);
					AppendPreviewInlines(Quote.Source, Writer, Depth + 1, Emphasis);
				}
				else if (UDnd5eContentLibrary::TryGetUnsupportedBlock(Block, Unsupported) && !Unsupported.DisplayText.IsEmpty())
				{
					Writer.Append({}, Unsupported.DisplayText);
				}
				else { Writer.Append({}, LOCTEXT("BlockFallback", "[See typed details for this block]").ToString()); }
				if (bTrailingNewline || &Block != &Blocks.Last()) { Writer.Append({}, TEXT("\n")); }
			}
		}
	}

	void AppendBlocks(const TArray<FDnd5eContentBlock>& Blocks, FString& Out, int32 Depth)
	{
		FPreviewWriter Writer{Out};
		AppendPreviewBlocks(Blocks, Writer, Depth);
	}

	void AppendRichDescription(const TArray<FDnd5eContentBlock>& Blocks, FString& Plain, FString& Markup,
		const FReferenceLink* LinkReference)
	{
		FPreviewWriter Writer{Plain, &Markup, LinkReference};
		AppendPreviewBlocks(Blocks, Writer, 0);
	}

	void AppendRichInlines(const TArray<FDnd5eInlineContent>& Inlines, FString& Plain, FString& Markup,
		const FReferenceLink* LinkReference)
	{
		FPreviewWriter Writer{Plain, &Markup, LinkReference};
		AppendPreviewInlines(Inlines, Writer, 0);
	}

	FText FinishPreview(FString Description)
	{
		const bool bAtLimit = Description.Len() >= MaxPreviewChars;
		Description.TrimStartAndEndInline();
		if (bAtLimit) { Description += LOCTEXT("Truncated", "\n[Preview shortened. See typed details.]").ToString(); }
		return Description.IsEmpty() ? LOCTEXT("NoDescription", "No description supplied.") : FText::FromString(Description);
	}

	FString FormatInlines(const TArray<FDnd5eInlineContent>& Inlines)
	{
		FString Text;
		FPreviewWriter Writer{Text};
		AppendPreviewInlines(Inlines, Writer, 0);
		return Text.TrimStartAndEnd();
	}

	FText FormatDescription(const TArray<FDnd5eContentBlock>& Blocks)
	{
		FString Description;
		AppendBlocks(Blocks, Description, 0);
		return FinishPreview(MoveTemp(Description));
	}

	static FText FormatRichBlocks(TConstArrayView<FDnd5eContentBlock> Blocks, bool bItalic, const FReferenceLink* LinkReference)
	{
		FString Plain;
		FString Markup;
		FPreviewWriter Writer{Plain, &Markup, LinkReference};
		AppendPreviewBlocks(Blocks, Writer, 0, FInlineEmphasis{false, bItalic});
		Markup.TrimStartAndEndInline();
		if (Plain.Len() >= MaxPreviewChars)
		{
			Markup += EscapeRichText(LOCTEXT("Truncated", "\n[Preview shortened. See typed details.]").ToString());
		}
		if (Markup.IsEmpty())
		{
			return FText::FromString(EscapeRichText(LOCTEXT("NoDescription", "No description supplied.").ToString()));
		}
		return FText::FromString(MoveTemp(Markup));
	}

	FText FormatRichDescription(const TArray<FDnd5eContentBlock>& Blocks, bool bItalic, const FReferenceLink* LinkReference)
	{
		return FormatRichBlocks(Blocks, bItalic, LinkReference);
	}

	FText FormatRichBlock(const FDnd5eContentBlock& Block, const FReferenceLink* LinkReference)
	{
		return FormatRichBlocks(MakeArrayView(&Block, 1), false, LinkReference);
	}

	FText FormatRichInlines(const TArray<FDnd5eInlineContent>& Inlines, bool bBold, const FReferenceLink* LinkReference)
	{
		FString Plain;
		FString Markup;
		FPreviewWriter Writer{Plain, &Markup, LinkReference};
		AppendPreviewInlines(Inlines, Writer, 0, FInlineEmphasis{bBold, false});
		Markup.TrimStartAndEndInline();
		if (Plain.Len() >= MaxPreviewChars)
		{
			Markup += EscapeRichText(LOCTEXT("Truncated", "\n[Preview shortened. See typed details.]").ToString());
		}
		return FText::FromString(MoveTemp(Markup));
	}
}

#undef LOCTEXT_NAMESPACE