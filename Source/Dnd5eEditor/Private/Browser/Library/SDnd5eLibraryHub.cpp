// Developed by Neko Creative Technologies
#include "Browser/Library/SDnd5eLibraryHub.h"

#include "Logging/MessageLog.h"
#include "Misc/ScopedSlowTask.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "Dnd5eLibraryHub"

TConstArrayView<FDnd5eLibraryGroup> GetDnd5eLibraryGroups()
{
	static const FDnd5eLibraryGroup Groups[] = {
		{ TEXT("Characters"), LOCTEXT("Characters", "Characters") },
		{ TEXT("Equipment"), LOCTEXT("Equipment", "Equipment and Vehicles") },
		{ TEXT("Encounters"), LOCTEXT("Encounters", "Creatures and Encounters") },
		{ TEXT("Reference"), LOCTEXT("Reference", "Rules and Publications") },
		{ TEXT("Tables"), LOCTEXT("Tables", "Tables and Crafting") }
	};
	return Groups;
}

void SDnd5eLibraryHub::Construct(const FArguments& Args)
{
	Entries = Args._Entries;
	Summary = LOCTEXT("InitialSummary", "Load all catalogs or open a browser to load it individually.");
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(10, 10, 10, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
			[
				SNew(SButton).Text(LOCTEXT("LoadAll", "Load All"))
				.IsEnabled_Lambda([this] { return !bLoading; })
				.OnClicked_Lambda([this] { LoadAll(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
			[
				SNew(SButton).Text(LOCTEXT("Settings", "Library Settings"))
				.IsEnabled_Lambda([this] { return !bLoading; })
				.OnClicked_Lambda([Action = Args._OnLibrarySettings] { Action.ExecuteIfBound(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
			[
				SNew(SButton).Text(LOCTEXT("Apply", "Apply Settings"))
				.ToolTipText(LOCTEXT("ApplyTip", "Apply the library profile to all browser selections."))
				.IsEnabled_Lambda([this] { return !bLoading; })
				.OnClicked_Lambda([Action = Args._OnApplyLibrarySettings] { Action.ExecuteIfBound(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(LOCTEXT("Diagnostics", "Message Log"))
				.OnClicked_Lambda([] { FMessageLog(TEXT("Dnd5eDataset")).Open(EMessageSeverity::Info, true); return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(10, 2, 10, 6)
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([this] { return Summary; })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(10, 0, 10, 6)
		[
			SNew(SSearchBox).HintText(LOCTEXT("Search", "Find a browser"))
				.OnTextChanged(this, &SDnd5eLibraryHub::RefreshRows)
		]
		+ SVerticalBox::Slot().FillHeight(1).Padding(10, 0, 10, 10)
		[
			SAssignNew(BrowserList, SScrollBox)
		]
	];
	RefreshRows(FText::GetEmpty());
}

void SDnd5eLibraryHub::RefreshRows(const FText& Search)
{
	const FString Query = Search.ToString().TrimStartAndEnd();
	BrowserList->ClearChildren();
	int32 Matches = 0;
	for (const FDnd5eLibraryGroup& Group : GetDnd5eLibraryGroups())
	{
		bool bHasHeading = false;
		for (const FDnd5eLibraryEntry& Entry : Entries)
		{
			if (Entry.GroupId != Group.Id || (!Query.IsEmpty() && !Entry.Label.ToString().Contains(Query) && !Group.Label.ToString().Contains(Query)))
			{
				continue;
			}
			if (!bHasHeading)
			{
				BrowserList->AddSlot().Padding(0, 9, 0, 3)
				[
					SNew(STextBlock).Text(Group.Label).TextStyle(FAppStyle::Get(), "DetailsView.CategoryTextStyle")
				];
				bHasHeading = true;
			}
			++Matches;
			BrowserList->AddSlot().Padding(0, 1)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 6, 0)
				[
					SNew(SButton).Text(Entry.Label)
					.OnClicked_Lambda([Action = Entry.OpenBrowser] { Action.ExecuteIfBound(); return FReply::Handled(); })
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
				[
					SNew(STextBlock).Text_Lambda([this, Id = Entry.BrowserId] { return GetStatus(Id); })
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton).Text(LOCTEXT("BrowserSettings", "Settings"))
					.IsEnabled_Lambda([this] { return !bLoading; })
					.ToolTipText(FText::Format(LOCTEXT("BrowserSettingsTip", "Open dataset settings for {0}."), Entry.Label))
					.OnClicked_Lambda([Action = Entry.OpenSettings] { Action.ExecuteIfBound(); return FReply::Handled(); })
				]
			];
		}
	}
	if (Matches == 0)
	{
		BrowserList->AddSlot()[SNew(STextBlock).Text(LOCTEXT("NoMatches", "No browsers match your search."))];
	}
}

FText SDnd5eLibraryHub::GetStatus(FName BrowserId) const
{
	const FText* Status = Statuses.Find(BrowserId);
	return Status ? *Status : FText::GetEmpty();
}

FDnd5eLibraryLoadSummary SDnd5eLibraryHub::LoadAll(bool bShowProgress)
{
	if (bLoading) { return {}; }

	TGuardValue<bool> LoadingGuard(bLoading, true);
	Statuses.Reset();
	Summary = LOCTEXT("Loading", "Loading library catalogs…");
	FMessageLog Log(TEXT("Dnd5eDataset"));
	Log.SuppressLoggingToOutputLog();
	Log.NewPage(LOCTEXT("BatchPage", "Load all Dnd5e catalogs"));

	FScopedSlowTask Progress(Entries.Num(), LOCTEXT("Progress", "Loading the Dnd5e library"), bShowProgress);
	if (bShowProgress) { Progress.MakeDialog(true); }

	FDnd5eLibraryLoadSummary Result;
	bool bCancelled = false;
	for (const FDnd5eLibraryEntry& Entry : Entries)
	{
		bCancelled = bCancelled || (bShowProgress && Progress.ShouldCancel());
		if (bCancelled)
		{
			Statuses.Add(Entry.BrowserId, LOCTEXT("Skipped", "Skipped"));
			++Result.Skipped;
			continue;
		}

		Progress.EnterProgressFrame(1, Entry.Label);
		Log.Info(FText::Format(LOCTEXT("DatasetHeading", "Loading {0}"), Entry.Label));
		const bool bLoaded = Entry.Load(&Log);
		if (bLoaded)
		{
			Statuses.Add(Entry.BrowserId, LOCTEXT("Loaded", "Loaded"));
			++Result.Loaded;
		}
		else
		{
			Statuses.Add(Entry.BrowserId, LOCTEXT("Failed", "Failed"));
			++Result.Failed;
		}
	}

	Summary = FText::Format(LOCTEXT("BatchSummary", "{0} loaded, {1} failed, {2} skipped. See the Message Log for details."),
		FText::AsNumber(Result.Loaded), FText::AsNumber(Result.Failed), FText::AsNumber(Result.Skipped));
	Log.Info(Summary);
	return Result;
}

#undef LOCTEXT_NAMESPACE
