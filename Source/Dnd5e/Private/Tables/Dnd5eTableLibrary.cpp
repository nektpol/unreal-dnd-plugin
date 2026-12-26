// Developed by Neko Creative Technologies
#include "Tables/Dnd5eTableLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Tables::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Dnd5e::Category::Table,TEXT("dnd5e:table:v1:"));
}

bool UDnd5eTableLibrary::CollectTableReferences(const FDnd5eTableRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Tables::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid table identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 for (int32 I=0;I<Owner.Tables.Num();++I)
 {
  if (!Blocks(Owner,{Owner.Tables[I].Content},FString::Printf(TEXT("/Tables/%d"),I),Out,Diagnostics)) { return false; }
 }
 for (int32 I=0;I<Owner.Reprints.Num();++I)
 {
  const auto& Target=Owner.Reprints[I];
  FDnd5eRecordId TargetId;
  const FString Path=FString::Printf(TEXT("/Reprints/%d"),I);
  if (!Dnd5e::Tables::TryMakeId(Id.DatasetNamespace,Target,TargetId)||TargetId==Id)
  { return CollectionFailure(Owner,Path,TEXT("Expected a distinct qualified table reprint."),Diagnostics); }
  if (!Selector(Owner,Target,Path,Target.Name+TEXT("|")+Target.SourceId,Out,Diagnostics,&TargetId)) { return false; }
 }
 Occurrences=MoveTemp(Out);
 return true;
}
