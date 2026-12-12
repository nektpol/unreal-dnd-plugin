# Optional features and feats

Character options import selected local feat and optional-feature documents into a source-qualified read-only catalog. They reuse shared Content, provenance, source memberships, spell grants, proficiency choice values, ability minimums, distances and grant progressions. They do not evaluate eligibility or apply a selection to a character.

## Files and API

Runtime code is grouped under `Options` and `Catalog/Options`; JSON adapters are under `Readers/Options`. `FDnd5eCharacterOption` represents either existing Category.Feat or Category.OptionalFeature identities. No new gameplay tags are required.

`FDnd5eJsonOptionReader::ReadDocuments` accepts document text and explicit namespace/path contexts. It reads `feat`, `optionalfeature`, `featFluff` and `optionalfeatureFluff` arrays. `UDnd5eJsonOptionLibrary::BuildCatalog` publishes a complete replacement only after conversion and native validation succeed. `LoadCatalog` selects `feats.json` and `optionalfeatures.json` from an explicit local data root, plus `fluff-feats.json` and `fluff-optionalfeatures.json` when supplementary loading is enabled. Shared local-file checks reject unsafe paths, oversized inputs and invalid contexts. No network access or automatic packaging is performed.

`UDnd5eOptionCatalogObject` exposes Blueprint-callable replacement, copied record retrieval, category/namespace ID queries, selector matching, reference resolution and progression-definition queries. Exact identities use namespace, category, normalized name and publication; escaping preserves part boundaries. Display names do not merge same-name publications. Failed replacement preserves the previous catalog, and failed lookup resets its output.

## Record chapters

### Identity, Content and publications

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | ID, display name, contributing origins and memberships |
| Identity | `FDnd5eRecordSelector{}` | Explicit name, publication and category |
| Description | `TArray<FDnd5eContentBlock>{}` | Shared structured entries |
| FeatureTypes | `TArray<FString>{}` | Authored optional-feature type codes |
| FeatCategory | `FString{}` | Authored feat category code |
| TraitLabels | `TArray<FString>{}` | Authored trait index labels |
| bIsVariantFeature | `bool = false` | Explicit class-feature variant flag |
| OtherSources / AdditionalSources | `TArray<FDnd5eRecordProvenance>{}` each | Separate citation lists, using the shared source-citation reader |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>{}` | Explicit reprint destinations, including cross-category targets declared through a tag/UID object |
| bHasSupplementaryContent | `bool = false` | Whether selected lore/images were attached |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Shared lore and artwork definitions |
| SourceRecordJson | `FString{}` | Complete assembled source evidence |
| PreservedFields | `TArray<FDnd5eOptionExtension>{}` | Unknown future declarations with field name, full JSON and located metadata |

Unknown future top-level fields produce PreservedDeclaration diagnostics. Unsupported required shapes fail atomically. An accepted future field is not silently described as typed semantic coverage.

### Prerequisites

`Prerequisites` is `TArray<FDnd5eOptionPrerequisite>{}`. Its outer elements are alternatives (**OR**); each element's `TArray<FDnd5eOptionRequirement> AllOf{}` is a conjunction (**AND**). Metadata retains the original declaration and location.

`EDnd5eOptionRequirementKind` distinguishes level, ability, feat, optional feature, species, background, spell, proficiency, campaign, named feature, item description, pact, feat category, exclusive feat category, the three distinct spellcasting predicates, other prose and summarized prose.

`FDnd5eOptionRequirement` has `int32 Level = 0`, `FDnd5eRecordSelector Class{}` and `Subclass{}`, `bool bVisible = false`, `bVisibleStats = false`, and `bFlag = false`. It retains `TArray<FDnd5eAbilityMinimumGroup> AbilityAlternatives{}`; each group's minimums are jointly required, while groups are alternatives. `TArray<FDnd5eOptionProficiencyAlternative> ProficiencyAlternatives{}` likewise retains alternatives of conjunctive `FDnd5eOptionProficiencyPredicate` values, with separate `FString Domain{}` and `Value{}`.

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

## Class references and progression definitions

`UDnd5eOptionLibrary::ReportClassReferences` walks class Content and explicit required progression selectors. `ReportOptionReferences` also inspects prerequisite feat/optional-feature selectors. Both return detached `FDnd5eOptionReferenceReport` values containing collection status, diagnostics and `TArray<FDnd5eOptionResolution>{}`. A resolution retains its model path, selector, match status and candidate IDs.

A supplied publication resolves case-insensitively within the exact requested namespace. MissingSource retains candidates without selecting a publication, even when only one candidate exists. Conflicting explicit IDs/selectors are InvalidInput. Reprints retain their own targets rather than rewriting the original record.

`QueryProgression` matches the authored `featureType` or feat `category` codes. Results are available definitions from the chosen namespace, **not an eligibility result or granted selections**. Required selectors are resolved separately. Class source, feature source, edition and character eligibility are not inferred from a category filter.

## Editor inspection

See [Class editor browser](class-browser.md). Enable **Load Character Options** and select **Option Dataset Root**, pointing to the containing `data` directory. When that field is empty, the toolbar uses the parent of the class directory. Loading stages class and option catalogs together: failure in either preserves both active catalogs and sends no refresh event.

**Options & feats** lists every loaded definition and displays prerequisites, prose, ability/training/sense/spell grants, resource costs, lore, citations and reprints. Class progression candidates and explicit resolved references offer Inspect buttons. Typed details contains a read-only detached option snapshot. The shared Images page displays local class/option artwork, including WebP, with titles, credits and background hints. Set Artwork Root to the supplied image pack's `img` directory. Full image metadata remains in Typed details.

## Verification

Portable tests cover alternative/conjunction semantics, ability choices and caps, resource bounds, repeatability presence, copied lore, authored versions, source-aware resolution, atomic rejection and the production browser. The opt-in `Dnd5e.Options.LocalSnapshot` case uses `-Dnd5eOptionsRoot=<absolute-data-directory>`, loads the complete files, independently traverses actual Content and class references, and writes aggregate coverage under host `Saved/Automation/OptionAudit`. [Automated tests](testing.md) records the verified counts and limitations.

### Supplied snapshot results

The full 2.39.0 snapshot converts 305 primary feats, 221 optional features and nine generated feat versions (535 records). All 45 supplementary rows attach. The assembled records contain 350 prerequisite alternatives, 179 ability-increase alternatives, 205 spell-grant sets, 66 training/defense grant fields, eight sense grants and 134 reprint selectors. The audit independently traverses 1,514 Content references and reports zero preserved declaration fields and zero unsupported Content diagnostics.

Across the complete class snapshot, 236 option references are collected: all 175 explicit-source targets match, 61 omitted-source references retain MissingSource, and zero explicit targets are absent. All 40 class optional-feature/feat progression declarations have supplied matching definitions. These counts describe the selected files, not automatic eligibility, filter execution or complete interpretation of prose mechanics.

See [automated tests](testing.md) for the current Win64 build, selected test count and reflected model coverage.
