// Developed by Neko Creative Technologies
#include "Deities/Dnd5eDeityLibrary.h"
#include "Grants/Dnd5eDeclarationReferences.h"
#include "Records/Dnd5eIdentityInternal.h"

FString UDnd5eDeityLibrary::GetPantheon(const FDnd5eRecordSelector& Selector)
{
 const auto* Q=Selector.Qualifier.GetPtr<FDnd5eDeitySelector>();
 return Selector.Category==Dnd5e::Category::Deity&&Q?Q->Pantheon:FString{};
}

FDnd5eRecordSelector UDnd5eDeityLibrary::MakeDeitySelector(const FString& Name,const FString& Pantheon,const FString& Source)
{
 FDnd5eRecordSelector S;S.Category=Dnd5e::Category::Deity;S.Name=Name;S.SourceId=Source;S.bHasSource=!Source.IsEmpty();
 if (!Pantheon.IsEmpty())
 {
  FDnd5eDeitySelector Q;Q.Pantheon=Pantheon;S.Qualifier=FInstancedStruct::Make<FDnd5eDeitySelector>(MoveTemp(Q));
 }
 return S;
}

bool Dnd5e::Deities::TryMakeId(const FString& Namespace,const FDnd5eRecordSelector& S,FDnd5eRecordId& Out)
{
 using namespace IdentityInternal;
 Out={};
 FString Scope,Name,Pantheon,Source;
 if (S.Category!=Category::Deity||!S.bHasSource||!NormalizeIdPart(Namespace,false,Scope)||!NormalizeIdPart(S.Name,true,Name)||
     !NormalizeIdPart(UDnd5eDeityLibrary::GetPantheon(S),true,Pantheon)||!NormalizeIdPart(S.SourceId,true,Source)) { return false; }
 Out.DatasetNamespace=Scope;Out.Category=Category::Deity;
 Out.SourceKey=TEXT("dnd5e:deity:v1:")+EscapeIdPart(Name)+TEXT("|")+EscapeIdPart(Pantheon)+TEXT("|")+EscapeIdPart(Source);
 return true;
}

bool UDnd5eDeityLibrary::CollectDeityReferences(const FDnd5eDeityRecord& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics)
{
 using namespace Dnd5e::DeclarationReferences;
 using Dnd5e::Deities::TryMakeId;
 Occurrences.Reset();Diagnostics.Reset();
 const auto& Id=Owner.Header.RecordId;FDnd5eRecordId Expected;
 if (!TryMakeId(Id.DatasetNamespace,Owner.Identity,Expected)||Expected!=Id)
 { return CollectionFailure(Owner,TEXT("/Header/RecordId"),TEXT("Invalid deity identity."),Diagnostics); }
 TArray<FDnd5eContentReferenceOccurrence> Out;
 const auto Link=[&](const FDnd5eRecordSelector& S,const TCHAR* Path)
 {
  if (!S.Category.IsValid()) { return true; }
  FDnd5eRecordId Target;
  if (!TryMakeId(Id.DatasetNamespace,S,Target)||Target==Id)
  { return CollectionFailure(Owner,Path,TEXT("Invalid deity source link."),Diagnostics); }
  return Selector(Owner,S,Path,TEXT(""),Out,Diagnostics,&Target);
 };
 if (!Link(Owner.CopySource,TEXT("/CopySource"))||!Link(Owner.ExtensionOf,TEXT("/ExtensionOf"))||
     !Inlines(Owner,Owner.Symbol,TEXT("/Symbol"),Out,Diagnostics)) { return false; }
 if (Owner.SymbolImage.Kind.IsValid())
 {
  const int32 First=Out.Num();
  if (!Blocks(Owner,{Owner.SymbolImage},TEXT(""),Out,Diagnostics)) { return false; }
  for (int32 I=First;I<Out.Num();++I) { Out[I].ContentPath=TEXT("/SymbolImage")+Out[I].ContentPath.RightChop(2); }
 }
 if (!Owner.Description.IsEmpty()&&!Blocks(Owner,Owner.Description,TEXT("/Description"),Out,Diagnostics)) { return false; }
 Occurrences=MoveTemp(Out);return true;
}
