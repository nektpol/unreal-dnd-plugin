// Developed by Neko Creative Technologies
#include "Catalog/Psionics/Dnd5ePsionicCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"

namespace Dnd5e::Psionics
{
 bool ValidDescription(const FDnd5eRecordId& Id,const TArray<FDnd5eContentBlock>& Blocks)
 { return !Blocks.IsEmpty()&&UDnd5eContentValidationLibrary::ValidateContent(Id,Blocks).bValid; }

 bool ValidEffect(const FDnd5eRecordId& Id,const FDnd5ePsionicEffect& Effect,bool bGrouping)
 {
  if (Effect.Name.TrimStartAndEnd().IsEmpty()||!ValidDescription(Id,Effect.Description)) { return false; }
  if (Effect.bHasCost)
  {
   if (Effect.MinCost<1||Effect.MaxCost<Effect.MinCost) { return false; }
  }
  else if (!bGrouping||Effect.MinCost!=0||Effect.MaxCost!=0) { return false; }
  const auto& Time=Effect.ConcentrationDuration;
  if (!Effect.bRequiresConcentration) { return Time.Unit==EDnd5eTimeUnit::Unspecified&&Time.Amount.Kind==EDnd5eNumberKind::Unspecified; }
  return Time.Amount.Kind==EDnd5eNumberKind::Integer&&Time.Amount.Integer>0&&
   (Time.Unit==EDnd5eTimeUnit::Round||Time.Unit==EDnd5eTimeUnit::Minute||Time.Unit==EDnd5eTimeUnit::Hour);
 }
}

bool FDnd5ePsionicCatalog::ReplaceRecords(const TArray<FDnd5ePsionic>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Psionics.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Psionic record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Psionics::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate psionic identity.")); }
  if (!Dnd5e::Psionics::ValidDescription(Id,R.Description)) { return Fail(TEXT("Invalid psionic description.")); }
  if (R.Kind==EDnd5ePsionicKind::Talent)
  {
   if (!R.Order.IsEmpty()||!R.Focus.IsEmpty()||!R.Modes.IsEmpty()) { return Fail(TEXT("A talent cannot declare discipline fields.")); }
  }
  else if (R.Kind!=EDnd5ePsionicKind::Discipline||R.Order.TrimStartAndEnd().IsEmpty()||
           !Dnd5e::Psionics::ValidDescription(Id,R.Focus)||R.Modes.IsEmpty()||R.Modes.Num()>1024)
  { return Fail(TEXT("Expected a talent or a discipline with an order, focus and modes.")); }
  for (const auto& Mode:R.Modes)
  {
   if (Mode.Submodes.Num()>1024||!Dnd5e::Psionics::ValidEffect(Id,Mode.Effect,!Mode.Submodes.IsEmpty()))
   { return Fail(TEXT("Invalid psionic mode.")); }
   for (const auto& Submode:Mode.Submodes)
   {
    if (!Dnd5e::Psionics::ValidEffect(Id,Submode,false)) { return Fail(TEXT("Invalid psionic submode.")); }
   }
  }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5ePsionicCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5ePsionic& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5ePsionicCatalog::QueryIds(const FString& Namespace,EDnd5ePsionicKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5ePsionicKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5ePsionicCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,Dnd5e::Category::Psionic,Dnd5e::Psionics::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5ePsionicCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5ePsionic& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Dnd5e::Category::Psionic,Dnd5e::Psionics::TryMakeId,*this);
}
