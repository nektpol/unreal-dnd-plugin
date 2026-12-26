// Developed by Neko Creative Technologies
#include "Encounter/Dnd5eEncounterLibrary.h"
#include "Dnd5eTags.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5ePublicationLookup.h"

namespace Dnd5e::Encounter
{
 UE_DEFINE_GAMEPLAY_TAG_COMMENT(Publication,"Dnd5e.Category.Encounter","Random encounter tables");

 bool DiceBounds(const FString& Expression,int32& Minimum,int32& Maximum)
 {
  Minimum=Maximum=0;
  if (Expression.IsEmpty()||Expression.Len()>64) { return false; }
  int32 At=0,Low=0,High=0;
  const auto Digits=[&](int32& Number)
  {
   Number=0;
   while (At<Expression.Len()&&FChar::IsDigit(Expression[At]))
   {
    Number=Number*10+(Expression[At++]-TEXT('0'));
    if (Number>10000) { return false; }
   }
   return Number>0;
  };
  for (;;)
  {
   int32 Count=1,Sides=0;
   if (At>=Expression.Len()) { return false; }
   if (Expression[At]!=TEXT('d')&&!Digits(Count)) { return false; }
   if (At>=Expression.Len()||Expression[At++]!=TEXT('d')||!Digits(Sides)||Sides<2) { return false; }
   Low+=Count;
   High+=Count*Sides;
   if (High>10000) { return false; }
   if (At==Expression.Len()) { break; }
   while (At<Expression.Len()&&Expression[At]==TEXT(' ')) { ++At; }
   if (At>=Expression.Len()||Expression[At++]!=TEXT('+')) { return false; }
   while (At<Expression.Len()&&Expression[At]==TEXT(' ')) { ++At; }
  }
  Minimum=Low;
  Maximum=High;
  return true;
 }

 bool TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
 {
  Out={};
  if (Selector.Category!=Publication) { return false; }
  return Dnd5e::PublicationLookup::MakeId(Namespace,Selector,Out,Selector.Category,TEXT("dnd5e:encounter:v1:"));
 }

}

bool UDnd5eEncounterLibrary::FindEncounterRow(const FDnd5eEncounterTable& Table,int32 Roll,FDnd5eEncounterRow& Out)
{
 Out={};
 if (Roll<Table.RollMinimum||Roll>Table.RollMaximum) { return false; }
 for (const auto& Row:Table.Rows)
 {
  if (Roll>=Row.Minimum&&Roll<=Row.Maximum) { Out=Row;return true; }
 }
 return false;
}

TArray<int32> UDnd5eEncounterLibrary::FindEncounterTables(const FDnd5eEncounterRecord& Record,int32 Level)
{
 TArray<int32> Indices;
 if (Level<1||Level>20) { return Indices; }
 for (int32 I=0;I<Record.Tables.Num();++I)
 {
  const auto& Table=Record.Tables[I];
  if (Table.MinLevel==-1||(Level>=Table.MinLevel&&Level<=Table.MaxLevel)) { Indices.Add(I); }
 }
 return Indices;
}

bool UDnd5eEncounterLibrary::CollectEncounterReferences(const FDnd5eEncounterRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 Occurrences.Reset();Diagnostics.Reset();
 FDnd5eRecordId Id;
 if (!Dnd5e::Encounter::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid encounter identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 for (int32 I=0;I<Owner.Tables.Num();++I)
 {
  const auto& Table=Owner.Tables[I];
  const FString Prefix=FString::Printf(TEXT("/Tables/%d"),I);
  for (int32 J=0;J<Table.Rows.Num();++J)
  {
   const auto& Row=Table.Rows[J];
   const FString Path=Prefix+FString::Printf(TEXT("/Rows/%d"),J);
   if (!Inlines(Owner,Row.Result,Path+TEXT("/Result"),Out,Diagnostics)||
       !Inlines(Owner,Row.Attitude,Path+TEXT("/Attitude"),Out,Diagnostics)) { return false; }
  }
  for (int32 J=0;J<Table.Footnotes.Num();++J)
  {
   if (!Inlines(Owner,Table.Footnotes[J].Text,Prefix+FString::Printf(TEXT("/Footnotes/%d/Text"),J),Out,Diagnostics)) { return false; }
  }
 }
 Occurrences=MoveTemp(Out);
 return true;
}

TArray<FDnd5eRecordId> UDnd5eEncounterLibrary::FindEncounterCreatures(const UDnd5eCreatureCatalogObject* Bestiary,const FDnd5eRecordSelector& Target)
{
 if (!IsValid(Bestiary)||Target.Category!=Dnd5e::Category::Creature||Target.Name.TrimStartAndEnd().IsEmpty()||
     Target.Qualifier.IsValid()||(Target.bHasSource&&Target.SourceId.TrimStartAndEnd().IsEmpty())) { return {}; }
 FDnd5eCreatureQuery Query;
 Query.Name=Target.Name;
 // The encounter format uses the 2014 Monster Manual for a missing creature publication.
 Query.SourceId=Target.bHasSource?Target.SourceId:TEXT("MM");
 return Bestiary->QueryCreatureIds(Query);
}
