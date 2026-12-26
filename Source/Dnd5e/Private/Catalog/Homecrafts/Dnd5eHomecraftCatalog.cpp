// Developed by Neko Creative Technologies
#include "Catalog/Homecrafts/Dnd5eHomecraftCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Options/Dnd5eOptionValidation.h"

namespace Dnd5e::Homecrafts
{
 bool ValidConfiguration(const FDnd5eHomecraftRecord& R)
 {
  if (R.Level==EDnd5eHomecraftLevel::Unspecified||R.Level>EDnd5eHomecraftLevel::Advanced||
      R.PatternType.TrimStartAndEnd().IsEmpty()||R.Designers.IsEmpty()||R.Hooks.IsEmpty()||
      R.Yarn.IsEmpty()||R.Gauge.IsEmpty()||R.Instructions.IsEmpty()) { return false; }
  for (const auto& Designer:R.Designers) { if (Designer.TrimStartAndEnd().IsEmpty()) { return false; } }
  for (const auto& Group:R.Hooks)
  {
   if (Group.Millimeters.IsEmpty()) { return false; }
   for (double Diameter:Group.Millimeters)
   { if (!FMath::IsFinite(Diameter)||Diameter<=0) { return false; } }
  }
  for (const auto& Size:R.Sizes)
  {
   if (Size.Width.Millimeters<=0||Size.Width.Display.IsEmpty()||Size.Height.Millimeters<0||
       (Size.Height.Millimeters==0)!=Size.Height.Display.IsEmpty()) { return false; }
  }
  for (const auto* Links:{&R.RelatedItems,&R.RelatedCreatures})
  {
   const FGameplayTag& Expected=Links==&R.RelatedItems?Dnd5e::Category::Item:Dnd5e::Category::Creature;
   for (const auto& Link:*Links)
   { if (Link.Category!=Expected||!Link.bHasSource||!PublicationLookup::ValidLink(Link)) { return false; } }
  }
  for (const auto* Blocks:{&R.Yarn,&R.Notions,&R.Gauge,&R.Abbreviations,&R.Stitches,&R.Notes,&R.Instructions,&R.Finishing})
  { if (!UDnd5eContentValidationLibrary::ValidateContent(R.Header.RecordId,*Blocks).bValid) { return false; } }
  return true;
 }
}

bool FDnd5eHomecraftCatalog::ReplaceRecords(const TArray<FDnd5eHomecraftRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Homecrafts.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Homecraft record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Homecrafts::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate homecraft identity.")); }
  if (!Dnd5e::Homecrafts::ValidConfiguration(R)) { return Fail(TEXT("Invalid homecraft measurements, links or sections.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid||
      (!R.bHasSupplementaryContent&&(!R.SupplementaryContent.Entries.IsEmpty()||!R.SupplementaryContent.Images.IsEmpty())))
  { return Fail(TEXT("Invalid homecraft Content.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eHomecraftCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eHomecraftRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eHomecraftCatalog::QueryIds(const FString& Namespace,EDnd5eHomecraftLevel Level) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Level==EDnd5eHomecraftLevel::Unspecified||Level==R.Level)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eHomecraftCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,Dnd5e::Category::Homecraft,Dnd5e::Homecrafts::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eHomecraftCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eHomecraftRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Dnd5e::Category::Homecraft,Dnd5e::Homecrafts::TryMakeId,*this);
}
