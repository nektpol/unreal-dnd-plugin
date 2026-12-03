// Developed by Neko Creative Technologies
#pragma once

#include "CoreMinimal.h"

struct FDnd5eContentBlock;
struct FDnd5eInlineContent;
struct FDnd5eDistance;
struct FDnd5eNumber;
struct FDnd5eTableRollRange;
struct FDnd5eRecordHeader;
enum class EDnd5eCurrency : uint8;

namespace Dnd5eBrowserText
{
	inline constexpr int32 MaxPreviewChars = 32768;

	FString FormatNumber(const FDnd5eNumber& Number);
	FString FormatTableRoll(const FDnd5eTableRollRange& Range);
	FString FormatCurrency(EDnd5eCurrency Currency);
	FString FormatDistance(const FDnd5eDistance& Distance);
	FText FormatSource(const FDnd5eRecordHeader& Header);
	void AppendPreview(FString& Out, const FString& Text);
	void AppendBlocks(const TArray<FDnd5eContentBlock>& Blocks, FString& Out, int32 Depth);
	FText FinishPreview(FString Description);
	FText FormatDescription(const TArray<FDnd5eContentBlock>& Blocks);
	FString EscapeRichText(FString Text);
	void AppendRichDescription(const TArray<FDnd5eContentBlock>& Blocks, FString& Plain, FString& Markup);
	FText FormatRichDescription(const TArray<FDnd5eContentBlock>& Blocks, bool bItalic = false);
	FText FormatRichBlock(const FDnd5eContentBlock& Block);
	FText FormatRichInlines(const TArray<FDnd5eInlineContent>& Inlines, bool bBold = false);
	FString FormatInlines(const TArray<FDnd5eInlineContent>& Inlines);
}