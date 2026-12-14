# Class and feature data

This workstream imports classes, subclasses, class features, and subclass features from selected local class documents. It provides qualified identities, copy assembly, feature-list links, level tables, selected progression/value fields, lore, and native/Blueprint catalogs. All top-level declaration fields in the supplied snapshot now have dedicated mappings, including ability/proficiency choices, starting equipment, additional spells and publication citations. The inspected primary and supplementary Content also converts without opaque fallbacks; importing a row does not establish full class-rule support.

## Contents

- [Models](#models)
- [Qualified identity](#qualified-identity)
- [Feature UID defaults](#feature-uid-defaults)
- [Copies and provenance](#copies-and-provenance)
- [Catalogs and loading](#catalogs-and-loading)
- [Grants and requirements](#grants-and-requirements)
- [Shared Content](#shared-content)
- [Remaining coverage](#remaining-coverage)

## Models

[Dnd5eClassRecord.h](../Source/Dnd5e/Public/Classes/Dnd5eClassRecord.h) and [Dnd5eClassTypes.h](../Source/Dnd5e/Public/Classes/Dnd5eClassTypes.h) declare exported Blueprint-visible values. Model fields are EditAnywhere/BlueprintReadWrite. Reader result fields are BlueprintReadOnly.

### FDnd5eClassRecord

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | Shared identity, name, classifications and contributing provenance |
| Identity | `FDnd5eRecordSelector{}` | Complete qualified identity selector |
| ShortName | `FString{}` | Authored subclass short name when supplied |
| Level | `int32 = 0` | Feature level; zero for class/subclass records |
| Description | `TArray<FDnd5eContentBlock>{}` | Ordered feature entries |
| Features | `TArray<FDnd5eClassFeatureLink>{}` | Authored ordered class/subclass feature lists |
| Progressions | `TArray<FDnd5eClassProgression>{}` | Cantrips, known/prepared spells, and fixed known-spell values |
| LevelTables | `TArray<FDnd5eContentBlock>{}` | Shared table blocks for level tables |
| ParentClass | `FDnd5eRecordSelector{}` | Declared owning class |
| ParentSubclass | `FDnd5eRecordSelector{}` | Owning subclass for subclass features |
| bHasHitDice | `bool = false` | Distinguishes absent hit dice |
| HitDice | `FDnd5eDiceExpression{}` | Unevaluated authored hit-dice expression |
| SavingThrows | `FGameplayTagContainer{}` | Existing Ability tags for saving throw proficiencies |
| SpellcastingAbility | `FGameplayTag{}` | Existing Ability tag, when supplied |
| CasterProgression | `FString{}` | Source progression classification |
| PreparedSpellsExpression | `FString{}` | Unevaluated source formula |
| PreparedSpellsChange | `FString{}` | Source declaration for prepared-spell changes |
| SubclassTitle | `FString{}` | Authored subclass grouping title |
| bIsSidekick | `bool = false` | Source sidekick classification |
| bIsVariantFeature | `bool = false` | Source variant-feature classification |
| bHasHeaderLevel | `bool = false` | Distinguishes absent presentation heading depth |
| HeaderLevel | `int32 = 0` | Source heading depth, separate from feature level |
| FeatureType | `FString{}` | Source feature presentation type |
| ConsumedResource | `FString{}` | Authored resource name |
| bHasResourceAmount | `bool = false` | Whether a fixed resource amount was declared |
| ResourceAmount | `int32 = 0` | Declared fixed amount |
| bHasResourceRange | `bool = false` | Whether a resource amount range was declared |
| ResourceMinimum | `int32 = 0` | Inclusive declared minimum |
| ResourceMaximum | `int32 = 0` | Inclusive declared maximum |
| Relationships | `TArray<FDnd5eRecordRelationship>{}` | Reprints and retained source evidence |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>{}` | Qualified declared reprint targets |
| PreservedFields | `TArray<FDnd5eClassPreservedField>{}` | Explicit declaration coverage gaps |
| bHasSupplementaryContent | `bool = false` | Whether selected lore was attached |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Shared lore and image blocks |
| PrimaryAbilities | `TArray<FDnd5eAbilityGroup>{}` | Alternatives of jointly applicable primary abilities |
| bHasStartingProficiencies | `bool = false` | Distinguishes an omitted starting-proficiency object |
| StartingProficiencies | `TArray<FDnd5eProficiencyGrant>{}` | Structured alternatives and separate authored display |
| bHasMulticlassing | `bool = false` | Distinguishes absent from explicit empty multiclassing |
| bHasMulticlassRequirements | `bool = false` | Whether requirements were explicitly declared |
| MulticlassRequirements | `FDnd5eAbilityRequirements{}` | All minima, OR groups and requirement Content |
| MulticlassProficiencies | `TArray<FDnd5eProficiencyGrant>{}` | Training declared when multiclassing |
| bHasItemMasteries | `bool = false` | Whether the mastery flag was declared |
| bItemMasteries | `bool = false` | Explicit authored mastery flag, including false |
| GrantProgressions | `TArray<FDnd5eGrantProgression>{}` | Optional-feature, feat and mastery level counts |
| bHasStartingEquipment | `bool = false` | Whether a starting-equipment object was declared |
| StartingEquipment | `FDnd5eStartingEquipment{}` | Whole-bundle alternatives, quantities, currency and parsed presentation |
| AdditionalSpells | `TArray<FDnd5eSpellGrantSet>{}` | Named blocks of spell selections with unlocks and usage groups |
| FixedKnownSpells | `TArray<FDnd5eFixedSpellProgression>{}` | Explicit owner-level/spell-level count cells |
| bHasFixedSpellsAllowLowerLevel | `bool = false` | Presence of spellsKnownProgressionFixedAllowLowerLevel |
| bFixedSpellsAllowLowerLevel | `bool = false` | Explicit permission flag, including false |
| OtherSources | `TArray<FDnd5eRecordProvenance>{}` | Other publication citations, separate from contributing row origins |
| bHasIsReprinted | `bool = false` | Whether the source isReprinted flag was declared |
| bIsReprinted | `bool = false` | Explicit reprint flag; does not invent a target |
| SourceRecordJson | `FString{}` | Complete assembled source object |

Explicit edition values classic/one map to the existing Original2014/Revised2024 tags. Unknown edition values retain source evidence with a diagnostic. Publications and source membership flags do not silently select an edition. Raw availability hints and remaining source metadata are available in the source snapshot and provenance.

### Supporting values

The shared [FDnd5eSubclassSelector](shared-models.md#fdnd5esubclassselector) qualifies a subclass by its owning class. The outer selector carries the subclass short name and publication.

`FDnd5eClassFeatureLink` contains `FDnd5eRecordSelector DeclaredSelector{}`, `FDnd5eRecordSelector EffectiveSelector{}`, `FDnd5eRecordId TargetId{}`, `FString SourceUid{}`, `bool bAppliedSourceDefaults = false`, `bool bGainSubclassFeature = false`, `bool bGainSubclassFeatureHasContent = false`, `TArray<FDnd5eInlineContent> TableDisplayName{}`, and `FDnd5eContentMetadata Metadata{}`. Subclass unlocks remain declarations; the plugin does not choose a subclass or grant its features.

`FDnd5eClassProgression` contains `FString Field{}`, `TArray<FDnd5eNumber> Values{}`, and `FDnd5eContentMetadata Metadata{}`. Array index zero represents class level one. Values are not cumulative gains or multiclass progression calculations.

`FDnd5eClassPreservedField` contains `FString Field{}`, `FString SourceJson{}`, and `FDnd5eContentMetadata Metadata{}`. Object, array, and scalar declarations remain recoverable JSON fragments. A PreservedDeclaration diagnostic identifies each unmodeled declaration. These fields are incomplete semantic coverage, not an alternative claim of typed rule support.

## Qualified identity

`Dnd5e::Classes::TryMakeId` validates a complete selector. It uses shared identity normalization and escaping. Namespace case is preserved; names and publication identifiers are trimmed and folded to lowercase. The opaque source key starts with `dnd5e:class:v1:`. Category remains a separate identity component.

| Category | Identity components before escaping |
| --- | --- |
| Class | Name, publication |
| Subclass | Short name, class name, class publication, subclass publication |
| ClassFeature | Feature name, class name, class publication, level, feature publication |
| SubclassFeature | Feature name, class name, class publication, subclass short name, subclass publication, level, feature publication |

Same-name features at different levels or under different parents remain distinct. Use the helper rather than building keys manually. Complete inline class/subclass/feature references now receive their domain IDs; incomplete selectors retain their omissions. Item mastery/property references likewise reuse the existing definition identity helper when their publication is explicit.

## Feature UID defaults

`Dnd5e::Classes::ParseFeatureUid` preserves the declared UID or, when explicitly requested, applies the inspected source UID defaults. `CompleteSelector` applies PHB for an omitted class publication and an omitted subclass publication; feature publication defaults to the class publication for class features or subclass publication for subclass features. This is format normalization, not inference from an owning spell or selected edition.

Strong classFeatures/subclassFeatures fields and structured refClassFeature/refSubclassFeature blocks use this declared source grammar. Feature links expose both declared and effective selectors and mark whether defaults were applied. Generic inline tokens preserve source omission. `ResolveReference` applies UID defaults only when the caller sets bApplyFeatureUidDefaults; its default-free path returns MissingSource for incomplete selectors, even when only one candidate exists.

## Copies and provenance

The reader stages all selected rows before resolving copies, allowing cross-document dependencies. Qualified identity determines the target. Missing targets, cycles, excessive depth, duplicate identities and unsupported modifiers fail atomically. Child fields replace inherited fields. Publication metadata excluded by the source copy policy is inherited only when its _preserve flag allows it. The inspected primary copies have no modifiers; supplementary image appendArr modifiers are supported.

Primary provenance precedes dependency provenance. Each origin keeps its original source object, including copy declarations. SourceRecordJson keeps the assembled object. Inherited Content field origins retain their contributing file, pointer and publication. Lore can attach directly, follow an explicit _subclassFluff declaration, or follow a copied parent's available lore. Helper lore rows used as copy dependencies do not become catalog records.

## Catalogs and loading

[FDnd5eClassCatalog](../Source/Dnd5e/Public/Catalog/Classes/Dnd5eClassCatalog.h) provides ReplaceRecords, TryGetRecord, QueryIds, MatchSelector, ResolveReference and GetRecordCount. Failed replacement preserves the previous snapshot. Successful empty replacement clears it. Returned values are independent copies. The caller owns synchronization.

[UDnd5eClassCatalogObject](../Source/Dnd5e/Public/Catalog/Classes/Dnd5eClassCatalogObject.h) exposes those operations to Blueprint. Retain the constructed object in the host. Match results distinguish NotAttempted, Matched, MissingSource, Ambiguous, NoMatch, InvalidInput and UnsupportedCategory. Subclass matching can use its short name or authored display name with the same parent/source context. Reference copy-out is reset on failure; an explicit target ID must agree with the selector and namespace. Use the same logical dataset namespace for owners and target definitions; catalogs do not implicitly bridge unrelated namespaces.

[FDnd5eJsonClassReader::ReadDocuments](../Source/Dnd5eJson/Public/Readers/Classes/Dnd5eJsonClassReader.h) accepts supplied class/feature/lore documents without I/O. `FDnd5eJsonClassReadResult` exposes `EDnd5eJsonReadStatus Status = NotAttempted`, `TArray<FDnd5eClassRecord> Records{}`, `TArray<FDnd5eDiagnostic> Diagnostics{}`, `int32 CopiesResolved = 0`, `int32 SupplementsAttached = 0`, and `int32 UnmatchedSupplements = 0`. Failure returns no partial rows or success counters.

[UDnd5eJsonClassLibrary](../Source/Dnd5eJson/Public/Readers/Classes/Dnd5eJsonClassLibrary.h) provides BuildCatalog for supplied documents and LoadCatalog for a selected local class directory. LoadCatalog reads index.json and, when requested, fluff-index.json. It reads only their selected files, rejecting traversal and duplicate selections. It reuses the bounded local-document service; no source files, images or fonts are acquired or packaged automatically.

```cpp
const auto Result = UDnd5eJsonClassLibrary::LoadCatalog(
    CatalogObject, SelectedClassDirectory, TEXT("my-dataset"), true);
```

The reader caps inputs at 1024 documents, 100000 rows, 64 Mi characters total, and 64 inheritance steps. Per-document JSON and Content budgets remain in force; file loading also enforces the shared byte limits.

## Grants and requirements

Class records compose the canonical shared [grants and requirements](shared-models.md#grants-and-requirements). Native values live in Grants, and reusable adapter helpers live in Readers/Grants; class composition remains in Classes.

`ReadPrimaryAbilities` maps primaryAbility to alternative Ability-tag groups. `ReadProficiencyGrants` reads startingProficiencies and multiclassing.proficienciesGained using the same domain/option/choice types. It preserves presentation strings and objects alongside structured grants. Display-only weapon/tool text is not treated as machine-executable grant logic. `ReadAbilityRequirements` retains explicit minima, separate OR clauses and requirement entries. Missing revised-class requirements remain absent; primary abilities do not silently become score thresholds.

`ReadGrantProgressions` maps optionalfeatureProgression and featProgression to category-qualified declarations with type/category filters, dense or sparse counts and required selectors. `ReadMasteryProgression` uses the same progression value for itemMasteriesProgression; the separate itemMasteries flag retains explicit presence. Sparse levels and count meanings are preserved without calculating level gains or applying features. These are data-reader helpers, not Blueprint character-generation commands.

`ReadStartingEquipment` maps defaultData groups through the shared [equipment grant models](shared-models.md#equipment-grants), preserving complete bundles, item selectors, quantities, equipment-category alternatives, copper-valued currency and special equipment. Default/entry presentation and the parsed gold alternative remain separate from structured grants.

`ReadAdditionalSpells` maps known, innate, prepared and expanded declarations through shared [spell grant models](shared-models.md#additional-spell-grants). It preserves owner-level versus accessible-spell-level unlocks, named blocks, specific spells, filters and explicit choices, shared/per-spell usage groups, ability-based use counts, resource costs and cast-level suffixes. Omitted publications remain selectors. `ReadFixedSpellProgression` converts the fixed known-spell matrix; the allow-lower-level flag retains explicit presence/value separately.

`ReadSourceCitations`, shared with rule definitions, converts otherSources into typed provenance values while retaining their citation role and inherited source locations. They do not become primary row origins or edition assignments. isReprinted retains its explicit boolean value; reprintedAs remains the separate target-selector/relationship declaration.

Malformed choices, invalid abilities/minima, noncanonical levels, excessive required selections and invalid field types fail atomically with source-located diagnostics. Native catalog replacement validates the same models. Full assembled source and original declarations remain available as evidence, including copied field origins.

## Shared Content

The shared [Choice block](shared-models.md#choice-blocks) preserves optional cardinality and ordered Content options. Structured feature/feat/optional-feature references remain data for the caller to present and resolve.

Level tables use the shared table model. Signed bonus cells retain numeric values and their source role, zero speed bonuses retain zero while displaying an em dash, and dice cells reuse DiceRoll annotations with original object evidence. The shared reader also maps ability-based DC/attack formulas, internal page links, literal-title tooltips, standalone items, reference list children, embedded stat-block requests and grouped tables. Formula evaluation, feature application and character state remain consumer-owned. Unknown future Content still uses explicit fallback data with diagnostics.

## Remaining coverage

All 345 declaration fields identified by the previous audit now have dedicated typed mappings. The inspected snapshot has zero PreservedFields entries and zero PreservedDeclaration diagnostics. Unknown fields in future/custom documents still use the explicit preservation mechanism; the importer does not silently treat an unknown field as modeled.

All 194 previously reported Content fallbacks now have supported mappings. The audit requires zero unsupported Content diagnostics and zero opaque Content owners, independently checking the converted trees through validation and reference collection. Filter/formula evaluation, target resolution in unread domains and complete prose-rule interpretation remain consumer or future-model work. The [class editor browser](class-browser.md) now inspects these records, including progression tables, declared features, grants and lore. The [option catalog](character-options.md) resolves explicit references to feats, optional features and character creation options. Progression filters select feat and optional-feature definitions. Missing-source outcomes retain candidates. Character building and grant application remain separate consumer tasks. See [Automated tests](testing.md) for verified scope and local audit selection.

## Verified source slice

Verified on 4 December 2026 against the supplied 5etools 2.39.0 indexed class directory. All 2,536 primary rows import: 30 classes, 330 subclasses, 677 class features and 1,499 subclass features. All 199 primary copies resolve. Lore attaches to 268 records, including copied and explicitly referenced lore. All 2,042 declared feature-list links resolve in the selected complete snapshot.

The declaration audit now reports zero preserved fields. The completed final batch covers 213 additionalSpells declarations, 27 startingEquipment declarations, 99 otherSources declarations, 2 isReprinted flags, 2 fixed-spell matrices and 2 allow-lower-level flags. These 345 counts include assembled copies. Independent source walks compare every spell selection, exact named UID multiplicity, equipment group/bundle/grant counts and equipment currency totals against typed output.

The source snapshot now reports zero unsupported Content diagnostics and zero opaque Content owners, alongside zero preserved declaration fields. The unknown-form preservation mechanism remains intact for future/custom input. Data conversion does not establish complete D&D prose-rule execution. [Automated tests](testing.md) lists the current Win64 build and optional local audit.

## Complete class reference collection

`UDnd5eClassContentLibrary::CollectClassReferences` accepts one qualified class/subclass/feature record and returns copied `TArray<FDnd5eContentReferenceOccurrence>` values plus diagnostics. It collects description and level-table Content, supplementary entries/images, equipment presentation and fixed item selectors, multiclass requirement prose, proficiency display inlines, feature links/table labels, parent selectors, reprints, named spell grants and required progression selections. Filter expressions are declarations and do not invent record occurrences.

Every occurrence has a model path and the existing shared reference payload. Source-omitted selectors remain omitted; feature links use their already declared effective IDs. Inputs are unchanged. Failure resets all occurrences, including when a later structured selector is malformed; collection is limited to 100,000 occurrences alongside the shared Content traversal bounds. It does not choose external dataset namespaces or replace unresolved publications with guessed values.

The browser's References page shows the class, selected subclass and their declared feature inventories. Existing class/option catalogs provide explicit match statuses and source-qualified Inspect navigation. Other target domains and publication omissions remain readable selectors; their own import workstreams determine target availability. The Images page completes local class/subclass/option artwork presentation. Character construction, prerequisite/filter execution and gameplay application are outside the current data-reading implementation scope.

The full inspection audit traverses all 2,536 records and collects 13,680 reference occurrences, including 8,289 outside the main description/level-table/supplementary trees. All 189 unique local class/subclass artwork references decode successfully from the supplied image pack. Host-only aggregate report: `Saved/Automation/ClassAudit/inspection-coverage.tsv`.
