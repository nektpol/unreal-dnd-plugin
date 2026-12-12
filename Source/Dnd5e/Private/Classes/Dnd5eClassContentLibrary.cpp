// Developed by Neko Creative Technologies
#include "Classes/Dnd5eClassContentLibrary.h"
#include "Dnd5eTags.h"
namespace
{
 constexpr int32 Limit=100000;
 bool CollectionFailure(const FDnd5eClassRecord& Owner,const FString& Path,const TCHAR* Message,TArray<FDnd5eDiagnostic>& Issues)
 { auto& D=Issues.AddDefaulted_GetRef();D.Severity=EDnd5eDiagnosticSeverity::Error;D.Code=TEXT("Dnd5e.Classes.ReferenceCollection");D.Message=Message;D.JsonPointer=Path;if (!Owner.Header.Provenance.IsEmpty()) { D.RelativeFilePath=Owner.Header.Provenance[0].RelativeFilePath; }return false; }
 bool Blocks(const FDnd5eClassRecord& Owner,const TArray<FDnd5eContentBlock>& Values,const FString& Prefix,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues)
 {
  FDnd5eSpell Proxy;Proxy.Header=Owner.Header;Proxy.Description=Values;TArray<FDnd5eContentReferenceOccurrence> Found;TArray<FDnd5eDiagnostic> Local;
  const bool Ok=UDnd5eSpellContentLibrary::CollectSpellReferences(Proxy,Found,Local);Issues.Append(Local);if (!Ok) { return false; }
  if (Found.Num()>Limit-Out.Num()) { return CollectionFailure(Owner,Prefix,TEXT("Class reference limit exceeded."),Issues); }
  for (auto& V:Found) { V.ContentPath=Prefix+V.ContentPath.RightChop(FString(TEXT("/Description")).Len());Out.Add(MoveTemp(V)); }return true;
 }
 bool Inlines(const FDnd5eClassRecord& Owner,const TArray<FDnd5eInlineContent>& Values,const FString& Prefix,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues)
 {
  FDnd5eParagraphContent P;P.Inlines=Values;FDnd5eContentBlock B;B.Kind=Dnd5e::Content::Block::Paragraph;B.Payload=FInstancedStruct::Make<FDnd5eParagraphContent>(P);
  TArray<FDnd5eContentReferenceOccurrence> Found;if (!Blocks(Owner,{B},TEXT(""),Found,Issues)) { return false; }
  if (Found.Num()>Limit-Out.Num()) { return CollectionFailure(Owner,Prefix,TEXT("Class reference limit exceeded."),Issues); }
  const FString Stem=TEXT("/0/Payload/Inlines");for (auto& F:Found) { F.ContentPath=Prefix+F.ContentPath.RightChop(Stem.Len());Out.Add(MoveTemp(F)); }return true;
 }
 bool Selector(const FDnd5eClassRecord& Owner,const FDnd5eRecordSelector& Value,const FString& Path,const FString& Uid,TArray<FDnd5eContentReferenceOccurrence>& Out,TArray<FDnd5eDiagnostic>& Issues,const FDnd5eRecordId* Id=nullptr)
 {
  if (!Value.Category.IsValid()||Value.Name.TrimStartAndEnd().IsEmpty()||(Value.bHasSource&&Value.SourceId.TrimStartAndEnd().IsEmpty())) { return CollectionFailure(Owner,Path,TEXT("Invalid class target selector."),Issues); }
  if (Out.Num()>=Limit) { return CollectionFailure(Owner,Path,TEXT("Class reference limit exceeded."),Issues); }
  auto& F=Out.AddDefaulted_GetRef();F.ContentPath=Path;F.Reference.bHasTargetSelector=true;F.Reference.TargetSelector=Value;F.Reference.SourceReference=Uid;
  if (Id) { F.Reference.bHasTargetRecordId=true;F.Reference.TargetRecordId=*Id; }return true;
 }
}
bool UDnd5eClassContentLibrary::CollectClassReferences(const FDnd5eClassRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 Occurrences.Reset();Diagnostics.Reset();FDnd5eRecordId Id;if (!Dnd5e::Classes::TryMakeId(Owner.Header.RecordId.DatasetNamespace,Owner.Identity,Id)||Id!=Owner.Header.RecordId) { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid qualified class owner identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 for (const auto& Pair:TArray<TPair<FString,const TArray<FDnd5eContentBlock>*>>{{TEXT("/Description"),&Owner.Description},{TEXT("/LevelTables"),&Owner.LevelTables},{TEXT("/SupplementaryContent/Entries"),&Owner.SupplementaryContent.Entries},{TEXT("/SupplementaryContent/Images"),&Owner.SupplementaryContent.Images},{TEXT("/StartingEquipment/DefaultDescription"),&Owner.StartingEquipment.DefaultDescription},{TEXT("/StartingEquipment/Entries"),&Owner.StartingEquipment.Entries},{TEXT("/MulticlassRequirements/Entries"),&Owner.MulticlassRequirements.Entries}})
 { if (!Blocks(Owner,*Pair.Value,Pair.Key,Out,Diagnostics)) { return false; } }
 if (!Inlines(Owner,Owner.StartingEquipment.GoldAlternative,TEXT("/StartingEquipment/GoldAlternative"),Out,Diagnostics)) { return false; }
 for (int32 Group=0;Group<2;++Group)
 { const auto& Grants=Group==0?Owner.StartingProficiencies:Owner.MulticlassProficiencies;for (int32 I=0;I<Grants.Num();++I) { for (int32 J=0;J<Grants[I].Display.Num();++J)
 { if (!Inlines(Owner,Grants[I].Display[J].Display,(Group==0?FString::Printf(TEXT("/StartingProficiencies/%d/Display/%d/Display"),I,J):FString::Printf(TEXT("/MulticlassProficiencies/%d/Display/%d/Display"),I,J)),Out,Diagnostics)) { return false; } } } }
 for (int32 I=0;I<Owner.Features.Num();++I)
 { const auto& F=Owner.Features[I];if (!Selector(Owner,F.EffectiveSelector,FString::Printf(TEXT("/Features/%d/EffectiveSelector"),I),F.SourceUid,Out,Diagnostics,&F.TargetId)||!Inlines(Owner,F.TableDisplayName,FString::Printf(TEXT("/Features/%d/TableDisplayName"),I),Out,Diagnostics)) { return false; } }
 for (const auto& Parent:TArray<TPair<FString,const FDnd5eRecordSelector*>>{{TEXT("/ParentClass"),&Owner.ParentClass},{TEXT("/ParentSubclass"),&Owner.ParentSubclass}})
 { if (Parent.Value->Category.IsValid()&&!Selector(Owner,*Parent.Value,Parent.Key,TEXT(""),Out,Diagnostics)) { return false; } }
 for (int32 I=0;I<Owner.ReprintSelectors.Num();++I) { if (!Selector(Owner,Owner.ReprintSelectors[I],FString::Printf(TEXT("/ReprintSelectors/%d"),I),TEXT(""),Out,Diagnostics)) { return false; } }
 for (int32 I=0;I<Owner.AdditionalSpells.Num();++I) { for (int32 J=0;J<Owner.AdditionalSpells[I].Grants.Num();++J) { const auto& G=Owner.AdditionalSpells[I].Grants[J];for (int32 K=0;K<G.Spells.Num();++K)
 { if (!Selector(Owner,G.Spells[K].Selector,FString::Printf(TEXT("/AdditionalSpells/%d/Grants/%d/Spells/%d/Selector"),I,J,K),G.Spells[K].SourceUid,Out,Diagnostics)) { return false; } } } }
 for (int32 I=0;I<Owner.GrantProgressions.Num();++I) { for (int32 J=0;J<Owner.GrantProgressions[I].Steps.Num();++J) { const auto& Step=Owner.GrantProgressions[I].Steps[J];for (int32 K=0;K<Step.Required.Num();++K)
 { if (!Selector(Owner,Step.Required[K],FString::Printf(TEXT("/GrantProgressions/%d/Steps/%d/Required/%d"),I,J,K),TEXT(""),Out,Diagnostics)) { return false; } } } }
 for (int32 I=0;I<Owner.StartingEquipment.Choices.Num();++I) { const auto& G=Owner.StartingEquipment.Choices[I];for (int32 J=0;J<G.Options.Num();++J) { for (int32 K=0;K<G.Options[J].Items.Num();++K)
 { const auto& Item=G.Options[J].Items[K];if (Item.Kind==EDnd5eEquipmentGrantKind::Item&&!Selector(Owner,Item.Item,FString::Printf(TEXT("/StartingEquipment/Choices/%d/Options/%d/Items/%d/Item"),I,J,K),TEXT(""),Out,Diagnostics)) { return false; } } } }
 Occurrences=MoveTemp(Out);return true;
}
