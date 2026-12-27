#pragma once
#include "Content/Dnd5eContentType.h"
class SWidget;
namespace Dnd5eBrowserContent { struct FLinks; }
namespace Dnd5eBrowserTable
{
 TSharedRef<SWidget> TableWidget(const FDnd5eTableContent& Table, const Dnd5eBrowserContent::FLinks* Links = nullptr);
}
