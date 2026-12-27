// Developed by Neko Creative Technologies

#pragma once

#include "CoreMinimal.h"
#include "Browser/Dnd5eBrowserReferences.h"

struct FDnd5eItem;
struct FDnd5eItemGroup;

enum class EDnd5eItemBrowserLinkKind : uint8 { Member, Definition, Spell, Related };

struct FDnd5eItemBrowserLink
{
	EDnd5eItemBrowserLinkKind Kind;
	FText Label;
	FText Status;
	TOptional<FDnd5eRecordId> Target;
};

namespace Dnd5eItemBrowserLinks
{
	TArray<FDnd5eItemBrowserLink> Build(const FDnd5eItem& Item, const FDnd5eItemGroup* Group,
		const Dnd5eBrowserReferences::FCatalogs& Catalogs);
}
