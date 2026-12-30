# Species, subraces and backgrounds

The Origins reader imports species (called `race` in the input), subraces, backgrounds and their supplementary files. The two categories share a catalog and editor session. Each publication keeps a distinct identity. Imported choices describe the source rules. Applying them to a character is outside this reader.

## Local setup

1. Open **Tools → Dnd5e → Characters → Species and Backgrounds → Dataset Settings**. Set **Dataset Root** to the local `data` directory containing `races.json` and `backgrounds.json`. Set **Dataset Namespace** to the identifier for this collection. The default is `local-origins`.
2. Leave **Include Supplementary** enabled to read `fluff-races.json` and `fluff-backgrounds.json`. Disable it when only the primary pair is available.
3. For art, select the image pack's absolute `img` directory under **Artwork Root**. The gallery reads local files on demand. The plugin does not ship a data or image pack.
4. Enable **Load Character Options** to expand fixed feat definitions. The loader uses the same root unless **Option Dataset Root** is set. It loads the [option files](character-options.md) under the same namespace and supplementary setting.
5. Open **Tools → Dnd5e → Characters → Species and Backgrounds → Open Browser** and select **Load origins**. **Tools → Dnd5e → Characters → Species and Backgrounds → Load Dataset** performs the same load. A failed load preserves the previous catalogs and selection.

The settings are per project and user. Catalogs live in the current editor session. Reload them after restarting or changing files.

## Browser

| Page | What to inspect |
| --- | --- |
| Overview | Publication, aliases, edition, creature types, sizes, movement, measurements and authored text. Nested sections and tables retain their order. |
| Choices & grants | Feature entries, alternative ability packages, training, defenses, senses, feats, starting equipment and spell grants. Expand a matched fixed feat to read its definition. |
| Lore | Attached supplementary text. Availability hints remain independent from the files loaded. |
| Images | Local artwork through the shared PNG, JPEG and Windows WebP gallery. Maximum eight displayed images per selection. External URLs remain references. |
| References | Parent and child links, generated versions, reprints, publication evidence and located selectors. The preview shows up to 1,024 selector rows. |
| Typed details | Read-only reflected copy including provenance, assembled evidence and the original version declaration. |

**Species** includes subspecies and generated versions. Filtering a selected row out clears the details. A reload retains only an exact identity still present. The browser detaches the Details view before replacing its backing record.

## Runtime entry points

The runtime module owns `Origins/` and `Catalog/Origins/`. The JSON adapter lives under `Readers/Origins/`. Editor settings, the session, Slate widgets and automation stay in private editor folders.

| Function | Contract |
| --- | --- |
| `FDnd5eJsonOriginReader::ReadDocuments` | Takes `TArray<FDnd5eJsonDocument>` with explicit namespace and relative path. Supply any combination of supported arrays across documents. Parent and copy dependencies must be supplied. |
| `UDnd5eJsonOriginLibrary::BuildCatalog` | Stages a validated import and replaces a supplied `UDnd5eOriginCatalogObject` only on success. |
| `UDnd5eJsonOriginLibrary::LoadCatalog` | Loads the selected local file set using the common dataset path and file-size checks. No directory scan or network access. |
| `Dnd5e::Origins::TryMakeId` | Makes an ID from namespace, category, name and explicit source. The key uses `dnd5e:origin:v1:` and escaped, normalized name and source separated by a pipe. |
| `FDnd5eOriginCatalog::ReplaceRecords` | Validates canonical IDs, parent relationships, Content, equipment and grant constraints before publishing. |
| `QueryIds`, `GetRecordCount`, `TryGetRecord` | Query by namespace and category, count records, or retrieve a detached value by ID. Empty namespace and invalid category are unrestricted query filters. A lookup miss clears its output. |
| `MatchSelector`, `ResolveReference` | Use `EDnd5eOptionMatchStatus`. Omitted source returns `MissingSource` even with one candidate. A conflicting ID and selector returns `InvalidInput`. Neither authorizes retrieval. |
| `UDnd5eOriginContentLibrary::CollectOriginReferences` | Returns `TArray<FDnd5eContentReferenceOccurrence>` with model paths for narrative, size, lore, images, prerequisites, equipment, feat grants, spells, parents and reprints. Clears partial output on failure. Filters are declarations and do not produce invented target IDs. |

The Blueprint catalog object exposes the native catalog operations. Check `Status == Success` before using a read result. The reader accepts up to 1,024 documents, 67,108,864 aggregate characters, 100,000 rows including supplements and generated versions, and 64 copy edges per recursive traversal. Shared JSON and Content limits also apply.

## Model

### FDnd5eOriginRecord

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader{}` | Canonical ID, display name, aliases and contributing locations |
| Identity | `FDnd5eRecordSelector{}` | Species or Background with authored publication |
| Edition | `FString{}` | Explicit source edition code |
| bIsSubspecies / SubspeciesName | `bool = false` / `FString{}` | Child role and local name, which can be empty |
| ParentSpecies | `FDnd5eRecordId{}` | Exact base species ID for a child |
| OverwrittenFields | `TArray<FString>{}` | Declared replacement flags |
| Species | `FDnd5eSpeciesTraits{}` | Species-specific measurements and traits |
| Description | `TArray<FDnd5eContentBlock>{}` | Assembled primary Content |
| FeatureBlockIndices | `TArray<int32>{}` | Ordered zero-based positions in Description marked by `data.isFeature` |
| Prerequisites | `TArray<FDnd5eOptionPrerequisite>{}` | Alternative conjunctions, including campaigns and separate explanatory notes |
| AbilityIncreases | `TArray<FDnd5eAbilityIncreaseOption>{}` | Alternative fixed, selectable or weighted ability adjustments |
| Grants | `TArray<FDnd5eOptionGrant>{}` | Training choices and joint defense declarations |
| Senses | `TArray<FDnd5eOptionSense>{}` | Darkvision and blindsight distances |
| TraitLabels | `TArray<FString>{}` | Source trait labels |
| AdditionalSpells | `TArray<FDnd5eSpellGrantSet>{}` | Casting abilities, unlocks, selections and usage groups |
| FeatAlternatives | `TArray<FDnd5eOriginFeatChoice>{}` | Alternatives in source order |
| FromFeature | `TArray<FString>{}` | Grant fields attributed to a feature |
| StartingEquipment | `FDnd5eStartingEquipment{}` | Ordered unconditional bundles and alternative groups |
| bHasSupplementaryContent | `bool = false` | A supplied supplementary record was joined |
| SupplementaryTextHint / SupplementaryImagesHint | `EDnd5eDataAvailability = Unknown` each | Authored text and image flags, independent of successful loading |
| SupplementaryContent | `FDnd5eSupplementaryContent{}` | Joined lore and image blocks |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>{}` | Qualified reprints, including cross-category feat targets |
| OtherSources / AdditionalSources | `TArray<FDnd5eRecordProvenance>{}` each | Separate citation lists |
| bIsGeneratedVersion / VersionParent | `bool = false` / `FDnd5eRecordId{}` | Generated version and exact original ID |
| PreservedFields | `TArray<FDnd5eOptionExtension>{}` | Future top-level fields retained with evidence and a warning |
| SourceRecordJson / VersionDeclarationJson | `FString{}` each | Assembled row and original authored version declaration |

### Species traits and choices

| Struct and field | C++ type and default | Meaning |
| --- | --- | --- |
| FDnd5eSpeciesTraits.Sizes | `TArray<EDnd5eSize>{}` | Authored size choices |
| bVariableSize | `bool = false` | Source `V` without forcing a fixed size |
| SizeDescription | `TArray<FDnd5eContentBlock>{}` | Size entry text |
| Speeds | `TArray<FDnd5eOriginSpeed>{}` | Movement by mode |
| CreatureTypes / CreatureTypeTags | `TArray<FString>{}` each | Declared types and subtypes |
| Lineage / bIsLineage | `FString{}` / `bool = false` | Lineage code or boolean declaration |
| MatureYears / MaximumYears | `int32 = -1` each | Age in years. Zero is distinct from absent. |
| BaseHeightInches / BaseWeightPounds | `int32 = -1` each | Base measurements in source units |
| HeightModifier / WeightModifier | `FString{}` each | Original dice or constant expressions |
| Pronunciation | `FDnd5eMediaReference{}` | Validated relative audio reference. Playback is outside the browser. |
| FDnd5eOriginSpeed.Mode | `FString{}` | Walk, swim, climb, fly or burrow |
| bEqualsWalk / Distance | `bool = false` / `FDnd5eDistance{}` | A walking-speed link or an explicit distance in feet |
| FDnd5eOriginFeatChoice.Fixed | `FDnd5eRecordSelector{}` | Exact named feat when populated |
| Categories | `TArray<FString>{}` | Allowed categories. Empty with no fixed target means any feat. |
| Count / Metadata | `int32 = 1` / `FDnd5eContentMetadata{}` | Required count and original declaration |

### Read result

`FDnd5eJsonOriginReadResult` contains `EDnd5eJsonReadStatus Status = NotAttempted`, `TArray<FDnd5eOriginRecord> Records{}` and `TArray<FDnd5eDiagnostic> Diagnostics{}`. Four `int32` counters default to zero. `CopiesResolved` counts primary copies. `VersionsGenerated` counts concrete versions. `SupplementsAttached` counts owners with a join. `UnmatchedSupplements` counts unjoined rows that also did not supply a copy dependency.

## Assembly rules

- Resolve primary and supplementary copies in separate indexes. Detect cycles, missing parents, ambiguous replacements and duplicate identities before publication.
- Qualify named children as `Base (Child)`, folding existing parentheses into `Base (Qualifier; Child)`. For an unnamed same-publication child, the child takes the plain name and the parent gets `(Base)`. Copies resolve against original rows before this rename.
- Apply parent inheritance, named entry replacements, ordered ability and skill merges, trait and language concatenation, explicit overwrite flags and null removals. Each child keeps its own publication and membership evidence.
- Expand concrete versions and abstract templates with their implementation variables after child assembly. Keep version parent IDs and original source evidence. The inspected copy forms use named or indexed array operations and a case-insensitive literal text replacement.
- Join lore by exact namespace, category, name and publication. If no direct row exists, check the version original, copy ancestry and base species. Keep copied metadata and links distinct from inferred character rules.

## Verified snapshot

The supplied 2.39.0 data produces **536 records** from 160 species, 98 subraces, 103 generated versions and 175 backgrounds. All 43 primary copies resolve. The assembled records contain 114 marked feature blocks, 197 equipment groups, 104 feat alternatives and 127 spell grant sets. The 513 joined owners include inherited lore. No supplementary rows are unaccounted for. No unknown top-level declarations or unsupported Content diagnostics were observed.

The audit collected 5,118 references. All 90 fixed feat grants and 424 explicitly identified origin links resolve. Another 12 origin links omit their publication. All 287 unique local images decoded through the shared gallery loader. See [automated tests](testing.md) for reproduction.


## Browser references

Species and background cards have gold titles and publication-specific source colors. Resolved links in the overview, grants, lore, and References page open a short preview on hover and a floating card on click. These links include base species, subspecies, versions, reprints, fixed feats, and references to other loaded catalogs in the same dataset namespace. Opening a card keeps the current selection, filter, and page. Unavailable targets remain readable.
