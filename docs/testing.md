# Automated tests

Runtime APIs and editor integration are tested by Dnd5eEditor under the Dnd5e automation prefix. The suite uses Unreal's C++ automation framework, editor context, product filter, and WITH_DEV_AUTOMATION_TESTS guard. Tests are not part of the packaged runtime module. Runtime models/helpers are exercised across the module boundary; editor settings/session behavior has separate cases.

The volume heading and markup changes passed all **1,524 selected Dnd5e tests** on Unreal Engine 5.8 with the configured dataset roots. This run used an isolated Editor host after the main host's unrelated Windowing plugin encountered a linker error. The log is `Saved/Logs/VolumeAnchorsIsolated.log`.

The cross-catalog reference changes built on Unreal Engine 5.8 and verified **1,519 tests** across the local dataset suite and a focused inline-coverage rerun. Two legacy assertions were updated to expect canonical IDs for explicit item and creature references. The host logs are `Saved/Logs/ReferenceAuditVerified.log` and `Saved/Logs/ReferenceAuditCoverage.log`.

The dataset audit follow-up built on Unreal Engine 5.8 and passed all **1,518 selected tests** on 26 December 2026 using the local dataset roots. This includes the external item import and its check that tables carrying SRD membership metadata stay readable, the Bestiary source and template fields, the item-type supplement join, and the item browser composition. The host log is `Saved/Logs/DatasetFindingsVerified.log`.

On 26 December 2026 the Win64 Development Editor build succeeded with Unreal Engine 5.8. **All 1,495 selected tests passed**, including Books and Adventures, Names and Life History, Random Encounters, Loot, Tables, Homecrafts, Recipes, Variant Rules, Cults and Boons, Deities, Decks and Cards, Vehicles, Traps and Hazards, Objects, Bastions, Psionics and Rewards groups. The run supplied roots for Books and Adventures, Names and Life History, Random Encounters, Loot, Tables, Homecrafts, Recipes, Variant Rules, Cults and Boons, Deities, Decks and Cards, Vehicles, Traps and Hazards, Objects, Bastions, Psionics, Rewards, Origins, options, classes, shared rules, Bestiary, SRD Bestiary and local artwork. The host log is `Saved/Logs/VolumeFinal.log`. Test selection depends on the dataset arguments.

The fixed model manifest covers 256 structs and 1,591 fields. The Objects tests also check the default values, copies and serialization of the shared Bestiary defense lists and entries. The native tag manifest contains 231 identities. Creature models and loader/browser behaviors also have dedicated Bestiary tests. Schema/default/copy/serialization, Blueprint access and reflected invocation, extraction reset/copy behavior, and domain behavior are checked separately. Do not interpret a storage contract as proof of full D&D rule semantics. Older batch counts later in this document describe historical verification runs.

## Distribution verification

The Unreal Engine 5.8 Win64 package passed the Development Editor and Game Development and Shipping builds. All four runtime precompiled manifests resolve their build products inside the package. The package carries the plugin license, icon and public docs. Dataset files, artwork, host settings and internal audit material remain outside it.

A fresh Blueprint-only project loaded all three packaged editor DLLs and passed **1,523 selected Dnd5e tests** without supplying dataset roots. The installed DLL hashes matched the package. The external-data checks above are separate dataset verification runs.

A fresh C++ consumer exposed collisions between file-local helpers when Unreal combined source files in a unity build. The plugin modules compile their sources as separate translation units in downstream projects. [Installation and packaging](distribution.md)

The C++ consumer built from the installed package and passed **1,524 selected tests**. The downstream smoke loaded one original synthetic spell through the public C++ JSON loader. Both the native catalog and a compiled Blueprint function returned the spell by exact ID, rejected a missing ID and cleared the failed lookup's result.

## Coverage

The historical spell-coverage run includes all standard cases plus 25 opt-in spell cases: eighteen primary-file conversions (969 records), availability integration (969 lookup entries / 14,448 associations), explicit file loading, 389 reprint targets, reference collection/reporting, independent scaled-token counts, and the new primary-plus-supplement completion audit. That audit validates all **969 primary / 92 supplementary records and 91 images** and compares raw source openings to typed occurrences for all **27 source-token kinds**. No opaque payloads remain in this inspected primary/supplementary input. Mechanical-description reference collection finds **1,906 occurrences**, with **0 opaque-fallback owners**; 67 original targets resolve, 68 selectors normalize and their normalized targets resolve.

The primary reader returns **1,847 warning diagnostics** and the primary-plus-supplement build returns **1,849**; these are returned unresolved-reference/preservation data, not automation log warnings or silently discarded content. Typed selectors without imported target domains/publications remain useful unresolved data. Snapshot acceptance does not establish every future/custom form, complete prose-rule semantics, destination navigation, or gameplay execution.

Batches C–H add 203 standard cases to the previously verified 543. Coverage includes all generic selector domains and feature qualifiers, document/quickref/filter grammar, nested labels and note/list/table presentation, exact extraction/copy/reset, media paths, supplementary reader output reset and atomic joins/file loading, namespace/publication isolation, source membership/hints, explicit edition policy, validation branches and shared limits, optional candidate validation and actual Blueprint invocation. The standard suite uses original synthetic fixtures only. The external inventory remains opt-in and outside Git.

| Test group | Contract exercised |
| --- | --- |
| Dnd5e.Model.Contract | Every exported model: reflected field names/types, complete array element types, Blueprint visibility/editability, runtime module ownership, and default/presence semantics |
| Dnd5e.Model.CopyAndSerialization | Every model: populated reflected storage, ordinary value-copy isolation, and binary reflected serialization/load round trips, including Unicode, nested arrays, and instanced payloads |
| Dnd5e.Model.EnumContract | All public enum names, member identities/order, and Blueprint exposure |
| Dnd5e.Content.Extraction | Every wrapper extractor: correct payload preservation, independent copy-out, complete output reset, read-only failure, empty payloads, invalid/wrong/parent/child kinds, and all other public struct payload types |
| Dnd5e.Content.Annotation.DiceExpression | DiceRoll/DamageRoll inner values, syntax/expression preservation, independent copy-out, output reset, invalid kinds/storage/types, and separation of outer annotation from inner value |
| Dnd5e.Json.Contract | Supplied text/context/index preservation; independent diagnostic/result ownership; result round trips; reflected replacement of success/failure values without stale payloads |
| Dnd5e.Json.Annotations.NumericAndRollValues / Dnd5e.Content.Annotation.NumericExtractorOwnership / ChanceReferenceTraversal | Literal DC/d20/attack/percent values, signed integer boundaries and preserved literals, labels/names/outcomes, exact role/type extraction and copy/reset, malformed/overflow/extra-argument fallbacks, and chance Value.Success/Failure before Display references |
| Dnd5e.Json.Annotations.ScaledRollValues / Dnd5e.Content.Annotation.ScaledExtractorAndDisplayTraversal | Thirty supported/fallback progression cases, separate alternatives and raw expressions, exact mode/axis mapping, labels, role/type extraction/copy/reset, opaque expression strings, nested display references, and recursive failure without partial output |
| Dnd5e.Json.ExternalScaling | Optional independent decoded-source/typed-output count agreement for every selected primary file; all 14 scaledice and 148 scaledamage tokens verified in the supplied snapshot |
| Dnd5e.Json.Reader | Actual ReadSpell calls: complete synthetic mapping, strict field/type/presence and vocabulary handling, numeric token/range checks, Unicode/escaped identity, immutable requests, fresh results, source locations, metadata, fallback, reprint normalization/preservation, concentration association, duplicates, and input/depth/value limits |
| Dnd5e.Content.References / Dnd5e.Blueprint.SpellContent | All 29 current child-container routes and exact model paths, parent/Display and description/higher-level order, independent copied output, opaque leaves, excluded annotation Value payloads, malformed wrappers, atomic failure, inclusive depth/node/occurrence limits, per-call reset, reader integration, and reflected invocation/signature |
| Dnd5e.Json.ExternalReferenceCollection | Opt-in collection from every converted supplied spell, unique rooted model paths and source context, aggregate typed-reference/fallback counts; no claim about references hidden in fallback text |
| Dnd5e.Json.ReferenceReport / Dnd5e.Blueprint.SpellCatalog.ReferenceReport | Sixteen independent-stage combinations, conflicting valid original/normalized IDs, model locations and per-stage diagnostics, immutable owner/catalog, copy/snapshot ownership, replacement, structural/limit failure, empty success, and actual reader-to-report reflected invocation |
| Dnd5e.Json.ExternalReferenceReport | Opt-in full supplied-catalog reporting, per-spell collection agreement, second-lookup gating, and aggregate stage outcomes; no implicit repair or hidden-fallback coverage |
| Dnd5e.Json.ReferenceNormalization | 34 token/input cases, inclusive token-size bounds, missing-source/ambiguity policy, unchanged source/display, failure-copy preservation, exact canonical ID correction, ownership/aliasing, replacement, and actual reader-to-normalizer-to-lookup integration |
| Dnd5e.Json.Reprints.Selectors / IdentityAgreementAndOrder | Sixteen explicit/trimmed/Unicode/percent, unsupported-selector, and structural-failure cases; original selector preservation, output flags/default IDs, located warnings, stable order, and shared header/inline/reprint identity |
| Dnd5e.Catalog.Relationship.ReaderToLookup | Normalized target absent/present in selected catalog, independent copy, no implicit replacement, and no recursive traversal even with a cycle |
| Dnd5e.Json.ExternalReprints | Optional caller-asserted complete-directory audit: independent source edge count, normalized targets, exact resolution, and retained selector agreement with target name/publication |
| Dnd5e.Catalog | Exact C++/reflected ID equality and hashing, stable filtered queries, independent copy-out/reset, atomic replacement, variant/qualification filters, and incomplete availability diagnostics |
| Dnd5e.Catalog.Selector.Matching | 24 cases covering whole case-insensitive name/source matching, exact namespace, no alias/substring/trimming fallback, missing source with zero/one/many candidates, primary/missing/contributing provenance, invalid input, output reset, and immutable input/catalog values |
| Dnd5e.Catalog.Selector.AmbiguityAndExistingContracts / OutputOwnershipAndReplacement | Canonical IDs and installation order for ambiguous equivalents, unchanged case-sensitive query-source/exact-ID contracts, independent output arrays/strings, and fresh answers after replacement/clear |
| Dnd5e.Catalog.Reference.Failures | 21 cases covering missing flags/inactive IDs, invalid/control-character identity text, validation precedence, unsupported categories, exact case/whitespace behavior, empty catalogs, no name/alias fallback, output reset, diagnostic severity/location, and input/catalog immutability |
| Dnd5e.Catalog.Reference.ExactLookupAndCopy / ReplacementLifecycle / ReaderToLookup | Full nested copy isolation, exact IDs among equal names, load/clear/replacement lifecycle, and actual JSON source-explicit reference extraction to target lookup while omitted sources remain unresolved |
| Dnd5e.Json.Availability | All nine provider branches with synthetic qualifiers/context, source pointers, missing versus known-empty data, immutable requests, round trips, malformed metadata, and atomic failure |
| Dnd5e.Json.Catalog | Multi-document conversion and lookup joins, namespace boundaries, duplicate IDs, explicit clearing, inactive optional values, later failures, and document limits |
| Dnd5e.Json.ExternalCatalog | Optional supplied-directory/lookup build, all-record count, association totals, and unfiltered query; discovered only with both explicit path arguments |
| Dnd5e.Json.ExternalLoader | Optional explicitly selected spell-directory audit through the production file loader, with independent expected counts and relative provenance; no availability lookup supplied in this case |
| Dnd5e.Json.Loader.Selection | 26 Windows selection cases: namespace/root requirements, relative/drive-relative roots, labels/extensions/traversal/wildcards, platform-aware duplicates, optional lookup paths, and document limits; every failure preserves seeded records and input values |
| Dnd5e.Json.Loader.ReadBuildAndProvenance | Ordered selected files, Unicode names, case-insensitive JSON extensions, inactive lookup ignored, exact namespace, relative filenames, and per-file pointers |
| Dnd5e.Json.Loader.AtomicFailureAndClear | Missing later file, full preflight before reads, malformed later JSON, duplicate records across distinct files, empty text/directory reads, and explicit empty-array clearing |
| Dnd5e.Json.Loader.AvailabilityAndWarnings | Filesystem lookup join, missing/malformed lookup preservation, returned unsupported-content Warning and missing-entry Info |
| Dnd5e.Json.Loader.EncodingAndByteLimits | Engine UTF-8/UTF-16 BOM handling, inclusive 16 MiB per-file and 64 MiB aggregate byte boundaries, oversized inputs, lookup bytes included, and per-call budget reset |
| Dnd5e.Editor.Dataset.Schema | Editor class ownership/bases, per-project user config without DefaultConfig, all five picker/config fields, stable preference location, and transient non-config catalog/result fields |
| Dnd5e.Editor.Dataset.PathConversion | Absolute picker paths to relative filenames, preserved order/namespace/settings, inactive lookup, active lookup, and rejectable outside-root/different-drive selections |
| Dnd5e.Editor.Dataset.ConfigIsolation | Save/reload all selection fields through an explicit temporary INI; actual user-config bytes and settings CDO remain unchanged |
| Dnd5e.Editor.Dataset.SessionAndAtomicLoading | Unloaded initial state, explicit lazy catalog creation, separate owners, failure preserving the same object/records, complete result storage, and successful retry without settings changes |
| Dnd5e.Editor.Dataset.LifetimeAndDeinitialize | Reflected strong ownership across collection, deinitialization reset, and collection of the released catalog |
| Dnd5e.Editor.Dataset.MenuRegistration | Auto-registered settings object, unique Tools entries with module-matching owner, and registered Message Log listing where UI services exist |
| Dnd5e.Editor.SpellBrowser.ModelMetadataAndIdentity / ModelNameSearch / ModelRebuildAndOwnership | Catalog order, case-sensitive opaque IDs, matching-name variants, primary/missing source, cantrip level, case-insensitive trimmed name substrings, empty/no-match filters, replacement/null rebuilds, and independent display metadata |
| Dnd5e.Editor.SpellBrowser.CatalogNotifications | Success/known-empty replacement notify after state installation; failure preserves records without notifying; deinitialization observers see cleared state |
| Dnd5e.Editor.SpellBrowser.ReportSelectionSchema / ReferenceReportInspection | Private transient/read-only report storage; production selection builds the report and cached summary against the same catalog; independent stage counts, opaque warning count, zero/failure states, populated details ticks, GC/copy isolation, and search/refresh clearing |
| Dnd5e.Editor.SpellBrowser.DetailsSelectionLifecycle | Production selection wrapper and standard object inspector: populated nested Content, eight selection/clear cycles, actual detail ticks, disabled editing, and survival through garbage collection |
| Dnd5e.Editor.SpellBrowser.WidgetSelectionAndRefresh | Production widget's actual Slate list/search/inspector controls: exact-ID selection, independent copy, strong ownership, search clearing, notification refresh retaining search, and release after close |
| Dnd5e.Editor.SpellBrowser.MenuAndTabRegistration | Stable browser tab factory and one Tools entry with the module cleanup owner |
| Dnd5e.Json.External | Optional caller-selected local-file smoke test; discovered only when an explicit Dnd5eJsonSmokeFile argument is supplied, outside the default synthetic suite |
| Dnd5e.Json.ExternalDataset | Optional explicit-directory audit: one case per spells-*.json file, converting every selected record and reporting counts/codes/locations without source passages |
| Dnd5e.Blueprint.ExtractionAPI | All helper functions retain their reflected static/callable/pure flags, const struct input, concrete output, and bool success return |
| Dnd5e.Blueprint.SpellCatalog.Reflection | Catalog/library module/base/type flags; twelve catalog/JSON function signatures, complete array element types, const/static/pure flags, output directions, FString NativeConst metadata, and native-only mutable access; the separate SpellContent case checks the thirteenth operation and its third library class |
| Dnd5e.Blueprint.SpellCatalog.MatchSelector | ProcessEvent with the new request/enum: unique canonical match, one-candidate MissingSource, NoMatch, invalid-input reset, ambiguity, recovery, and exact lookup of the returned ID |
| Dnd5e.Blueprint.SpellCatalog.ResolveRelationship | Reflected relationship input, enum/copy/diagnostic outputs, all failure statuses, output reset, recovery, and input immutability |
| Dnd5e.Blueprint.SpellCatalog.ResolveReference | ProcessEvent with an initialized reflected frame: enum return, full copy-out, all four failure statuses, input immutability, stale-output clearing, and recovery to diagnostic-free success |
| Dnd5e.Blueprint.SpellCatalog.BuildQueryAndCopyOut | ProcessEvent invocation of build/count/query/get using initialized reflected parameter frames; typed Content/annotations, immutable requests, exact lookup/copy-out/reset, and level versus publication constraints |
| Dnd5e.Blueprint.SpellCatalog.AtomicFailureAndDiagnostics | Invalid/null targets, fixed diagnostic codes/locations, failed JSON/core replacement preserving old records, and explicit clearing |
| Dnd5e.Blueprint.SpellCatalog.AvailabilityWarnings | Missing availability warning, supplied lookup join, provider query, and preservation warnings returned unchanged |
| Dnd5e.Blueprint.SpellCatalog.OwnershipAndGarbageCollection | Separate initially empty catalogs, independent ID copies, survival under a strong reference, and collection after that reference is released |
| Dnd5e.Blueprint.SpellCatalog.LoadFiles | LoadSpellCatalog through an initialized ProcessEvent frame, retained object installation, immutable input, and invalid target before request validation/file reads |
| Dnd5e.Tags.NativeVocabulary | Fixed public native tag strings, dictionary registration, uniqueness, root spelling, and absence of obsolete duplicate identities |
| Dnd5e.Tags.HierarchyAndRoles | Intended map ancestry; action/bonus-action siblings; shared timing, attack mode, school, and concentration scope; separate range/origin identities |
| Dnd5e.Tags.ConfiguredRedirects | Any host-configured Dnd5e leaf redirects reach registered current names through reflected text import; a fresh host may have no legacy redirects |
| Dnd5e.Spell | A composed synthetic spell: nested Content, source-order timing/duration alternatives, per-entry concentration, distinct classification roles, mixed-denomination costs, provenance, normalized/unresolved relationships, reflected round trip, and deep copy isolation |
| Dnd5e.Values.PresenceAndNumericBoundaries | int32 endpoints, explicit zero versus unspecified, double precision/literal preservation, numeric versus textual page references, and absent versus explicit zero cost |
| Dnd5e.Content.Section.OutputReset / Dnd5e.Content.CopyIndependence | Original focused regression tests, retained and rerun with the full suite |

The fixed model and tag manifests are compiled test expectations, reviewed against the documented API. They are not generated from runtime reflection during test execution and do not read source headers or a dataset. Intentional public API changes require reviewing/updating the expectations alongside the model documentation. Type-directed checks also link every public struct from the editor module, helping catch missing runtime exports.

Storage probes deliberately populate every reflected field, including FName diagnostic codes using controlled test identifiers and inactive optional fields, to detect dropped data. They are serialization probes, not validated D&D definitions. The separately authored synthetic spell exercises contextual composition. Neither probe pretends that an extraction helper validates a rule: correctly typed default payloads remain extractable under the documented contract.

The extraction tests load development-only child tags from temporary INI sources under the host Saved/Automation directory, then delete the generated files. Editor modules cannot declare native gameplay tags, so these fixtures are not native declarations or persistent project-config edits. Their in-memory dictionary nodes may remain until the editor worker exits/restarts. They prove that hierarchical descendants cannot bypass exact discriminator matching. The 205 documented exported native identities belong to the runtime module.

## Running the suite

Build the development host's Editor target first. Open that host project, go to Session Frontend's Automation tab, enable the Product/Project filter, select Dnd5e, and run the selected tests. Play In Editor is not required. A Functional Testing Editor shortcut is optional; the C++ suite uses the automation framework directly.

For an unattended run, invoke the engine's UnrealEditor-Cmd executable with your host .uproject and these arguments:

```text
-unattended -nop4 -nosplash -nullrhi -nosound -NoLiveCoding
-ExecCmds="Automation RunTests Dnd5e."
-TestExit="Automation Test Queue Empty"
-ReportExportPath="<host>/Saved/Automation/Dnd5eFullSuite"
```

Use the actual absolute report directory and quote paths containing spaces. The standard suite runs without external datasets or media; its fixtures and catalog records are original synthetic values. Tests do not download content or open fixture URL/media paths. Optional audits read only explicitly selected external files. Binary archive tests are in-memory round trips, not a new plugin import/export API or a promise of compatibility with future saved formats.

For an optional local compatibility check, select Dnd5e.Json.External and additionally pass `-Dnd5eJsonSmokeFile="<absolute-user-supplied-json-file>" -Dnd5eJsonSmokeIndex=<explicit-index>`. The harness loads the chosen file and passes its text to the supplied-text reader; that reader itself still performs no I/O. This case is discovered only when the file argument is present and is outside the standard synthetic cases. It checks acceptance, identity presence, and selected-record provenance without logging passages. Keep the file and reports outside the repository.

To audit every spell in explicitly selected files, pass `-Dnd5eJsonSmokeDirectory="<absolute-user-supplied-spells-directory>"` and select Dnd5e.Json.ExternalDataset, or the full Dnd5e prefix to combine the audit with the standard suite. The harness discovers spells-*.json under that directory and calls ReadSpell with every explicit index. It registers a failing case if the supplied directory has no matching files. Source acceptance includes explicit fallback/reference warnings; it does not establish typed semantics for every retained token. The default suite does not discover/read this directory without that argument.

Inspect the report's test list, success/failure counts, and errors; an editor process starting or exiting is insufficient evidence. Logs and exported reports belong under the host's Saved directory, outside the plugin repository. Native tags/configuration should be exercised in a fresh editor worker after a rebuild, rather than relying on an old Live Coding session.

For the catalog integration case, supply both `-Dnd5eJsonSmokeDirectory="<absolute-user-supplied-spells-directory>"` and `-Dnd5eJsonAvailabilityFile="<absolute-user-supplied-lookup-file>"`, then select Dnd5e.Json.ExternalCatalog or the full prefix. In that case the harness opens files and the builder receives text. The earlier 2026-10-30 Batch B run is under the development host's Saved/Automation/Dnd5eSpellBatchB, outside Git. Earlier reports remain under their preceding batch directories, including Saved/Automation/Dnd5eReprintNormalizationVerified. The standard suite remains independent of these real-data paths.

To enable the additional Dnd5e.Json.ExternalReprints closure audit, also pass `-Dnd5eJsonAuditReprints` and select a complete directory with the SmokeDirectory argument. This separate opt-in asserts that every declared reprint in that selection can normalize and find a loaded target; it is not an acceptance requirement for a deliberately partial dataset. The audit registers only when its flag is present and fails clearly if the directory argument is missing. No publication names or passages are logged. The verified snapshot contained 389 edges across 969 spells.

Select Dnd5e.Json.ExternalLoader with the explicit SmokeDirectory argument to exercise actual production file reads. The harness enumerates spells-*.json in that selected directory and supplies their relative names/root to LoadCatalog; this is opt-in test discovery, not production automatic dataset discovery. The independent count pass and actual loader both read the selected files. The loader case omits availability. It also supports a directory containing a caller-prepared subset without changing plugin fixtures.

A separate 2026-10-30 opt-in loader run passed its one case against the local source-marked SRD 5.1 subset and installed all 319 selected records. Its report is under the host Saved/Automation/Dnd5eFileLoaderSrd51. The user subsequently confirmed the new LoadSpellCatalog Blueprint graph works after supplying the explicit SpellFiles array. That manual result is distinct from both the native audit and synthetic ProcessEvent coverage.

File-loader fixtures are original synthetic documents under unique generated children of the host Saved/Automation/Dnd5eLoaderFixtures directory. They include temporary boundary-size files. Cleanup checks the resolved target stays under that fixture parent and is not the parent before recursively removing its own child. Tests neither modify the selected external datasets nor save their passages into the repository.

Editor cases use a separate generated child under Saved/Automation/Dnd5eEditorFixtures. The config case supplies an explicit temporary filename and SaveConfig's bAllowCopyToDefaultObject=false; the engine's default true could otherwise change the real settings CDO. It unloads the temporary cache entry before reloading from disk and checks both actual preference-file bytes and the real CDO snapshot afterward. Personal paths are compared privately in memory, not copied into fixtures or printed on success. Settings/session tests do not click the live load command or save the actual preferences.

Browser notification fixtures use guarded unique children under Saved/Automation/Dnd5eBrowserFixtures. The actual widget test temporarily installs an independent synthetic catalog through the editor subsystem's reflected Catalog property, retains and restores the original catalog object, and never changes its records, last load result, or remembered settings. The details regression uses the production editor selection class rather than a duplicate test-only UObject. Tests exercise real control callbacks and PropertyEditor ticks, including nested Content; they do not simulate mouse gestures, every painted expansion, or unloading their own module.

The registration case passed against the real settings/menu/listing registrations in the verified worker. In a non-rendering environment with no level-editor Tools menu it reports that limitation explicitly. It never unloads the module containing its executing test code. Shutdown callbacks/owner cleanup are reviewed; native dialogs and restart persistence also rely on the user's manual editor check.

## Test files and assertions

The optional external smoke case was also run separately on 2026-10-29 against one explicitly selected 2014 PHB spell in the local dataset: one test passed, with zero failed/not-run cases and no test warnings/errors. This verifies that selected record's acceptance under the limited subset, not every record or complete 2014 coverage.

All test sources live under Source/Dnd5eEditor/Private/Tests and are guarded by WITH_DEV_AUTOMATION_TESTS. Dnd5eEditor.Build.cs declares Engine, GameplayTags, and Json for direct test use. Dnd5eJson publicly depends on Core/CoreUObject/Dnd5e/Engine and privately on Json/GameplayTags. Engine supplies the public Blueprint library base; GameplayTags is a direct private dependency because conversion calls AddTag. The developer wrote the original envelopes and Blueprint wrappers; the assistant completed the reader and automated behavior tests under explicit authorization.

| File | Responsibility |
| --- | --- |
| Dnd5eTestSupport.h/.cpp | Shared in-memory fixtures, recursive default checks, storage probes, one-leaf mutation including enum-only models, and archive round-trip helpers |
| Dnd5eModelContracts.inl | Reviewed expectations for 246 model schemas and 1,497 reflected fields across both runtime modules |
| Dnd5eAnnotationValueTests.cpp | Batch A reader matrix, inner-value extractor ownership/failure coverage, and nested chance-outcome traversal |
| Dnd5eScaledRollTests.cpp | Scaling parser matrix, extractor/display/failure behavior, and opt-in raw-source versus typed-output audit |
| Dnd5eModelTests.cpp | Parameterized model/default/Blueprint-reflection cases, copies/serialization, and 63 enum contracts |
| Dnd5eExtractionTests.cpp | Parameterized extraction failure matrix, inner dice values, transient child-tag fixture loading, and reflected Blueprint function signatures |
| Dnd5eNativeTagContracts.inl | Frozen expected symbol/string pairs for all 205 exported native identities |
| Dnd5eTagTests.cpp | Native registration, uniqueness, hierarchy/role checks, and configured legacy text-import redirects |
| Dnd5eJsonContractTests.cpp | Cross-module JSON request/result storage tests, diagnostic codes/locations, and value replacement |
| Dnd5eJsonSpellReaderTests.cpp | Synthetic reader scenarios, rejected-field matrix, recursive Content/inline conversion, new scaling values, percentile/sentinel bounds, input/conversion budgets, and optional explicit-file/directory audits |
| Dnd5eSpellCatalogTests.cpp | Exact identity/reflection, core ownership/query behavior, supplementary availability parsing, atomic supplied-document builds, and the opt-in external catalog integration case |
| Dnd5eReferenceCollectionTests.cpp | Synthetic container/path/order/copy/failure/limit cases, reader integration, and optional supplied-directory typed-reference collection audit |
| Dnd5eReferenceReportTests.cpp | Synthetic independent-stage combinations, collection/copy/limit/replacement behavior, and optional full-catalog report audit |
| Dnd5eReferenceResolutionTests.cpp | Native reference failure matrix, deep copy isolation, replacement lifecycle, and synthetic JSON-reference extraction followed by exact catalog lookup |
| Dnd5eReprintTests.cpp | Reprint grammar/preservation/identity integration, native relationship lookup, and the separately enabled external closure audit |
| Dnd5eSpellReferenceNormalizerTests.cpp | Synthetic retained-token normalization matrix, copy/aliasing/replacement, and reader-to-exact-lookup integration |
| Dnd5eSpellSelectorTests.cpp | Native selector matrix, ambiguity/canonical ID behavior, unchanged query/lookup contracts, and output ownership/replacement |
| Dnd5eBlueprintCatalogTests.cpp | Reflected wrapper contracts and ProcessEvent invocation, copy/reset behavior, atomic failure/diagnostics, availability forwarding, independent objects, and garbage-collection lifetime |
| Dnd5eJsonSpellLoaderTests.cpp | Synthetic filesystem selection/read/limit cases, reflected loading, guarded temporary-fixture cleanup, and the opt-in selected-directory loader audit |
| Dnd5eEditorDatasetTests.cpp | Private editor schemas, picker conversion, isolated config save/reload, session atomicity, GC/deinitialization, and available settings/menu/listing registration |
| Dnd5eSpellBrowserDetailsTests.cpp | Production selection wrapper, standard object inspector, repeated nested-Content updates, editing disabled, and GC retention |
| Dnd5eSpellBrowserTests.cpp | Metadata/search/rebuild models, notifications, actual Slate control selection/refresh/copy/close behavior, and menu/tab registration |
| Dnd5eSpellTests.cpp | Original synthetic composed spell, nested copy isolation, contextual role preservation, and numeric/presence boundaries |
| Dnd5eContentLibraryTests.cpp | Original two regression tests, retained unchanged |

IMPLEMENT_COMPLEX_AUTOMATION_TEST registers a group whose GetTests method lists named cases; RunTest receives the selected case name. IMPLEMENT_SIMPLE_AUTOMATION_TEST registers one scenario directly. Assertions record expected versus actual behavior in the report. A failed essential setup check returns early before unsafe access; a passing case returns without recorded errors. The fixtures construct inputs, production functions perform the operation, and assertions check the observable contract. None of the helpers is a new runtime plugin API.

To maintain coverage, review/update the model/tag manifests when intentionally changing the public schema or tag vocabulary. Add a behavioral scenario when a new importer, resolver, validator, or other capability exists. Do not regenerate expected results from live runtime reflection to make a failing contract test pass.

## Current limits

Tests cover shared model/reflection/extraction, native identities, spell and item conversion/catalogs, creature copies/templates/versions and lore, source preservation, bounded Content validation, Blueprint wrappers, filesystem loading, and editor dataset/browser behavior. The local Bestiary audit inspects assembled records rather than treating a successful file parse as complete Content coverage. Omitted-source references and targets in unread domains may remain unresolved. Complete prose-rule semantics, general document navigation and all future media/source extensions remain incomplete. Gameplay execution belongs to consuming projects.

ProcessEvent tests exercise the reflected API; they do not compile arbitrary Blueprint assets. Slate widget assertions check structure, style data, selection, and lifecycle, not pixel-perfect presentation on every display. No compatibility with another engine release or historical binary archives is implied. Loaders are explicit; the plugin does not fetch or package datasets. User preferences and external data remain outside the distributable plugin repository.

## Historical batch verification

The following dated reports and case counts describe earlier checkpoints. Use the current verification section for the closure result.

## Spell-coverage verification environment

The final report is in the host's `Saved/Automation/Dnd5eSpellCoverageVerified/index.json`, outside Git, with its `Saved/Logs/Dnd5eSpellCoverageVerified.log`. The preceding final run passed all 771 cases but captured two ambient Home Screen HTTP reachability timeouts. The verification repeat disables that unrelated UI only for the command-line process with `-ini:Engine:[ConsoleVariables]:HomeScreen.EnableHomeScreen=0`; no persisted host/engine preferences or plugin checks are changed.

The explicitly enabled `Dnd5e.Json.ExternalCoverageCompletion` case reads primary and fluff documents from Dnd5eJsonSmokeDirectory, enables Content validation, checks exact attachment/unmatched accounting and image counts, compares independently scanned source-token counts with typed output, and checks opaque payload absence. `-Dnd5eJsonAuditReprints` separately enables the existing closure audit. Directory paths and external passages are never embedded in test source or committed reports.

## Reader-folder organization verification

On 2026-11-01, the ten spell-specific public headers and ten private implementation files moved under Readers/Spells. Non-include code, exported schema, module/reflection names, IDs, behavior and fixtures remain unchanged. The Editor build succeeds and all 771 existing combined cases pass again with zero failed/not-run cases or automation warnings/errors. The host-only report is Saved/Automation/Dnd5eSpellOrganization/index.json. Public source links and include examples use the new paths; no dataset or generated report is included in the plugin.

## Item foundation verification

On 2026-11-01, the Development Editor target builds and all **752 standard / 777 combined cases** pass with no failed/not-run cases or automation warnings/errors. The host-only report is Saved/Automation/Dnd5eItemFoundation/index.json with Saved/Logs/Dnd5eItemFoundation.log. No runtime correction was required for the submitted item foundation.

The foundation adds six standard cases: schema/default/Blueprint-access and populated copy/serialization contracts for FDnd5eItem and FDnd5eItemDefinitionSelector, a rarity/definition-role case, and nested selector/Content ownership plus editor presence metadata. Twelve native identities extend the existing vocabulary contract. The combined run retains all 25 explicitly supplied spell audit cases; it does not import or audit item datasets. Items have foundation storage only, with no reader, resolver, item validator, price/mass/attunement mapping or item catalog yet.

## Item values verification

On 2026-11-02, the Development Editor target builds and all **764 standard / 789 combined cases** pass with zero failed/not-run cases, automation warnings or automation errors. The local report is Saved/Automation/Dnd5eItemValues/index.json and the log is Saved/Logs/Dnd5eItemValues.log. No runtime correction was required; appending the new item fields after SupplementaryContent preserves the declared contract.

This batch adds twelve standard cases: schema/default/access and populated copy/serialization for three shared structs, three enum contracts, and three behavior cases for price presence/currency baskets, fractional mass/attunement ownership, and editor presence conditions. The item schema includes its nine new fields. Tests distinguish absent/null/zero prices, retain multiplier-only prices and separate denominations, preserve numeric source literals and units, and verify nested copies and independent primary/alternative conditions. The previous 25 opt-in spell audits remain enabled; these results do not claim item JSON conversion, structured eligibility evaluation or item dataset coverage.

## Attunement index verification

On 2026-11-03, the Development Editor target builds and all **776 standard / 801 combined cases** pass with zero failed/not-run cases or automation warnings/errors. The local report is Saved/Automation/Dnd5eAttunementIndex/index.json and the log is Saved/Logs/Dnd5eAttunementIndex.log. The reviewed runtime declarations needed no functional correction; their flat Alignment namespace and EDnd5eSize enum are the documented contract.

This batch adds twelve standard cases: schema/default/access and populated copy/serialization for four structs, the size enum contract, and three behavioral cases. The expanded attunement requirement schema covers index presence/storage. Native tag expectations add the six exact sibling Alignment identities.

The behavioral cases preserve ten distinct concrete encodings (the nine grid alignments plus Unaligned), including singleton Neutral for True Neutral, paired Neutral Good and Lawful Neutral, and separate Lawful Good/Chaotic Evil alternatives. They explicitly demonstrate why a Neutral subset test cannot distinguish these cases. They also exercise independent primary/alternative groups, selectors with explicit/omitted sources, language terms, ability minimums, both fallback levels, completeness storage, inactive index retention, explicit false versus absent boolean fields, and editor EditCondition metadata. These are storage tests; there is no alignment matcher, eligibility evaluator, item index parser or validator to test yet. Existing opt-in audits still concern spells, not item conversion.

## Item equipment verification

On 2026-11-03, the Development Editor target builds and all **792 standard / 817 combined cases** pass with zero failed/not-run cases or automation warnings/errors. The local report is Saved/Automation/Dnd5eItemEquipment/index.json and the log is Saved/Logs/Dnd5eItemEquipment.log. The submitted runtime declarations match the guide; no runtime correction was required.

This batch adds sixteen standard cases: schema/default/access and populated copy/serialization for five structs, three enum contracts, and three equipment behavior cases. The FDnd5eItem contract includes its four new optional-data fields. Native tag and extraction-helper counts are unchanged.

Behavioral tests preserve constant and dice damage expressions with separate types, normal/long distances and units, independent weapon/armor payloads, copy ownership, base versus bonus AC roles, all Dexterity modes and inactive cap storage, Strength absent/null/zero, stealth absent versus explicit false, reload/range presence, inactive payload retention and eleven editor conditions. These verify reference-data storage, not rolling, final AC, movement, ammunition use, equipment state or item JSON conversion. The existing 25 explicitly supplied spell audits remain enabled and do not establish item dataset coverage.

## Item definition verification

The Development Editor build and all **803 standard / 828 combined cases** passed on 2026-11-03, with zero failures, skipped cases or automation warnings. The local report is Saved/Automation/Dnd5eItemDefinitions/index.json.

This batch adds eight schema and copy/serialization cases for four structs, plus three behavior cases for definition ownership and source separation, unexpanded template presence and retention, and independent mastery-reference notes. The item schema includes Masteries and the native vocabulary includes Category.ItemMastery. The external audits cover spells. Definition lookup and JSON conversion are pending.

## Item definition catalog verification

The Development Editor build and all **807 standard / 832 combined cases** passed on 2026-11-03. The report records zero failures, skipped cases and automation warnings. See Saved/Automation/Dnd5eDefinitionCatalog/index.json.

Four new cases cover the match status enum, canonical ID escaping and output reset, atomic replacement and scoped lookup, and reflected getter invocation. They exercise duplicate rejection, rollback after an invalid final domain, omitted publication candidates, qualifier rejection and copy ownership. The reflected case invokes the property getter through ProcessEvent and checks the output pin flags and reset on a miss.


## Item definition JSON verification

The Development Editor build and all **812 standard / 838 combined cases** passed on 2026-11-08. The report records zero failures, skipped cases and automation warnings. See Saved/Automation/Dnd5eDefinitionReaderFinal/index.json.

New tests cover conversion of the three definition domains, forward type copies, explicit entry overrides, metadata and unresolved reprint preservation, invalid field locations, duplicate rejection and rollback through the Blueprint library. The result schema has contract and copy/serialization coverage.

The opt-in external definition test takes `-Dnd5eJsonDefinitionFile=<path-to-items-base.json>`. The inspected local snapshot contains 67 type, 27 property and 8 mastery rows. The test checks all 102 definitions and both inherited type descriptions. It logs errors by pointer and message, while fixtures and dataset input remain local.


## Base item JSON verification

The Development Editor build and all **814 standard / 841 combined cases** passed on 2026-11-10 with zero failures, skipped cases or automation warnings. The local report is Saved/Automation/Dnd5eBaseItem/index.json.

The new cases cover item identity escaping and reset, conversion through the Blueprint library's C++ entry point, fractional prices and weight, source-qualified selectors and notes, retained equipment input, price presence and rejection of case-folded duplicates. With `-Dnd5eJsonDefinitionFile` supplied, the same local snapshot also exercises all 230 base-item rows.


## Base-item equipment verification

The Development Editor build and all **816 standard / 843 combined cases** passed on 2026-11-10. The local report is Saved/Automation/Dnd5eBaseEquipmentFinal/index.json.

The synthetic cases cover literal and dice damage expressions, both range distances, reload count, medium armor, shield AC, Strength presence and explicit false stealth. They check that converted fields are consumed, unsupported damage codes and AC overrides remain raw, and a reversed range in a later row discards the entire result.

The existing opt-in base-item audit now checks the typed counts for the inspected 230-row snapshot. It expects 102 weapon categories, 101 primary and 17 alternate damage expressions, 52 ranges, 16 reload counts, 27 AC values, six Strength thresholds and 15 stealth fields.


## Ordinary-item verification

The Development Editor build and all **818 standard / 845 combined cases** passed on 2026-11-10 with zero failures, skipped cases and automation warnings. The local report is Saved/Automation/Dnd5eOrdinaryItemFinal/index.json. The ordinary-item conversion cases use synthetic rows.

The synthetic cases exercise the Blueprint library entry point, selection by source index, omitted type, rarity and damage mappings, single-distance range, readable primary and alternative attunement, and raw index retention. Failure cases check out-of-range indices, both dependency fields and a malformed attunement value. A later valid row can be read independently.

### Structured ordinary-item attunement indexes

The Development Editor build and all **847 combined cases** passed on 2026-11-10, including **820 standard cases** and 27 opt-in audits. The run reported zero failures, not-run cases, or automation warnings. The local report is Saved/Automation/Dnd5eStructuredAttunementFinal/index.json.

The two new synthetic cases cover independent primary and alternative indexes, group boundaries, source-qualified and source-less selectors, explicit Boolean presence, Intelligence, alignment, size, creature type and language. Fallback assertions cover unsupported members, malformed groups and envelopes, scalar fragment serialization, escaped diagnostic paths and empty versus absent indexes. The existing ordinary-item conversion test now verifies that readable conditions and a typed background index coexist. No external ordinary-item conversion audit runs as part of this suite.

### Direct base-item links

The Development Editor build and all **850 combined cases** passed on 2026-11-10, including **823 standard cases** and 27 opt-in audits. The run reported zero failed, not-run, or warning cases. The local report is Saved/Automation/Dnd5eBaseItemReference/index.json.

Three synthetic cases cover canonical normalization against base rows, explicit publication, malformed or self links, and reflected Blueprint lookup. The lookup tests cover unique, missing, cross-namespace and duplicate matches, default output on failure, and output value isolation. The existing item schema and copy/serialization tests cover the two reflected fields. The base-item link cases use synthetic documents.

### Modifier-free ordinary-item copy assembly

The Development Editor build and all **854 combined cases** passed on 2026-11-10, including **826 standard cases** and 28 opt-in audits. The report under Saved/Automation/Dnd5eItemCopyAssembly records zero failures, not-run cases or automation warnings.

Three synthetic cases cover the preview and typed handoff, child-to-ancestor origins, whole-field overrides, null removal, explicit null retention, preserve rules, malformed or unsupported directives, missing or ambiguous targets, cycles and the 32-hop limit. The preview result's Blueprint access flags and callable node are also verified.

Pass `-Dnd5eJsonItemCopyFile="<absolute-path-to-items.json>"` to enable the inspected-snapshot audit. It checks all 13 modifier-free copy chains among the snapshot's 67 declared copies. The opt-in test reads the supplied file locally and exercises raw assembly. The ordinary reader's typed handoff is covered by the synthetic case.

### Ordinary-item copy modifiers

The Development Editor build and all **856 combined cases** passed on 2026-11-10, including **828 standard cases** and 28 opt-in audits. The report under Saved/Automation/Dnd5eItemCopyModifiersFinal records zero failures, not-run cases or automation warnings.

Two synthetic tests verify all four supported operations, directive and dependency order, the -1 append sentinel, insertion clamping, exact property comparison, array creation, origin updates, and atomic failure. The existing `-Dnd5eJsonItemCopyFile` audit now exercises all 67 declared copies, including the 54 with modifiers. The audit checks raw assembly against the supplied snapshot. Typed conversion of a modified preview is covered by the synthetic test.

### Direct typed item copy reading

The Development Editor build and all **858 combined cases** passed on 2026-11-10, including **830 standard cases** and 28 opt-in audits. The report under Saved/Automation/Dnd5eTypedItemCopyReader records zero failures, not-run cases or automation warnings.

Two synthetic cases exercise Blueprint access, direct conversion, nested Content source overrides, original and escaped JSON pointers, inherited page and membership attribution, modifier anchors, and atomic failures at inherited values or modifier locations. The existing `-Dnd5eJsonItemCopyFile` audit verifies both raw assembly and direct typed conversion for all 67 declared copies in the supplied snapshot. It checks the original selected row and lineage consistency. The spell suite also exercises the shared Content and diagnostic helpers with ordinary provenance.

### Magic variant matching

The Development Editor build and all **861 combined cases** passed on 2026-11-10, including **832 standard cases** and 29 opt-in audits. The report under Saved/Automation/Dnd5eItemVariantMatcher records zero failures, not-run cases or automation warnings.

Two synthetic tests cover Blueprint access, exact predicate types and casing, alternative requirement groups, independent exclusions, edition policies, bundled bases, and file-specific diagnostics with atomic failure. Pass `-Dnd5eJsonVariantFile="<absolute-path-to-magicvariants.json>"` and `-Dnd5eJsonDefinitionFile="<absolute-path-to-items-base.json>"` to audit the inspected local snapshot. Its 225 standalone templates and 230 base rows produce 3,508 eligible pairs under SourceDefault and 2,873 under PreferClassic. The audit counts the five template copies separately.

### Specific magic item variant generation

The Development Editor build and all **863 combined cases** passed on 2026-11-10, including **834 standard cases** and 29 opt-in audits. The report under Saved/Automation/Dnd5eItemVariantGeneration records zero failures, not-run cases or automation warnings.

Two synthetic tests cover generated name and pair identity, base cleanup, literal entries, property notes, linked loot, the ordinary reader handoff, original row locations, and atomic failures. The snapshot audit selects the first eligible base under SourceDefault for each of the 221 standalone templates that has a match. It verifies 130 generated previews and 91 located deferrals. Four standalone templates have no eligible base under that policy. This audit samples one eligible pair per template.

### Magic item variant entry substitutions

The Development Editor build and all **865 combined cases** passed on 2026-11-10, including **836 standard cases** and 29 opt-in audits. The report under Saved/Automation/Dnd5eItemVariantEntries records zero failures, not-run cases or automation warnings.

Two synthetic tests verify nested entry substitution, original base names, exact article and damage display spelling, existing markup, numeric bonus literals, unchanged base entries and the typed preview handoff. Failure checks cover unknown tokens, modifiers, incomplete syntax, missing inputs and the per-string substitution limit. The existing snapshot audit now verifies 189 generated previews and 32 expected deferrals for the first eligible base under SourceDefault for each of the 221 matching standalone templates.

### Standalone magic item variant transforms

The Development Editor build and all **867 combined cases** passed on 2026-11-10, including **838 standard cases** and 29 opt-in audits. The report under Saved/Automation/Dnd5eItemVariantTransforms records zero failures, not-run cases or automation warnings.

Two synthetic tests cover base-relative price and weight, exact property removal before additions, barding type inheritance, flattened damage and condition traits, and source-located failures. They distinguish a fixed zero from an absent or null base amount. The snapshot audit generates the first eligible preview for each of the 221 matching standalone templates under SourceDefault. Two generated previews retain their source-located price diagnostics because the sampled bases omit a numeric price. Five copied templates remain outside this batch.

### Copied magic item templates

The Development Editor build and all **869 combined cases** passed on 2026-11-10, including **840 standard cases** and 29 opt-in audits. The report under Saved/Automation/Dnd5eItemVariantCopies records zero failures, not-run cases or automation warnings.

The synthetic cases verify ancestor order, protected flags and explicit null deletion, scalar and array modifiers, branch isolation, distinct effective and identity publications, Blueprint access, and atomic failures for missing targets, duplicate targets, cycles, unsupported paths, invalid pages and excessive chain depth. The opt-in audit verifies all five copied templates with the two edition policies. Each has one eligible pair under SourceDefault and an empty match list under PreferClassic. All five eligible copied previews generate successfully. The 225 standalone templates retain their previous match counts, 221 first-eligible previews and two missing-price diagnostics.

### Typed magic item variant import

The Development Editor build and all **871 combined cases** passed on 2026-11-10, including **842 standard cases** and 29 opt-in audits. The report under Saved/Automation/Dnd5eTypedItemVariants records zero failures, not-run cases or automation warnings.

Two synthetic tests check preview and typed pair ID parity, a valid same-name base link, original numeric literals, Blueprint access, and two-document provenance. Atomic failure checks cover a bad base weight, a bad inherited weight, a nested base entry, a composed template entry and a bad base index. The snapshot audit directly converts all five eligible copied pairs with the same pair IDs and source-row ancestry as their previews.

### Item group reader

The Development Editor build and all **874 combined cases** passed on 2026-11-10, including **844 standard cases** and 30 opt-in audits. The report under Saved/Automation/Dnd5eItemGroups records zero failures, not-run cases or automation warnings.

Two synthetic tests verify group identity, a same-name base link, common item data and provenance, Blueprint access, hidden groups, ordered duplicate members, and atomic failures. The new opt-in case uses the existing supplied items-file argument `-Dnd5eJsonItemCopyFile="<absolute-path-to-items.json>"`. It reads all 119 groups and checks 669 member declarations, including 511 with explicit publications and 158 with omitted publications. The audit also verifies all 12 hidden groups.

### Reusable item entry templates and references

The Development Editor build and all **877 combined cases** passed on 2026-11-11, including **846 standard cases** and 31 opt-in audits. The report under Saved/Automation/Dnd5eItemEntryTemplates records zero failures, not-run cases or automation warnings.

Two synthetic tests check recipe identity, nested JSON and placeholder preservation, original numeric literals, provenance, Blueprint access and atomic failure. Content checks cover whole-entry strings and structured references, canonical IDs, omitted sources, malformed UIDs, extra object fields and embedded prose. The new opt-in case uses the existing definition, item and variant file arguments. It verifies all 13 recipe definitions and probes all 122 authored reference strings through the item Content reader. The 92 explicit-source references identify supplied recipes. The remaining 30 retain their omitted sources and located diagnostics. This audit covers recipe storage and typed references. Placeholder evaluation is a later batch.

### Reusable item entry expansion

The Development Editor build and all **879 combined cases** passed on 2026-11-11, including **848 standard cases** and 31 opt-in audits. The report under Saved/Automation/Dnd5eItemEntryExpansionVerified records zero failures, not-run cases or automation warnings.

Two synthetic tests verify all four substitutions, formatted damage names, explicitly empty arguments, nested Content and unchanged numeric literals. Lookup, ambiguity, missing arguments, malformed JSON, unsupported placeholders and output limits return located diagnostics. The existing opt-in recipe audit expands all 122 authored references with arguments from the original item or variant row. The audit supplies DMG for the 30 selectors with omitted publications.

### Supplementary item content

The Development Editor build and all **882 combined cases** passed on 2026-11-11, including **850 standard cases** and 32 opt-in audits. The report under Saved/Automation/Dnd5eItemSupplements records zero failures, not-run cases or automation warnings.

Two synthetic tests cover copy chains, child overrides, explicit clears, inherited image locations, exact attachment, and failure for duplicate identities, missing targets, cycles and invalid field shapes. The opt-in case takes `-Dnd5eJsonItemSupplementFile="<absolute-path-to-fluff-items.json>"`. It verifies 980 supplementary rows, 149 copy declarations, 26 resolved text blocks and 984 resolved typed image blocks. The existing spell supplement tests exercise the shared image converter.

### Item charges and recharge

The Development Editor build and all **891 combined cases** passed on 2026-11-11, including **858 standard cases** and 33 opt-in audits. The report under Saved/Automation/Dnd5eItemChargesVerified records zero failures, not-run cases or automation warnings.

The model suite freezes the charge structs, fields and enum values. Two synthetic tests verify fixed and dice values, numeric text, zero, explicit null, omission, retained metadata and the ordinary, base, copied, group and generated item read paths. The opt-in audit uses the supplied items and magic variants arguments and projects authored fields into minimal base-item records. The shared reader converts all 326 charge counts, 325 triggers and 293 recharge amounts, including five dice capacities and 252 dice recharge amounts.

### Item bonuses and attached spells

The Development Editor build and all **902 combined cases** passed on 2026-11-11, including **868 standard cases** and 34 opt-in audits. The report under Saved/Automation/Dnd5eItemMagic records zero failures, not-run cases or automation warnings.

The model suite verifies the three item magic structs and two enums. Two synthetic tests cover signed bonus literals, all observed usage modes, numeric bucket ordering, zero cost, source omission, cast-level suffixes, null and empty declarations, whole-field fallback, and the ordinary, copied, group and generated paths. The opt-in audit uses the supplied items and magic variants arguments. The shared typed reader converts all 519 authored bonuses and 462 spell declarations with 1,196 references, including 18 with cast levels.


### Typed item catalog

The Development Editor build and all **906 combined cases** passed on 2026-11-11, including **872 standard cases** and 34 opt-in audits. The report is under Saved/Automation/Dnd5eItemCatalog.

The catalog tests cover atomic replacement, source diagnostics, edition namespace filtering, aliases, exact ID lookup, order, and isolation of stored records from input and output changes. The model suite verifies the reflected query's fields and defaults.

### Supplied-document item catalog builder

Two synthetic cases verify input ordering, multiple namespaces, typed copy conversion, group members, empty replacement and Blueprint access. They check that malformed JSON, a missing copy target and duplicate IDs preserve the active catalog and retain earlier diagnostics. The main report covers 907 cases under Saved/Automation/Dnd5eItemCatalogBuilder. The one selected-spell smoke case is reported separately under Saved/Automation/Dnd5eItemCatalogBuilderSmoke.

### Item catalog variants and supplements

Two synthetic cases cover selected variant generation, pair identity, the base link, supplementary attachment to ordinary items and groups, same-name records across namespaces, and unmatched supplementary rows. They also cover invalid request indices and duplicate supplementary identities across documents, including the duplicate row location and preservation of the active catalog. The 910-case report is under Saved/Automation/Dnd5eItemCatalogEnrichment.

### Item catalog joins

Three synthetic automation cases exercise multi-document definition replacement across namespaces, malformed input and duplicate atomicity, group member ambiguity and source handling, and the attached-spell adapter against a loaded spell catalog. The initial report under Saved/Automation/Dnd5eItemCatalogJoins includes one unrelated editor HTTP timeout warning and one attached-spell fixture failure. The corrected join tests are reported under Saved/Automation/Dnd5eItemCatalogJoinsVerified.

### Offline item catalog loading

Two synthetic tests exercise the public file loader with temporary local files. They cover a combined base and definition file, explicit variant selection, supplementary attachment, relative provenance, a second namespace with an empty definition catalog, and separate object lifetimes. Duplicate, traversal, missing-file and malformed-item requests check that both result objects stay null and previously returned catalogs remain available. The spell loader suite continues to exercise the shared file checks. The combined report under Saved/Automation/Dnd5eOfflineItemLoader contains 909 clean passes and six passes with editor HTTP warnings. No cases failed or were skipped.

### Full offline item import audit

Pass `-Dnd5eJsonItemAuditRoot="<absolute-local-dataset-data-directory>"` and run `Dnd5e.Items.Loader.External.CompleteImport`. The opt-in case expects items-base.json, items.json, magicvariants.json, fluff-items.json and spells/spells-xphb.json under the selected directory. It compares the public loader's item, group and definition counts with the raw arrays. It also checks supplementary attachment, definition and member selectors, representative attached-spell matches, and generated variants selected under both policies. Reported locations and diagnostic counts omit source passages.

The two edition checks load the same mixed input under separate namespaces and apply different variant policies. This verifies namespace isolation and variant eligibility. Edition-specific record coverage depends on the selected files.

The inspected snapshot passed the opt-in audit with 2,861 primary records and 102 definitions. Supplementary content attached to 875 items and 46 groups. The audit matched 452 group member declarations and retrieved 350 attached-spell targets from the selected spell file. PreferClassic produced 2,873 eligible pairs, including zero copied pairs. SourceDefault produced 3,513 eligible pairs, including five copied pairs. The audit loaded one or two selected generated records respectively. The report is under Saved/Automation/Dnd5eItemImportAudit/Complete.

### Editor item dataset loading

Two synthetic cases verify file-picker conversion and per-project settings schema, ordered role arrays, publication of both catalogs before notification, failure preserving both active objects, garbage collection, a subsequent successful replacement, and teardown. These tests exercise the editor subsystem without writing real user preferences. The combined report is under Saved/Automation/Dnd5eEditorItemDataset. A focused rerun under Saved/Automation/Dnd5eEditorItemDatasetMenu covers the new settings section and Tools entries through the existing registration case.

### Editor Item Browser

The synthetic widget case drives the production item and group selection, read-only details, copy isolation, garbage collection, filtering, and refresh. The shared browser registration case checks both tab spawners and menu entries. Pass `-Dnd5eJsonSrdItemBrowserRoot="<absolute-local-SRD-5.1-item-directory>"` to enable the optional SRD case. It loads the prepared base and primary files through the editor subsystem and verifies all 590 rows in the browser model, including search and clearing. The combined report under Saved/Automation/Dnd5eEditorItemBrowser contains 919 clean passes and one pass with an unrelated editor HTTP warning.

### Readable item details

Two formatter cases cover mixed currency order, absent and explicit-null prices, zero weight and charges, dice charges, nested sections and lists, inline display text, supplementary order, and table cells in the plain-text preview (the closure replaces the earlier table placeholder). The production widget case additionally checks item and group overviews and their removal on search and refresh. The combined report is under Saved/Automation/Dnd5eItemOverview.

### Item Browser reference navigation

The reference status case covers missing publications, ambiguous matches, and absent targets. The production widget case clicks a group member hidden by search, opens a definition preview, and checks that a spell reload enables a link on the selected item. It then clicks that link and verifies exact-ID selection in the visible Spell Browser, including a same-name spell fixture and a search that originally hid the intended target. The report is under Saved/Automation/Dnd5eItemNavigation.

### Item stat cards

The Item Browser run under Saved/Automation/Dnd5eItemStatCardVerified checks the prepared SRD 5.1 cards for Longsword, Longbow, Leather Armor, and Chain Mail. It verifies source and page, price conversion and weight, primary and versatile damage, both ranges, armor formulas, and the direct Leather Armor description. The synthetic widget and formatter cases continue to cover selection, navigation, and clearing.

### Item description composition

The formatter case verifies direct, definition and supplementary text order, duplicate property suppression, explicit-source precedence and namespace isolation. The production widget case confirms a loaded definition contributes to its visible overview. For the opt-in SRD browser audit, `-Dnd5eJsonSrdCardDefinitionFile` optionally specifies a relative definition filename containing the two local summaries. The audit confirms the item and definition counts and checks the Longsword and Cobbler's Tools previews. The focused report is under Saved/Automation/Dnd5eItemDescriptionVerified.

### Spell stat cards

The focused editor run under Saved/Automation/Dnd5eSpellStatCard checks the shared item and spell preview behavior. The spell formatter case reads a synthetic spell through the production parser and verifies source and page, classification, casting options, a self-origin area, typed material cost and consumption, duration-specific concentration, and higher-level text. The browser tests exercise the visible card through exact-ID navigation and clear it on search.

## Bestiary reader

Run the `Dnd5e.Bestiary.Reader` automation filter for the synthetic conversion and failure tests. The ICU copy text test covers global boundary matches and captures, inline tag protection, modifier order, and invalid regex diagnostics. The replacement and removal test covers named entries, forced removal, whole-field deletion followed by append, and sibling isolation. The copy array test checks append and prepend, inherited operation order, sibling isolation, and invalid modifier diagnostics. The copy audit test covers reversed inheritance chains, preserve and clear behavior, missing and ambiguous parents, cycles, and ancestor diagnostic locations. The ability score presence test covers omitted sets, authored zero, and field diagnostics for partial or null scores. The skills and page test covers signed bonuses, compound text, ordered choice groups, numeric versus text page zero, and invalid values. The direct record forms test covers passive Perception formulas and presence, AC array presence, ordered creature type choices, and invalid forms. The movement test covers omitted and null movement, hover, conditional zero, ordered alternates and choices, and field-level diagnostics. The hit points test covers field presence, zero averages, authored formulas, special inline references, and malformed values. The creature subtype test covers ordered mixed subtype forms, retained prefixes and visibility, and exact diagnostics for malformed tags. The armor class test covers ordered numeric and special entries, typed condition references, parentheses hints, and field-level diagnostics. The challenge rating test covers field presence, fractional and alternate CR, authored XP overrides, and exact diagnostics for invalid fields. The alignment test covers omitted and empty arrays, simple tags, compound codes, qualified alternatives, and exact diagnostics for malformed values. The creature type test checks all 14 native types in plain and nested forms and verifies exact diagnostic locations for unsupported type strings. The conversion and failure tests exercise numeric and sourced AC, signed skills, record identity, grouped Content, and precise failures for invalid, duplicate, missing, and copy rows.

Run `Dnd5e.Bestiary.Local.GoblinSmoke` with `-Dnd5eBestiaryRoot="<absolute path to the supplied data/bestiary folder>"` to include the optional local check. The check uses the supplied MM and XMM documents. The plugin repository contains only synthetic fixtures.

The portable `Dnd5e.Bestiary.Reader.DocumentAudit` test checks traversal past malformed rows, raw shape capture, identity diagnostics, and copy classification. The opt-in `Dnd5e.Bestiary.Local.SnapshotAudit` uses the same local root argument as the Goblin smoke test. It batches the indexed files for cross-document copy resolution and writes `Saved/Automation/BestiaryAudit/summary.tsv` under the host project. Conversion failures are counted as coverage gaps. File and document-envelope failures fail the audit test.

## Bestiary workstream closure

The full local audit opens 112 indexed files, converts all 4,574 source creature rows (including 1,144 copies), and publishes 4,942 creatures with versions enabled, including 368 generated versions. All 263 legendary-group references resolve. Base-only SRD preview counts are 323 legacy and 336 revised. The recursive `Dnd5e.Bestiary.Local.ContentFallbackAudit` includes lore and parsed headings and reports zero preserved unsupported Content fragments in this snapshot. This does not imply zero reference diagnostics or complete rule semantics.

Enable these local checks alongside the full Dnd5e prefix with:

```text
-Dnd5eBestiaryRoot="<absolute-local-data/bestiary>"
-Dnd5eSrdBestiaryRoot="<absolute-local-SrdBestiary-root>"
-Dnd5eBestiaryArtworkRoot="<absolute-local-image-packet/img>"
```

The audit writes `Saved/Automation/BestiaryAudit/content-fallbacks.tsv` under the host project. Keep datasets, media, and reports outside the plugin repository. The Bestiary widget case uses the supplied artwork root to check real local decoding, token/page separation, titles/credits, background hints, and selection clearing. Without the root, portable synthetic checks still run.

`Dnd5e.Bestiary.Presentation.SharedHints` checks small caps with nested emphasis and escaping, unchanged plain casing, decimal/Roman/unmarked/hanging lists, large start values without overflow, table cells/ranges/footnotes, and explicit shortening for oversized tables. Existing stat-card/widget cases check six-score layout, footer ordering, authored emphasis, reprints, lore quotes/tables, source records, and stale-selection cleanup. Shared item previews now assert visible table cells instead of a placeholder. Pronunciation references are readable; playback is not implemented.

## Shared rule definitions

The five default files cover primary conditions, diseases, statuses, actions, skills, senses, languages, and language scripts. Supplementary files attach by exact identity. [Variant rules](#variant-rules) use the same catalog and are selected separately. `Dnd5e.Rules` exercises category-specific details, membership presence, textual and numeric timings, source-qualified reprints, cross-category reprint objects, source omissions, copy isolation and reset, atomic replacement, malformed input, font path safety, duplicate selection, local loading, reflected Blueprint retrieval, and reference resolution from actual spell/item/creature reader output.

The local compatibility check takes `-Dnd5eRulesRoot="<absolute-local-data-directory>"`. It explicitly selects the five primary files and two supplementary files and checks 363 imported records (30 conditions, 29 diseases, 5 statuses, 48 actions, 36 skills, 8 senses, 201 languages, 6 scripts), 39 attached supplements, no unmatched supplements, and absence of opaque Content/unmodeled primary fields in the inspected snapshot. References to unread categories or omitted publications remain unresolved data; this is independent of typed Content coverage.

Model contracts include the common envelope, category details, timing alternatives, JSON result, and subclass-feature selector. Inline tests additionally cover class and subclass-feature grammar and explicit-source rule IDs. The source memberships and activation parser are now shared by spells and rule definitions. Identity normalization is shared with item identity helpers. The domain-independent Content validator is exercised by rule catalogs.

## Classes, subclasses and features

`Dnd5e.Classes` covers qualified identity, level-distinct features, explicit UID-default normalization, class/subclass references, strong feature links, class values, progression tables, signed bonus/dice/speed cells, choices, copied source origins, supplementary copies, image append operations, atomic failure, duplicate IDs, missing/cyclic dependencies, invalid levels/UIDs, indexed loading, path traversal and actual reflected Blueprint retrieval. Model contracts freeze the class values, selector, choice payload and JSON result. The generic extraction contract covers the shared Choice block.

Pass `-Dnd5eClassesRoot="<absolute-local-data/class-directory>"` to enable the snapshot checks through the production loader. It follows index.json and fluff-index.json rather than importing integration files indiscriminately. The 2.39.0 audit imports all 2,536 primary rows, resolves 199 primary copies, attaches lore to 268 records and resolves all 2,042 feature-list links. It writes metadata-only coverage counts to `Saved/Automation/ClassAudit/coverage.tsv`. The inspected output has zero preserved declaration fields, zero unsupported Content diagnostics and zero opaque Content owners. Import success and graph closure do not certify complete semantic coverage. Source data, media and generated reports remain outside the plugin repository.

### Class grants and requirements

`Dnd5e.Classes.Grants.ImportAndValidation` verifies primary-ability AND/OR grouping, fixed proficiencies and named pools, explicit-count and all-filter choices, presentation restrictions and optional flags, multiclass requirement clauses, copied origins, sparse/dense progression counts, required selectors, presence semantics and atomic native-catalog rejection. Sixteen `Dnd5e.Classes.Grants.Reject` cases reject malformed later declarations without partial records. Model contracts and serialization cover all nine new shared structs; the enum contract freezes the five proficiency-domain identities.

The supplied class audit freezes both the earlier 112 converted declaration fields and all 345 declarations from the final batch by kind, and requires zero preserved declaration fields. Successful import does not evaluate filters or apply grants to a character.

### Final class declarations

`Dnd5e.Classes.Declarations.CompleteMapping` exercises unconditional equipment groups, complete alternative bundles, item quantities/publications, alternative equipment categories, shared money/copper amounts, special grants, parsed gold dice, primary/copy origins, all four spell-grant modes, level/slot unlocks, explicit UID/cast-level suffixes, source omissions, filter/list choices, shared daily pools, per-spell counts, ability-based uses, resource costs, rest/ritual/at-will/limited usage, fixed-spell matrix cells, presence flags and publication citations. Native invalid snapshots must preserve the active catalog, including invalid quantities, duplicate/extreme matrix levels, missing resources and conflicting shared-pool counts. Thirty-four `Dnd5e.Classes.Declarations.Reject` cases reject malformed later declarations atomically with source-located errors.

The full snapshot independently walks assembled source evidence and compares all 1,961 spell selections and their exact UID multiplicities/filter counts, plus 223 equipment grants, choice groups, complete bundle alternatives and copper totals. It checks every citation count, the 345 converted top-level fields by kind, zero remaining PreservedFields entries and the unchanged catalog graph. This is data mapping verification; source Content coverage is now also checked independently, while prose-rule interpretation remains separate work.

### Class Content completion

The former 194 diagnostics comprised 148 internal page links, 29 ability formula blocks, 4 tooltips, 4 tables with generator metadata, 3 standalone item blocks, 2 lists containing feature references, 2 embedded stat-block requests, 1 table group and 1 six-argument class navigation reference. All now convert through supported shared payloads. The snapshot explicitly requires zero unsupported diagnostics and validates/collects the actual converted trees to require zero opaque owners; diagnostics have not merely been suppressed. The metadata-only fallback-locations.tsv remains available beside coverage.tsv and contains only its header when coverage is complete.

`Dnd5e.Classes.Content.TypedForms` exercises payload roles, ability alternatives/context, independent extraction/reset, retained page/record fragments, literal tooltip titles, complete source evidence, list references, generator metadata, table order, embedded references, native validation, reference collection and readable previews. Ten Malformed cases reject invalid known shapes atomically. UnknownFormsPreserved proves unsupported future tags and unsafe/unsupported destinations still retain their complete source fragments. Three additional collection routes and three generic exact-extraction cases cover the new containers, and model contracts cover every new field and value.

## Class editor browser

Five `Dnd5e.Classes.Editor` cases exercise source-qualified class/subclass selection and declared feature lists, readable equipment/proficiency/spell grants, per-project settings persistence, atomic failed reload, session ownership, production Slate pages, read-only inspection snapshots, garbage collection and stale-selection cleanup. `LocalSnapshot` uses the existing `-Dnd5eClassesRoot` argument and checks all 30 class publications and 330 subclasses against qualified parent identities. The synthetic cases need no external dataset. The browser uses shared rich text styles also exercised by the existing Bestiary tests. These are widget-tree and behavior checks, not screenshot comparisons.

## Character creation options, optional features and feats

The nine `Dnd5e.Options` tests exercise alternative prerequisites and notes, training pools, spell choices, ability increases, resource bounds, repeatability, copied lore, generated versions, publication-aware matching, independent snapshots and atomic load failure. The fixed model manifest covers the creation type array, both supplementary hints and the prerequisite note.

Three portable `Dnd5e.Options.Creation` tests cover the new category.

- `ReferenceIdentityAndNotes` verifies colliding names across categories, explicit and omitted publications, note references, cross-category reprints, unknown type codes and atomic inventory reset.
- `AtomicValidation` rejects missing, empty and malformed type arrays, malformed notes and native record replacements that violate the contract.
- `LocalFileSelection` exercises a standalone creation root, the original feat and optional-feature pair, supplementary selection and mixed-file failure in a temporary host folder.

`Dnd5e.Options.Editor.SelectionAndRefresh` constructs the production Class Browser. It checks the creation view, note, category, image-only supplement, reprint label, switching back to a feat, garbage collection and reload. These checks inspect the widget tree. They do not compare rendered screenshots.

Pass `-Dnd5eOptionsRoot="<absolute-data-directory>"` for the supplied 2.39.0 audit. The directory needs all three primary files, all three supplementary files and the indexed `class` directory. Pass `-Dnd5eBestiaryArtworkRoot="<absolute-img-directory>"` to decode creation artwork. The audit checks source array lengths, independently traverses Content and structured declarations, and writes `Saved/Automation/OptionAudit/coverage.tsv`. See the [option contract](character-options.md) for counts.

The editor subsystem test stages both catalogs, checks ownership through garbage collection, and verifies that a later option-file failure preserves both active catalogs without a refresh notification. No source records, passages or artwork are committed with the tests.

## Class inspection completion

`Dnd5e.Classes.References.StructuredAndContent` verifies complete model paths across readable Content and structured equipment, spell, feature, reprint and required-option selectors, atomic reset on a later malformed selector, Blueprint availability and readable code-label fallback. `Dnd5e.Classes.Editor.ArtworkAndReferencePages` generates a tiny local PNG fixture and exercises the production widget's lazy Images/References pages, shared texture ownership through garbage collection, path traversal/external-resource rejection and cleanup after reload.

`Dnd5e.Classes.Local.ReferenceAndArtworkAudit` uses the existing `-Dnd5eClassesRoot` and `-Dnd5eBestiaryArtworkRoot` arguments to independently collect all 2,536 class records and decode every unique declared local class/subclass image through the shared PNG/JPEG/WebP loader. Host-only aggregate evidence is `Saved/Automation/ClassAudit/inspection-coverage.tsv`. The shared decoder continues to run the existing Bestiary WebP and widget tests. No source artwork is copied into the plugin.

## Species, subraces and backgrounds

Run `Dnd5e.Origins` to select the six origin tests. Synthetic fixtures exercise publication and category collisions, unnamed subraces, named replacement, null removals, templates, copied lore, weighted abilities, proficiency-based spell usage, equipment, reference extraction, invalid input, replacement atomicity and read-only Slate selection across garbage collection and reloads.

Pass `-Dnd5eOriginsRoot="<absolute-data-directory>"` for the supplied 2.39.0 primary and supplementary files and the related character option files. Add `-Dnd5eBestiaryArtworkRoot="<absolute-img-directory>"` for the shared decoder audit. These arguments use local files without changing editor preferences.

- `LocalSnapshot` imports the full set and checks all 536 IDs, 103 generated versions, 43 primary copies, feature markers, joins and preservation diagnostics. It writes `Saved/Automation/OriginAudit/coverage.tsv`.
- `Local.LinksArtworkAndReload` checks the option join, both character creation reprints, six species choices with omitted publications, fixed feats, origin reference outcomes, local image decoding and the two-catalog reload boundary. It writes `Saved/Automation/OriginAudit/links.tsv`.

The [Origins contract](origins.md) lists the data coverage. The headless tests construct Slate widgets and decode actual textures. They do not compare rendered screenshots.

## Rewards

Select `Dnd5e.Rewards`. To exercise the 2.39.0 local coverage check, supply `-Dnd5eRewardsRoot="<absolute data directory>"`. It expects the reward and option files, including their supplements, in the same directory. With no root, `LocalSnapshot` reports that the local check was skipped. The other cases use invented documents.

| Test under `Dnd5e.Rewards` | Checks |
| --- | --- |
| `Reader.RecordsAndReferences` | Out-of-order supplements, publication isolation, spell choices and usage, embedded object extraction, four-part creature links, exact and source-omitted matches, and clearing partial results |
| `Reader.AtomicRejection` | Invalid links, types, grants, duplicate records, unsupported inheritance, future field preservation and retention of a valid catalog after failure |
| `Editor.SelectionAndReload` | Slate selection, matched facility and feat previews, named spell resources, lore, lazy gallery, inspector ownership and stale selection cleanup |
| `LocalSnapshot` | File loading, catalog round trips, type counts, validation, exact reprint targets, reference traversal, rejected secondary loads and primary-only replacement |

The verified [Rewards](rewards.md) run recorded 278 records, nine types, eight records with rarity, 89 grant sets, 113 spell selections (22 with explicit sources and 18 with cast levels), 30 facility links, 14 reward reprints, 11 feat reprints, three embedded object stat blocks and 466 reference occurrences. No declarations or unsupported Content needed preservation. This count includes references with omitted sources. The aggregate report is `Saved/Automation/RewardAudit/coverage.tsv` in the host project. Slate tests inspect the widget tree under NullRHI and do not compare rendered screenshots.

## Psionics

Select `Dnd5e.Psionics`. The optional snapshot test uses `-Dnd5ePsionicsRoot="<absolute data directory>"` and reads `psionics.json`. Without that argument, it reports the missing local root and skips the snapshot checks. The other cases use synthetic data.

| Test under `Dnd5e.Psionics` | Checks |
| --- | --- |
| `Reader.ModesAndReferences` | Typed discipline and talent records, fixed and ranged costs, a parent with alternatives, concentration, reference paths, publication isolation and conflicting IDs |
| `Reader.AtomicRejection` | Invalid kinds, misplaced fields, empty focus, costs, durations, nested alternatives, duplicate IDs, future fields, unsupported inheritance and preservation of the active catalog |
| `Editor.SelectionAndReload` | Slate text for modes and alternatives, located references, read-only inspector lifetime, switching kinds and clearing stale selections |
| `LocalSnapshot` | Loading the supplied file, type and order counts, readable Content, embedded table, psi-based roll annotations, publication-aware lookup, reference totals and failed reloads |

The [Psionics browser](psionics.md) tests exercise the Slate widget tree under NullRHI. The aggregate snapshot report goes to `Saved/Automation/PsionicAudit/coverage.tsv` in the host project.

The 2.39.0 audit loaded 40 disciplines across five orders and 12 talents, with 40 focus descriptions, 172 modes, seven submodes, 77 concentration durations, 32 psi-scaled rolls and one table. It found 141 fixed costs, 37 ranged costs and one parent with costs on its alternatives. Every primary field and Content element mapped successfully. The 170 reference occurrences cover 71 statuses, 68 conditions, 24 skills and seven creatures. All omit their publication, so they remain typed selectors without inferred record IDs.

## Bastions

Select `Dnd5e.Bastions`. The first three tests use synthetic documents. For `LocalSnapshot` supply `-Dnd5eBastionsRoot="<absolute data directory>"` containing `bastions.json`, `fluff-bastions.json`, `rewards.json` and `fluff-rewards.json`. Without that argument the test reports that the local check was skipped. Supply `-Dnd5eBastionsArtworkRoot="<absolute img directory>"` to decode every linked image.

| Test under `Dnd5e.Bastions` | Checks |
| --- | --- |
| `Reader.RecordsAndReferences` | Supplement joins in either document order, same names across publications, basic and special facilities, exact counts, ranges, open minimums, prerequisites, located links and contradictory IDs |
| `Reader.AtomicRejection` | Invalid levels, kinds, staffing, space and order codes, prerequisites, duplicates, unsupported inheritance, future declarations and preservation of the prior catalog |
| `Editor.SelectionAndReload` | Slate overview, linked and unloaded rewards, lore, gallery, read-only inspector lifetime, selection changes and reload cleanup |
| `LocalSnapshot` | Coverage of primary and supplementary data, optional artwork, cross-links, publication in both editor sessions, failed companion loads and a primary-only reload |

The [Bastions](bastions.md) audit for 2.39.0 found 70 facilities across five publications. Six are basic. The 64 special facilities include 21 at level 5, 22 at level 9, 14 at level 13 and seven at level 17. There are 92 space declarations, 68 staffing rules, all six order types and 36 prerequisite terms in 34 groups. Four facilities specify counts by room size. One gives an open minimum. All 16 supplements attached. One supplies lore and 15 supply images. All 15 decoded with the local artwork root. No primary fields or unsupported Content needed preservation.

Of 240 reference occurrences, one points to another facility and 30 point to rewards. The reverse check found the same 30 pairs across 12 facilities and 29 rewards. Other categories remain available to their own catalogs. The audit writes `Saved/Automation/BastionAudit/coverage.tsv` in the host project. The editor tests inspect widget state under NullRHI. They do not compare rendered screenshots.

## Objects

Select `Dnd5e.Objects`. The first three cases use synthetic data. To exercise the local audit, supply `-Dnd5eObjectsRoot="<absolute data directory>"` containing `objects.json` and `fluff-objects.json`. Supply `-Dnd5eObjectsArtworkRoot="<absolute img directory>"` to decode all distinct token and gallery files. Without a data root, `LocalSnapshot` reports the missing input and skips that audit.

| Test under `Dnd5e.Objects` | Checks |
| --- | --- |
| `Reader.StatisticsAndReferences` | Fixed and special statistics, variable size, absent scores, zero movement, defenses, actions, tokens, copy provenance, reference paths, publication ambiguity and conflicting IDs |
| `Reader.AtomicRejection` | Invalid statistics, malformed attacks, unsafe token paths, duplicate IDs, missing and cyclic copy sources, unsupported inheritance, future declarations and retention of the last successful catalog |
| `Editor.SelectionAndReload` | Slate stat block, actions, credits, alternate tokens, source links, switching publications, read-only inspector lifetime and reload cleanup |
| `LocalSnapshot` | Primary and supplementary data, typed Content, attacks, reprints, artwork decoding, failed reload and a primary-only load |

The [Objects](objects.md) audit for 2.39.0 covers 37 objects across 12 publications. The records comprise 26 siege weapons, one generic object and ten other objects. There are 33 supplied ability scores, five movement entries, one special AC, five special HP values and 30 actions. Seven actions store separate attack and hit entries. The reference inventory comprises 47 inline record references, seven resolved reprints, four document links and two quick references. The reader preserved no unsupported primary fields or Content.

Of 11 supplementary rows, ten have primary counterparts and one supplies shared artwork to three of those ten. The 37 primary token uses, six alternate tokens and 13 gallery image uses resolve to 50 distinct local files. All 50 decoded on Win64. The host writes the aggregate report to `Saved/Automation/ObjectAudit/coverage.tsv`. Slate tests inspect the widget tree under NullRHI, so layout and appearance still require visual inspection.

## Books and adventures

Run `Dnd5e.Volume` for the [volume importer and browser](volumes.md). The reader and browser fixtures are synthetic and need no disk artwork.

| Automation test | Coverage |
| --- | --- |
| `Reader.ChaptersAndLinks` | Index/body join, kind-qualified document codes, repeated headings, anchor casing, publication and section links, map polygons, parent lookup, search and failed batch retention |
| `Editor.Navigation` | Publication aliases, table of contents, chapter search, history, maps and links views, and clearing an invalidated selection |
| `LocalSnapshot` | Full index/body coverage, local image paths, four decoded artwork examples, anchor lookup, map parent and area resolution, and retention after a failed reload |

Set `-Dnd5eVolumeRoot="<data directory>"` to the 2.39.0 dataset directory containing the indexes and body folders. Optionally add `-Dnd5eVolumeArtRoot="<image root>"` to verify local artwork. The test writes `Saved/Automation/VolumeAudit/coverage.tsv`.

| Local dataset audit | Count |
| --- | ---: |
| Books | 67 |
| Adventures | 102 |
| Chapters | 1,224 |
| Indexed headings | 15,141 |
| Headings with verified destinations | 15,106 |
| Chapter images | 8,754 |
| Maps within chapter images | 2,270 |
| Player maps | 968 |
| Map parents resolved | 983 |
| Map regions resolved | 11,012 |
| Document and area links resolved | 28,321 |

With the matching local artwork root, all 8,923 cover and chapter image references had files. The audit decodes a representative cover, illustration, GM map and player map.

## Names and life history

Run `Dnd5e.Life` for the [life catalog and editor](life.md). The reader and Slate tests work with original fixtures in memory.

| Test under `Dnd5e.Life` | Coverage |
| --- | --- |
| `Reader.NamesAndHistories` | Inclusive and adjacent roll bands, printed 00, single-result percentile zero, ordered positions, pointer escaping, class and background targets, cross-category identity, selector lookup, malformed input, duplicate batches and rollback |
| `Editor.SelectionAndReload` | Name options, range display, additional class sections, backgrounds, trinkets, selection changes and catalog clearing |
| `LocalSnapshot` | Load both files into an isolated session, check every outcome, resolve all history subjects and creature links, collect garbage and confirm an invalid reload retains the catalog |

Supply `-Dnd5eLifeRoot="<data directory>"` containing `names.json` and `life.json` plus the standard `class`, Origins and Bestiary inputs for cross-catalog testing. The 2.39.0 audit writes `Saved/Automation/LifeAudit/coverage.tsv` and expects the following counts.

| Metric | Baseline |
| --- | ---: |
| Catalog records | 36 |
| Name collections | 10 |
| Name sections | 61 |
| Name intervals | 2,822 |
| Percentile tables ending in 00 | 55 |
| Class histories | 12 |
| Background histories | 13 |
| Reasons | 150 |
| Additional class sections | 38 |
| Additional entries | 244 |
| Trinkets | 100 |
| Unique history subject matches | 25 |
| Unique creature reference matches | 2 |

To check navigation manually, load Classes, Origins and Bestiary alongside the life catalog. Select a class history, then a background history and finally Trinkets. Use **References** in each to open the corresponding publication. Check that the selected target has the same source, including the combined PHB background case documented in the [link rules](life.md#subject-and-inline-references).

## Random encounter tables

Run `Dnd5e.Encounter` to check the [random encounter tables](encounters.md). The synthetic reader and Slate tests need no local data.

| Test under `Dnd5e.Encounter` | Coverage |
| --- | --- |
| `Reader.RangesAndLinks` | Catalog identity, level filtering, mixed dice, percentile endpoints, reference paths, invalid dice, broken intervals and rollback |
| `Editor.SelectionAndReload` | Switching between two collections, replacing the visible results, displaying attitudes and percentile zero, missing, unique and ambiguous Bestiary matches after reload, clearing the session |
| `LocalSnapshot` | Optional import, every roll total, complete Bestiary matching, garbage collection and retention on failure |

Supply `-Dnd5eEncounterRoot="<data directory>"` containing `encounters.json`, `bestiary/index.json`, `bestiary/template.json` and the indexed creature documents. The audit loads an isolated Bestiary without generated versions or lore. Read `Saved/Automation/EncounterAudit/coverage.tsv` for aggregate counts. The local 2.39.0 baseline includes 42 collections, 93 tables, 2,299 rows, 48 level bands, 59 attitudes and 10 footnotes. All 2,568 creature occurrences must resolve uniquely. For manual navigation, load both catalogs, choose an encounter, click a creature in References and verify the Bestiary selection and Stat Block page.

## Loot and treasure tables

Run `Dnd5e.Loot` for the [loot reader and browser](loot.md). The synthetic tests run without any source data.

| Test under `Dnd5e.Loot` | Coverage |
| --- | --- |
| `Reader.RollAndRollback` | Same-name category isolation, CR and price lookup, coin math, inclusive endpoints, subrolls, reference collection, overflow, gaps, overlaps and rollback |
| `Editor.SelectionAndReload` | Slate currency and nested choice text, selection replacement, clearing and restoration of the previous session |
| `LocalSnapshot` | Optional local load, roll coverage, choice totals, qualified reprints, aggregate evidence and failed reload retention |

Supply `-Dnd5eLootRoot="<data directory>"` containing `loot.json`. Check the audit file at `Saved/Automation/LootAudit/coverage.tsv`. The 2.39.0 baseline contains 76 records, 1,280 rows, 14 nested entries, 217 grants, 60 type options, 172 choices with 299 item selectors, 12 spell levels and 11 reprints. The unnamed mundane dragon array contributes one catalog record with 25 rows.

## Tables and table groups

Run `Dnd5e.Tables` for the [table reader and browser](tables.md). The reader and editor fixtures use invented publications.

| Test under `Dnd5e.Tables` | Coverage |
| --- | --- |
| `Reader.GroupsAndReferences` | Primary and generated joins, table versus group identity, section order and pages, typed roll ranges, row hints, item overrides, reprints and source omissions |
| `Reader.FailuresAndRetention` | Reversed ranges, duplicate identities, invalid chapter indexes, self-links, malformed members, empty grids and failed batch retention |
| `Editor.SelectionAndReload` | Shared Slate grid, nested formatting, location trails, references, selection changes, inspection across garbage collection and reload |
| `LocalSnapshot` | Full local catalog, header bands, members, roll data, references, illustrations and failed reload |

Supply `-Dnd5eTablesRoot="<data directory>"` containing `tables.json` and `generated/gendata-tables.json`. Add `-Dnd5eTablesArtworkRoot="<img directory>"` for local decoding. The audit writes `Saved/Automation/TableAudit/coverage.tsv`. Shared tests cover the five new model schemas, table kind, qualified and unqualified links and native presentation tags.

The 2.39.0 snapshot contains 2,390 standalone tables and 22 groups in 63 publications. It covers 26,842 standalone rows, 1,056 rows in 92 group members, 65,823 body cells, 180 typed roll ranges, 10 multi-band headers and 9 illustrations. All 71 reprints and 22 qualified inline table references resolve. The 121 publication-free selectors retain the missing source status. The audit counts 14,037 reference occurrences across categories. Three source column-style warnings retain their original evidence. All inline tokens and cell blocks in this snapshot have modeled payloads.

## Homecrafts

Run `Dnd5e.Homecrafts` for the [crochet pattern reader and browser](homecrafts.md). The first three tests use synthetic documents.

| Test under `Dnd5e.Homecrafts` | Coverage |
| --- | --- |
| `Reader.MeasurementsAndReferences` | Named hooks, decimal diameters, optional height, publication lookup, difficulty filters, related records and supplement joins |
| `Reader.FailuresAndRetention` | Invalid measurements, empty arrays, unknown levels, malformed links, duplicate identities, retained extensions and atomic replacement |
| `Editor.SelectionAndReload` | Slate content, selection changes, related records, artwork state, inspector lifetime and reload |
| `LocalSnapshot` | Both local files, content formatting, publication coverage, reference collection, local artwork decoding and failed reload |

Supply `-Dnd5eHomecraftsRoot="<data directory>"` containing `homecrafts.json` and `fluff-homecrafts.json`. Add `-Dnd5eHomecraftsArtworkRoot="<img directory>"` to decode each illustration. The report goes to `Saved/Automation/HomecraftAudit/coverage.tsv`. Shared tests cover the five model schemas, difficulty enum, native category and qualified and source-free crochet links.

The 2.39.0 snapshot contains 20 patterns by four designers. Seven are beginner, eleven intermediate and two advanced. It includes 20 size entries, 19 heights, 23 hook diameters, two named hook groups, nine explicit item links, eight explicit creature links and 104 illustrations.

## Recipes

Run `Dnd5e.Recipes` for the [recipe reader and editor](recipes.md). The first three tests use synthetic documents and run without a local dataset.

| Test under `Dnd5e.Recipes` | Coverage |
| --- | --- |
| `Reader.QuantitiesAndReferences` | Mixed sections, fraction and unit formatting, numeric yields, copied text, namespace and category isolation, qualified and unqualified links |
| `Reader.FailuresAndRetention` | Invalid slots, quantities, units, serving combinations, duplicate identities, copy cycles, unknown fields and retention of the last valid catalog |
| `Editor.SelectionAndReload` | Slate content, switching recipes, empty artwork state, references, inspector lifetime and refresh |
| `LocalSnapshot` | Complete primary and supplementary import, diet counts, readable Content, link resolution, optional local artwork decoding and failed reload |

Supply `-Dnd5eRecipesRoot="<data directory>"` containing `recipes.json` and `fluff-recipes.json`. Add `-Dnd5eRecipesArtworkRoot="<img directory>"` to decode each distinct image. The report goes to `Saved/Automation/RecipeAudit/coverage.tsv`. The shared model tests cover five structs and the diet enum. The inline coverage tests check both forms of `@recipe`.

The 2.39.0 snapshot expects 316 recipes across five publications, 95 named groups, 3,405 ingredient lines, 80 equipment lines and 3,372 quantities. Three quantities are present but unused by their templates. The 316 supplements include one copy. There are 315 backgrounds, 230 illustrated recipes, 262 image uses and 252 distinct local files. The 28 authored recipe links yield 29 occurrences because the copied background repeats one qualified link. Of these, 27 have a publication and two omit it.

## Variant rules

Run `Dnd5e.VariantRules` for the [variant rule reader and editor](variant-rules.md). The group includes three synthetic tests and a local snapshot. Shared model tests cover the details struct, its serialization and both enums. `Dnd5e.Json.Coverage.InlineKinds.variantrule` checks explicit and omitted publications.

| Test under `Dnd5e.VariantRules` | Coverage |
| --- | --- |
| Reader.PublicationsAndReferences | Shared action and rule definitions, type and layout, membership and citation retention, nested references, structured page links, hazard routing, missing publications, metadata and output reset |
| Reader.ValidationAndReplacement | Invalid classifications and layouts, malformed links, reprints and inheritance, mismatched records, duplicate input and atomic index replacement |
| Editor.SelectionAndReload | Slate headings, table footnotes, lazy gallery, source and hazard labels, inspector lifetime, selection changes and reload |
| LocalSnapshot | File loading through the editor subsystem, all field counts, formatted previews, local artwork, action selectors, forward and reverse reprints and failed reload retention |

Use `-Dnd5eVariantRulesRoot="<data directory>"` containing `variantrules.json`, `actions.json` and `trapshazards.json`. Set `-Dnd5eRulesRoot` to that same directory to check all 594 definitions in one catalog. With just the variant root, the combined load checks the 231 rules and 48 actions. Add `-Dnd5eVariantRulesArtworkRoot="<img directory>"` to decode local illustrations.

The 2.39.0 audit writes `Saved/Automation/VariantRuleAudit/coverage.tsv`. The 231 rules span 15 publications. The reader converts 188 tables with 1,138 rows, 11 illustrations across seven rules and five additional citations. It collects 1,108 references including all 204 inline rule links and 13 reprints. All 200 source-qualified rule links resolve. Four omit a source. Two reprints resolve to rules and two to hazards. Nine XDMG targets are absent from this rule file. In the action data, one `fromVariant` selector resolves and seven lack publication context. Two action reprints link to a rule.

## Cults and boons

Select `Dnd5e.CultsBoons`. The four synthetic tests use invented records. For the 2.39.0 snapshot supply `-Dnd5eCultsBoonsRoot="<data directory>"` containing `cultsboons.json`. With `-Dnd5eDeitiesRoot="<data directory>"` the snapshot also loads deities in the same namespace and checks the explicit pantheon-qualified link.

| Test under `Dnd5e.CultsBoons` | Checks |
| --- | --- |
| Reader.PublicationsAndReferences | Distinct kinds with identical names and publications, rich text, source evidence, ordered spell references, omitted publications and future fields |
| Reader.ReprintCategories | Original tag and UID, exact boon precedence, fallback limited to tagged reprints, namespace bounds and reverse links |
| Reader.AtomicFailures | Malformed labels, wrong-kind fields, invalid reprints, unsupported inheritance, duplicate records and catalog retention |
| Editor.SelectionAndReload | Slate selection, conditional fields, references, earlier printings, inspector lifetime and clearing stale state |
| LocalSnapshot | File loading, publication and field totals, reference paths, preview formatting, reprint resolution, failed reloads and aggregate evidence |

The [cults and boons](cults-boons.md) audit writes `Saved/Automation/CultBoonAudit/coverage.tsv`. The current snapshot has 30 cults and 12 boons across four publications with nine goals, ten cultist lists, eight ability adjustments, eighteen signature spell lists and four additional citations. It contains 201 references, including 65 signature spells and 77 typical cultist references. Of these 201 references, 184 omit the source. All ten reprints resolve in both directions. Nine retain a boon tag with a cult target. No unknown fields or unsupported Content were encountered.

This milestone adds 16 cases. Alongside the five above, the shared model suite checks three struct contracts, three copy and serialization round trips and the kind enum. The inline coverage suite checks `@cult` and `@boon` independently with explicit and omitted sources.

## Deities

Select `Dnd5e.Deities`. Three synthetic tests exercise invented records. For the 2.39.0 local snapshot supply `-Dnd5eDeitiesRoot="<data directory>"` containing both `deities.json` and `rewards.json`. Add `-Dnd5eDeitiesArtworkRoot="<image directory>"` to decode each distinct image. The report is written under the host at `Saved/Automation/DeityAudit/coverage.tsv`.

| Test under `Dnd5e.Deities` | Checks |
| --- | --- |
| Reader.PantheonsAndCopies | Same-source namesakes, missing publication, exact selection, forward copy chains, inheritance, aliases, related printings, source paths and conflicting reference IDs |
| Reader.AtomicFailures | Malformed alignments, images, domains, piety flags, extension UIDs, incomplete and cyclic parents, duplicate identities and preservation of both catalog indexes |
| Editor.SelectionAndReload | Facts, lore, reward previews, related links, separate artwork galleries, selection changes, typed inspection after garbage collection and reload |
| LocalSnapshot | All published identities, inherited facts, references, piety rewards, local art, no preserved primary fields or unsupported Content, and retention of both catalogs after a failed reload |

The [deity snapshot](deities.md) contains 563 records in 23 pantheons from 13 publications. Six copy parents and six custom extension links resolve. Fifteen piety tracks link to four distinct rewards each. There are 216 records with lore, 502 text symbols, 158 symbol images and 15 illustrations. The artwork pass decoded all 148 distinct files. Separate model tests cover the record and result contracts. Shared inline tests cover full deity references, omitted pantheons and omitted sources.

## Decks and cards

Run `Dnd5e.Decks` for the reader, catalog, editor and snapshot tests. The three synthetic cases use invented records. The local case reads `decks.json` when supplied with `-Dnd5eDecksRoot="<data directory>"`. Add `-Dnd5eDecksArtworkRoot="<image directory>"` to decode each distinct image under the selected root. The host writes aggregate counts to `Saved/Automation/DeckAudit/coverage.tsv`.

| Test under `Dnd5e.Decks` | Checks |
| --- | --- |
| Reader.PublicationsAndSpreads | Forward copies across documents, set and source collisions, zero ranks, repeated slots, source defaults, nested outcomes, reprints and qualified references |
| Reader.AtomicFailures | Malformed members, invalid selectors, ranks, image kinds, modifiers and cycles, count overflow, outcomes outside the deck and preservation of the prior catalog |
| Editor.SelectionAndReload | Deck ordering, position text, navigation, per-slot back preference, unlisted cards, lazy loading, garbage collection and selection reset |
| LocalSnapshot | Publication totals, membership and reverse links, Content previews, source locations, typed declarations, artwork decoding and failed reload recovery |

The 2.39.0 [deck dataset](decks.md) produced 35 decks and 765 card definitions across 16 publications. The 856 membership rows represent 864 physical cards, with 180 replacement rows and 35 defaulted membership sources. Two definitions have no containing deck. The reader assembled two copies and retained eight spreads, 28 positions, eight header links and 68 outcomes. The audit resolved 1,129 deck or card references and reported 44 source omissions with candidates, including references in copied content. All five reprint links resolved. No primary fields or unsupported Content needed fallbacks.

The artwork pass decoded all 700 distinct local files referenced by 765 faces, 93 individual backs, 30 deck backs including inherited backs and one illustration. This checks decoding and the Slate widget tree. It does not compare rendered pixels.

## Vehicles and upgrades

Select `Dnd5e.Vehicles`. The three synthetic tests use invented data. Supply `-Dnd5eVehiclesRoot="<data directory>"` to exercise the local snapshot and `-Dnd5eVehiclesArtworkRoot="<image directory>"` to decode local artwork. The data root contains `vehicles.json` and `fluff-vehicles.json`. The artwork root contains `vehicles/`. The audit writes aggregate counts to `Saved/Automation/VehicleAudit/coverage.tsv`.

| Test under `Dnd5e.Vehicles` | Checks |
| --- | --- |
| Reader.MixedPublications | Distinct same-name identities, source omission, reprints, component references, attachment joins, capacity units, zero scores, movement, half-mile pace and upgrade types |
| Reader.AtomicFailure | Located input errors, invalid prices, movement, counts, map links, offsets, duplicate IDs and retention of the last good catalog |
| Editor.SelectionAndReload | Slate selection, magical attack labels, derived armor, crew thresholds, nested actions and costs, source navigation labels, lazy artwork, upgrade selection and garbage collection |
| LocalSnapshot | Full local load with and without supplements, typed section previews, references, map roles, local image decoding when requested and failed reload retention |

The 2.39.0 [vehicle dataset](vehicles.md) supplied 39 vehicles and 31 upgrades across 11 publications. All 36 supplementary records joined. The audit counted 75 components and 46 component actions, 34 records with lore, 39 tokens and 64 gallery images. The 22 main maps and 17 player maps all retain their square grids. All 102 distinct local files decoded.

One reprint and one source-qualified inline vehicle reference resolved. Two inline vehicle links omitted a publication and returned `MissingSource`. The collector also found 95 references outside the vehicle catalog. The run found zero preserved primary fields or unsupported Content diagnostics. The Slate tests inspect widget state and text headlessly. They do not compare rendered pixels.

## Traps and Hazards

Select `Dnd5e.TrapsHazards`. Three tests use synthetic documents. To run the local audit, add `-Dnd5eTrapsHazardsRoot="<absolute data directory>"` containing both `trapshazards.json` and `fluff-trapshazards.json`. The optional `-Dnd5eTrapsHazardsArtworkRoot="<absolute img directory>"` enables image decoding. Also supplying `-Dnd5eObjectsRoot="<absolute data directory>"` checks hazard references from Objects. Without the trap and hazard root, the local audit reports the missing input and skips that check.

| Test under `Dnd5e.TrapsHazards` | Checks |
| --- | --- |
| `Reader.MixedPublications` | Same-name trap and hazard, distinct publication IDs, supplementary attachment, durations, ratings, zero bonus, reference paths, conflicts, omitted sources and unknown declarations |
| `Reader.AtomicFailure` | Malformed tiers, threats, durations, initiative, bonuses, invalid reprints and duplicate rows. Direct catalog rejection and failed imports both preserve prior data |
| `Editor.SelectionAndReload` | Slate content, publication switches, source locations, missing imagery, detection threshold, typed inspector lifetime and selection cleanup |
| `LocalSnapshot` | File import, primary-only reload, category totals, complete sections, references, typed Content, image decoding and failure recovery |

The 2.39.0 [Traps and Hazards](traps-hazards.md) audit loaded 37 traps and 73 hazards from 14 publications. It found 52 ratings across 46 records, 22 triggers, 10 effects, 14 countermeasure sections, four complex traps, four haunt bonuses and eight durations. All eight supplementary records attached and all eight gallery images decoded. The reader produced no preserved primary declarations or unsupported Content fallbacks.

Of 359 record references, 23 are reprints and all 23 resolved. The two inline hazard references in the dataset have one exact match and one missing publication. The three hazard references in Objects have one exact match and two missing publications. Source-free references deliberately return candidates. The audit writes aggregate counts to `Saved/Automation/TrapsHazardsAudit/coverage.tsv`. Slate tests inspect the widget tree under NullRHI. They do not compare rendered pixels.
