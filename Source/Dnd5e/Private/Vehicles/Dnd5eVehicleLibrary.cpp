// Developed by Neko Creative Technologies
#include "Vehicles/Dnd5eVehicleLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Vehicles::IsCategory(FGameplayTag Category)
{
 return Category==Dnd5e::Category::Vehicle||Category==Dnd5e::Category::VehicleUpgrade;
}

bool Dnd5e::Vehicles::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 Out={};
 if (!IsCategory(Selector.Category)) { return false; }
 const TCHAR* Prefix=Selector.Category==Dnd5e::Category::Vehicle?TEXT("dnd5e:vehicle:v1:"):TEXT("dnd5e:vehicle-upgrade:v1:");
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Selector.Category,Prefix);
}

bool UDnd5eVehicleLibrary::CollectVehicleReferences(const FDnd5eVehicleRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Vehicles::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid vehicle or upgrade identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 const auto Collect=[&](const TArray<FDnd5eContentBlock>& Values,const FString& Path)
 { return Values.IsEmpty()||Blocks(Owner,Values,Path,Out,Diagnostics); };
 const auto Inline=[&](const TArray<FDnd5eInlineContent>& Values,const FString& Path)
 { return Inlines(Owner,Values,Path,Out,Diagnostics); };
 if (!Inline(Owner.CargoNote,TEXT("/CargoNote"))||!Inline(Owner.CrewNote,TEXT("/CrewNote"))||
     !Collect(Owner.Description,TEXT("/Description"))||!Collect(Owner.Traits,TEXT("/Traits"))||
     !Collect(Owner.Actions,TEXT("/Actions"))||!Collect(Owner.ActionStations,TEXT("/ActionStations"))||
     !Collect(Owner.Reactions,TEXT("/Reactions"))||!Collect(Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"))||
     !Collect(Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"))) { return false; }
 for (int32 I=0;I<Owner.Travel.Num();++I)
 {
  if (!Inline(Owner.Travel[I].Condition,FString::Printf(TEXT("/Travel/%d/Condition"),I))) { return false; }
 }
 for (int32 I=0;I<Owner.Components.Num();++I)
 {
  const auto& Part=Owner.Components[I];const FString P=FString::Printf(TEXT("/Components/%d/"),I);
  if (!Inline(Part.Name,P+TEXT("Name"))||!Inline(Part.HitPointNote,P+TEXT("HitPointNote"))||
      !Collect(Part.Description,P+TEXT("Description"))||!Collect(Part.Actions,P+TEXT("Actions"))) { return false; }
  for (int32 J=0;J<Part.Speeds.Num();++J)
  { if (!Collect(Part.Speeds[J].Description,P+FString::Printf(TEXT("Speeds/%d/Description"),J))) { return false; } }
  for (int32 J=0;J<Part.Costs.Num();++J)
  { if (!Inline(Part.Costs[J].Note,P+FString::Printf(TEXT("Costs/%d/Note"),J))) { return false; } }
 }
 const auto Defenses=[&](const FDnd5eCreatureDefenseList& List,const FString& Prefix)
 {
  for (int32 I=0;I<List.Entries.Num();++I)
  {
   const auto& X=List.Entries[I];const FString P=Prefix+TEXT("/Entries/")+FString::FromInt(I);
   if (!Inline(X.Special,P+TEXT("/Special"))||!Inline(X.Note,P+TEXT("/Note"))||!Inline(X.PreNote,P+TEXT("/PreNote"))) { return false; }
  }
  return true;
 };
 if (!Defenses(Owner.DamageImmunities,TEXT("/DamageImmunities"))||!Defenses(Owner.ConditionImmunities,TEXT("/ConditionImmunities"))) { return false; }
 for (int32 I=0;I<Owner.ReprintSelectors.Num();++I)
 {
  const auto& Reprint=Owner.ReprintSelectors[I];FDnd5eRecordId Target;
  const FString P=TEXT("/ReprintSelectors/")+FString::FromInt(I);
  if (Reprint.Category!=Id.Category||!Dnd5e::Vehicles::TryMakeId(Id.DatasetNamespace,Reprint,Target)||Target==Id)
  { return CollectionFailure(Owner,P,TEXT("Expected a source-qualified reprint of the same category."),Diagnostics); }
  if (!Selector(Owner,Reprint,P,TEXT(""),Out,Diagnostics,&Target)) { return false; }
 }
 Occurrences=MoveTemp(Out);return true;
}
