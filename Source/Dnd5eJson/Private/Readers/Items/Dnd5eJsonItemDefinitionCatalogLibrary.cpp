// Developed by Neko Creative Technologies

#include "Readers/Items/Dnd5eJsonItemDefinitionCatalogLibrary.h"
#include "Items/Dnd5eItemDefinitionIdentity.h"

FDnd5eJsonItemDefinitionReadResult UDnd5eJsonItemDefinitionCatalogLibrary::ReadItemDefinitions(
	const FDnd5eJsonDocument& Document)
{
	return FDnd5eJsonItemDefinitionReader::Read(Document);
}

bool UDnd5eJsonItemDefinitionCatalogLibrary::BuildItemDefinitionCatalog(
	UDnd5eItemDefinitionCatalogObject* CatalogObject, const FDnd5eJsonDocument& Document,
	TArray<FDnd5eDiagnostic>& Diagnostics)
{
	return BuildItemDefinitionCatalogFromDocuments(CatalogObject, {Document}, Diagnostics);
}

bool UDnd5eJsonItemDefinitionCatalogLibrary::BuildItemDefinitionCatalogFromDocuments(
	UDnd5eItemDefinitionCatalogObject* CatalogObject, const TArray<FDnd5eJsonDocument>& Documents,
	TArray<FDnd5eDiagnostic>& Diagnostics)
{
	Diagnostics.Reset();
	if (!IsValid(CatalogObject))
	{
		FDnd5eDiagnostic Diagnostic;
		Diagnostic.Severity = EDnd5eDiagnosticSeverity::Error;
		Diagnostic.Code = TEXT("Dnd5e.ItemDefinitions.InvalidCatalog");
		Diagnostic.Message = TEXT("Supply a valid item definition catalog object.");
		Diagnostics.Add(MoveTemp(Diagnostic));
		return false;
	}

	TArray<FDnd5eItemTypeDefinition> Types;
	TArray<FDnd5eItemTypeSupplement> Supplements;
	TArray<FDnd5eItemPropertyDefinition> Properties;
	TArray<FDnd5eItemMasteryDefinition> Masteries;
	for (const auto& Document : Documents)
	{
		auto Read = FDnd5eJsonItemDefinitionReader::Read(Document);
		Diagnostics.Append(MoveTemp(Read.Diagnostics));
		if (Read.Status != EDnd5eJsonReadStatus::Success) { return false; }

		Types.Append(MoveTemp(Read.Types));
		Supplements.Append(MoveTemp(Read.TypeSupplements));
		Properties.Append(MoveTemp(Read.Properties));
		Masteries.Append(MoveTemp(Read.Masteries));
	}

	TMap<FDnd5eRecordId, int32> TypeIndex;
	for (int32 Index = 0; Index < Types.Num(); ++Index)
	{
		TypeIndex.Add(Types[Index].Header.RecordId, Index);
	}
	for (auto& Supplement : Supplements)
	{
		const auto& Selector = Supplement.AppliesTo;
		FDnd5eRecordId Id;
		const int32* Index = nullptr;
		if (Selector.bHasSource && Dnd5e::ItemDefinitions::TryMakeId(Supplement.DatasetNamespace,
			Selector.Category, Selector.Name, Selector.SourceId, Id))
		{
			Index = TypeIndex.Find(Id);
		}
		if (Index)
		{
			Types[*Index].Supplements.Add(MoveTemp(Supplement));
			continue;
		}

		auto& Diagnostic = Diagnostics.AddDefaulted_GetRef();
		Diagnostic.Severity = EDnd5eDiagnosticSeverity::Warning;
		Diagnostic.Code = TEXT("Dnd5e.Json.UnresolvedReference");
		Diagnostic.Message = TEXT("No item type matches the additional entries selector.");
		Diagnostic.RelativeFilePath = Supplement.Provenance.RelativeFilePath;
		Diagnostic.JsonPointer = Supplement.Provenance.JsonPointer + TEXT("/appliesTo");
	}

	TArray<FDnd5eDiagnostic> BuildDiagnostics;
	const bool bBuilt = CatalogObject->ReplaceDefinitions(Types, Properties, Masteries, BuildDiagnostics);
	Diagnostics.Append(MoveTemp(BuildDiagnostics));
	return bBuilt;
}
