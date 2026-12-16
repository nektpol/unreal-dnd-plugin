// Developed by Neko Creative Technologies
#include "Browser/Bastions/Dnd5eFacilityBrowserDetails.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Options/Dnd5eOptionBrowserDetails.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace Dnd5eFacilityBrowserDetails
{
 using namespace Dnd5eBrowserContent;

 FString KindLabel(const FDnd5eFacility& Record)
 {
  return Record.Kind==EDnd5eFacilityKind::Basic?FString(TEXT("Basic facility")):
   FString::Printf(TEXT("Level %d special facility"),Record.Level);
 }

 template<typename Enum>
 FString Label(Enum Value) { return StaticEnum<Enum>()->GetNameStringByValue(static_cast<int64>(Value)); }

 void Detail(SVerticalBox& Box,const TCHAR* Title,const TArray<FString>& Values)
 {
  if (Values.IsEmpty()) { return; }
  Box.AddSlot().AutoHeight().Padding(0,0,0,5)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)[SNew(STextBlock).Text(FText::FromString(Title)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10))]
   +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(FString::Join(Values,TEXT(" or "))))]];
 }

 void Overview(SVerticalBox& Box,const FDnd5eFacility& Record)
 {
  Box.AddSlot().AutoHeight().Padding(0,0,0,10)[SNew(STextBlock).Text(FText::FromString(KindLabel(Record)))
   .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"),11)).ColorAndOpacity(Blue)];
  if (!Record.Prerequisites.IsEmpty()) { Text(Box,Dnd5eOptionBrowserDetails::Prerequisites(Record.Prerequisites)); }
  TArray<FString> Spaces,Staff,Orders;
  for (const auto Space:Record.Spaces) { Spaces.Add(Label(Space)); }
  for (const auto& H:Record.Hirelings)
  {
   FString Count=FString::FromInt(H.Count);
   if (H.Kind==EDnd5eHirelingCountKind::Minimum) { Count+=TEXT("+"); }
   if (H.Kind==EDnd5eHirelingCountKind::Range) { Count+=TEXT("-")+FString::FromInt(H.Maximum); }
   if (H.Space!=EDnd5eFacilitySpace::Unspecified) { Count+=TEXT(" (")+Label(H.Space)+TEXT(")"); }
   Staff.Add(MoveTemp(Count));
  }
  for (const auto Order:Record.Orders) { Orders.Add(Label(Order)); }
  Detail(Box,TEXT("Space"),Spaces);
  Detail(Box,TEXT("Hirelings"),Staff);
  Detail(Box,TEXT("Orders"),Orders);
  Heading(Box,TEXT("Description"));
  Content(Box,Record.Description);
 }
}
