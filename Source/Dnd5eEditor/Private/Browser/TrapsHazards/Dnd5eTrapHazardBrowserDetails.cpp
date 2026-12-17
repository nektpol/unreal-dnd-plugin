// Developed by Neko Creative Technologies
#include "Browser/TrapsHazards/Dnd5eTrapHazardBrowserDetails.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace Dnd5eTrapHazardBrowserDetails
{
 using namespace Dnd5eBrowserContent;
 using Kind=EDnd5eTrapHazardKind;

 FString KindLabel(const FDnd5eTrapHazardRecord& R)
 {
  switch (R.Kind)
  {
   case Kind::MechanicalTrap:return TEXT("Mechanical trap");
   case Kind::MagicalTrap:return TEXT("Magical trap");
   case Kind::SimpleTrap:return TEXT("Simple trap");
   case Kind::ComplexTrap:return TEXT("Complex trap");
   case Kind::HauntedTrap:return TEXT("Haunted trap");
   case Kind::Trap:return TEXT("Trap");
   case Kind::Weather:return TEXT("Weather");
   case Kind::EnvironmentalHazard:return TEXT("Environmental hazard");
   case Kind::WildernessHazard:return TEXT("Wilderness hazard");
   case Kind::Generic:return TEXT("Generic hazard");
   case Kind::EldritchStorm:return TEXT("Eldritch storm");
   default:return TEXT("Hazard");
  }
 }

 void StatBlock(SVerticalBox& Box,const FDnd5eTrapHazardRecord& R)
 {
  const auto Section=[&](const TCHAR* Label,const TArray<FDnd5eContentBlock>& Blocks)
  {
   if (!Blocks.IsEmpty()) { Heading(Box,Label);Content(Box,Blocks); }
  };
  Box.AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(STextBlock).Text(FText::FromString(KindLabel(R)))
   .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"),11)).ColorAndOpacity(Blue)];
  const TCHAR* Levels[]={TEXT("1–4"),TEXT("5–10"),TEXT("11–16"),TEXT("17–20")};
  for (const auto& Rating:R.Ratings)
  {
   if (Rating.Tier<1||Rating.Tier>4) { continue; }
   const FString Label=StaticEnum<EDnd5eThreat>()->GetNameStringByValue(static_cast<int64>(Rating.Threat));
   Box.AddSlot().AutoHeight().Padding(0,0,0,4)[SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10))
     .Text(FText::FromString(FString::Printf(TEXT("Levels %s"),Levels[Rating.Tier-1])))]
    +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(Label)).ColorAndOpacity(Gold)]];
  }
  const bool bDescriptionFirst=R.Kind==Kind::SimpleTrap||R.Kind==Kind::ComplexTrap;
  if (bDescriptionFirst) { Section(TEXT("Description"),R.Description); }
  Section(TEXT("Trigger"),R.Trigger);
  if (!R.Durations.IsEmpty()) { Heading(Box,TEXT("Duration")); }
  for (const auto& D:R.Durations)
  {
   if (D.Kind==EDnd5eDurationKind::Instantaneous) { Text(Box,FText::FromString(TEXT("Instantaneous"))); }
   else { Content(Box,D.Description); }
  }
  if (R.bHasHauntBonus)
  {
   Heading(Box,TEXT("Detection"));
   Text(Box,FText::FromString(FString::Printf(TEXT("Haunt bonus %+d  •  Passive Wisdom (Perception) %lld or higher"),R.HauntBonus,10LL+R.HauntBonus)));
  }
  if (!bDescriptionFirst) { Section(TEXT("Description"),R.Description); }
  Section(TEXT("Effect"),R.Effect);
  if (R.Initiative!=EDnd5eTrapInitiative::Unspecified)
  {
   Heading(Box,TEXT("Initiative"));
   FString Label=R.Initiative==EDnd5eTrapInitiative::Counts20And10?TEXT("Counts 20 and 10"):
    R.Initiative==EDnd5eTrapInitiative::Count20?TEXT("Count 20"):TEXT("Count 10");
   if (!R.InitiativeNote.IsEmpty()) { Label+=TEXT(" (")+Dnd5eBrowserText::FormatInlines(R.InitiativeNote)+TEXT(")"); }
   Text(Box,FText::FromString(Label));
  }
  Section(TEXT("Active elements"),R.ActiveElements);
  Section(TEXT("Dynamic elements"),R.DynamicElements);
  Section(TEXT("Constant elements"),R.ConstantElements);
  Section(TEXT("Countermeasures"),R.Countermeasures);
  Section(TEXT("Lore"),R.SupplementaryContent.Entries);
 }

 void Images(SVerticalBox& Box,const FDnd5eTrapHazardRecord& R,const FString& Root)
 {
  if (!R.SupplementaryContent.Images.IsEmpty())
  {
   Heading(Box,TEXT("Artwork"));
   Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(R.SupplementaryContent.Images,Root)];
  }
  else if (R.SupplementaryImagesHint==EDnd5eDataAvailability::Present)
  { Text(Box,FText::FromString(TEXT("Artwork declared. Check the supplementary dataset and reload."))); }
  else { Text(Box,FText::FromString(TEXT("No artwork is declared for this selection."))); }
 }
}
