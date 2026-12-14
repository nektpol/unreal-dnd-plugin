#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Catalog/Options/Dnd5eOptionCatalogObject.h"
#include "Classes/Dnd5eClassRecord.h"
#include "Spells/Dnd5eSpellContentLibrary.h"
#include "Dnd5eOptionLibrary.generated.h"
USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionResolution
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") FString ContentPath;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") FDnd5eRecordSelector Selector;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") EDnd5eOptionMatchStatus Status = EDnd5eOptionMatchStatus::NotAttempted;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") TArray<FDnd5eRecordId> Candidates;
};
USTRUCT(BlueprintType)
struct DND5E_API FDnd5eOptionReferenceReport
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") bool bCollected = false;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") TArray<FDnd5eOptionResolution> Resolutions;
 UPROPERTY(BlueprintReadOnly, Category="Dnd5e|Option") TArray<FDnd5eDiagnostic> Diagnostics;
};
UCLASS()
class DND5E_API UDnd5eOptionLibrary : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") static bool CollectOptionReferences(const FDnd5eCharacterOption& Owner,TArray<FDnd5eContentReferenceOccurrence>& Occurrences,TArray<FDnd5eDiagnostic>& Diagnostics);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") static FDnd5eOptionReferenceReport ReportClassReferences(UDnd5eOptionCatalogObject* Catalog,const FDnd5eClassRecord& Owner);
 UFUNCTION(BlueprintCallable, Category="Dnd5e|Option") static FDnd5eOptionReferenceReport ReportOptionReferences(UDnd5eOptionCatalogObject* Catalog,const FDnd5eCharacterOption& Owner);
};
