// Developed by Neko Creative Technologies
#include "Catalog/Bastions/Dnd5eFacilityCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Bastions
{
 bool ValidConfiguration(const FDnd5eFacility& R)
 {
  using Space=EDnd5eFacilitySpace;
  using Order=EDnd5eFacilityOrder;
  using Count=EDnd5eHirelingCountKind;
  if (R.Spaces.IsEmpty()||R.Spaces.Num()>3) { return false; }
  TSet<Space> Spaces;
  for (const auto Value:R.Spaces)
  {
   if (Value==Space::Unspecified||Value>Space::Vast||Spaces.Contains(Value)) { return false; }
   Spaces.Add(Value);
  }
  if (R.Kind==EDnd5eFacilityKind::Basic)
  { return R.Level==0&&R.Hirelings.IsEmpty()&&R.Orders.IsEmpty()&&R.Prerequisites.IsEmpty(); }
  if (R.Kind!=EDnd5eFacilityKind::Special||R.Level<1||R.Level>20||R.Orders.IsEmpty()||R.Orders.Num()>6||
      R.Hirelings.IsEmpty()||R.Hirelings.Num()>R.Spaces.Num()) { return false; }
  TSet<Order> Orders;
  for (const auto Value:R.Orders)
  {
   if (Value==Order::Unspecified||Value>Order::Trade||Orders.Contains(Value)) { return false; }
   Orders.Add(Value);
  }
  TSet<Space> Staffed;
  for (const auto& H:R.Hirelings)
  {
   if (H.Count<1||H.Kind==Count::Unspecified||H.Kind>Count::Range||
       (H.Kind==Count::Range?H.Maximum<H.Count:H.Maximum!=0)) { return false; }
   if (H.Space==Space::Unspecified) { return R.Hirelings.Num()==1; }
   if (!Spaces.Contains(H.Space)||Staffed.Contains(H.Space)) { return false; }
   Staffed.Add(H.Space);
  }
  return Staffed.Num()==Spaces.Num();
 }
}

bool FDnd5eFacilityCatalog::ReplaceRecords(const TArray<FDnd5eFacility>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Bastions.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Facility record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Bastions::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate facility identity.")); }
  if (!Dnd5e::Bastions::ValidConfiguration(R)) { return Fail(TEXT("Invalid facility kind, level, spaces, staffing or orders.")); }
  if (!Dnd5e::OptionValidation::ValidatePrerequisites(Id,R.Prerequisites,Fail)) { return false; }
  if (R.Description.IsEmpty()||!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid||
      (!R.bHasSupplementaryContent&&(!R.SupplementaryContent.Entries.IsEmpty()||!R.SupplementaryContent.Images.IsEmpty())))
  { return Fail(TEXT("Invalid facility Content.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eFacilityCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eFacility& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eFacilityCatalog::QueryIds(const FString& Namespace,EDnd5eFacilityKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5eFacilityKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eFacilityCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,Dnd5e::Category::Facility,Dnd5e::Bastions::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eFacilityCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eFacility& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Dnd5e::Category::Facility,Dnd5e::Bastions::TryMakeId,*this);
}
