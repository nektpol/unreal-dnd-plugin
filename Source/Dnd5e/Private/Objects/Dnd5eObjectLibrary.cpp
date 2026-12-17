// Developed by Neko Creative Technologies
#include "Objects/Dnd5eObjectLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Objects::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Dnd5e::Category::Object,TEXT("dnd5e:object:v1:"));
}

bool UDnd5eObjectLibrary::CollectObjectReferences(const FDnd5eObjectRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Objects::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid object identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Blocks(Owner,Owner.Description,TEXT("/Description"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"),Out,Diagnostics)||
     !Inlines(Owner,Owner.ArmorClass.Special,TEXT("/ArmorClass/Special"),Out,Diagnostics)||
     !Inlines(Owner,Owner.HitPoints.Special,TEXT("/HitPoints/Special"),Out,Diagnostics)) { return false; }
 const auto Defenses=[&](const FDnd5eCreatureDefenseList& List,const FString& Prefix)
 {
  for (int32 I=0;I<List.Entries.Num();++I)
  {
   const auto& X=List.Entries[I];const FString P=Prefix+TEXT("/Entries/")+FString::FromInt(I);
   if (!Inlines(Owner,X.Special,P+TEXT("/Special"),Out,Diagnostics)||!Inlines(Owner,X.PreNote,P+TEXT("/PreNote"),Out,Diagnostics)||
       !Inlines(Owner,X.Note,P+TEXT("/Note"),Out,Diagnostics)) { return false; }
  }
  return true;
 };
 if (!Defenses(Owner.DamageVulnerabilities,TEXT("/DamageVulnerabilities"))||!Defenses(Owner.DamageResistances,TEXT("/DamageResistances"))||
     !Defenses(Owner.DamageImmunities,TEXT("/DamageImmunities"))||!Defenses(Owner.ConditionImmunities,TEXT("/ConditionImmunities"))) { return false; }
 for (int32 I=0;I<Owner.Actions.Num();++I)
 {
  const auto& Action=Owner.Actions[I];const FString P=TEXT("/Actions/")+FString::FromInt(I);
  if (!Inlines(Owner,Action.Name,P+TEXT("/Name"),Out,Diagnostics)||!Blocks(Owner,Action.Description,P+TEXT("/Description"),Out,Diagnostics)||
      !Blocks(Owner,Action.AttackEntries,P+TEXT("/AttackEntries"),Out,Diagnostics)||!Blocks(Owner,Action.HitEntries,P+TEXT("/HitEntries"),Out,Diagnostics)) { return false; }
 }
 for (int32 I=0;I<Owner.ReprintSelectors.Num();++I)
 {
  const auto& Reprint=Owner.ReprintSelectors[I];FDnd5eRecordId Target;
  const FString P=TEXT("/ReprintSelectors/")+FString::FromInt(I);
  if (!Dnd5e::Objects::TryMakeId(Id.DatasetNamespace,Reprint,Target))
  { return CollectionFailure(Owner,P,TEXT("Expected a source-qualified object reprint."),Diagnostics); }
  if (!Selector(Owner,Reprint,P,TEXT(""),Out,Diagnostics,&Target)) { return false; }
 }
 Occurrences=MoveTemp(Out);return true;
}
