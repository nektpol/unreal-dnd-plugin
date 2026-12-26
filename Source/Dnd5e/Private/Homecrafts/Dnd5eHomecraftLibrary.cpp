// Developed by Neko Creative Technologies
#include "Homecrafts/Dnd5eHomecraftLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

bool Dnd5e::Homecrafts::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Dnd5e::Category::Homecraft,TEXT("dnd5e:homecraft:v1:"));
}

bool UDnd5eHomecraftLibrary::CollectHomecraftReferences(const FDnd5eHomecraftRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Homecrafts::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid homecraft identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 for (const auto* Links:{&Owner.RelatedItems,&Owner.RelatedCreatures})
 {
  const FString Prefix=Links==&Owner.RelatedItems?TEXT("/RelatedItems/"):TEXT("/RelatedCreatures/");
  for (int32 I=0;I<Links->Num();++I)
  {
   const auto& Target=(*Links)[I];
   if (!Selector(Owner,Target,Prefix+FString::FromInt(I),Target.Name+TEXT("|")+Target.SourceId,Out,Diagnostics)) { return false; }
  }
 }
 if (!Blocks(Owner,Owner.Yarn,TEXT("/Yarn"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Notions,TEXT("/Notions"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Gauge,TEXT("/Gauge"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Abbreviations,TEXT("/Abbreviations"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Stitches,TEXT("/Stitches"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Notes,TEXT("/Notes"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Instructions,TEXT("/Instructions"),Out,Diagnostics)||
     !Blocks(Owner,Owner.Finishing,TEXT("/Finishing"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Entries,TEXT("/SupplementaryContent/Entries"),Out,Diagnostics)||
     !Blocks(Owner,Owner.SupplementaryContent.Images,TEXT("/SupplementaryContent/Images"),Out,Diagnostics)) { return false; }
 Occurrences=MoveTemp(Out);return true;
}
