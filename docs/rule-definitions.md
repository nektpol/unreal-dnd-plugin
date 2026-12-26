# Shared rule definitions

Conditions, diseases, statuses, actions, skills, senses, languages, language scripts and [variant rules](variant-rules.md) share a record envelope, catalog and JSON adapter. Source publications remain separate records. The consuming project decides which rules apply and how to execute them.

## Contents

- [Models](#models)
- [Category details](#category-details)
- [Identity and catalogs](#identity-and-catalogs)
- [Reference resolution](#reference-resolution)
- [Readers and local loading](#readers-and-local-loading)
- [Validation and preservation](#validation-and-preservation)
- [Verified snapshot](#verified-snapshot)

## Models

Declared in [Dnd5eRuleDefinition.h](../Source/Dnd5e/Public/Rules/Dnd5eRuleDefinition.h). All model fields are editable and BlueprintReadWrite. The JSON result fields are BlueprintReadOnly.

### FDnd5eRuleDefinition

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | Shared identity, name, classification and contributing provenance |
| Description | `TArray<FDnd5eContentBlock>{}` | Authored definition Content |
| Relationships | `TArray<FDnd5eRecordRelationship>{}` | Ordered reprints; supported explicit identities normalize |
| Details | `FInstancedStruct{}` | Exact category payload from the table below |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>{}` | Ordered reprint selectors, including cross-category targets |
| SupplementaryTextHint | `EDnd5eDataAvailability::Unknown` | Source-declared text availability, independent of loaded content |
| SupplementaryImagesHint | `EDnd5eDataAvailability::Unknown` | Source-declared image availability |
| OtherSources | `TArray<FDnd5eRecordProvenance>{}` | Additional publication citations with pages and original metadata |
| AdditionalSources | `TArray<FDnd5eRecordProvenance>{}` | Authored additional-source citations |
| bHasSupplementaryContent | `bool = false` | Whether an explicitly supplied supplement was attached |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Shared supplementary text and image blocks |
| SourceRecordJson | `FString{}` | Complete primary source object, including extensions |

The primary origin stores the original source object in AdditionalMetadataJson. Attached supplements append their own origin and original object. Supplement source data therefore remains distinguishable from the primary record. Source membership flags use the existing shared inclusion enum, preserving absent, false, true, and supported alternate names. Edition classifications are not guessed from membership flags or publication spelling.

## Category details

Header.RecordId.Category determines the Details type. `UDnd5eRuleDefinitionLibrary` exposes `TryGetVariantRuleDetails`, `TryGetActionDefinitionDetails`, `TryGetSkillDefinitionDetails`, `TryGetDiseaseDefinitionDetails`, `TryGetLanguageDefinitionDetails`, and `TryGetLanguageScriptDefinitionDetails`. Each requires the exact category and payload type, returns an independent copy, and resets output on failure.

| Category | Exact Details payload |
| --- | --- |
| Condition / Status / Sense | Empty `FInstancedStruct` |
| Rule | [`FDnd5eVariantRuleDetails`](variant-rules.md#model) |
| Disease | `FDnd5eDiseaseDefinitionDetails` |
| Action | `FDnd5eActionDefinitionDetails` |
| Skill | `FDnd5eSkillDefinitionDetails` |
| Language | `FDnd5eLanguageDefinitionDetails` |
| LanguageScript | `FDnd5eLanguageScriptDefinitionDetails` |

### Disease and skill

`FDnd5eDiseaseDefinitionDetails.Type` is `FString{}` and retains source terminology such as a contagion classification. `FDnd5eSkillDefinitionDetails.Ability` is `FGameplayTag{}` and maps the six source ability codes onto the existing Ability tags. Unsupported skill ability codes fail conversion.

### Actions

| Field | C++ type and default |
| --- | --- |
| bHasTiming | `bool = false` |
| Times | `TArray<FDnd5eActionTiming>{}` |
| RelatedActions | `TArray<FDnd5eRecordSelector>{}` |
| bHasVariantRule | `bool = false` |
| VariantRule | `FDnd5eRecordSelector{}` |

Each `FDnd5eActionTiming` contains `FDnd5eCastingTime Time{}` and `FString Special{}`. The existing timing value is reused because its unit tags belong to Activation.Time and apply beyond spells. A numeric alternative populates Time; a textual alternative such as Free or Varies populates Special. Their source order is preserved. An absent time field leaves bHasTiming false; an explicitly empty timing array is invalid. `RelatedActions` preserves `seeAlsoAction` selectors. `VariantRule` preserves `fromVariant` and resolves through `MatchSelector` when the caller loads the corresponding rule and supplies the publication.

### Languages

| Field | C++ type and default |
| --- | --- |
| Type | `FString{}` |
| Script | `FString{}` |
| ScriptSelector | `FDnd5eRecordSelector{}` |
| Origin | `TArray<FDnd5eInlineContent>{}` |
| TypicalSpeakers | `TArray<FDnd5eContentBlock>{}` |
| Dialects | `TArray<FString>{}` |
| Fonts | `TArray<FDnd5eMediaReference>{}` |

Source type and script text remain available. A script other than the literal none also creates a LanguageScript selector without an invented publication. Origin and speaker declarations use shared Content, including their references. `FDnd5eLanguageScriptDefinitionDetails.Fonts` is also `TArray<FDnd5eMediaReference>{}`. Font paths must be dataset-relative; the importer neither opens fonts nor downloads them.

## Identity and catalogs

`Dnd5e::Rules::TryMakeId` validates the supported category and identity parts. Names and publications are trimmed and folded to lowercase before percent escaping. Dataset namespaces preserve case. The opaque source key uses `dnd5e:rule:v1:<escaped-name>|<escaped-source>`; category remains a separate identity component. Use the helper rather than constructing keys manually.

[FDnd5eRuleDefinitionCatalog](../Source/Dnd5e/Public/Catalog/Rules/Dnd5eRuleDefinitionCatalog.h) provides atomic ReplaceDefinitions, exact TryGetDefinition, QueryIds, MatchSelector, ResolveReference and FindPriorPrintings. The last of these returns the installed definitions that explicitly name the selected publication as a reprint target. The caller owns synchronization. Queries return IDs in installed order; empty filters select all installed records. A supplied name/source filter matches an exact trimmed value without case sensitivity. Namespace filters are exact and case-sensitive. Successful empty replacement clears the catalog; rejected replacement preserves it.

[UDnd5eRuleDefinitionCatalogObject](../Source/Dnd5e/Public/Catalog/Rules/Dnd5eRuleDefinitionCatalogObject.h) owns a catalog for Blueprint consumers. Construct an object with a suitable Outer, retain it in a reflected property in the host, and use its callable methods. Read operations return value copies.

## Reference resolution

The shared Content reader now constructs explicit-source target IDs for these categories in spell, item, creature, and rule descriptions. Existing selector-only references also resolve through the rule catalog. Owners do not need to be rewritten or reimported solely to resolve an already retained selector.

`EDnd5eRuleDefinitionMatchStatus` distinguishes NotAttempted, Matched, MissingSource, Ambiguous, NoMatch, InvalidInput, and UnsupportedCategory. MatchSelector clears Candidates before matching. ResolveReference also resets the output record and fills it only on Matched. Conflicting explicit target IDs and selectors are invalid. The requested namespace must agree with the explicit target ID. Load owners and definitions under the same logical dataset namespace when resolving explicit IDs; cross-dataset namespaces are not implicitly remapped.

An omitted publication always returns MissingSource, including when there is one candidate. Candidates help a caller request explicit source context; they do not authorize retrieval as an unambiguous resolved result. No publication is inferred from the owning spell, item, or creature. Class references and subclass-feature references found in these definitions also retain typed selectors, including class/subclass publications and feature level. Their catalogs are not imported by this batch. Unsupported target domains remain typed selectors. Cross-domain reprint objects retain their tag and UID in source evidence and ReprintSelectors. Source-qualified variant rules receive normalized IDs. Include `variantrules.json` in the same catalog to resolve them. Hazard reprints use the [Traps and Hazards](traps-hazards.md) catalog.

## Readers and local loading

[FDnd5eJsonRuleDefinitionReader](../Source/Dnd5eJson/Public/Readers/Rules/Dnd5eJsonRuleDefinitionReader.h) accepts supplied JSON text through Read or ReadDocuments. Recognized primary arrays are condition, disease, status, action, skill, sense, language, languageScript and variantrule. Recognized supplementary arrays use the corresponding Fluff suffix except languageScript and variantrule. Primary/supplement order across documents does not matter. Exact namespace/category/name/publication identity controls attachment; duplicate primary IDs and duplicate supplement IDs fail. Unmatched supplements are counted and diagnosed.

`FDnd5eJsonRuleDefinitionReadResult` exposes `EDnd5eJsonReadStatus Status = NotAttempted`, `TArray<FDnd5eRuleDefinition> Definitions{}`, `TArray<FDnd5eDiagnostic> Diagnostics{}`, `int32 AttachedSupplements = 0`, and `int32 UnmatchedSupplements = 0`. Failure returns no partial definitions or attachment counts.

[UDnd5eJsonRuleDefinitionLibrary](../Source/Dnd5eJson/Public/Readers/Rules/Dnd5eJsonRuleDefinitionLibrary.h) exposes BuildCatalog for supplied documents and LoadCatalog for selected local files. Both publish only after successful conversion and catalog validation.

`FDnd5eJsonRuleDefinitionLoadRequest` has `FString DatasetRoot{}`, `FString DatasetNamespace{}`, and `TArray<FString> Files`. Files defaults to conditionsdiseases.json, actions.json, skills.json, senses.json, and languages.json. Select a local data directory as DatasetRoot. To attach the available artwork, explicitly append fluff-conditionsdiseases.json and fluff-languages.json. The file selection is otherwise caller-controlled; local paths and source data stay outside the plugin repository.

```cpp
FDnd5eJsonRuleDefinitionLoadRequest Request;
Request.DatasetRoot = SelectedDataDirectory;
Request.DatasetNamespace = TEXT("my-rules");
Request.Files.Add(TEXT("variantrules.json"));
Request.Files.Add(TEXT("fluff-conditionsdiseases.json"));
Request.Files.Add(TEXT("fluff-languages.json"));
const auto Result = UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(CatalogObject, Request);
```

## Validation and preservation

The shared `UDnd5eContentValidationLibrary::ValidateContent(Owner, Blocks)` validates a domain-independent Content array. It retains the existing depth/visited-struct limits and returns owner IDs, paths and diagnostics. ValidateSpellContent remains available with its spell-specific roots. Catalog replacement checks category/Details agreement, identity consistency, supported skill abilities, action timings and selectors, font path safety and Content structure.

The readers use the existing JSON syntax, duplicate-key, input-size, depth and Content budgets. ReadDocuments additionally limits selection to 1024 documents, 100000 total primary/supplement rows and 64 Mi characters. The loader reuses the bounded local-document service (16 MiB per file, 64 MiB total), preflights every selected path, rejects traversal/duplicate files, and preserves the active catalog on failure.

Unknown definition fields remain in SourceRecordJson and produce metadata diagnostics. Unsupported Content remains explicit fallback data with diagnostics. Rule definition _copy assembly is rejected as unsupported rather than being presented as an applied inheritance operation. The [Variant Rules browser](variant-rules.md#editor-browser) exposes the rule publications and their artwork. It reads local files only.

## Verified snapshot

The 2.39.0 snapshot supplies 363 definitions from the five default files and 231 additional rule publications from `variantrules.json`. All 39 selected supplements attach to the original definitions. See [automated tests](testing.md#shared-rule-definitions) for selection and verification.
