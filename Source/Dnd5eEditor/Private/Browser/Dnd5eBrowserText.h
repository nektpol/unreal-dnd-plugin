// Developed by Neko Creative Technologies
#pragma once

#include "CoreMinimal.h"

struct FDnd5eContentBlock;
struct FDnd5eInlineContent;
struct FDnd5eDistance;
struct FDnd5eNumber;
struct FDnd5eTableRollRange;
struct FDnd5eRecordHeader;
struct FDnd5eReferenceContent;
enum class EDnd5eCurrency : uint8;
enum class EDnd5eListMarkerStyle : uint8;

namespace Dnd5eBrowserText
{
	inline constexpr int32 MaxPreviewChars = 32768;

	FString FormatNumber(const FDnd5eNumber& Number);
	FString FormatListMarker(EDnd5eListMarkerStyle Style, int64 Number);
	FString FormatTableRoll(const FDnd5eTableRollRange& Range);
	FString FormatCurrency(EDnd5eCurrency Currency);
	FString FormatDistance(const FDnd5eDistance& Distance);
	FText FormatSource(const FDnd5eRecordHeader& Header);
	void AppendPreview(FString& Out, const FString& Text);
	void AppendBlocks(const TArray<FDnd5eContentBlock>& Blocks, FString& Out, int32 Depth);
	FText FinishPreview(FString Description);
	FText FormatDescription(const TArray<FDnd5eContentBlock>& Blocks);
	FString EscapeRichText(FString Text);
	using FReferenceLink = TFunction<TOptional<int32>(const FDnd5eReferenceContent&)>;
	void AppendRichDescription(const TArray<FDnd5eContentBlock>& Blocks, FString& Plain, FString& Markup,
		const FReferenceLink* LinkReference = nullptr);
	void AppendRichInlines(const TArray<FDnd5eInlineContent>& Inlines, FString& Plain, FString& Markup,
		const FReferenceLink* LinkReference = nullptr);
	FText FormatRichDescription(const TArray<FDnd5eContentBlock>& Blocks, bool bItalic = false, const FReferenceLink* LinkReference = nullptr);
	FText FormatRichBlock(const FDnd5eContentBlock& Block, const FReferenceLink* LinkReference = nullptr);
	FText FormatRichInlines(const TArray<FDnd5eInlineContent>& Inlines, bool bBold = false, const FReferenceLink* LinkReference = nullptr);
	FString FormatInlines(const TArray<FDnd5eInlineContent>& Inlines);
}