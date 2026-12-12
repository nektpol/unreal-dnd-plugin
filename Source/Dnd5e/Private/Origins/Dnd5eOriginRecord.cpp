#include "Origins/Dnd5eOriginRecord.h"
#include "Records/Dnd5eIdentityInternal.h"
#include "Dnd5eTags.h"
bool Dnd5e::Origins::IsCategory(FGameplayTag Category) { return Category==Dnd5e::Category::Species||Category==Dnd5e::Category::Background; }
bool Dnd5e::Origins::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& Selector,FDnd5eRecordId& Out)
{
 using namespace Dnd5e::IdentityInternal;Out={};FString Scope,Name,Source;
 if (!IsCategory(Selector.Category)||Selector.Qualifier.IsValid()||!Selector.bHasSource||!NormalizeIdPart(Namespace,false,Scope)||!NormalizeIdPart(Selector.Name,true,Name)||!NormalizeIdPart(Selector.SourceId,true,Source)) { return false; }
 Out.DatasetNamespace=Scope;Out.Category=Selector.Category;Out.SourceKey=TEXT("dnd5e:origin:v1:")+EscapeIdPart(Name)+TEXT("|")+EscapeIdPart(Source);return true;
}
