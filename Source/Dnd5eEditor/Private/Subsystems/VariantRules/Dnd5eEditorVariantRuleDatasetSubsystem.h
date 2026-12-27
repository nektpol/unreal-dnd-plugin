// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Rules/Dnd5eJsonRuleDefinitionLibrary.h"
#include "Readers/TrapsHazards/Dnd5eJsonTrapHazardLibrary.h"
#include "Dnd5eEditorVariantRuleDatasetSubsystem.generated.h"

struct FDnd5eEditorVariantRuleLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorVariantRuleDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorVariantRuleLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bLoadHazards=false, bool bLoadSharedRules=false, bool bIncludeSharedRuleSupplementary=false);
 UDnd5eRuleDefinitionCatalogObject* GetCatalog() const { return Catalog; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetDefinitionCount():0; }
 UDnd5eTrapHazardCatalogObject* GetHazards() const { return Hazards; }
 const FDnd5eEditorVariantRuleLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eTrapHazardCatalogObject> Hazards;
 UPROPERTY(Transient) TObjectPtr<UDnd5eRuleDefinitionCatalogObject> Catalog;
 FDnd5eEditorVariantRuleLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
