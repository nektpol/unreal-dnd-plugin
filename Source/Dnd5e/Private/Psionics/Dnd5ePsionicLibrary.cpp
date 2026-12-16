// Developed by Neko Creative Technologies
#include "Psionics/Dnd5ePsionicLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Psionics::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Dnd5e::Category::Psionic,TEXT("dnd5e:psionic:v1:"));
}

bool UDnd5ePsionicLibrary::CollectPsionicReferences(const FDnd5ePsionic& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Psionics::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid psionic identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Blocks(Owner,Owner.Description,TEXT("/Description"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Focus,TEXT("/Focus"),Out,Diagnostics)) { return false; }
 for (int32 I=0;I<Owner.Modes.Num();++I)
 {
  const auto& Mode=Owner.Modes[I];
  const FString Path=FString::Printf(TEXT("/Modes/%d"),I);
  if (!Blocks(Owner,Mode.Effect.Description,Path+TEXT("/Effect/Description"),Out,Diagnostics)) { return false; }
  for (int32 J=0;J<Mode.Submodes.Num();++J)
  {
   const FString Subpath=Path+FString::Printf(TEXT("/Submodes/%d/Description"),J);
   if (!Blocks(Owner,Mode.Submodes[J].Description,Subpath,Out,Diagnostics)) { return false; }
  }
 }
 Occurrences=MoveTemp(Out);return true;
}
