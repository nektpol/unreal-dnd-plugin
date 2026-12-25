// Developed by Neko Creative Technologies
#include "CultsBoons/Dnd5eCultBoonLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::CultsBoons::IsCategory(FGameplayTag Category)
{
 return Category==Dnd5e::Category::Cult||Category==Dnd5e::Category::Boon;
}

bool Dnd5e::CultsBoons::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 Out={};
 if (!IsCategory(Selector.Category)) { return false; }
 const TCHAR* Prefix=Selector.Category==Dnd5e::Category::Cult?TEXT("dnd5e:cult:v1:"):TEXT("dnd5e:boon:v1:");
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Selector.Category,Prefix);
}

bool UDnd5eCultBoonLibrary::CollectCultBoonReferences(const FDnd5eCultBoonRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::CultsBoons::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid cult or boon identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Inlines(Owner,Owner.Goal,TEXT("/Goal"),Out,Diagnostics)||
     !Inlines(Owner,Owner.TypicalCultists,TEXT("/TypicalCultists"),Out,Diagnostics)||
     !Inlines(Owner,Owner.AbilityAdjustment,TEXT("/AbilityAdjustment"),Out,Diagnostics)||
     !Inlines(Owner,Owner.SignatureSpells,TEXT("/SignatureSpells"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Description,TEXT("/Description"),Out,Diagnostics)) { return false; }
 for (int32 I=0;I<Owner.Reprints.Num();++I)
 {
  const auto& Link=Owner.Reprints[I];FDnd5eRecordId Target;
  const FString Path=FString::Printf(TEXT("/Reprints/%d/Target"),I);
  if (!Dnd5e::CultsBoons::TryMakeId(Id.DatasetNamespace,Link.Target,Target)||Target==Id)
  { return CollectionFailure(Owner,Path,TEXT("Expected a source-qualified cult or boon reprint."),Diagnostics); }
  if (!Selector(Owner,Link.Target,Path,Link.SourceUid,Out,Diagnostics,&Target)) { return false; }
 }
 Occurrences=MoveTemp(Out);return true;
}
