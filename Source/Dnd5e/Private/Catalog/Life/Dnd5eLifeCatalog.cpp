// Developed by Neko Creative Technologies
#include "Catalog/Life/Dnd5eLifeCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Life
{
 static bool ValidSections(const FDnd5eLifeRecord& Record)
 {
  const auto& Id=Record.Header.RecordId;
  const auto Subject=SubjectCategory(Id.Category);
  if (Record.bHasSubject!=Subject.IsValid()||Record.Sections.IsEmpty()) { return false; }
  if (Record.bHasSubject)
  {
   const auto& S=Record.Subject;
   if (S.Category!=Subject||!S.bHasSource||S.SourceId!=Record.Identity.SourceId||
       S.Name!=SubjectName(Record.Identity)||S.Qualifier.IsValid()) { return false; }
  }
  else if (Record.Subject.Category.IsValid()||!Record.Subject.Name.IsEmpty()||Record.Subject.bHasSource||
           !Record.Subject.SourceId.IsEmpty()||Record.Subject.Qualifier.IsValid()) { return false; }
  if ((Id.Category==Trinkets||Id.Category==BackgroundHistory)&&Record.Sections.Num()!=1) { return false; }
  TSet<FString> Labels;
  for (int32 I=0;I<Record.Sections.Num();++I)
  {
   const auto& Group=Record.Sections[I];
   if (Group.Label.TrimStartAndEnd().IsEmpty()||Group.Entries.IsEmpty()||Group.Maximum<1||Group.Maximum>10000||
       Group.bReasons!=(Subject.IsValid()&&I==0)) { return false; }
   if (!Group.bReasons)
   {
    const FString Key=Group.Label.TrimStartAndEnd().ToLower();
    if (Labels.Contains(Key)) { return false; }
    Labels.Add(Key);
   }
   const bool bNames=Id.Category==NameTable;
   if (bNames)
   {
    if (Group.DiceExpression!=FString::Printf(TEXT("d%d"),Group.Maximum)||Group.Maximum<2) { return false; }
   }
   else if (!Group.DiceExpression.IsEmpty()||Group.Maximum!=Group.Entries.Num()) { return false; }
   int32 Next=1;
   for (const auto& Entry:Group.Entries)
   {
    if (Entry.Minimum!=Next||Entry.Maximum<Next||Entry.Maximum>Group.Maximum||
        (!bNames&&Entry.Maximum!=Next)||(Entry.bPercentileZero&&(!bNames||Entry.Maximum!=100||Group.Maximum!=100))||
        Entry.Result.IsEmpty()||!Dnd5e::OptionValidation::Inlines(Id,Entry.Result)) { return false; }
    Next=Entry.Maximum+1;
   }
   if (Next!=Group.Maximum+1) { return false; }
  }
  return true;
 }
}

bool FDnd5eLifeCatalog::ReplaceRecords(const TArray<FDnd5eLifeRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Life.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Life record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Life::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate life identity.")); }
  if (!Dnd5e::Life::ValidSections(R)) { return Fail(TEXT("Invalid life subject, section or roll range.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eLifeCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eLifeRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eLifeCatalog::QueryIds(const FString& Namespace) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if (Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eLifeCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 if (!Dnd5e::Life::IsCategory(S.Category)) { Candidates.Reset();return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,S.Category,Dnd5e::Life::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eLifeCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eLifeRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 const auto Category=Ref.bHasTargetRecordId?Ref.TargetRecordId.Category:Ref.TargetSelector.Category;
 if ((Ref.bHasTargetRecordId||Ref.bHasTargetSelector)&&!Dnd5e::Life::IsCategory(Category))
 {
  Out={};
  Candidates.Reset();
  return EDnd5eOptionMatchStatus::UnsupportedCategory;
 }
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Category,Dnd5e::Life::TryMakeId,*this);
}
