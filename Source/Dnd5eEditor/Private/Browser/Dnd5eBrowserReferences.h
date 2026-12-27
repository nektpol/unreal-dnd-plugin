// Developed by Neko Creative Technologies
#pragma once

#include "CoreMinimal.h"
#include "Records/Dnd5eRecordId.h"
#include "Content/Dnd5eContentType.h"

class UDnd5eCreatureCatalogObject;
class UDnd5eDeckCatalogObject;
class UDnd5eVehicleCatalogObject;
class UDnd5eItemCatalogObject;
class UDnd5eItemDefinitionCatalogObject;
class UDnd5eRuleDefinitionCatalogObject;
class UDnd5eTableCatalogObject;
class UDnd5eClassCatalogObject;
class UDnd5eOptionCatalogObject;
class UDnd5eTrapHazardCatalogObject;
class UDnd5eSpellCatalogObject;
class UDnd5eOriginCatalogObject;
class UDnd5eRewardCatalogObject;
struct FDnd5eReferenceContent;
class UEditorSubsystem;

namespace Dnd5eBrowserReferences
{
	struct FCatalogs
	{
		const UDnd5eSpellCatalogObject* Spells = nullptr;
		const UDnd5eItemCatalogObject* Items = nullptr;
		const UDnd5eCreatureCatalogObject* Creatures = nullptr;
		const UDnd5eRuleDefinitionCatalogObject* Rules = nullptr;
		const UDnd5eItemDefinitionCatalogObject* ItemDefinitions = nullptr;
		const UDnd5eDeckCatalogObject* Decks = nullptr;
		const UDnd5eVehicleCatalogObject* Vehicles = nullptr;
		const UDnd5eTableCatalogObject* Tables = nullptr;
		const UDnd5eClassCatalogObject* Classes = nullptr;
		const UDnd5eOptionCatalogObject* Options = nullptr;
		const UDnd5eTrapHazardCatalogObject* Hazards = nullptr;
		const UDnd5eOriginCatalogObject* Origins = nullptr;
		const UDnd5eRewardCatalogObject* Rewards = nullptr;
	};

	struct FPreview
	{
		FText Title;
		FText Source;
		FText Subtitle;
		FText Facts;
		FText Body;
		FString SourceId;
		TArray<FDnd5eContentBlock> BodyBlocks;
	};

	FCatalogs GetEditorCatalogs();
	void WatchEditorCatalogs(const UEditorSubsystem* Excluded, const FSimpleDelegate& OnChanged, TArray<TFunction<void()>>& Removers);
	TOptional<FDnd5eRecordId> Resolve(const FCatalogs& Catalogs, const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference);
	bool ReadPreview(const FCatalogs& Catalogs, const FDnd5eRecordId& Id, FPreview& Out);
}
