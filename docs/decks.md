# Decks and cards

A deck is an ordered list of card memberships. A card has a separate definition and can appear in several decks, multiple times in one deck, or in none. The catalog retains every definition. Reading spreads, outcomes and replacement flags are data for callers. Shuffling, drawing, and applying effects are outside this importer.

## Editor browser

Open **Tools → Dnd5e → Tables and Crafting → Decks and Cards → Open Browser**. In **Dataset settings**, select the directory containing `decks.json`, give it a dataset namespace and optionally point **Artwork Root** at the local `img` directory. Choose **Load decks and cards**. The editor keeps the previous catalog if a reload fails.

- **Overview** lists decks first in the sidebar. Select a deck to inspect its description, physical count, ordered card buttons, replacement flags and reading spreads. Open a card to see its set, suit, value, aliases, description and links back to each containing deck.
- **Images** loads local artwork on demand. On a deck, **Previous** and **Next** move by membership row. A row marked ×3 represents three physical cards in one slot. A card-specific back takes priority over a shared deck back. Opening a standalone card shows each distinct applicable deck back when it has no individual back.
- **References** shows source relationships and links to matching records. Source omissions remain visible. A book or adventure destination stores a document and anchor even when the publication text is unavailable.
- **Typed details** exposes a read-only copy of the selected record, including the original row and copy provenance.

For a local example select **Tarokka Deck** from **CoS**. Its 54 cards and five reading positions exercise the membership list and adventure outcomes. Compare the **DMG** and **XDMG** editions of **Deck of Many Things (13 Cards)** to inspect copied tables and source chains.

## Loading and querying

1. Construct a `UDnd5eDeckCatalogObject` and keep a reference to it. Call `UDnd5eJsonDeckLibrary::LoadCatalog` with that object, the local data directory and namespace. For supplied JSON documents use `BuildCatalog` instead. C++ callers can use `FDnd5eJsonDeckReader::ReadDocuments` without retaining a catalog.
2. On `EDnd5eJsonReadStatus::Success`, call `QueryIds` with `EDnd5eDeckKind::Deck`, `Card`, or `Unspecified` for both. An empty namespace includes all loaded namespaces. Use `TryGetRecord` for each ID.
3. For each deck member, pass its `CardId` to `TryGetRecord`. Use `UDnd5eDeckLibrary::CountCards` to sum the counts, and `GetCardSet` on a card selector for the set. `FindContainingDecks` returns each matching deck once.
4. Use `UDnd5eDeckLibrary::CollectDeckReferences` for occurrences with property paths, including memberships, descriptions, outcomes and reprints. Use `MatchSelector` or `ResolveReference` in the same namespace. Only `Matched` authorizes a resolved selection. Other domain targets, such as a recipe mentioned by a card, retain their own categories.

The runtime implementation is `FDnd5eDeckCatalog`. `ReplaceRecords` checks unique identities, content, membership counts, card IDs and spread targets before publishing both the forward and reverse indexes. Invalid or missing members, conflicting IDs, cyclic copies and unsupported copy operations fail the batch.

## Identity and source handling

Deck keys use `dnd5e:deck:v1:<name>|<source>`. Card keys use `dnd5e:card:v1:<name>|<set>|<source>`. Components use the shared normalization and escaping rules. The dataset namespace is separate. A set can differ from the deck title.

The JSON reader accepts `deck` and `card` arrays together or in separate documents. A membership can be a UID string or an object containing `uid`, optional positive `count` and optional boolean `replacement`. Membership and outcome UIDs use the format default DMG when the source is omitted. For ordinary inline references such as `{@card Name|Set}`, an omitted publication produces `MissingSource` even with a single candidate. A display override is the fourth component of `{@card Name|Set|Source|Display}`.

A deck `_copy` can refer forward or backward by name and publication in its namespace. Missing cards, descriptions, backs, art hints and spreads inherit from the parent. Page and source memberships follow explicit `_preserve` flags. The supported `_mod.entries` operation replaces a single indexed entry using `replaceArr`. Provenance lists the derived row first. Unknown primary fields are preserved with a warning. The reader bounds the input to 1,024 documents, 100,000 records, 67,108,864 input code units and 32 copy steps.

## Data contracts

### FDnd5eDeckRecord

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Header | `FDnd5eRecordHeader`, default | ID, display name, aliases and source chain. |
| Identity | `FDnd5eRecordSelector`, default | Publication selector. Cards carry a set qualifier. |
| Kind | `EDnd5eDeckKind`, `EDnd5eDeckKind::Unspecified` | Deck or Card on a published record. |
| Cards | `TArray<FDnd5eDeckMember>`, empty | Ordered membership rows, including repeats. |
| Spreads | `TArray<FDnd5eDeckSpread>`, empty | Readings with position instructions and destinations. |
| CardArtHint | `EDnd5eDataAvailability`, `EDnd5eDataAvailability::Unknown` | Explicit hasCardArt declaration where present. |
| Suit | `FString`, empty | Card suit as authored. |
| Value | `int32`, `-1` | Numeric rank. Zero is valid and -1 means absent. |
| ValueName | `FString`, empty | Optional named rank. |
| Face | `FDnd5eContentBlock`, default | Card face as a shared Image block. |
| Back | `FDnd5eContentBlock`, default | Shared deck back or individual card back. |
| Description | `TArray<FDnd5eContentBlock>`, empty | Authored entries, including tables, quotes and illustrations. |
| ReprintSelectors | `TArray<FDnd5eRecordSelector>`, empty | Source-qualified reprint targets. |
| OtherSources | `TArray<FDnd5eRecordProvenance>`, empty | Additional citations. |
| PreservedFields | `TArray<FDnd5eOptionExtension>`, empty | Unknown top-level fields with source evidence. |
| SourceRecordJson | `FString`, empty | Serialized input row before deck copy assembly. |

### FDnd5eCardSelector

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| SetName | `FString`, empty | Required card set, independent of the publishing source. |

### FDnd5eDeckMember

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Card | `FDnd5eRecordSelector`, default | Effective set-qualified card selector. |
| CardId | `FDnd5eRecordId`, default | Validated ID in the owning deck namespace. |
| SourceUid | `FString`, empty | Original UID, including any source omission. |
| Count | `int32`, `1` | Number of physical cards represented by this row. |
| bReplacement | `bool`, `false` | Source flag for returning this card after drawing. |

### FDnd5eDeckSpread

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Name | `FString`, empty | Reading name. |
| Origin | `FDnd5eRecordProvenance`, default | Publication, page and input location of this spread. |
| Description | `TArray<FDnd5eContentBlock>`, empty | Instructions for the reading. |
| SeeAlso | `TArray<FDnd5eDocumentLinkContent>`, empty | Book and adventure headings with chapter and section data. |
| Positions | `TArray<FDnd5eDeckPosition>`, empty | Ordered reading positions. |
| Outcomes | `TArray<FDnd5eDeckOutcome>`, empty | Reading-wide card destinations. |

### FDnd5eDeckPosition

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Name | `FString`, empty | Optional position heading. |
| Suits | `TArray<FString>`, empty | Allowed suits, in source order. |
| Description | `TArray<FDnd5eContentBlock>`, empty | Instructions for this position. |
| Outcomes | `TArray<FDnd5eDeckOutcome>`, empty | Position-specific card destinations. |

### FDnd5eDeckOutcome

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Card | `FDnd5eRecordSelector`, default | A member of this deck. |
| DocumentKind | `FGameplayTag`, empty | Book or adventure. |
| DocumentId | `FString`, empty | Target publication. |
| AnchorId | `FString`, empty | Target entry in that publication. |

### FDnd5eJsonDeckReadResult

| Field | C++ type and default | Meaning |
| --- | --- | --- |
| Status | `EDnd5eJsonReadStatus`, `EDnd5eJsonReadStatus::NotAttempted` | Check for Success before using the records. |
| Records | `TArray<FDnd5eDeckRecord>`, empty | Assembled records. Empty on failure. |
| Diagnostics | `TArray<FDnd5eDiagnostic>`, empty | Reader and catalog issues with paths when available. |

See [shared content and selectors](shared-models.md) and [automation coverage](testing.md#decks-and-cards).
