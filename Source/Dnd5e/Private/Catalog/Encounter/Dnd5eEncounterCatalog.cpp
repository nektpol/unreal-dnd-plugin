// Developed by Neko Creative Technologies
#include "Catalog/Encounter/Dnd5eEncounterCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Encounter
{
 static bool ValidTables(const FDnd5eEncounterRecord& Record)
 {
  if (Record.Tables.IsEmpty()) { return false; }
  const auto& Id=Record.Header.RecordId;
  for (const auto& Table:Record.Tables)
  {
   int32 Low,High;
   if (!DiceBounds(Table.DiceExpression,Low,High)||Table.RollMinimum!=Low||Table.RollMaximum!=High||
       Table.Rows.IsEmpty()||Table.Rows.Num()>10000||Table.Page < -1||Table.Page==0) { return false; }
   if ((Table.MinLevel!=-1||Table.MaxLevel!=-1)&&(Table.MinLevel<1||Table.MaxLevel<Table.MinLevel||Table.MaxLevel>20)) { return false; }
   int32 Next=Low;
   for (const auto& Row:Table.Rows)
   {
    if (Row.Minimum!=Next||Row.Maximum<Row.Minimum||Row.Maximum>High||
        (Row.bPercentileZero&&(High!=100||Row.Maximum!=100))||
        Row.Result.IsEmpty()||(!Table.bRollAttitude&&!Row.Attitude.IsEmpty())||
        !Dnd5e::OptionValidation::Inlines(Id,Row.Result)||!Dnd5e::OptionValidation::Inlines(Id,Row.Attitude)) { return false; }
    Next=Row.Maximum+1;
   }
   if (Next!=High+1) { return false; }
   for (const auto& Note:Table.Footnotes)
   {
    if (Note.Text.IsEmpty()||!Dnd5e::OptionValidation::Inlines(Id,Note.Text)) { return false; }
   }
  }
  return true;
 }
}

bool FDnd5eEncounterCatalog::ReplaceRecords(const TArray<FDnd5eEncounterRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Encounter.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Encounter record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Encounter::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate encounter identity.")); }
  if (!Dnd5e::Encounter::ValidTables(R)) { return Fail(TEXT("Invalid encounter table or incomplete roll ranges.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eEncounterCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eEncounterRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eEncounterCatalog::QueryIds(const FString& Namespace) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if (Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eEncounterCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 if (S.Category!=Dnd5e::Encounter::Publication) { Candidates.Reset();return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,S.Category,Dnd5e::Encounter::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eEncounterCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eEncounterRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Dnd5e::Encounter::Publication,Dnd5e::Encounter::TryMakeId,*this);
}
