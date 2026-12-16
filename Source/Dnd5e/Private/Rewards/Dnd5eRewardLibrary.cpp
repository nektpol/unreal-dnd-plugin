// Developed by Neko Creative Technologies
#include "Rewards/Dnd5eRewardLibrary.h"
#include "Bastions/Dnd5eFacility.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Rewards::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Dnd5e::Category::Reward,TEXT("dnd5e:reward:v1:"));
}

bool UDnd5eRewardLibrary::CollectRewardReferences(const FDnd5eReward& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Rewards::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid reward identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Blocks(Owner,Owner.Description,TEXT("/Description"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"),Out,Diagnostics)||
     !CollectSpellGrantsAndReprints(Owner,Out,Diagnostics)) { return false; }
 for (int32 I=0;I<Owner.Facilities.Num();++I)
 {
  const auto& Facility=Owner.Facilities[I];
  const FString Path=FString::Printf(TEXT("/Facilities/%d"),I);
  if (Facility.Category!=Dnd5e::Category::Facility) { return CollectionFailure(Owner,Path,TEXT("Expected a facility selector."),Diagnostics); }
  FDnd5eRecordId Target;
  if (Facility.bHasSource&&!Dnd5e::Bastions::TryMakeId(Id.DatasetNamespace,Facility,Target))
  { return CollectionFailure(Owner,Path,TEXT("Invalid qualified facility selector."),Diagnostics); }
  if (!Selector(Owner,Facility,Path,TEXT(""),Out,Diagnostics,Facility.bHasSource?&Target:nullptr)) { return false; }
 }
 Occurrences=MoveTemp(Out);return true;
}
