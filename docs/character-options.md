# Character creation options, optional features and feats

The option catalog combines three categories of character data. Use it to inspect prerequisites, rules text, choices, artwork and published versions. The importer leaves eligibility checks and character changes to consumers.

## Files and API

`FDnd5eCharacterOption` lives under `Options`, with catalog code under `Catalog/Options` and JSON adapters under `Readers/Options`. Each category uses its existing gameplay tag.

| Category | Primary file and array | Supplementary file and array |
| --- | --- | --- |
| `CharacterOption` | `charcreationoptions.json` → `charoption` | `fluff-charcreationoptions.json` → `charoptionFluff` |
| `Feat` | `feats.json` → `feat` | `fluff-feats.json` → `featFluff` |
| `OptionalFeature` | `optionalfeatures.json` → `optionalfeature` | `fluff-optionalfeatures.json` → `optionalfeatureFluff` |

`FDnd5eJsonOptionReader::ReadDocuments` accepts selected document text with namespace and relative path contexts in any order. `UDnd5eJsonOptionLibrary::BuildCatalog` validates the complete set before publishing a replacement. An invalid document, malformed record or duplicate identity leaves the active catalog intact.

`UDnd5eJsonOptionLibrary::LoadCatalog` reads an explicit local directory. It supports the original feat and optional-feature pair, a standalone character creation file, or all three primary files together. When either member of the pair is present, both are required. Enabling supplementary loading requires a matching supplementary file for every selected primary file. Disable it for a primary-only load. Files stay local and outside the packaged plugin.

`UDnd5eOptionCatalogObject` exposes Blueprint-callable replacement, copied record retrieval, namespace and category queries, selector matching, reference resolution and progression queries. The key combines namespace, category, normalized name and publication. A feat and a secret with the same name and publication have distinct IDs. Failed lookup resets its output.

### Character creation types

`CreationTypes` stores the ordered, nonempty `optionType` array for character creation records. Every code must be a nonblank string. Unknown codes remain readable verbatim. These codes are independent of feat categories and class progression filters.

| Code | Display label | Supplied records |
| --- | --- | ---: |
| `CS` | Character Secret | 17 |
| `SG` | Supernatural Gift | 10 |
| `RF:B` | Background Replacement Feature | 9 |
| `DG` | Dark Gift | 8 |

To retrieve the 44 records through C++ or Blueprints, call `QueryIds` with the loaded namespace and `Dnd5e.Category.CharacterOption`, then use `TryGetRecord` for the selected ID. In C++ the native tag is `Dnd5e::Category::CharacterOption`.

## Record chapters

### Identity, Content and publications

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | ID, display name, contributing origins and memberships |
| Identity | `FDnd5eRecordSelector{}` | Explicit name, publication and category |
| Description | `TArray<FDnd5eContentBlock>{}` | Shared structured entries |
| FeatureTypes | `TArray<FString>{}` | Authored optional-feature type codes |
| CreationTypes | `TArray<FString>{}` | Authored character creation type codes |
| FeatCategory | `FString{}` | Authored feat category code |
| TraitLabels | `TArray<FString>{}` | Authored trait index labels |
| bIsVariantFeature | `bool = false` | Explicit class-feature variant flag |
| OtherSources / AdditionalSources | `TArray<FDnd5eRecordProvenance>{}` each | Separate citation lists, using the shared source-citation reader |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>{}` | Explicit reprint destinations, including cross-category targets declared through a tag/UID object |
| SupplementaryTextHint / SupplementaryImagesHint | `EDnd5eDataAvailability::Unknown` each | Source flags for lore and artwork, independent of which supplementary files were loaded |
| bHasSupplementaryContent | `bool = false` | Whether selected lore/images were attached |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Shared lore and artwork definitions |
| SourceRecordJson | `FString{}` | Complete assembled source evidence |
| PreservedFields | `TArray<FDnd5eOptionExtension>{}` | Unknown future declarations with field name, full JSON and located metadata |

Unknown future top-level fields produce PreservedDeclaration diagnostics. Unsupported required shapes fail atomically. An accepted future field is not silently described as typed semantic coverage.

### Prerequisites

`Prerequisites` is `TArray<FDnd5eOptionPrerequisite>{}`. Its outer elements are alternatives (**OR**). Each element's `TArray<FDnd5eOptionRequirement> AllOf{}` is a conjunction (**AND**). Metadata retains the original declaration and location. Each alternative can carry a separate `TArray<FDnd5eInlineContent> Note{}`. The browser places that note after the conditions. A note alone cannot satisfy the requirement for a condition.

`EDnd5eOptionRequirementKind` distinguishes level, ability, feat, optional feature, species, background, spell, proficiency, campaign, named feature, item description, pact, feat category, exclusive feat category, the three distinct spellcasting predicates, other prose, summarized prose, membership, spellcasting focus and expertise.

`FDnd5eOptionRequirement` has `int32 Level = 0`, `FDnd5eRecordSelector Class{}` and `Subclass{}`, `bool bVisible = false`, `bVisibleStats = false`, and `bFlag = false`. It retains `TArray<FDnd5eAbilityMinimumGroup> AbilityAlternatives{}`; each group's minimums are jointly required, while groups are alternatives. `TArray<FDnd5eOptionProficiencyAlternative> ProficiencyAlternatives{}` likewise retains alternatives of conjunctive `FDnd5eOptionProficiencyPredicate` values, with separate `FString Domain{}` and `Value{}`.

[Bastions](bastions.md) uses these same groups. `Membership` and `SpellcastingFocus` store named alternatives in `Values`. An unrestricted spellcasting focus has `bFlag = true` and an empty list. `Proficiency` and `Expertise` both support skill predicates. `FDnd5eOptionProficiencyPredicate::bAny` defaults to `false`. An unrestricted skill sets `bAny = true` and leaves `Value` empty. Each named skill becomes a separate predicate in the same conjunction and contributes a skill reference with its original location.

Other payloads are `TArray<FDnd5eOptionRequirementChoice> Choices{}`, `TArray<FString> Values{}`, `TArray<FDnd5eInlineContent> Display{}`, `FString Summary{}` and `FDnd5eContentMetadata Metadata{}`. A requirement choice contains a selector, optional subspecies, spell filter and spell suffix, separate display inlines and summary. A spell's `#c` and `#x` declarations remain distinct. Item prerequisite prose stays prose; it does not invent an item record. Omitted class/species/background publications remain omitted. Visibility hints affect presentation only.

### Grants and resources

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| AbilityIncreases | `TArray<FDnd5eAbilityIncreaseOption>{}` | Alternative increase packages |
| Grants | `TArray<FDnd5eOptionGrant>{}` | Skills, tools, languages, armor, weapons, saves, mixed training, expertise, resistance and immunity declarations |
| Senses | `TArray<FDnd5eOptionSense>{}` | Shared measured distances, with separate bonus-distance role |
| AdditionalSpells | `TArray<FDnd5eSpellGrantSet>{}` | Shared spell selections, pools, unlocks and casting abilities |
| GrantProgressions | `TArray<FDnd5eGrantProgression>{}` | Shared optional-feature and feat selection counts |
| ConsumedResource | `FString{}` | Authored resource name |
| bHasResourceAmount / ResourceAmount | `bool = false` / `int32 = 0` | Presence and fixed cost |
| bHasResourceRange / ResourceMinimum / ResourceMaximum | `bool = false` / `int32 = 0` each | Presence and inclusive cost bounds |
| bHasRepeatable / bRepeatable / bRepeatableHidden | `bool = false` each | Presence, repeatability and its display hint |

Ability packages contain `TArray<FDnd5eAbilityIncrease> Fixed{}`, `FGameplayTagContainer ChooseFrom{}`, `TArray<int32> Weights{}`, `int32 Count = 1`, `Amount = 1`, `Maximum = 20`, `bool bHidden = false`, display inlines and metadata. Fixed increases hold an existing Ability identity and an integer amount. An empty Weights array uses Amount per chosen ability. A weighted package assigns its ordered weights to distinct choices. Count equals the number of weights. The [Origins reader](origins.md) also supports signed fixed modifiers and the standard language, gaming set and mixed training pools.

Each option grant has a source-field role, shared `TArray<FDnd5eProficiencyOption> Alternatives{}` and metadata. Training arrays are alternatives; members of one package are jointly granted. Resistance/condition arrays grant all members, including independent choices. Shared choice values distinguish finite `From` lists from a union of choice pools through `bFromPools`; a count of three drawn from skill/tool pools is not limited to two literal strings. Pool/filter expansion is deferred to consumers.

Shared spell grants now support `FGameplayTagContainer AbilityChoices{}` and `bool bInheritAbility = false`, mutually exclusive with a fixed Ability. Inheritance does not guess the owner's casting ability. Shared grant progressions now support `bool bHasWildcardCount = false` and `int32 WildcardCount = 0` for an authored `*` count with no specified owner level. The reader does not assign that count to level one.

### Copies and authored versions

Lore copies resolve by category, publication and namespace, with cycle/depth checks. Contributing origins and inherited field locations are retained. The inspected feat `_versions` generate independent qualified records with `bool bIsGeneratedVersion = false` by default, `FDnd5eRecordId VersionParent{}` and `FString VersionDeclarationJson{}`. The nine supplied versions apply explicit overrides and checked named/indexed array replacements/removals. The complete original version declaration remains available alongside the assembled record. Unsupported modifier modes fail; duplicate generated identities fail atomically.

## References and progression definitions

`UDnd5eOptionLibrary::CollectOptionReferences` returns located references from description, supplementary entries and images, ability and prerequisite displays, notes, structured target selectors, progression requirements, spell grants, reprints and generated version parents. Failure clears the result. The inventory includes destinations outside the option catalog.

`ReportClassReferences` and `ReportOptionReferences` resolve option links and return detached `FDnd5eOptionReferenceReport` values. Each resolution carries a model path, selector, match status and candidate IDs. The option report keeps lineage and reprints separate for display. A qualified `{@charoption Name|Source}` link has an exact option ID. A missing publication yields `MissingSource` with candidates, even when only one candidate exists.

A plain reprint UID inherits its owner's category. A tagged UID keeps its explicit category. For a background reprint, pass the target selector to `UDnd5eOriginCatalogObject::MatchSelector` in the same namespace. Both supplied background targets match. Six species choices across two secrets omit the publication and remain unqualified.

`QueryProgression` matches authored optional-feature `featureType` or feat `category` codes. It returns matching definitions without evaluating eligibility or granting selections.

## Editor inspection

See [Class editor browser](class-browser.md). Enable **Load Character Options** and select **Option Dataset Root**, pointing to the containing `data` directory. When that field is empty, the toolbar uses the parent of the class directory. Loading stages class and option catalogs together. A failure in either preserves both active catalogs and sends no refresh event.

**Options & feats** lists every loaded definition and displays prerequisites, prose, ability/training/sense/spell grants, resource costs, lore, citations and reprints. Use **Character creation only** to show just those definitions in a mixed catalog. Selecting a linked feat or optional feature restores the full list. Class progression candidates and explicit resolved references offer Inspect buttons. Typed details contains a read-only detached option snapshot. The shared Images page displays local class/option artwork, including WebP, with titles, credits and background hints. Set Artwork Root to the supplied image pack's `img` directory. Full image metadata remains in Typed details.

## Verification

Portable tests cover alternative/conjunction semantics, ability choices and caps, resource bounds, repeatability presence, copied lore, authored versions, source-aware resolution, atomic rejection and the production browser. The opt-in `Dnd5e.Options.LocalSnapshot` case uses `-Dnd5eOptionsRoot=<absolute-data-directory>`, loads the complete files, independently traverses actual Content and class references, and writes aggregate coverage under host `Saved/Automation/OptionAudit`. [Automated tests](testing.md) records the verified counts and limitations.

### Supplied snapshot results

The supplied 2.39.0 snapshot produces **579 records** from 305 feats, 221 optional features, 44 character creation options and nine generated feat versions. All 50 supplementary rows attach. Five character creation records include local artwork. All five images decode successfully.

The assembled records contain 352 prerequisite alternatives, 179 ability increase alternatives, 205 spell grant sets, 66 training and defense grant fields, eight sense grants and 136 reprint selectors. The audit counts 1,580 Content references and 2,266 occurrences when structured fields are included. It finds zero preserved declaration fields and zero unsupported Content diagnostics.

The class audit counts 236 option references. All 175 explicit targets match and 61 omit the publication. All 40 class optional-feature and feat progression declarations have matching definitions.

See [automated tests](testing.md) for the current Win64 build, selected test count and reflected model coverage.
