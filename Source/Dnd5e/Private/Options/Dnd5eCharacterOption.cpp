#include "Options/Dnd5eCharacterOption.h"
#include "Records/Dnd5eIdentityInternal.h"
#include "Dnd5eTags.h"
bool Dnd5e::Options::IsCategory(FGameplayTag Category) { return Category==Dnd5e::Category::Feat||Category==Dnd5e::Category::OptionalFeature||Category==Dnd5e::Category::CharacterOption; }
bool Dnd5e::Options::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 using namespace Dnd5e::IdentityInternal;Out={};FString Scope,Name,Source;
 if (!IsCategory(Selector.Category)||Selector.Qualifier.IsValid()||!Selector.bHasSource||!NormalizeIdPart(Namespace,false,Scope)||!NormalizeIdPart(Selector.Name,true,Name)||!NormalizeIdPart(Selector.SourceId,true,Source)) { return false; }
 Out.DatasetNamespace=Scope;Out.Category=Selector.Category;Out.SourceKey=TEXT("dnd5e:option:v1:")+EscapeIdPart(Name)+TEXT("|")+EscapeIdPart(Source);return true;
}
