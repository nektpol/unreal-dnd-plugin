// Developed by Neko Creative Technologies
#include "Recipes/Dnd5eRecipeLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Recipes::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Dnd5e::Category::Recipe,TEXT("dnd5e:recipe:v1:"));
}

bool UDnd5eRecipeLibrary::CollectRecipeReferences(const FDnd5eRecipeRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Recipes::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid recipe identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (!Inlines(Owner,Owner.Serves.Note,TEXT("/Serves/Note"),Out,Diagnostics)) { return false; }
 for (int32 I=0;I<Owner.Ingredients.Num();++I)
 {
  const auto& Group=Owner.Ingredients[I];
  const FString Path=FString::Printf(TEXT("/Ingredients/%d"),I);
  if (!Inlines(Owner,Group.Heading,Path+TEXT("/Heading"),Out,Diagnostics)) { return false; }
  for (int32 J=0;J<Group.Lines.Num();++J)
  {
   if (!Inlines(Owner,Group.Lines[J].Display,Path+FString::Printf(TEXT("/Lines/%d/Display"),J),Out,Diagnostics)) { return false; }
  }
 }
 for (int32 I=0;I<Owner.Equipment.Num();++I)
 {
  if (!Inlines(Owner,Owner.Equipment[I].Display,FString::Printf(TEXT("/Equipment/%d/Display"),I),Out,Diagnostics)) { return false; }
 }
 if (!Blocks(Owner,Owner.Instructions,TEXT("/Instructions"),Out,Diagnostics)||
     !Blocks(Owner,Owner.CooksNotes,TEXT("/CooksNotes"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"),Out,Diagnostics)) { return false; }
 Occurrences=MoveTemp(Out);return true;
}
