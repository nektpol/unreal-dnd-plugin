// Developed by Neko Creative Technologies
#include "Settings/Dnd5eEditorLibrarySettings.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Settings/Dnd5eEditorBestiaryDatasetSettings.h"
#include "Settings/Dnd5eEditorDatasetSettings.h"
#include "Settings/Dnd5eEditorDatasetPaths.h"
#include "Settings/Dnd5eEditorItemDatasetSettings.h"
#include "Settings/Classes/Dnd5eEditorClassDatasetSettings.h"
#include "Settings/Origins/Dnd5eEditorOriginDatasetSettings.h"
#include "Settings/Rewards/Dnd5eEditorRewardDatasetSettings.h"
#include "Settings/Bastions/Dnd5eEditorFacilityDatasetSettings.h"
#include "Settings/Objects/Dnd5eEditorObjectDatasetSettings.h"
#include "Settings/TrapsHazards/Dnd5eEditorTrapHazardDatasetSettings.h"
#include "Settings/Vehicles/Dnd5eEditorVehicleDatasetSettings.h"
#include "Settings/Deities/Dnd5eEditorDeityDatasetSettings.h"
#include "Settings/VariantRules/Dnd5eEditorVariantRuleDatasetSettings.h"
#include "Settings/Volume/Dnd5eEditorVolumeDatasetSettings.h"
#include "Settings/Life/Dnd5eEditorLifeDatasetSettings.h"
#include "Settings/Encounter/Dnd5eEditorEncounterDatasetSettings.h"
#include "Settings/Loot/Dnd5eEditorLootDatasetSettings.h"
#include "Settings/Tables/Dnd5eEditorTableDatasetSettings.h"
#include "Settings/Homecrafts/Dnd5eEditorHomecraftDatasetSettings.h"
#include "Settings/Recipes/Dnd5eEditorRecipeDatasetSettings.h"
#include "Settings/CultsBoons/Dnd5eEditorCultBoonDatasetSettings.h"
#include "Settings/Decks/Dnd5eEditorDeckDatasetSettings.h"
#include "Settings/Psionics/Dnd5eEditorPsionicDatasetSettings.h"

#define LOCTEXT_NAMESPACE "Dnd5eEditorLibrarySettings"

namespace
{
	FFilePath LibraryFile(const FString& Path)
	{
		FFilePath File;
		File.FilePath = Path;
		return File;
	}

	bool ReadSpellIndex(const FString& Root, const TCHAR* Index, const TCHAR* Prefix, TArray<FFilePath>& Out, FText& Error)
	{
		FString Json;
		TSharedPtr<FJsonObject> Object;
		if (!FFileHelper::LoadFileToString(Json, *(Root / TEXT("spells") / Index)) ||
			!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Object) || !Object || Object->Values.IsEmpty())
		{
			Error = FText::Format(LOCTEXT("BadSpellIndex", "Could not read the spell index {0}."), FText::FromString(Index));
			return false;
		}

		TArray<FString> Sources;
		Sources.Reserve(Object->Values.Num());
		for (const auto& Entry : Object->Values) { Sources.Emplace(Entry.Key); }
		Sources.Sort();
		TSet<FString> Seen;
		for (const FString& Source : Sources)
		{
			FString Filename;
			if (!Object->TryGetStringField(Source, Filename) || FPaths::GetCleanFilename(Filename) != Filename ||
				!Filename.StartsWith(Prefix) || !Filename.EndsWith(TEXT(".json")) ||
				Seen.Contains(Filename.ToLower()) || !IFileManager::Get().FileExists(*(Root / TEXT("spells") / Filename)))
			{
				Error = FText::Format(LOCTEXT("BadSpellFile", "The spell index {0} has a missing or invalid file for source {1}."),
					FText::FromString(Index), FText::FromString(Source));
				return false;
			}
			Seen.Add(Filename.ToLower());
			Out.Add(LibraryFile(FPaths::Combine(TEXT("spells"), Filename)));
		}
		return true;
	}

	template <typename SettingsType>
	SettingsType& ConfigureDataset(const UDnd5eEditorLibrarySettings& Profile, const TCHAR* Subdirectory = TEXT(""))
	{
		auto& Settings = *GetMutableDefault<SettingsType>();
		Settings.DatasetRoot.Path = Profile.DatasetRoot.Path / Subdirectory;
		FPaths::NormalizeDirectoryName(Settings.DatasetRoot.Path);
		Settings.DatasetNamespace = Profile.DatasetNamespace.TrimStartAndEnd();
		if constexpr (requires { Settings.ArtworkRoot; })
		{
			Settings.ArtworkRoot = Profile.ArtworkRoot;
		}
		if constexpr (requires { Settings.bIncludeSupplementary; })
		{
			Settings.bIncludeSupplementary = Profile.bIncludeSupplementary;
		}
		return Settings;
	}
}

bool UDnd5eEditorLibrarySettings::ResolveFiles(TArray<FFilePath>& SpellFiles, TArray<FFilePath>& SpellFluffFiles, FText& Error) const
{
	SpellFiles.Reset();
	SpellFluffFiles.Reset();
	Error = FText::GetEmpty();
	const FString& Root = DatasetRoot.Path;
	if (Root.IsEmpty() || FPaths::IsRelative(Root) || !IFileManager::Get().DirectoryExists(*Root) || DatasetNamespace.TrimStartAndEnd().IsEmpty())
	{
		Error = LOCTEXT("InvalidProfile", "Choose an absolute local 5e.tools data directory and enter a dataset namespace.");
		return false;
	}
	if (!ArtworkRoot.Path.IsEmpty() && (FPaths::IsRelative(ArtworkRoot.Path) || !IFileManager::Get().DirectoryExists(*ArtworkRoot.Path)))
	{
		Error = LOCTEXT("InvalidArtRoot", "Choose an existing absolute artwork directory or leave it empty.");
		return false;
	}
	static const TCHAR* RequiredFiles[] = {
		TEXT("bestiary/index.json"), TEXT("bestiary/template.json"), TEXT("class/index.json"),
		TEXT("generated/gendata-spell-source-lookup.json"), TEXT("generated/gendata-tables.json"),
		TEXT("items-base.json"), TEXT("items.json"), TEXT("magicvariants.json"),
		TEXT("races.json"), TEXT("backgrounds.json"), TEXT("feats.json"), TEXT("optionalfeatures.json"), TEXT("charcreationoptions.json"),
		TEXT("books.json"), TEXT("adventures.json"), TEXT("rewards.json"), TEXT("bastions.json"),
		TEXT("objects.json"), TEXT("trapshazards.json"), TEXT("vehicles.json"), TEXT("deities.json"),
		TEXT("variantrules.json"), TEXT("life.json"), TEXT("names.json"), TEXT("encounters.json"), TEXT("loot.json"), TEXT("tables.json"),
		TEXT("homecrafts.json"), TEXT("recipes.json"), TEXT("cultsboons.json"), TEXT("decks.json"), TEXT("psionics.json"),
		TEXT("conditionsdiseases.json"), TEXT("actions.json"), TEXT("skills.json"), TEXT("senses.json"), TEXT("languages.json")
	};
	static const TCHAR* SupplementaryFiles[] = {
		TEXT("bestiary/fluff-index.json"), TEXT("class/fluff-index.json"), TEXT("fluff-items.json"),
		TEXT("fluff-races.json"), TEXT("fluff-backgrounds.json"), TEXT("fluff-feats.json"), TEXT("fluff-optionalfeatures.json"),
		TEXT("fluff-charcreationoptions.json"), TEXT("fluff-rewards.json"), TEXT("fluff-bastions.json"),
		TEXT("fluff-objects.json"), TEXT("fluff-trapshazards.json"), TEXT("fluff-vehicles.json"),
		TEXT("fluff-homecrafts.json"), TEXT("fluff-recipes.json"), TEXT("fluff-conditionsdiseases.json"), TEXT("fluff-languages.json")
	};
	const auto CheckFiles = [&Root, &Error](TConstArrayView<const TCHAR*> Files)
	{
		for (const TCHAR* File : Files)
		{
			if (!IFileManager::Get().FileExists(*(Root / File)))
			{
				Error = FText::Format(LOCTEXT("MissingLibraryFile", "The selected library is missing {0}."), FText::FromString(File));
				return false;
			}
		}
		return true;
	};
	if (!CheckFiles(RequiredFiles) || (bIncludeSupplementary && !CheckFiles(SupplementaryFiles)))
	{
		return false;
	}
	TArray<FFilePath> Primary, Fluff;
	if (!ReadSpellIndex(Root, TEXT("index.json"), TEXT("spells-"), Primary, Error) ||
		(bIncludeSupplementary && !ReadSpellIndex(Root, TEXT("fluff-index.json"), TEXT("fluff-spells-"), Fluff, Error)))
	{
		return false;
	}
	SpellFiles = MoveTemp(Primary);
	SpellFluffFiles = MoveTemp(Fluff);
	return true;
}

bool UDnd5eEditorLibrarySettings::ApplyToBrowsers(FText& Error)
{
	TArray<FFilePath> SpellFiles, SpellFluffFiles;
	if (!ResolveFiles(SpellFiles, SpellFluffFiles, Error)) { return false; }

	auto& Spells = ConfigureDataset<UDnd5eEditorDatasetSettings>(*this);
	Spells.SpellFiles = MoveTemp(SpellFiles);
	Spells.SpellFluffFiles = MoveTemp(SpellFluffFiles);
	Spells.bHasAvailabilityLookup = true;
	Spells.AvailabilityFile = LibraryFile(TEXT("generated/gendata-spell-source-lookup.json"));
	Spells.SaveConfig();

	const auto* PreviousItems = GetDefault<UDnd5eEditorItemDatasetSettings>();
	const bool bKeepVariantSelections = FPaths::IsSamePath(PreviousItems->DatasetRoot.Path, DatasetRoot.Path) &&
		PreviousItems->BaseFiles.Num() == 1 &&
		Dnd5eEditorDatasetPaths::ToDatasetRelativePath(PreviousItems->BaseFiles[0].FilePath, DatasetRoot.Path) == TEXT("items-base.json") &&
		PreviousItems->VariantFiles.Num() == 1 &&
		Dnd5eEditorDatasetPaths::ToDatasetRelativePath(PreviousItems->VariantFiles[0].FilePath, DatasetRoot.Path) == TEXT("magicvariants.json");
	auto& Items = ConfigureDataset<UDnd5eEditorItemDatasetSettings>(*this);
	Items.BaseFiles = { LibraryFile(TEXT("items-base.json")) };
	Items.ItemFiles = { LibraryFile(TEXT("items.json")) };
	Items.DefinitionFiles = Items.BaseFiles;
	Items.VariantFiles = { LibraryFile(TEXT("magicvariants.json")) };
	Items.SupplementFiles.Reset();
	if (bIncludeSupplementary) { Items.SupplementFiles.Add(LibraryFile(TEXT("fluff-items.json"))); }
	if (!bKeepVariantSelections) { Items.VariantSelections.Reset(); }
	Items.SaveConfig();

	auto& Bestiary = ConfigureDataset<UDnd5eEditorBestiaryDatasetSettings>(*this, TEXT("bestiary"));
	Bestiary.TemplateFile = LibraryFile(TEXT("template.json"));
	Bestiary.LoreFile = {};
	Bestiary.bUseLoreIndex = bIncludeSupplementary;
	Bestiary.bIncludeVersions = true;
	Bestiary.SaveConfig();

	auto& Classes = ConfigureDataset<UDnd5eEditorClassDatasetSettings>(*this, TEXT("class"));
	Classes.bLoadCharacterOptions = true;
	Classes.OptionDatasetRoot = DatasetRoot;
	Classes.SaveConfig();

	auto& Origins = ConfigureDataset<UDnd5eEditorOriginDatasetSettings>(*this);
	Origins.bLoadCharacterOptions = true;
	Origins.OptionDatasetRoot = DatasetRoot;
	Origins.SaveConfig();

	auto& Rewards = ConfigureDataset<UDnd5eEditorRewardDatasetSettings>(*this);
	Rewards.bLoadCharacterOptions = true;
	Rewards.OptionDatasetRoot = DatasetRoot;
	Rewards.bLoadFacilities = true;
	Rewards.FacilityDatasetRoot = DatasetRoot;
	Rewards.SaveConfig();

	auto& Facilities = ConfigureDataset<UDnd5eEditorFacilityDatasetSettings>(*this);
	Facilities.bLoadRewards = true;
	Facilities.RewardDatasetRoot = DatasetRoot;
	Facilities.SaveConfig();

	auto& Deities = ConfigureDataset<UDnd5eEditorDeityDatasetSettings>(*this);
	Deities.bLoadRewards = true;
	Deities.SaveConfig();

	auto& Rules = ConfigureDataset<UDnd5eEditorVariantRuleDatasetSettings>(*this);
	Rules.bLoadHazards = true;
	Rules.bLoadSharedRules = true;
	Rules.bIncludeSharedRuleSupplementary = bIncludeSupplementary;
	Rules.SaveConfig();

	auto& Tables = ConfigureDataset<UDnd5eEditorTableDatasetSettings>(*this);
	Tables.bIncludeGenerated = true;
	Tables.SaveConfig();

	ConfigureDataset<UDnd5eEditorObjectDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorTrapHazardDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorVehicleDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorVolumeDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorLifeDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorEncounterDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorLootDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorHomecraftDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorRecipeDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorCultBoonDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorDeckDatasetSettings>(*this).SaveConfig();
	ConfigureDataset<UDnd5eEditorPsionicDatasetSettings>(*this).SaveConfig();
	SaveConfig();
	return true;
}

#undef LOCTEXT_NAMESPACE
