// Developed by Neko Creative Technologies
#include "Bastions/Dnd5eFacilityLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Bastions::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Dnd5e::Category::Facility,TEXT("dnd5e:facility:v1:"));
}

bool UDnd5eFacilityLibrary::CollectFacilityReferences(const FDnd5eFacility& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Bastions::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid facility identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Blocks(Owner,Owner.Description,TEXT("/Description"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"),Out,Diagnostics)||
     !CollectPrerequisites(Owner,Out,Diagnostics)) { return false; }
 Occurrences=MoveTemp(Out);return true;
}
