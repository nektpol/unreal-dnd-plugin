// Developed by Neko Creative Technologies
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FMessageLog;
class SScrollBox;

inline const FName Dnd5eLibraryHubTabName(TEXT("Dnd5eLibraryHub"));

struct FDnd5eLibraryGroup
{
	FName Id;
	FText Label;
};

struct FDnd5eLibraryEntry
{
	FName BrowserId;
	FName GroupId;
	FText Label;
	FSimpleDelegate OpenBrowser;
	FSimpleDelegate OpenSettings;
	TFunction<bool(FMessageLog*)> Load;
};

struct FDnd5eLibraryLoadSummary
{
	int32 Loaded = 0;
	int32 Failed = 0;
	int32 Skipped = 0;
};

TConstArrayView<FDnd5eLibraryGroup> GetDnd5eLibraryGroups();

class SDnd5eLibraryHub : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDnd5eLibraryHub) {}
		SLATE_ARGUMENT(TArray<FDnd5eLibraryEntry>, Entries)
		SLATE_EVENT(FSimpleDelegate, OnLibrarySettings)
		SLATE_EVENT(FSimpleDelegate, OnApplyLibrarySettings)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	FDnd5eLibraryLoadSummary LoadAll(bool bShowProgress = true);

private:
	void RefreshRows(const FText& Search);
	FText GetStatus(FName BrowserId) const;

	TArray<FDnd5eLibraryEntry> Entries;
	TSharedPtr<SScrollBox> BrowserList;
	TMap<FName, FText> Statuses;
	FText Summary;
	bool bLoading = false;
};
