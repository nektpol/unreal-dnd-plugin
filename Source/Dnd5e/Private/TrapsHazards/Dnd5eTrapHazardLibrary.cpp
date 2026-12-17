// Developed by Neko Creative Technologies
#include "TrapsHazards/Dnd5eTrapHazardLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::TrapsHazards::IsCategory(FGameplayTag Category)
{
 return Category==Dnd5e::Category::Trap||Category==Dnd5e::Category::Hazard;
}

bool Dnd5e::TrapsHazards::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 Out={};
 if (!IsCategory(Selector.Category)) { return false; }
 const TCHAR* Prefix=Selector.Category==Dnd5e::Category::Trap?TEXT("dnd5e:trap:v1:"):TEXT("dnd5e:hazard:v1:");
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Selector.Category,Prefix);
}

bool UDnd5eTrapHazardLibrary::CollectTrapHazardReferences(const FDnd5eTrapHazardRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::TrapsHazards::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid trap or hazard identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 const auto Collect=[&](const TArray<FDnd5eContentBlock>& Values,const FString& Path)
 { return Values.IsEmpty()||Blocks(Owner,Values,Path,Out,Diagnostics); };
 if (!Collect(Owner.Description,TEXT("/Description"))||!Collect(Owner.Trigger,TEXT("/Trigger"))||
     !Collect(Owner.Effect,TEXT("/Effect"))||!Inlines(Owner,Owner.InitiativeNote,TEXT("/InitiativeNote"),Out,Diagnostics)||
     !Collect(Owner.ActiveElements,TEXT("/ActiveElements"))||!Collect(Owner.DynamicElements,TEXT("/DynamicElements"))||
     !Collect(Owner.ConstantElements,TEXT("/ConstantElements"))||!Collect(Owner.Countermeasures,TEXT("/Countermeasures"))||
     !Collect(Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"))||
     !Collect(Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"))) { return false; }
 for (int32 I=0;I<Owner.Durations.Num();++I)
 {
  if (!Collect(Owner.Durations[I].Description,FString::Printf(TEXT("/Durations/%d/Description"),I))) { return false; }
 }
 for (int32 I=0;I<Owner.ReprintSelectors.Num();++I)
 {
  const auto& Reprint=Owner.ReprintSelectors[I];FDnd5eRecordId Target;
  const FString P=TEXT("/ReprintSelectors/")+FString::FromInt(I);
  if (Reprint.Category!=Id.Category||!Dnd5e::TrapsHazards::TryMakeId(Id.DatasetNamespace,Reprint,Target)||Target==Id)
  { return CollectionFailure(Owner,P,TEXT("Expected a source-qualified reprint of the same category."),Diagnostics); }
  if (!Selector(Owner,Reprint,P,TEXT(""),Out,Diagnostics,&Target)) { return false; }
 }
 Occurrences=MoveTemp(Out);return true;
}
