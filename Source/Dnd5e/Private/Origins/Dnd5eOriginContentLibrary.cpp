#include "Origins/Dnd5eOriginContentLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"

bool UDnd5eOriginContentLibrary::CollectOriginReferences(const FDnd5eOriginRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();FDnd5eRecordId Id;
 if (!Dnd5e::Origins::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid origin identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Blocks(Owner,Owner.Description,TEXT("/Description"),Out,Diagnostics)||
  !Blocks(Owner,Owner.Species.SizeDescription,TEXT("/Species/SizeDescription"),Out,Diagnostics)||
  !Blocks(Owner,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Out,Diagnostics)||
  !Blocks(Owner,Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"),Out,Diagnostics)||
  !CollectGrants(Owner,Out,Diagnostics)) { return false; }
 for (int32 I=0;I<Owner.FeatAlternatives.Num();++I)
 {
  const auto& F=Owner.FeatAlternatives[I];
  if (F.Fixed.Category.IsValid()&&!Selector(Owner,F.Fixed,FString::Printf(TEXT("/FeatAlternatives/%d/Fixed"),I),TEXT(""),Out,Diagnostics)) { return false; }
 }
 for (int32 I=0;I<Owner.AbilityIncreases.Num();++I)
 { if (!Inlines(Owner,Owner.AbilityIncreases[I].Display,FString::Printf(TEXT("/AbilityIncreases/%d/Display"),I),Out,Diagnostics)) { return false; } }
 for (int32 I=0;I<Owner.Prerequisites.Num();++I)
 {
  const auto& Group=Owner.Prerequisites[I];
  for (int32 J=0;J<Group.AllOf.Num();++J)
  {
   const auto& Term=Group.AllOf[J];const FString Path=FString::Printf(TEXT("/Prerequisites/%d/AllOf/%d"),I,J);
   if (!Inlines(Owner,Term.Display,Path+TEXT("/Display"),Out,Diagnostics)) { return false; }
   if (Term.Class.Category.IsValid()&&!Selector(Owner,Term.Class,Path+TEXT("/Class"),TEXT(""),Out,Diagnostics)) { return false; }
   if (Term.Subclass.Category.IsValid()&&!Selector(Owner,Term.Subclass,Path+TEXT("/Subclass"),TEXT(""),Out,Diagnostics)) { return false; }
   for (int32 K=0;K<Term.Choices.Num();++K)
   {
    const auto& Choice=Term.Choices[K];const auto P=Path+FString::Printf(TEXT("/Choices/%d"),K);
    if (!Inlines(Owner,Choice.Display,P+TEXT("/Display"),Out,Diagnostics)) { return false; }
    if (Choice.Selector.Category.IsValid()&&!Selector(Owner,Choice.Selector,P+TEXT("/Selector"),TEXT(""),Out,Diagnostics)) { return false; }
   }
  }
 }
 for (const auto& Parent:TArray<TPair<FString,FDnd5eRecordId>>{{TEXT("/ParentSpecies"),Owner.ParentSpecies},{TEXT("/VersionParent"),Owner.VersionParent}})
 {
  if (!Parent.Value.Category.IsValid()) { continue; }
  if (Out.Num()>=Limit||Parent.Value.DatasetNamespace!=Id.DatasetNamespace||Parent.Value.Category!=Id.Category||Parent.Value==Id)
  { return CollectionFailure(Owner,Parent.Key,TEXT("Invalid origin parent."),Diagnostics); }
  auto& Occurrence=Out.AddDefaulted_GetRef();Occurrence.ContentPath=Parent.Key;
  Occurrence.Reference.bHasTargetRecordId=true;Occurrence.Reference.TargetRecordId=Parent.Value;
 }
 Occurrences=MoveTemp(Out);return true;
}
