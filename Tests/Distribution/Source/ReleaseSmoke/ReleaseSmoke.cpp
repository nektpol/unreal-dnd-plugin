#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, ReleaseSmoke)

#if WITH_DEV_AUTOMATION_TESTS

#include "Catalog/Dnd5eSpellCatalogObject.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Readers/Spells/Dnd5eJsonSpellCatalogLoader.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace
{
    FEdGraphPinType MakePinType(FName Category, UObject* Type = nullptr)
    {
        FEdGraphPinType PinType;
        PinType.PinCategory = Category;
        PinType.PinSubCategoryObject = Type;
        return PinType;
    }

    UObject* MakeLookupBlueprint()
    {
        const FName GraphName(TEXT("LookupSpell"));
        UObject* Package = GetTransientPackage();
        UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(UObject::StaticClass(), Package,
            MakeUniqueObjectName(Package, UBlueprint::StaticClass(), TEXT("ReleaseLookup")),
            BPTYPE_Normal);
        UEdGraph* Graph = FBlueprintEditorUtils::CreateNewGraph(Blueprint, GraphName, UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
        FBlueprintEditorUtils::AddFunctionGraph<UClass>(Blueprint, Graph, true, nullptr);

        TArray<UK2Node_FunctionEntry*> Entries;
        Graph->GetNodesOfClass(Entries);
        if (Entries.Num() != 1)
        {
            return nullptr;
        }

        UK2Node_FunctionEntry* Entry = Entries[0];
        UK2Node_FunctionResult* Result = FBlueprintEditorUtils::FindOrCreateFunctionResultNode(Entry);
        UEdGraphPin* CatalogPin = Entry->CreateUserDefinedPin(TEXT("Catalog"), MakePinType(UEdGraphSchema_K2::PC_Object, UDnd5eSpellCatalogObject::StaticClass()), EGPD_Output);
        UEdGraphPin* IdPin = Entry->CreateUserDefinedPin(TEXT("Id"), MakePinType(UEdGraphSchema_K2::PC_Struct, FDnd5eRecordId::StaticStruct()), EGPD_Output);
        UEdGraphPin* FoundPin = Result->CreateUserDefinedPin(TEXT("Found"), MakePinType(UEdGraphSchema_K2::PC_Boolean), EGPD_Input);
        UEdGraphPin* SpellPin = Result->CreateUserDefinedPin(TEXT("Spell"), MakePinType(UEdGraphSchema_K2::PC_Struct, FDnd5eSpell::StaticStruct()), EGPD_Input);

        FGraphNodeCreator<UK2Node_CallFunction> CallCreator(*Graph);
        UK2Node_CallFunction* Call = CallCreator.CreateNode();
        Call->SetFromFunction(UDnd5eSpellCatalogObject::StaticClass()->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UDnd5eSpellCatalogObject, TryGetSpell)));
        CallCreator.Finalize();

        const UEdGraphSchema* Schema = Graph->GetSchema();
        UEdGraphPin* Then = Entry->FindPinChecked(UEdGraphSchema_K2::PN_Then);
        Then->BreakAllPinLinks();
        if (!Schema->TryCreateConnection(Then, Call->FindPinChecked(UEdGraphSchema_K2::PN_Execute)) ||
            !Schema->TryCreateConnection(Call->FindPinChecked(UEdGraphSchema_K2::PN_Then), Result->FindPinChecked(UEdGraphSchema_K2::PN_Execute)) ||
            !Schema->TryCreateConnection(CatalogPin, Call->FindPinChecked(UEdGraphSchema_K2::PN_Self)) ||
            !Schema->TryCreateConnection(IdPin, Call->FindPinChecked(TEXT("Id"))) ||
            !Schema->TryCreateConnection(Call->FindPinChecked(UEdGraphSchema_K2::PN_ReturnValue), FoundPin) ||
            !Schema->TryCreateConnection(Call->FindPinChecked(TEXT("Spell")), SpellPin))
        {
            return nullptr;
        }

        FKismetEditorUtilities::CompileBlueprint(Blueprint);
        return Blueprint->Status == BS_Error ? nullptr : NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass);
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDnd5eInstalledLookupSmoke, "Dnd5e.Distribution.Install.NativeAndCompiledBlueprint", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDnd5eInstalledLookupSmoke::RunTest(const FString& Parameters)
{
    const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("Dnd5e"));
    if (!TestTrue(TEXT("The enabled plugin is an installed package in this project's Plugins directory"),
        Plugin.IsValid() && Plugin->IsEnabled() && Plugin->GetDescriptor().bInstalled &&
        FPaths::IsSamePath(Plugin->GetBaseDir(), FPaths::ProjectPluginsDir() / TEXT("Dnd5e"))))
    {
        return false;
    }

    FDnd5eSpellCatalog NativeCatalog;
    TStrongObjectPtr<UDnd5eSpellCatalogObject> BlueprintCatalog(NewObject<UDnd5eSpellCatalogObject>());
    TestEqual(TEXT("Fresh native catalog is empty"), NativeCatalog.GetSpellCount(), 0);
    TestEqual(TEXT("Fresh Blueprint catalog is empty"), BlueprintCatalog->GetSpellCount(), 0);

    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("LocalSmokeDataset"));
    const FString Filename = TEXT("release-fixture.json");
    FDnd5eJsonSpellCatalogLoadRequest Request;
    Request.DatasetNamespace = TEXT("release-smoke");
    Request.DatasetRoot = Root / TEXT("missing");
    Request.SpellFiles.Add(Filename);
    TestTrue(TEXT("A missing local dataset leaves an empty catalog"),
        FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, NativeCatalog).Status == EDnd5eJsonReadStatus::Failure &&
        NativeCatalog.GetSpellCount() == 0);

    IFileManager::Get().MakeDirectory(*Root, true);
    const FString Fixture = TEXT(R"JSON({"spell":[{"name":"Release Test Ember","source":"SYN","level":0,"school":"V","time":[{"number":1,"unit":"action"}],"range":{"type":"point","distance":{"type":"self"}},"components":{"v":true},"duration":[{"type":"instant"}],"entries":["An invented flame marks a glass bead."]}]})JSON");
    if (!TestTrue(TEXT("Write the original fixture outside the installed plugin"), FFileHelper::SaveStringToFile(Fixture, *(Root / Filename))))
    {
        return false;
    }

    Request.DatasetRoot = Root;
    const FDnd5eJsonSpellCatalogBuildResult Build = FDnd5eJsonSpellCatalogLoader::LoadCatalog(Request, NativeCatalog);
    if (!TestTrue(TEXT("Public JSON loader imports one record"), Build.Status == EDnd5eJsonReadStatus::Success && Build.SpellCount == 1))
    {
        return false;
    }

    FDnd5eSpellQuery Query;
    Query.DatasetNamespace = Request.DatasetNamespace;
    TArray<FDnd5eRecordId> Ids;
    TArray<FDnd5eDiagnostic> Diagnostics;
    if (!TestTrue(TEXT("Public C++ query returns the fixture ID"), NativeCatalog.QuerySpellIds(Query, Ids, Diagnostics) && Ids.Num() == 1))
    {
        return false;
    }

    const FDnd5eRecordId Id = Ids[0];
    FDnd5eSpell Spell;
    if (!TestTrue(TEXT("Public C++ exact lookup returns the fixture"), NativeCatalog.TryGetSpell(Id, Spell) &&
        Spell.Header.DisplayName == TEXT("Release Test Ember") && Spell.Level == 0) ||
        !TestTrue(TEXT("Populate a distinct Blueprint catalog"), BlueprintCatalog->ReplaceSpells({ Spell }, Diagnostics)))
    {
        return false;
    }

    FDnd5eRecordId Missing = Id;
    Missing.SourceKey += TEXT("-absent");
    TestFalse(TEXT("Public C++ lookup rejects a missing ID"), NativeCatalog.TryGetSpell(Missing, Spell));
    TestEqual(TEXT("C++ failed lookup clears the result"), Spell.Level, -1);

    UObject* Blueprint = MakeLookupBlueprint();
    if (!TestNotNull(TEXT("Compile a Blueprint function wired directly to Try Get Spell"), Blueprint))
    {
        return false;
    }

    UFunction* Lookup = Blueprint->FindFunction(TEXT("LookupSpell"));
    if (!TestNotNull(TEXT("Find the compiled Blueprint function"), Lookup))
    {
        return false;
    }

    const FObjectPropertyBase* CatalogProperty = FindFProperty<FObjectPropertyBase>(Lookup, TEXT("Catalog"));
    const FStructProperty* IdProperty = FindFProperty<FStructProperty>(Lookup, TEXT("Id"));
    const FBoolProperty* FoundProperty = FindFProperty<FBoolProperty>(Lookup, TEXT("Found"));
    const FStructProperty* SpellProperty = FindFProperty<FStructProperty>(Lookup, TEXT("Spell"));
    if (!TestTrue(TEXT("Compiled function exposes all four pins"), CatalogProperty && IdProperty && FoundProperty && SpellProperty))
    {
        return false;
    }

    FStructOnScope Arguments(Lookup);
    uint8* Memory = Arguments.GetStructMemory();
    CatalogProperty->SetObjectPropertyValue_InContainer(Memory, BlueprintCatalog.Get());
    *IdProperty->ContainerPtrToValuePtr<FDnd5eRecordId>(Memory) = Id;
    Blueprint->ProcessEvent(Lookup, Memory);
    const FDnd5eSpell* Returned = SpellProperty->ContainerPtrToValuePtr<FDnd5eSpell>(Memory);
    TestTrue(TEXT("Compiled Blueprint exact lookup returns the fixture"), FoundProperty->GetPropertyValue_InContainer(Memory) &&
        Returned->Header.DisplayName == TEXT("Release Test Ember") && Returned->Level == 0);

    *IdProperty->ContainerPtrToValuePtr<FDnd5eRecordId>(Memory) = Missing;
    Blueprint->ProcessEvent(Lookup, Memory);
    TestFalse(TEXT("Compiled Blueprint rejects a missing ID"), FoundProperty->GetPropertyValue_InContainer(Memory));
    TestEqual(TEXT("Blueprint failed lookup clears the result"), Returned->Level, -1);
    return true;
}

#endif
