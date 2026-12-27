# Variant rules

The `variantrule` array includes core, optional and variant rules. Each publication is a [shared rule definition](rule-definitions.md) with its own source, description and classification. This lets actions, spells, creatures and other Content owners refer to the same publication. The plugin reads the rules and leaves decisions about which ones apply to the consuming project.

## Editor browser

Enable **Load Shared Rules** in **Dataset settings** to browse conditions, diseases, statuses, actions, skills, senses, languages, and scripts alongside variant rules. **Include Shared Rule Supplementary** adds the condition, disease, and language supplements. Shared records show their category in the list and expose supplementary text and artwork when supplied. A failed companion load keeps the previous catalog.

Open **Tools → Dnd5e → Rules and Publications → Variant and Shared Rules → Dataset Settings**.

| Setting | Value |
| --- | --- |
| Dataset Root | Local directory containing `variantrules.json` |
| Dataset Namespace | Logical dataset name, initially `local-variant-rules` |
| Artwork Root | Optional local `img` directory containing `book` and `variantrules` |
| Load Hazards | Optional. Enable this to read `trapshazards.json` in the same data directory and preview hazard reprints. |

Return to the browser and choose **Load variant rules**. The editor publishes the selected catalogs together. A failed reload keeps the last successful selection available.

| Page | Example from the 2.39.0 dataset |
| --- | --- |
| Overview | **Customizing Ability Scores** includes a table and a labeled link to the source's point-buy calculator. Page links are displayed as text. |
| Images | **Ocean Environs** from GoS has two illustrations. The gallery decodes local images when opened. |
| References | **Simultaneous Effects** from XGE links to its XPHB printing. Follow **Earlier printings** to return. **Falling** from XGE has a hazard reprint. |
| Typed details | Inspect the selected record, memberships, source coordinates, ordered Content, reprint selectors and serialized input row. |

## Model

`FDnd5eRuleDefinition::Header.RecordId.Category` is `Dnd5e::Category::Rule`. The ID uses the same namespace and normalized name and publication as other rule definitions. Two printings with the same name remain independently addressable.

The `Details` payload is [FDnd5eVariantRuleDetails](../Source/Dnd5e/Public/Rules/Dnd5eVariantRuleDetails.h). Use `UDnd5eRuleDefinitionLibrary::TryGetVariantRuleDetails` to extract it. A category or payload mismatch clears the output and returns false.

| Field | C++ type and default | Source |
| --- | --- | --- |
| RuleType | `EDnd5eVariantRuleType::Unspecified` | `ruleType` classifies the rule |
| Layout | `EDnd5eVariantRuleLayout::Unspecified` | Root `type` preserves `entries` as `Entries` and `section` as `Section` |

| Source ruleType | Enum value | Records in 2.39.0 |
| --- | --- | ---: |
| `C` | Core | 115 |
| `O` | Optional | 43 |
| `V` | Variant | 17 |
| `VO` | VariantOptional | 16 |
| Omitted | Unspecified | 40 |
| `P` | Prerelease | 0 |
| `VV` | VariantVariant | 0 |
| `U` | Unknown | 0 |

An explicit unknown classification differs from an omitted one. Unrecognized codes and layouts fail conversion. The reader keeps the following fields in the shared envelope.

| Field | C++ type and default | Data |
| --- | --- | --- |
| Description | `TArray<FDnd5eContentBlock>{}` | Required nonempty `entries`, including nested sections, lists, tables, footnotes, quotes, illustrations and inline links |
| AdditionalSources | `TArray<FDnd5eRecordProvenance>{}` | Publication and page citations from `additionalSources` |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>{}` | Ordered targets from `reprintedAs` |
| Relationships | `TArray<FDnd5eRecordRelationship>{}` | Original string or object evidence and the normalized target ID for each reprint |
| SourceRecordJson | `FString{}` | Serialized primary row, including any unknown declarations |

## C++ and Blueprint loading

The shared loader keeps its original five-file default. Add `variantrules.json` to that list to resolve references between actions and rules. For a rules-only dataset, replace the list with just that file. The editor browser uses the rules-only selection.

```cpp
#include "Readers/Rules/Dnd5eJsonRuleDefinitionLibrary.h"
#include "Rules/Dnd5eRuleDefinitionLibrary.h"
#include "Dnd5eTags.h"

bool LoadVariantRules(UDnd5eRuleDefinitionCatalogObject* Catalog, const FString& Root,
 const FString& DatasetNamespace, TArray<FDnd5eRecordId>& RuleIds, TArray<FDnd5eDiagnostic>& Issues)
{
 RuleIds.Reset();
 FDnd5eJsonRuleDefinitionLoadRequest Request;
 Request.DatasetRoot = Root;
 Request.DatasetNamespace = DatasetNamespace;
 Request.Files.Add(TEXT("variantrules.json"));
 const auto Result = UDnd5eJsonRuleDefinitionLibrary::LoadCatalog(Catalog, Request);
 Issues = Result.Diagnostics;
 if (Result.Status != EDnd5eJsonReadStatus::Success) { return false; }
 RuleIds = Catalog->QueryIds(DatasetNamespace, Dnd5e::Category::Rule, TEXT(""), TEXT(""));
 return true;
}
```

In Blueprint, retain a `UDnd5eRuleDefinitionCatalogObject`. Pass the load request to **Load Catalog** in **Dnd5e | Rules**, check the result status, then use **Query Ids**, **Try Get Definition** and **Try Get Variant Rule Details**. For in-memory documents, use `BuildCatalog` or `FDnd5eJsonRuleDefinitionReader::ReadDocuments`.

## Reference resolution

- `CollectVariantRuleReferences` returns `TArray<FDnd5eContentReferenceOccurrence>` with paths below `/Description` and `/ReprintSelectors`.
- Use `ResolveReference` for `@variantrule` links and `MatchSelector` for an action's `VariantRule`. Only `Matched` identifies a target. A missing publication returns `MissingSource` even with one candidate.
- `FindPriorPrintings` returns direct incoming reprints in the installed catalog. A source-qualified target may have a valid ID and still return `NoMatch` when the selected files omit the record.
- A reprint tagged `hazard` belongs to the [Traps and Hazards catalog](traps-hazards.md). Use the same dataset namespace for both catalogs.

Of 204 inline rule references, 200 have explicit publications and resolve. Four omit the publication. Of 13 reprints, two lead to other rules and two to hazards. The remaining nine point to XDMG publications absent from the supplied rule array. The browser shows their names and publication codes. See [automated coverage](testing.md#variant-rules).
