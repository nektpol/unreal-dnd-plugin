// Developed by Neko Creative Technologies
#include "Life/Dnd5eLifeLibrary.h"
#include "Dnd5eTags.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

namespace Dnd5e::Life
{
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(NameTable,"Dnd5e.Category.Life.NameTable","Life history and names: NameTable");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(ClassHistory,"Dnd5e.Category.Life.ClassHistory","Life history and names: ClassHistory");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(BackgroundHistory,"Dnd5e.Category.Life.BackgroundHistory","Life history and names: BackgroundHistory");
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(Trinkets,"Dnd5e.Category.Life.Trinkets","Life history and names: Trinkets");

 bool IsCategory(FGameplayTag Category)
 {
  return Category==NameTable||Category==ClassHistory||Category==BackgroundHistory||Category==Trinkets;
 }

 FString SubjectName(const FDnd5eRecordSelector& Identity)
 {
  // The combined PHB history label points to the base publication record.
  if (Identity.Category==BackgroundHistory&&Identity.SourceId==TEXT("PHB")&&
      Identity.Name==TEXT("Guild Artisan (Guild Merchant)")) { return TEXT("Guild Artisan"); }
  return Identity.Name;
 }

 FGameplayTag SubjectCategory(FGameplayTag Category)
 {
  if (Category==ClassHistory) { return Dnd5e::Category::Class; }
  if (Category==BackgroundHistory) { return Dnd5e::Category::Background; }
  return {};
 }

 bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
 {
  Out={};
  if (!IsCategory(Selector.Category)) { return false; }
  return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Selector.Category,TEXT("dnd5e:life:v1:"));
 }

}

bool UDnd5eLifeLibrary::FindLifeEntry(const FDnd5eLifeSection& Section,int32 Number,FDnd5eLifeEntry& Out)
{
 Out={};
 if (Number<1||Number>Section.Maximum) { return false; }
 for (const auto& Entry:Section.Entries)
 {
  if (Entry.Minimum<=Number&&Number<=Entry.Maximum) { Out=Entry;return true; }
 }
 return false;
}

bool UDnd5eLifeLibrary::CollectLifeReferences(const FDnd5eLifeRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Life::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid life identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 if (Owner.bHasSubject&&!Selector(Owner,Owner.Subject,TEXT("/Subject"),Owner.Subject.Name+TEXT("|")+Owner.Subject.SourceId,Out,Diagnostics)) { return false; }
 for (int32 I=0;I<Owner.Sections.Num();++I)
 {
  const auto& Section=Owner.Sections[I];
  for (int32 J=0;J<Section.Entries.Num();++J)
  {
   const FString Path=FString::Printf(TEXT("/Sections/%d/Entries/%d/Result"),I,J);
   if (!Inlines(Owner,Section.Entries[J].Result,Path,Out,Diagnostics)) { return false; }
  }
 }
 Occurrences=MoveTemp(Out);
 return true;
}
