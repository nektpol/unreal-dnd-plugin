// Developed by Neko Creative Technologies
#include "Catalog/Vehicles/Dnd5eVehicleCatalog.h"
#include "Content/Dnd5eContentValidationLibrary.h"
#include "Dnd5eTags.h"
#include "Records/Dnd5ePublicationLookup.h"
#include "Catalog/Dnd5eStatValidation.h"

namespace Dnd5e::Vehicles
{
 template<class T>
 static bool Unique(const TArray<T>& Values,T Last)
 {
  TSet<T> Seen;
  for (const auto V:Values)
  {
   if (V==T::Unspecified||V>Last||Seen.Contains(V)) { return false; }
   Seen.Add(V);
  }
  return true;
 }

 static bool Numeric(const FDnd5eNumber& N)
 {
  return N.Kind==EDnd5eNumberKind::Integer?N.Integer>=0:N.Kind==EDnd5eNumberKind::Decimal&&FMath::IsFinite(N.Decimal)&&N.Decimal>=0;
 }

 static bool Price(const TArray<FDnd5eMoney>& Values)
 {
  for (const auto& M:Values)
  { if (M.Currency==EDnd5eCurrency::Unspecified||M.Currency>EDnd5eCurrency::Platinum||!Numeric(M.Amount)) { return false; } }
  return true;
 }

 static bool Integrity(const FDnd5eVehicleIntegrity& V)
 {
  return V.ArmorClass>=-1&&V.HitPoints>=-1&&V.DamageThreshold>=-1&&V.MishapThreshold>=-1&&
   (V.ArmorClass>=0||V.ArmorSources.IsEmpty())&&(V.HitPoints>=0||(V.HitPointFormula.Expression.IsEmpty()&&V.DamageThreshold==-1&&V.MishapThreshold==-1));
 }

 static bool Maps(const TArray<FDnd5eContentBlock>& Images)
 {
  TSet<FString> Anchors;
  for (const auto& Block:Images)
  {
   const auto* Image=Block.Payload.GetPtr<FDnd5eImageContent>();
   if (!Image) { return false; }
   if (Image->Classification.HasTagExact(Dnd5e::Content::ImageRole::Map)&&!Block.Metadata.AnchorId.IsEmpty())
   {
    if (Anchors.Contains(Block.Metadata.AnchorId)) { return false; }
    Anchors.Add(Block.Metadata.AnchorId);
   }
  }
  for (const auto& Block:Images)
  {
   const auto& Parent=Block.Payload.GetPtr<FDnd5eImageContent>()->ParentAnchorId;
   if (!Parent.IsEmpty()&&!Anchors.Contains(Parent)) { return false; }
  }
  return true;
 }

 static bool ValidConfiguration(const FDnd5eVehicleRecord& R)
 {
  using Kind=EDnd5eVehicleKind;
  using OptionValidation::Inlines;
  const auto& Id=R.Header.RecordId;
  const bool bUpgrade=R.Kind==Kind::Upgrade;
  if (R.Kind==Kind::Unspecified||R.Kind>Kind::Upgrade||bUpgrade!=(Id.Category==Category::VehicleUpgrade)||
      bUpgrade==R.UpgradeTypes.IsEmpty()||bUpgrade!=R.Terrain.IsEmpty()||
      !Unique(R.UpgradeTypes,EDnd5eVehicleUpgradeType::WarMachineGadget)||!Unique(R.Terrain,EDnd5eVehicleTerrain::Space)||
      !Unique(R.Sizes,EDnd5eSize::Gargantuan)||!Maps(R.SupplementaryContent.Images)) { return false; }
  if (bUpgrade&&(R.Description.IsEmpty()||!R.Sizes.IsEmpty()||!R.CreatureType.IsEmpty()||!R.Dimensions.IsEmpty()||!R.Components.IsEmpty()||
      !R.Travel.IsEmpty()||!R.Abilities.IsEmpty()||!R.ActionThresholds.IsEmpty()||!R.Cost.IsEmpty()||R.Crew!=-1||R.Passengers!=-1||
      R.CreatureCapacity!=-1||R.Weight.Unit!=EDnd5eMassUnit::Unspecified||R.CargoCapacity.Unit!=EDnd5eMassUnit::Unspecified||
      !R.CrewNote.IsEmpty()||!R.CargoNote.IsEmpty()||R.Token.Kind!=EDnd5eMediaReferenceKind::Unspecified||
      R.Integrity.ArmorClass!=-1||R.Integrity.HitPoints!=-1||R.Hull.ArmorClass!=-1||R.Hull.HitPoints!=-1||
      !R.DamageImmunities.Entries.IsEmpty()||!R.ConditionImmunities.Entries.IsEmpty())) { return false; }
  if (R.Crew< -1||R.Passengers< -1||R.CreatureCapacity< -1||!Price(R.Cost)||!Integrity(R.Integrity)||!Integrity(R.Hull)||
      !Inlines(Id,R.CargoNote)||!Inlines(Id,R.CrewNote)||!StatValidation::Abilities(R.Abilities,0)||
      !StatValidation::Defenses(Id,R.DamageImmunities)||!StatValidation::Defenses(Id,R.ConditionImmunities)) { return false; }
  if (R.Token.Kind==EDnd5eMediaReferenceKind::Unspecified)
  {
   if (!R.Token.RelativePath.IsEmpty()||!R.Token.Url.IsEmpty()||R.bCustomToken||!R.TokenCredit.IsEmpty()) { return false; }
  }
  else if (R.Token.Kind!=EDnd5eMediaReferenceKind::DatasetRelative||!R.Token.Url.IsEmpty()||!Dnd5eMedia::IsDatasetRelativePath(R.Token.RelativePath)) { return false; }
  for (const auto* M:{&R.Weight,&R.CargoCapacity})
  {
   if (M->Unit==EDnd5eMassUnit::Unspecified?M->Amount.Kind!=EDnd5eNumberKind::Unspecified:M->Unit>EDnd5eMassUnit::Tons||!Numeric(M->Amount)) { return false; }
  }
  if (R.CargoCapacity.Unit!=EDnd5eMassUnit::Unspecified&&!R.CargoNote.IsEmpty()) { return false; }
  for (const auto& D:R.Dimensions)
  { if (D.Unit!=EDnd5eDistanceUnit::Feet||D.Amount.Kind!=EDnd5eNumberKind::Integer||D.Amount.Integer<=0) { return false; } }
  TSet<int32> Modes;bool bFlight=false;
  for (const auto& Row:R.Travel)
  {
   const int32 Mode=Row.bHasMode?int32(Row.Mode):INDEX_NONE;
   const bool bSpeed=Row.Speed.Unit!=EDnd5eDistanceUnit::Unspecified;
   if (Modes.Contains(Mode)||Row.Mode>EDnd5eCreatureMovementMode::Swim||!Inlines(Id,Row.Condition)) { return false; }
   if (bSpeed?Row.Speed.Unit!=EDnd5eDistanceUnit::Feet||!Numeric(Row.Speed.Amount):!Row.Condition.IsEmpty()||Row.Speed.Amount.Kind!=EDnd5eNumberKind::Unspecified) { return false; }
   if ((!bSpeed||Row.MilesPerHour.Kind!=EDnd5eNumberKind::Unspecified)&&!Numeric(Row.MilesPerHour)) { return false; }
   bFlight|=bSpeed&&Row.bHasMode&&Row.Mode==EDnd5eCreatureMovementMode::Fly;
   Modes.Add(Mode);
  }
  if (R.bCanHover&&!bFlight) { return false; }
  int32 Actions=-1,Crew=-1;
  for (const auto& Row:R.ActionThresholds)
  {
   if (Row.Actions<=Actions||Row.MinimumCrew<=Crew) { return false; }
   Actions=Row.Actions;Crew=Row.MinimumCrew;
  }
  const auto Valid=[&](const auto& Blocks){return Blocks.IsEmpty()||UDnd5eContentValidationLibrary::ValidateContent(Id,Blocks).bValid;};
  for (const auto* Blocks:{&R.Traits,&R.Actions,&R.ActionStations,&R.Reactions})
  { if (!Blocks->IsEmpty()&&(bUpgrade||!Valid(*Blocks))) { return false; } }
  for (const auto& Part:R.Components)
  {
   if (Part.Kind==EDnd5eVehicleComponentKind::Unspecified||Part.Kind>EDnd5eVehicleComponentKind::Station||Part.Name.IsEmpty()||
       Part.Count< -1||Part.Count==0||Part.Crew< -1||!Unique(Part.Sizes,EDnd5eSize::Gargantuan)||!Integrity(Part.Integrity)||
       !Inlines(Id,Part.Name)||!Inlines(Id,Part.HitPointNote)||!Valid(Part.Actions)||!Valid(Part.Description)) { return false; }
   for (const auto& Speed:Part.Speeds)
   { if (Speed.Mode.TrimStartAndEnd().IsEmpty()||Speed.Description.IsEmpty()||!Valid(Speed.Description)) { return false; } }
   for (const auto& Cost:Part.Costs)
   { if ((Cost.Cost.IsEmpty()&&Cost.Note.IsEmpty())||!Price(Cost.Cost)||!Inlines(Id,Cost.Note)) { return false; } }
  }
  for (const auto& Origin:R.OtherSources) { if (Origin.SourceId.TrimStartAndEnd().IsEmpty()) { return false; } }
  for (const auto& S:R.ReprintSelectors)
  {
   FDnd5eRecordId Target;
   if (S.Category!=Id.Category||!TryMakeId(Id.DatasetNamespace,S,Target)||Target==Id) { return false; }
  }
  return true;
 }
}

bool FDnd5eVehicleCatalog::ReplaceRecords(const TArray<FDnd5eVehicleRecord>& Values,TArray<FDnd5eDiagnostic>& Issues)
{
 using namespace Dnd5e::PublicationLookup;
 Issues.Reset();
 TMap<FDnd5eRecordId,int32> Map;
 const FDnd5eRecordProvenance* Origin=nullptr;
 const auto Fail=[&](const TCHAR* Message)
 {
  auto& D=Issues.AddDefaulted_GetRef();
  D.Code=TEXT("Dnd5e.Vehicles.InvalidCatalog");D.Severity=EDnd5eDiagnosticSeverity::Error;D.Message=Message;
  if (Origin) { D.RelativeFilePath=Origin->RelativeFilePath;D.JsonPointer=Origin->JsonPointer; }
  return false;
 };
 if (Values.Num()>100000) { return Fail(TEXT("Vehicle and upgrade record limit exceeded.")); }
 for (int32 I=0;I<Values.Num();++I)
 {
  const auto& R=Values[I];const auto& Id=R.Header.RecordId;
  Origin=R.Header.Provenance.IsEmpty()?nullptr:&R.Header.Provenance[0];
  FDnd5eRecordId Expected;
  if (!Dnd5e::Vehicles::TryMakeId(Id.DatasetNamespace,R.Identity,Expected)||Expected!=Id||Map.Contains(Id)||!Origin||
      !Same(Origin->SourceId,R.Identity.SourceId)||R.Header.DisplayName.TrimStartAndEnd().IsEmpty())
  { return Fail(TEXT("Invalid or duplicate vehicle or upgrade identity.")); }
  if (!Dnd5e::Vehicles::ValidConfiguration(R)) { return Fail(TEXT("Invalid vehicle configuration, map or reprint.")); }
  if (!UDnd5eContentValidationLibrary::ValidateContent(Id,R.Description).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Entries).bValid||
      !UDnd5eContentValidationLibrary::ValidateContent(Id,R.SupplementaryContent.Images).bValid||
      (!R.bHasSupplementaryContent&&(!R.SupplementaryContent.Entries.IsEmpty()||!R.SupplementaryContent.Images.IsEmpty())))
  { return Fail(TEXT("Invalid vehicle or upgrade Content.")); }
  Map.Add(Id,I);
 }
 Records=Values;Indices=MoveTemp(Map);return true;
}

bool FDnd5eVehicleCatalog::TryGetRecord(const FDnd5eRecordId& Id,FDnd5eVehicleRecord& Out) const
{
 Out={};const auto* Index=Indices.Find(Id);
 if (!Index) { return false; }
 Out=Records[*Index];return true;
}

TArray<FDnd5eRecordId> FDnd5eVehicleCatalog::QueryIds(const FString& Namespace,EDnd5eVehicleKind Kind) const
{
 TArray<FDnd5eRecordId> Out;
 for (const auto& R:Records)
 {
  if ((Namespace.IsEmpty()||R.Header.RecordId.DatasetNamespace==Namespace)&&
      (Kind==EDnd5eVehicleKind::Unspecified||Kind==R.Kind)) { Out.Add(R.Header.RecordId); }
 }
 return Out;
}

EDnd5eOptionMatchStatus FDnd5eVehicleCatalog::MatchSelector(const FString& Namespace,const FDnd5eRecordSelector& S,TArray<FDnd5eRecordId>& Candidates) const
{
 if (!Dnd5e::Vehicles::IsCategory(S.Category)) { Candidates.Reset();return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Match(Namespace,S,Candidates,S.Category,Dnd5e::Vehicles::TryMakeId,Records,Indices);
}

EDnd5eOptionMatchStatus FDnd5eVehicleCatalog::ResolveReference(const FString& Namespace,const FDnd5eReferenceContent& Ref,FDnd5eVehicleRecord& Out,TArray<FDnd5eRecordId>& Candidates) const
{
 const auto Category=Ref.bHasTargetRecordId?Ref.TargetRecordId.Category:Ref.TargetSelector.Category;
 if ((Ref.bHasTargetRecordId||Ref.bHasTargetSelector)&&!Dnd5e::Vehicles::IsCategory(Category))
 { Candidates.Reset();Out={};return EDnd5eOptionMatchStatus::UnsupportedCategory; }
 return Dnd5e::PublicationLookup::Resolve(Namespace,Ref,Out,Candidates,Category,Dnd5e::Vehicles::TryMakeId,*this);
}
