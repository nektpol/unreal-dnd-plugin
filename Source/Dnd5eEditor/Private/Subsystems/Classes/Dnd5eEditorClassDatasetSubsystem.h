// Developed by Neko Creative Technologies
#pragma once
#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Readers/Classes/Dnd5eJsonClassLibrary.h"
#include "Readers/Options/Dnd5eJsonOptionLibrary.h"
#include "Dnd5eEditorClassDatasetSubsystem.generated.h"

struct FDnd5eEditorClassLoadResult
{
 EDnd5eJsonReadStatus Status = EDnd5eJsonReadStatus::NotAttempted;
 int32 RecordCount = 0;
 TArray<FDnd5eDiagnostic> Diagnostics;
};

UCLASS(Transient)
class UDnd5eEditorClassDatasetSubsystem : public UEditorSubsystem
{
 GENERATED_BODY()
public:
 const FDnd5eEditorClassLoadResult& LoadSelection(const FString& Root,const FString& Namespace,bool bIncludeSupplementary,const FString& OptionRoot=TEXT(""));
 UDnd5eClassCatalogObject* GetCatalog() const { return Catalog; }
 UDnd5eOptionCatalogObject* GetOptionCatalog() const { return Options; }
 int32 GetRecordCount() const { return Catalog?Catalog->GetRecordCount():0; }
 const FDnd5eEditorClassLoadResult& GetLastLoadResult() const { return LastLoadResult; }
 FSimpleMulticastDelegate& OnCatalogChanged() { return CatalogChanged; }
 virtual void Deinitialize() override;
private:
 UPROPERTY(Transient) TObjectPtr<UDnd5eClassCatalogObject> Catalog;
 UPROPERTY(Transient) TObjectPtr<UDnd5eOptionCatalogObject> Options;
 FDnd5eEditorClassLoadResult LastLoadResult;
 FSimpleMulticastDelegate CatalogChanged;
};
