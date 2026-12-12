// Developed by Neko Creative Technologies
#include "Grants/Dnd5eEquipmentGrant.h"
#include "Records/Dnd5eIdentityInternal.h"
#include "Dnd5eTags.h"

namespace Dnd5e::Grants
{
 bool ValidateEquipment(const FDnd5eStartingEquipment& V)
 {
  if (V.Choices.Num()>1024||(!V.bHasAdditionalFromBackground&&V.bAdditionalFromBackground)) { return false; }
  if (V.bHasGoldAlternative)
  { if (V.GoldAlternative.IsEmpty()||V.AlternativeCurrency!=EDnd5eCurrency::Gold) { return false; } }
  else if (!V.GoldAlternative.IsEmpty()||V.AlternativeCurrency!=EDnd5eCurrency::Unspecified) { return false; }
  for (const auto& Group:V.Choices)
  {
   if (Group.Options.IsEmpty()||Group.Options.Num()>1024||(!Group.bChoose&&(Group.Options.Num()!=1||Group.Options[0].Label!=TEXT("_")))) { return false; }
   TSet<FString> Labels;
   for (const auto& Bundle:Group.Options)
   {
    if (Bundle.Label.TrimStartAndEnd().IsEmpty()||Labels.Contains(Bundle.Label)||(Group.bChoose&&Bundle.Label==TEXT("_"))||Bundle.Items.IsEmpty()||Bundle.Items.Num()>1024) { return false; } Labels.Add(Bundle.Label);
    for (const auto& Item:Bundle.Items)
    {
     if (Item.Quantity<1||Item.Kind<EDnd5eEquipmentGrantKind::Item||Item.Kind>EDnd5eEquipmentGrantKind::Special) { return false; }
     const bool bItem=Item.Kind==EDnd5eEquipmentGrantKind::Item,bMoney=Item.Kind==EDnd5eEquipmentGrantKind::Money,bTypes=Item.Kind==EDnd5eEquipmentGrantKind::CategoryChoice,bSpecial=Item.Kind==EDnd5eEquipmentGrantKind::Special;
     if ((!bItem&&(Item.Item.Category.IsValid()||!Item.Item.Name.IsEmpty()))||(!bMoney&&!Item.Money.IsEmpty())||(!bTypes&&!Item.EquipmentTypes.IsEmpty())||(!bSpecial&&!Item.SpecialText.IsEmpty())) { return false; }
     if (bMoney&&(!Item.ContainedMoney.IsEmpty()||!Item.Worth.IsEmpty()||!Item.DisplayName.IsEmpty())) { return false; }
     for (const auto* Amounts:{&Item.ContainedMoney,&Item.Worth})
     {
      for (const auto& M:*Amounts)
      {
       if (M.Currency<EDnd5eCurrency::Copper||M.Currency>EDnd5eCurrency::Platinum||
        !((M.Amount.Kind==EDnd5eNumberKind::Integer&&M.Amount.Integer>=0)||(M.Amount.Kind==EDnd5eNumberKind::Decimal&&FMath::IsFinite(M.Amount.Decimal)&&M.Amount.Decimal>=0))) { return false; }
      }
     }
     if (bItem)
     {
      FString Normalized;
      if (Item.Item.Category!=Dnd5e::Category::Item||Item.Item.Qualifier.IsValid()||!IdentityInternal::NormalizeIdPart(Item.Item.Name,false,Normalized)||
       (Item.Item.bHasSource&&!IdentityInternal::NormalizeIdPart(Item.Item.SourceId,false,Normalized))) { return false; }
     }
     if (bMoney)
     {
      if (Item.Quantity!=1||Item.Money.IsEmpty()) { return false; }
      for (const auto& M:Item.Money)
      {
       if (M.Currency<EDnd5eCurrency::Copper||M.Currency>EDnd5eCurrency::Platinum||
        !((M.Amount.Kind==EDnd5eNumberKind::Integer&&M.Amount.Integer>=0)||(M.Amount.Kind==EDnd5eNumberKind::Decimal&&FMath::IsFinite(M.Amount.Decimal)&&M.Amount.Decimal>=0))) { return false; }
      }
     }
     if (bTypes)
     {
      if (Item.EquipmentTypes.IsEmpty()||Item.EquipmentTypes.Num()>1024) { return false; } TSet<FString> Seen;
      for (const auto& T:Item.EquipmentTypes) { if (T.TrimStartAndEnd().IsEmpty()||Seen.Contains(T)) { return false; } Seen.Add(T); }
     }
     if (bSpecial&&Item.SpecialText.TrimStartAndEnd().IsEmpty()) { return false; }
    }
   }
  } return true;
 }
}
