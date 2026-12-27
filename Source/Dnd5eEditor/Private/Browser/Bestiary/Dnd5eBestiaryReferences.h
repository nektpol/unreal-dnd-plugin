// Developed by Neko Creative Technologies
#pragma once

#include "CoreMinimal.h"
#include "Records/Dnd5eRecordId.h"

class UDnd5eCreatureCatalogObject;
class UDnd5eItemCatalogObject;
class UDnd5eItemDefinitionCatalogObject;
class UDnd5eRuleDefinitionCatalogObject;
class UDnd5eSpellCatalogObject;
struct FDnd5eReferenceContent;

namespace Dnd5eBestiaryReferences
{
	struct FCatalogs
	{
		const UDnd5eSpellCatalogObject* Spells = nullptr;
		const UDnd5eItemCatalogObject* Items = nullptr;
		const UDnd5eCreatureCatalogObject* Creatures = nullptr;
		const UDnd5eRuleDefinitionCatalogObject* Rules = nullptr;
		const UDnd5eItemDefinitionCatalogObject* ItemDefinitions = nullptr;
	};

	struct FPreview
	{
		FText Title;
		FText Source;
		FText Subtitle;
		FText Facts;
		FText Body;
	};

	TOptional<FDnd5eRecordId> Resolve(const FCatalogs& Catalogs, const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference);
	bool ReadPreview(const FCatalogs& Catalogs, const FDnd5eRecordId& Id, FPreview& Out);
}
