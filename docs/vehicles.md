# Vehicles and upgrades

The vehicle catalog combines vehicle stat blocks and upgrade descriptions from a local dataset. An upgrade remains a separate publication with its own identity and restrictions. Consumers decide which upgrades to install, how to assign crew and how to run encounters.

## Editor browser

1. Open **Tools → Dnd5e → Equipment and Vehicles → Vehicles → Dataset Settings**.
2. Choose the directory containing `vehicles.json` as **Dataset Root**. Set **Dataset Namespace** to a stable identifier for this dataset.
3. Enable **Include Supplementary** to load `fluff-vehicles.json` from the same directory. For images, set **Artwork Root** to the directory containing `vehicles/`.
4. Choose **Load vehicles and upgrades**. The editor keeps these settings per project and user. A failed reload leaves the last successful catalog available.

| Page | What to inspect |
| --- | --- |
| Stat Block | Capacity, speed, travel pace, armor, hit points, scores, immunities, actions, components and lore. Upgrade selections show their categories and description. |
| Images | Token, credit, artwork and deck plans. The gallery loads when opened. |
| References | Located references, available same-catalog targets, reprints and source citations. |
| Typed details | Read-only record including underlying measurements, source pointers and map metadata. |

In the 2.39.0 data, **Bombard** has a ship token and both versions of its deck plan. **Galley** shows how minimum crew changes the available actions. **Demon Grinder** has separate damage and mishap thresholds. **Stahlmaster** has both average hit points and a dice expression.

## Runtime model

[FDnd5eVehicleRecord](../Source/Dnd5e/Public/Vehicles/Dnd5eVehicleRecord.h) represents one `vehicle` or `vehicleUpgrade` declaration. Source name and publication identify the record within its category and dataset. Defaults below describe a newly constructed value.

| Field | C++ type and default | Source or meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader`, default | ID, display name, memberships and provenance |
| Identity | `FDnd5eRecordSelector`, default | Category, name and publication |
| Kind | `EDnd5eVehicleKind = Unspecified` | Ship, Spelljammer, InfernalWarMachine, ElementalAirship, Creature, Object or Upgrade |
| UpgradeTypes | `TArray<EDnd5eVehicleUpgradeType>`, empty | One or more distinct types on upgrades |
| CreatureType | `FString`, empty | Source `type` on creature vehicles |
| Terrain | `TArray<EDnd5eVehicleTerrain>`, empty | Land, Sea, Air and Space in source order |
| Sizes | `TArray<EDnd5eSize>`, empty | Single size or ordered size alternatives |
| Dimensions | `TArray<FDnd5eDistance>`, empty | Positive dimensions in feet in source order |
| Weight, CargoCapacity | `FDnd5eMass`, default each | Weight in pounds. Numeric cargo uses pounds on infernal war machines and tons elsewhere |
| CargoNote, CrewNote | `TArray<FDnd5eInlineContent>`, empty each | Textual cargo allowance or additional crew information |
| Crew, Passengers, CreatureCapacity | `int32 = -1` each | Separate supplied counts. Zero is explicit |
| Cost | `TArray<FDnd5eMoney>`, empty | Source copper price. The editor displays whole gold equivalents where appropriate |
| Integrity, Hull | `FDnd5eVehicleIntegrity`, default each | Vehicle and hull durability stay separate |
| Abilities | `TArray<FDnd5eObjectAbility>`, empty | Supplied scores including an explicit zero |
| Travel | `TArray<FDnd5eVehicleTravel>`, empty | Speed and pace grouped by movement mode |
| bCanHover | `bool = false` | Supplied flight flag |
| DamageImmunities, ConditionImmunities | `FDnd5eCreatureDefenseList`, default each | Shared Bestiary defense lists |
| ActionThresholds | `TArray<FDnd5eVehicleActionThreshold>`, empty | Minimum crew for each action count, sorted by action count |
| Components | `TArray<FDnd5eVehicleComponent>`, empty | Controls, movement systems, weapons and stations in group order |
| Description, Traits, Actions, ActionStations, Reactions | `TArray<FDnd5eContentBlock>`, empty each | Separate sections for `entries`, `trait`, `action`, `actionStation` and `reaction` |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>`, empty | Explicit same-category publication targets |
| OtherSources | `TArray<FDnd5eRecordProvenance>`, empty | Additional publication citations |
| Token | `FDnd5eMediaReference`, default | Local vehicle token |
| bCustomToken, TokenCredit | `bool = false`, `FString` empty | Custom artwork flag and author credit |
| SupplementaryTextHint, SupplementaryImagesHint | `EDnd5eDataAvailability = Unknown` each | Source declarations independent of attachments |
| bHasSupplementaryContent, SupplementaryContent | `bool = false`, `FDnd5eSupplementaryContent` default | Joined supplementary data |
| PreservedFields | `TArray<FDnd5eOptionExtension>`, empty | Unrecognized primary fields with JSON and source location |
| SourceRecordJson | `FString`, empty | Primary source evidence |

### Crew, speed and durability

`FDnd5eVehicleActionThreshold` stores `Actions` and `MinimumCrew` as `int32` values defaulting to zero. A source key of `"2"` with value `20` means two actions require at least 20 crew. Counts and corresponding crew requirements increase together.

`FDnd5eVehicleTravel` pairs `Speed` (`FDnd5eDistance`, feet) with `MilesPerHour` (`FDnd5eNumber`). Both start unspecified. An explicit movement key sets `bHasMode` and `Mode` (`EDnd5eCreatureMovementMode`). For an unqualified speed or pace, `bHasMode` stays false and the default Walk value carries no meaning. The optional `Condition` is an empty-by-default `TArray<FDnd5eInlineContent>`. A pace such as 3½ stores decimal 3.5 and retains the source text.

`FDnd5eVehicleIntegrity` uses `int32 = -1` for omitted `ArmorClass`, `HitPoints`, `DamageThreshold` and `MishapThreshold`. It also carries `ArmorSources` (`TArray<FString>`, empty) and `HitPointFormula` (`FDnd5eDiceExpression`, default). When an infernal war machine supplies Dexterity and omits armor class, the editor labels its derived AC as 19 plus Dexterity modifier, or 19 while motionless. The stored AC stays absent.

### Components and upgrades

`FDnd5eVehicleComponent` keeps each part's `Kind` (`EDnd5eVehicleComponentKind`, initially Unspecified), `Count` and `Crew` (`int32 = -1` each), `Sizes` (`TArray<EDnd5eSize>`), `Integrity` and `bIsControl` (false). All arrays begin empty.

| Field | C++ type | Meaning |
| --- | --- | --- |
| Name, HitPointNote | `TArray<FDnd5eInlineContent>` each | Part name and text qualifying the hit points |
| Speeds | `TArray<FDnd5eVehicleComponentSpeed>` | Each row pairs a `FString Mode` with `TArray<FDnd5eContentBlock> Description` |
| Costs | `TArray<FDnd5eVehicleComponentCost>` | Each row keeps `TArray<FDnd5eMoney> Cost` and `TArray<FDnd5eInlineContent> Note`. A note by itself carries no numeric price |
| Description, Actions | `TArray<FDnd5eContentBlock>` each | Part-specific text and actions |

Ship upgrades cover hull, movement, weapon, figurehead and miscellaneous types. Infernal war machine upgrades cover weapon, armor and gadget types. A shared name across categories or publications never attaches an upgrade automatically.

## Artwork and deck plans

A declared token uses `vehicles/tokens/<source>/<name>.webp` relative to the artwork root. Supplementary images use their own paths. The shared [image model](shared-models.md) stores map roles as gameplay tags, plus optional square grid size, signed offsets, scale and parent anchor. A player map's `ParentAnchorId` names a main map's `Metadata.AnchorId` within the same gallery. Different vehicles can reuse an anchor. The browser previews the supplied images. Grid calibration and interactive map controls are outside the importer.

## Catalog and references

- [ReadDocuments](../Source/Dnd5eJson/Public/Readers/Vehicles/Dnd5eJsonVehicleReader.h) reads primary and supplementary documents together. Attachments match on dataset, category, name and source. Unknown primary fields produce a warning and retain their original JSON. Unsupported primary inheritance, malformed known fields, invalid links between deck plans and duplicate identities fail publication.
- [FDnd5eVehicleCatalog](../Source/Dnd5e/Public/Catalog/Vehicles/Dnd5eVehicleCatalog.h) validates a replacement before publishing it. `Dnd5e::Vehicles::TryMakeId` uses distinct `dnd5e:vehicle:v1:` and `dnd5e:vehicle-upgrade:v1:` key prefixes.
- `UDnd5eVehicleLibrary::CollectVehicleReferences` visits sections, inline notes, components, defenses, supplements and reprints. The shared reader understands `{@vehicle ...}` and `{@vehupgrade ...}`. References to other categories remain available to their own catalogs.

## Blueprint example

1. Construct a `UDnd5eVehicleCatalogObject` and keep a reference to it.
2. Call [Load Catalog](../Source/Dnd5eJson/Public/Readers/Vehicles/Dnd5eJsonVehicleLibrary.h) with that object, the local data root, a dataset namespace and the supplementary flag. Use **Build Catalog** when supplying an array of JSON documents in memory.
3. On `Success`, use **Query Ids** with the same namespace and kind `Ship`. Kind `Unspecified` includes all vehicles and upgrades.
4. For each returned ID, call **Try Get Record** and read the output on success. For a link, use **Resolve Reference** and require `Matched`. An omitted source returns `MissingSource` even with one candidate.
