// Developed by Neko Creative Technologies
#include "Classes/Dnd5eClassContentLibrary.h"
#include "Dnd5eTags.h"
#include "Grants/Dnd5eDeclarationReferences.h"
using namespace Dnd5e::DeclarationReferences;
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
 for (int32 I=0;I<Owner.GrantProgressions.Num();++I) { for (int32 J=0;J<Owner.GrantProgressions[I].Steps.Num();++J) { const auto& Step=Owner.GrantProgressions[I].Steps[J];for (int32 K=0;K<Step.Required.Num();++K)
 { if (!Selector(Owner,Step.Required[K],FString::Printf(TEXT("/GrantProgressions/%d/Steps/%d/Required/%d"),I,J,K),TEXT(""),Out,Diagnostics)) { return false; } } } }
 if (!CollectGrants(Owner,Out,Diagnostics)) { return false; }
 Occurrences=MoveTemp(Out);return true;
}
