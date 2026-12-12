#pragma once
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Grants/Dnd5eEquipmentGrant.h"
#include "Dnd5eTags.h"
namespace Dnd5e::DeclarationReferences
{
 constexpr int32 Limit=100000;
 template<typename Record>
 bool CollectionFailure(const Record& Owner,const FString& Path,const TCHAR* Message,TArray<FDnd5eDiagnostic>& Issues)
 { auto& D=Issues.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;D.Code=Owner.Identity.Category==Dnd5e::Category::Species||Owner.Identity.Category==Dnd5e::Category::Background?TEXT("Dnd5e.Origins.ReferenceCollection"):TEXT("Dnd5e.Classes.ReferenceCollection");D.Message=Message;D.JsonPointer=Path;if (!Owner.Header.Provenance.IsEmpty()) { D.RelativeFilePath=Owner.Header.Provenance[0].RelativeFilePath; }return false; }
 template<typename Record>
 bool Blocks(const Record& Owner,const TArray<FDnd5eContentBlock>& Values,const FString& Prefix,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues)
 {
  FDnd5eSpell Proxy;Proxy.Header=Owner.Header;Proxy.Description=Values;TArray<FDnd5eContentReferenceOccurrence> Found;TArray<FDnd5eDiagnostic> Local;
  const bool Ok=UDnd5eSpellContentLibrary::CollectSpellReferences(Proxy,Found,Local);Issues.Append(Local);if (!Ok) { return false; }
  if (Found.Num()>Limit-Out.Num()) { return CollectionFailure(Owner,Prefix,TEXT("Record reference limit exceeded."),Issues); }
  for (auto& V:Found) { V.ContentPath=Prefix+V.ContentPath.RightChop(FString(TEXT("/Description")).Len());Out.Add(MoveTemp(V)); }return true;
 }
 template<typename Record>
 bool Inlines(const Record& Owner,const TArray<FDnd5eInlineContent>& Values,const FString& Prefix,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues)
 {
  FDnd5eParagraphContent P;P.Inlines=Values;FDnd5eContentBlock B;B.Kind=Dnd5e::Content::Block::Paragraph;B.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);
  TArray<FDnd5eContentReferenceOccurrence> Found;if (!Blocks(Owner,{B},TEXT(""),Found,Issues)) { return false; }
  if (Found.Num()>Limit-Out.Num()) { return CollectionFailure(Owner,Prefix,TEXT("Record reference limit exceeded."),Issues); }
  const FString Stem=TEXT("/0/Payload/Inlines");for (auto& F:Found) { F.ContentPath=Prefix+F.ContentPath.RightChop(Stem.Len());Out.Add(MoveTemp(F)); }return true;
 }
 template<typename Record>
 bool Selector(const Record& Owner,const FDnd5eRecordSelector& Value,const FString& Path,const FString& Uid,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues,const FDnd5eRecordId* Id=nullptr)
 {
  if (!Value.Category.IsValid()||Value.Name.TrimStartAndEnd().IsEmpty()||(Value.bHasSource&&Value.SourceId.TrimStartAndEnd().IsEmpty())) { return CollectionFailure(Owner,Path,TEXT("Invalid record target selector."),Issues); }
  if (Out.Num()>=Limit) { return CollectionFailure(Owner,Path,TEXT("Record reference limit exceeded."),Issues); }
  auto& F=Out.AddDefaulted_GetRef();F.ContentPath=Path;F.Reference.bHasTargetSelector=true;F.Reference.TargetSelector=Value;F.Reference.SourceReference=Uid;
  if (Id) { F.Reference.bHasTargetRecordId=true;F.Reference.TargetRecordId=*Id; }return true;
 }
 template<typename Record>
 bool CollectGrants(const Record& Owner,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Diagnostics)
 {
 for (int32 I=0;I<Owner.ReprintSelectors.Num();++I) { if (!Selector(Owner,Owner.ReprintSelectors[I],FString::Printf(TEXT("/ReprintSelectors/%d"),I),TEXT(""),Out,Diagnostics)) { return false; } }
 for (int32 I=0;I<Owner.AdditionalSpells.Num();++I) { for (int32 J=0;J<Owner.AdditionalSpells[I].Grants.Num();++J) { const auto& G=Owner.AdditionalSpells[I].Grants[J];for (int32 K=0;K<G.Spells.Num();++K)
 { if (!Selector(Owner,G.Spells[K].Selector,FString::Printf(TEXT("/AdditionalSpells/%d/Grants/%d/Spells/%d/Selector"),I,J,K),G.Spells[K].SourceUid,Out,Diagnostics)) { return false; } } } }
 for (int32 I=0;I<Owner.StartingEquipment.Choices.Num();++I) { const auto& G=Owner.StartingEquipment.Choices[I];for (int32 J=0;J<G.Options.Num();++J) { for (int32 K=0;K<G.Options[J].Items.Num();++K)
 { const auto& Item=G.Options[J].Items[K];if (Item.Kind==EDnd5eEquipmentGrantKind::Item&&!Selector(Owner,Item.Item,FString::Printf(TEXT("/StartingEquipment/Choices/%d/Options/%d/Items/%d/Item"),I,J,K),TEXT(""),Out,Diagnostics)) { return false; } } } }
  return true;
 }
}
