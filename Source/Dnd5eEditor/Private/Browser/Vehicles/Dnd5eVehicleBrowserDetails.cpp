// Developed by Neko Creative Technologies
#include "Browser/Vehicles/Dnd5eVehicleBrowserDetails.h"
#include "Browser/Bestiary/Dnd5eBestiaryStatBlockText.h"
#include "Browser/Dnd5eBrowserContent.h"
#include "Browser/Dnd5eBrowserMeasurements.h"
#include "Browser/Media/Dnd5eBrowserArtwork.h"
#include "Dnd5eTags.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace Dnd5eVehicleBrowserDetails
{
 using namespace Dnd5eBrowserContent;
 using namespace Dnd5eBrowserText;

 FString KindLabel(const FDnd5eVehicleRecord& R)
 {
  using K=EDnd5eVehicleKind;
  switch (R.Kind)
  {
  case K::Ship:return TEXT("Ship");
  case K::Spelljammer:return TEXT("Spelljammer");
  case K::InfernalWarMachine:return TEXT("Infernal war machine");
  case K::ElementalAirship:return TEXT("Elemental airship");
  case K::Creature:return TEXT("Creature vehicle");
  case K::Object:return TEXT("Object vehicle");
  case K::Upgrade:return TEXT("Vehicle upgrade");
  default:return {};
  }
 }

 template<class T>
 static FString Label(T V)
 {
  return FName::NameToDisplayString(StaticEnum<T>()->GetNameStringByValue(int64(V)),false);
 }

 template<class T>
 static FString Labels(const TArray<T>& Values)
 {
  TArray<FString> Names;
  for (const auto V:Values) { Names.Add(Label(V)); }
  return FString::Join(Names,TEXT(", "));
 }

 static FString Count(int32 N) { return N<0?FString{}:FText::AsNumber(N).ToString(); }

 void Field(SVerticalBox& Box,const TCHAR* Title,const FString& Value)
 {
  if (Value.IsEmpty()) { return; }
  Box.AddSlot().AutoHeight().Padding(0,0,0,4)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)[SNew(STextBlock).Text(FText::FromString(Title)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10))]
   +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(Value)).AutoWrapText(true)]];
 }

 static void Stats(SVerticalBox& Box,const FDnd5eVehicleIntegrity& V)
 {
  FString AC=Count(V.ArmorClass),HP=Count(V.HitPoints);
  if (!V.ArmorSources.IsEmpty()) { AC+=TEXT(" (")+FString::Join(V.ArmorSources,TEXT(", "))+TEXT(")"); }
  if (!V.HitPointFormula.Expression.IsEmpty()) { HP+=TEXT(" (")+V.HitPointFormula.Expression+TEXT(")"); }
  Field(Box,TEXT("Armor Class"),AC);
  Field(Box,TEXT("Hit Points"),HP);
  Field(Box,TEXT("Damage threshold"),Count(V.DamageThreshold));
  Field(Box,TEXT("Mishap threshold"),Count(V.MishapThreshold));
 }

 static void Section(SVerticalBox& Box,const TCHAR* Title,const TArray<FDnd5eContentBlock>& Blocks)
 {
  if (!Blocks.IsEmpty()) { Heading(Box,Title);Content(Box,Blocks); }
 }

 static void Component(SVerticalBox& Box,const FDnd5eVehicleComponent& C)
 {
  FString Title=Label(C.Kind)+TEXT("  •  ")+FormatInlines(C.Name);
  if (C.Count>=0) { Title+=TEXT(" × ")+Count(C.Count); }
  Heading(Box,Title);
  Field(Box,TEXT("Size"),Labels(C.Sizes));
  Field(Box,TEXT("Crew"),Count(C.Crew));
  if (C.bIsControl) { Field(Box,TEXT("Control"),TEXT("Yes")); }
  Stats(Box,C.Integrity);
  Field(Box,TEXT("Hit point note"),FormatInlines(C.HitPointNote));
  for (const auto& Row:C.Costs)
  {
   auto Parts=CostParts(Row.Cost);
   if (!Row.Note.IsEmpty()) { Parts.Add(FormatInlines(Row.Note)); }
   Field(Box,TEXT("Cost"),FString::Join(Parts,TEXT(" — ")));
  }
  for (const auto& Speed:C.Speeds)
  {
   Field(Box,TEXT("Movement"),Speed.Mode);
   Content(Box,Speed.Description);
  }
  if (!C.Description.IsEmpty()) { Content(Box,C.Description); }
  if (!C.Actions.IsEmpty()) { Content(Box,C.Actions); }
 }

 void StatBlock(SVerticalBox& Box,const FDnd5eVehicleRecord& R,const FString& Root)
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
  const FString Size=Labels(R.Sizes);
  const FString Title=Size.IsEmpty()?KindLabel(R):Size+TEXT("  •  ")+KindLabel(R);
  Facts->AddSlot().AutoHeight().Padding(0,0,0,8)[SNew(STextBlock).Text(FText::FromString(Title))
   .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Italic"),11)).ColorAndOpacity(Blue).AutoWrapText(true)];
  Field(*Facts,TEXT("Upgrade type"),Labels(R.UpgradeTypes));
  Field(*Facts,TEXT("Creature type"),R.CreatureType);
  Field(*Facts,TEXT("Terrain"),Labels(R.Terrain));
  TArray<FString> Dimensions;
  for (const auto& D:R.Dimensions) { Dimensions.Add(FormatDistance(D)); }
  Field(*Facts,TEXT("Dimensions"),FString::Join(Dimensions,TEXT(" × ")));
  Field(*Facts,TEXT("Cost"),FString::Join(CostParts(R.Cost),TEXT(", ")));
  Field(*Facts,TEXT("Weight"),FormatWeight(R.Weight));
  Field(*Facts,TEXT("Crew"),(Count(R.Crew)+TEXT(" ")+FormatInlines(R.CrewNote)).TrimStartAndEnd());
  Field(*Facts,TEXT("Passengers"),Count(R.Passengers));
  Field(*Facts,TEXT("Creature capacity"),Count(R.CreatureCapacity));
  Field(*Facts,TEXT("Cargo"),R.CargoNote.IsEmpty()?FormatWeight(R.CargoCapacity):FormatInlines(R.CargoNote));
  TArray<FString> Speeds,Paces;
  for (const auto& Row:R.Travel)
  {
   const FString Mode=Row.bHasMode?Label(Row.Mode)+TEXT(" "):FString{};
   if (Row.Speed.Unit!=EDnd5eDistanceUnit::Unspecified)
   { Speeds.Add((Mode+FormatDistance(Row.Speed)+TEXT(" ")+FormatInlines(Row.Condition)).TrimEnd()); }
   if (Row.MilesPerHour.Kind!=EDnd5eNumberKind::Unspecified) { Paces.Add(Mode+FormatNumber(Row.MilesPerHour)+TEXT(" mph")); }
  }
  if (R.bCanHover) { Speeds.Add(TEXT("hover")); }
  Field(*Facts,TEXT("Speed"),FString::Join(Speeds,TEXT(", ")));
  Field(*Facts,TEXT("Travel pace"),FString::Join(Paces,TEXT(", ")));
  if (R.Kind==EDnd5eVehicleKind::InfernalWarMachine&&R.Integrity.ArmorClass<0)
  {
   const auto* Dex=R.Abilities.FindByPredicate([](const auto& A){return A.Ability==Dnd5e::Ability::Dexterity;});
   if (Dex) { Field(*Facts,TEXT("Armor Class (derived)"),Count(19+Dex->Score/2-5)+TEXT(" (19 while motionless)")); }
  }
  Stats(*Facts,R.Integrity);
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
     .Text(FText::FromString(A.Score==0?FString(TEXT("0")):FString::Printf(TEXT("%d (%+d)"),A.Score,A.Score/2-5)))];
   }
   Box.AddSlot().AutoHeight()[Names];Box.AddSlot().AutoHeight().Padding(0,2,0,8)[Scores];
  }
  Field(Box,TEXT("Damage Immunities"),FormatDefenses(R.DamageImmunities));
  Field(Box,TEXT("Condition Immunities"),FormatDefenses(R.ConditionImmunities));
  Section(Box,TEXT("Description"),R.Description);
  Section(Box,TEXT("Traits"),R.Traits);
  if (!R.ActionThresholds.IsEmpty())
  {
   Heading(Box,TEXT("Actions by minimum crew"));
   for (const auto& Row:R.ActionThresholds)
   { Field(Box,*(Count(Row.MinimumCrew)+TEXT(" crew")),Count(Row.Actions)+(Row.Actions==1?TEXT(" action"):TEXT(" actions"))); }
  }
  Section(Box,TEXT("Actions"),R.Actions);
  Section(Box,TEXT("Reactions"),R.Reactions);
  Section(Box,TEXT("Action stations"),R.ActionStations);
  if (R.Hull.HitPoints>=0||R.Hull.ArmorClass>=0) { Heading(Box,TEXT("Hull"));Stats(Box,R.Hull); }
  for (const auto& C:R.Components) { Component(Box,C); }
  Section(Box,TEXT("Lore"),R.SupplementaryContent.Entries);
 }

 void Images(SVerticalBox& Box,const FDnd5eVehicleRecord& R,const FString& Root)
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
  if (!R.SupplementaryContent.Images.IsEmpty())
  {
   Heading(Box,TEXT("Artwork and deck maps"));
   Box.AddSlot().AutoHeight()[Dnd5eBrowserArtwork::MakeGallery(R.SupplementaryContent.Images,Root)];
  }
  else if (R.SupplementaryImagesHint==EDnd5eDataAvailability::Present)
  { Text(Box,FText::FromString(TEXT("Include supplementary data to load the artwork."))); }
  else if (R.Token.Kind==EDnd5eMediaReferenceKind::Unspecified)
  { Text(Box,FText::FromString(TEXT("No artwork is declared for this selection."))); }
 }
}
