// Developed by Neko Creative Technologies

#pragma once

#include "Records/Dnd5eRecordHeader.h"

enum class EDnd5eJsonReferenceMatch : uint8
{
	Matched,
	MissingSource,
	TargetNotFound,
	Ambiguous,
	InvalidReference
};

// Index the headers of records actually loaded for a reference lookup.
class DND5EJSON_API FDnd5eJsonReferenceIndex
{
public:
	void Add(const FDnd5eRecordHeader& Header);

	EDnd5eJsonReferenceMatch Resolve(const FString& DatasetNamespace, const FDnd5eReferenceContent& Reference,
		FDnd5eRecordId& Out, bool bUse5etoolsDefaultSource = false) const;

private:
	TSet<FDnd5eRecordId> Ids;
	TMap<FDnd5eRecordId, TArray<FDnd5eRecordId>> Names;
	TMap<FDnd5eRecordId, TArray<FDnd5eRecordId>> Aliases;
};
