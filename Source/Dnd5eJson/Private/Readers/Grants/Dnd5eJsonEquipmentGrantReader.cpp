// Developed by Neko Creative Technologies
#include "Readers/Grants/Dnd5eJsonGrantReaderInternal.h"
#include "Readers/Grants/Dnd5eJsonGrantValueInternal.h"

namespace
{
 using namespace Dnd5eJsonReader;
 using namespace Dnd5eJsonReader::GrantValues;
 bool ItemUid(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eRecordSelector& Out,FReadState& S)
 {
  FString Uid;if (!Text(V,At,Uid,S)) { return false; } TArray<FString> Parts;Uid.ParseIntoArray(Parts,TEXT("|"),false);
  if (Parts.IsEmpty()||Parts.Num()>2||!ValidateIdentityText(Parts[0],At,S)) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Expected an item name with optional publication.")); }
  Out.Category=Dnd5e::Category::Item;Out.Name=Parts[0];Out.bHasSource=Parts.Num()==2&&!Parts[1].IsEmpty();
  if (Out.bHasSource) { if (!ValidateIdentityText(Parts[1],At,S)) { return false; } Out.SourceId=Parts[1]; } return true;
 }
 bool EquipmentItem(const TSharedPtr<FJsonValue>& V,const FString& At,FDnd5eEquipmentGrant& Out,FReadState& S)
 {
  if (!Metadata(V,At,Out.Metadata,S)) { return false; }
  if (V->Type==EJson::String) { Out.Kind=EDnd5eEquipmentGrantKind::Item;return ItemUid(V,At,Out.Item,S); }
  TSharedPtr<FJsonObject> O;
  if (!RequireObject(V,At,O,S)||!CheckAllowedKeys(*O,{TEXT("item"),TEXT("equipmentType"),TEXT("equipmentTypes"),TEXT("value"),TEXT("special"),TEXT("quantity"),TEXT("displayName"),TEXT("containsValue"),TEXT("worthValue")},At,S)) { return false; }
  int32 Kinds=0;for (const TCHAR* K:{TEXT("item"),TEXT("equipmentType"),TEXT("equipmentTypes"),TEXT("value"),TEXT("special")}) { if (FindExactField(*O,K)) { ++Kinds; } }
  if (Kinds!=1) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("An equipment entry must declare exactly one grant kind.")); }
  if (const auto Q=FindExactField(*O,TEXT("quantity"))) { if (!Int(Q,AppendPointer(At,TEXT("quantity")),1,MAX_int32,Out.Quantity,S)) { return false; } }
  if (const auto Label=FindExactField(*O,TEXT("displayName"))) { if (!Text(Label,AppendPointer(At,TEXT("displayName")),Out.DisplayName,S)) { return false; } }
  for (const TCHAR* Field:{TEXT("containsValue"),TEXT("worthValue")})
  {
   if (const auto Amount=FindExactField(*O,Field))
   {
    FDnd5eMoney Money;Money.Currency=EDnd5eCurrency::Copper;
    if (!ReadNonnegativeNumber(Amount,AppendPointer(At,Field),Money.Amount,S)) { return false; }
    (FCString::Strcmp(Field,TEXT("containsValue"))==0?Out.ContainedMoney:Out.Worth).Add(MoveTemp(Money));
   }
  }
  if (const auto Item=FindExactField(*O,TEXT("item"))) { Out.Kind=EDnd5eEquipmentGrantKind::Item;return ItemUid(Item,AppendPointer(At,TEXT("item")),Out.Item,S); }
  if (const auto Value=FindExactField(*O,TEXT("value")))
  {
   if (FindExactField(*O,TEXT("quantity"))) { return Fail(S,Codes::InvalidFieldValue,At,TEXT("Currency amounts cannot also declare an equipment quantity.")); }
   Out.Kind=EDnd5eEquipmentGrantKind::Money;FDnd5eMoney Money;Money.Currency=EDnd5eCurrency::Copper;
   if (!ReadNonnegativeNumber(Value,AppendPointer(At,TEXT("value")),Money.Amount,S)) { return false; } Out.Money.Add(MoveTemp(Money));return true;
  }
  if (const auto Special=FindExactField(*O,TEXT("special")))
  { Out.Kind=EDnd5eEquipmentGrantKind::Special;return Text(Special,AppendPointer(At,TEXT("special")),Out.SpecialText,S); }
  Out.Kind=EDnd5eEquipmentGrantKind::CategoryChoice;
  if (const auto Type=FindExactField(*O,TEXT("equipmentType")))
  { FString T;if (!Text(Type,AppendPointer(At,TEXT("equipmentType")),T,S)) { return false; } Out.EquipmentTypes.Add(MoveTemp(T)); }
  else
  {
   const TArray<TSharedPtr<FJsonValue>>* A=nullptr;const FString P=AppendPointer(At,TEXT("equipmentTypes"));
   if (!RequireArray(FindExactField(*O,TEXT("equipmentTypes")),P,A,S)) { return false; }
   if (A->IsEmpty()||A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Expected 1 to 1024 equipment categories.")); }
   for (int32 I=0;I<A->Num();++I)
   { FString T;if (!Text((*A)[I],AppendPointer(P,FString::FromInt(I)),T,S)) { return false; } if (Out.EquipmentTypes.Contains(T)) { return Fail(S,Codes::InvalidFieldValue,P,TEXT("Duplicate equipment category.")); } Out.EquipmentTypes.Add(MoveTemp(T)); }
  } return true;
 }
}
namespace Dnd5eJsonReader
{
 using namespace GrantValues;
 bool ReadStartingEquipment(const TSharedPtr<FJsonValue>& Value,const FString& At,FDnd5eStartingEquipment& Out,FReadState& S)
 {
  TSharedPtr<FJsonObject> O;
  if (!RequireObject(Value,At,O,S)||!CheckAllowedKeys(*O,{TEXT("additionalFromBackground"),TEXT("default"),TEXT("entries"),TEXT("goldAlternative"),TEXT("defaultData")},At,S)||!Metadata(Value,At,Out.Metadata,S)) { return false; }
  Out.bHasAdditionalFromBackground=FindExactField(*O,TEXT("additionalFromBackground")).IsValid();
  if (!ReadOptionalBool(*O,TEXT("additionalFromBackground"),At,Out.bAdditionalFromBackground,S)) { return false; }
  if (const auto Default=FindExactField(*O,TEXT("default"))) { if (!ReadBlocks(Default,AppendPointer(At,TEXT("default")),Out.DefaultDescription,S)) { return false; } }
  if (const auto Entries=FindExactField(*O,TEXT("entries"))) { if (!ReadBlocks(Entries,AppendPointer(At,TEXT("entries")),Out.Entries,S)) { return false; } }
  if (const auto Gold=FindExactField(*O,TEXT("goldAlternative")))
  {
   FString T;if (!Text(Gold,AppendPointer(At,TEXT("goldAlternative")),T,S)||!ReadInlines(T,AppendPointer(At,TEXT("goldAlternative")),Out.GoldAlternative,S)) { return false; }
   Out.bHasGoldAlternative=true;Out.AlternativeCurrency=EDnd5eCurrency::Gold;
  }
  const auto Data=FindExactField(*O,TEXT("defaultData"));
  return !Data||ReadEquipmentChoices(Data,AppendPointer(At,TEXT("defaultData")),Out,S);
 }
 bool ReadEquipmentChoices(const TSharedPtr<FJsonValue>& Data,const FString& P,FDnd5eStartingEquipment& Out,FReadState& S)
 {
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if (!RequireArray(Data,P,A,S)) { return false; }
   if (A->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,P,TEXT("Too many equipment groups.")); }
   for (int32 I=0;I<A->Num();++I)
   {
    const FString Q=AppendPointer(P,FString::FromInt(I));TSharedPtr<FJsonObject> Group;FDnd5eEquipmentChoice Choice;
    if (!RequireObject((*A)[I],Q,Group,S)||!Metadata((*A)[I],Q,Choice.Metadata,S)) { return false; }
    const auto Labels=Keys(*Group);
    if (Labels.IsEmpty()||Labels.Num()>1024||(Labels.Contains(TEXT("_"))&&Labels.Num()!=1)) { return Fail(S,Codes::InvalidFieldValue,Q,TEXT("An equipment group is either unconditional or a set of alternatives.")); }
    Choice.bChoose=!Labels.Contains(TEXT("_"));
    for (const auto& K:Labels)
    {
     if (K.TrimStartAndEnd().IsEmpty()) { return Fail(S,Codes::InvalidFieldValue,Q,TEXT("Empty equipment bundle label.")); }
     FDnd5eEquipmentBundle Bundle;Bundle.Label=K;const FString B=AppendPointer(Q,K);const auto V=FindExactField(*Group,*K);const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
     if (!RequireArray(V,B,Items,S)||!Metadata(V,B,Bundle.Metadata,S)) { return false; }
     if (Items->IsEmpty()||Items->Num()>1024) { return Fail(S,Codes::ResourceLimitExceeded,B,TEXT("Expected 1 to 1024 bundled grants.")); }
     for (int32 J=0;J<Items->Num();++J) { FDnd5eEquipmentGrant Item;if (!EquipmentItem((*Items)[J],AppendPointer(B,FString::FromInt(J)),Item,S)) { return false; } Bundle.Items.Add(MoveTemp(Item)); }
     Choice.Options.Add(MoveTemp(Bundle));
    }
    Out.Choices.Add(MoveTemp(Choice));
   }
  return true;
 }
}
