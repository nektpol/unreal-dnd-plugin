// Developed by Neko Creative Technologies
#include "Rewards/Dnd5eRewardLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5eIdentityInternal.h"

bool Dnd5e::Rewards::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 using namespace Dnd5e::IdentityInternal;
 Out={};
 FString Scope,Name,Source;
 if (Selector.Category!=Dnd5e::Category::Reward||Selector.Qualifier.IsValid()||!Selector.bHasSource||
     !NormalizeIdPart(Namespace,false,Scope)||!NormalizeIdPart(Selector.Name,true,Name)||!NormalizeIdPart(Selector.SourceId,true,Source)) { return false; }
 Out.DatasetNamespace=Scope;Out.Category=Selector.Category;
 Out.SourceKey=TEXT("dnd5e:reward:v1:")+EscapeIdPart(Name)+TEXT("|")+EscapeIdPart(Source);
 return true;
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
  if (!Selector(Owner,Facility,Path,TEXT(""),Out,Diagnostics)) { return false; }
 }
 Occurrences=MoveTemp(Out);return true;
}
