// Developed by Neko Creative Technologies
#include "Browser/Objects/Dnd5eObjectBrowserDetails.h"
#include "Browser/Bestiary/Dnd5eBestiaryStatBlockText.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserText.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace Dnd5eObjectBrowserDetails
{
 using namespace Dnd5eBrowserContent;
 using namespace Dnd5eBrowserText;

 FString KindLabel(const FDnd5eObjectRecord& R)
 {
  FString Label=TEXT("Object");
  if (R.Kind==EDnd5eObjectKind::SiegeWeapon) { Label=TEXT("Siege weapon"); }
  if (R.Kind==EDnd5eObjectKind::Generic) { Label=TEXT("Generic object"); }
  if (R.bIsNpc) { Label+=TEXT(" (NPC)"); }
  return Label;
 }

 void Field(SVerticalBox& Box,const TCHAR* Title,const FString& Value)
 {
  if (Value.IsEmpty()) { return; }
  Box.AddSlot().AutoHeight().Padding(0,0,0,4)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[SNew(STextBlock).Text(FText::FromString(Title)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10))]
   +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(Value)).AutoWrapText(true)]];
 }

 void StatBlock(SVerticalBox& Box,const FDnd5eObjectRecord& R,const FString& Root)
 {
  using Dnd5eBestiaryStatBlockText::FormatDefenses;
  auto Facts=SNew(SVerticalBox);
  auto Top=SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(1)[Facts];
  Box.AddSlot().AutoHeight().Padding(0,0,0,6)[Top];
  if (auto Art=Dnd5eBrowserArtwork::LoadLocal(R.Token,Root,112))
  {
   Top->AddSlot().AutoWidth().VAlign(VAlign_Top).Padding(12,0,0,0)[SNew(SImage)
    .Image_Lambda([Art](){return &Art->Brush;}).ToolTipText(FText::FromString(R.TokenCredit))];
  }
  TArray<FString> Sizes,Speeds;
  for (const auto Size:R.Sizes) { Sizes.Add(StaticEnum<EDnd5eSize>()->GetNameStringByValue(static_cast<int64>(Size))); }
  const FString SizeLabel=R.bVariableSize?FString(TEXT("Variable size")):FString::Join(Sizes,TEXT(" or "));
  Facts->AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(FText::FromString(SizeLabel+TEXT("  •  ")+KindLabel(R)))
   .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"),11)).ColorAndOpacity(Blue).AutoWrapText(true)];
  const auto Stat=[](const FDnd5eObjectStat& Value){return Value.bHasValue?FString::FromInt(Value.Value):FormatInlines(Value.Special);};
  Field(*Facts,TEXT("Armor Class"),Stat(R.ArmorClass));
  Field(*Facts,TEXT("Hit Points"),Stat(R.HitPoints));
  for (const auto& Speed:R.Speeds)
  {
   const FString Mode=Speed.Mode==TEXT("walk")?FString{}:Speed.Mode+TEXT(" ");
   Speeds.Add(Mode+(Speed.bEqualsWalk?FString(TEXT("equal to walking speed")):FormatDistance(Speed.Distance)));
  }
  Field(*Facts,TEXT("Speed"),FString::Join(Speeds,TEXT(", ")));
  if (!R.Abilities.IsEmpty())
  {
   auto Scores=SNew(SHorizontalBox);
   auto Names=SNew(SHorizontalBox);
   for (const auto& A:R.Abilities)
   {
    const FString Tag=A.Ability.ToString();int32 Dot=INDEX_NONE;Tag.FindLastChar(TEXT('.'),Dot);
    const FString Label=Tag.Mid(Dot+1,3).ToUpper();
    Names->AddSlot().FillWidth(1).HAlign(HAlign_Center)[SNew(STextBlock).Text(FText::FromString(Label)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10))];
    Scores->AddSlot().FillWidth(1).HAlign(HAlign_Center)[SNew(STextBlock).ColorAndOpacity(Blue)
     .Text(FText::FromString(FString::Printf(TEXT("%d (%+d)"),A.Score,A.Score/2-5)))];
   }
   Box.AddSlot().AutoHeight()[Names];Box.AddSlot().AutoHeight().Padding(0,2,0,8)[Scores];
  }
  Field(Box,TEXT("Senses"),FString::Join(R.Senses,TEXT(", ")));
  Field(Box,TEXT("Damage Vulnerabilities"),FormatDefenses(R.DamageVulnerabilities));
  Field(Box,TEXT("Damage Resistances"),FormatDefenses(R.DamageResistances));
  Field(Box,TEXT("Damage Immunities"),FormatDefenses(R.DamageImmunities));
  Field(Box,TEXT("Condition Immunities"),FormatDefenses(R.ConditionImmunities));
  if (!R.Description.IsEmpty()) { Heading(Box,TEXT("Description"));Content(Box,R.Description); }
  if (!R.Actions.IsEmpty()) { Heading(Box,TEXT("Actions")); }
  for (const auto& A:R.Actions)
  {
   Box.AddSlot().AutoHeight().Padding(0,4,0,3)[SNew(STextBlock).Text(FText::FromString(FormatInlines(A.Name)))
    .Font(FCoreStyle::GetDefaultFontStyle(TEXT("BoldItalic"),11)).AutoWrapText(true)];
   if (A.AttackMode.IsValid())
   {
    const TCHAR* Mode=A.AttackMode==Dnd5e::Attack::Mode::Melee?TEXT("Melee Weapon Attack"):TEXT("Ranged Weapon Attack");
    Field(Box,Mode,FormatDescription(A.AttackEntries).ToString());
    Field(Box,TEXT("Hit"),FormatDescription(A.HitEntries).ToString());
   }
   else { Content(Box,A.Description); }
  }
  if (!R.SupplementaryContent.Entries.IsEmpty()) { Heading(Box,TEXT("Lore"));Content(Box,R.SupplementaryContent.Entries); }
 }

 void Images(SVerticalBox& Box,const FDnd5eObjectRecord& R,const FString& Root)
 {
  const auto Show=[&](const FDnd5eMediaReference& Token)
  {
   if (auto Art=Dnd5eBrowserArtwork::LoadLocal(Token,Root,260))
   {
    Box.AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,8)[SNew(SImage)
     .Image_Lambda([Art](){return &Art->Brush;}).ToolTipText(FText::FromString(Token.RelativePath))];
   }
   else { Text(Box,FText::FromString(TEXT("Local token unavailable: ")+Token.RelativePath)); }
  };
  if (R.Token.Kind!=EDnd5eMediaReferenceKind::Unspecified)
  {
   Heading(Box,R.bCustomToken?TEXT("Custom token"):TEXT("Token"));Show(R.Token);Field(Box,TEXT("Credit"),R.TokenCredit);
  }
  if (!R.AlternateTokens.IsEmpty())
  {
   Heading(Box,TEXT("Alternate tokens"));
   for (int32 I=0;I<FMath::Min(8,R.AlternateTokens.Num());++I) { Show(R.AlternateTokens[I]); }
   if (R.AlternateTokens.Num()>8) { Text(Box,FText::FromString(TEXT("More token paths are available in Typed details."))); }
  }
  if (!R.SupplementaryContent.Images.IsEmpty())
  {
   Heading(Box,TEXT("Artwork"));
   Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(R.SupplementaryContent.Images,Root)];
  }
  else if (R.SupplementaryImagesHint==EDnd5eDataAvailability::Present)
  { Text(Box,FText::FromString(TEXT("Include supplementary data to load the artwork."))); }
  else if (R.Token.Kind==EDnd5eMediaReferenceKind::Unspecified&&R.AlternateTokens.IsEmpty())
  { Text(Box,FText::FromString(TEXT("No artwork is declared for this selection."))); }
 }
}
