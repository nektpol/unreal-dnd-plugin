# Loot and treasure tables

## Editor browser

Open **Tools → Dnd5e → Tables and Crafting → Loot and Treasure → Open Browser**. Select **Dataset settings** and set Dataset Root to the directory containing `loot.json`. Set Dataset Namespace to a stable identifier such as `local-loot`. Save and click **Load loot**. Search by publication name or source. Select a record to inspect the roll bands, additional rewards, inline references and original data. Loading an invalid file keeps the previous catalog.

## Import

Use `UDnd5eJsonLootLibrary::LoadCatalog` for a local root or `BuildCatalog` for JSON documents. `FDnd5eJsonLootReader::ReadDocuments` validates the batch before publication. Each record keeps its dataset, source, pointer and serialized evidence. The seven categories own distinct identities, so individual and hoard tables can share a name and source.

| JSON array | Meaning |
| --- | --- |
| `individual` | Inclusive challenge range with currency per percentile band |
| `hoard` | Inclusive challenge range with guaranteed coins plus optional percentile rewards |
| `dragon` | Base currency and grants with optional d100 type choices and alternate rarity and tier |
| `gems`, `artObjects` | Price in gp per piece and one result per ordered string |
| `magicItems` | Table code, percentile entries, nested ranges, spell levels, and item choices |
| `dragonMundaneItems` | One ordered d100 table with synthetic source `loot.json` and pointer `/dragonMundaneItems` |

## Catalog and Blueprint lookup

1. Call `QueryIds` with a namespace and `Unspecified` for every category. Use `TryGetRecord` for a selected ID.
2. Use `FindByChallenge` with a source and Individual or Hoard. For example, challenge 4 belongs to a 0 through 4 range. Use `FindByType` with a source and a decimal price for valuables or a table code for magic items.
3. Pass your roll to `FindLootRow`. For nested results use `FindLootSubrow`. For a grant containing a type table use `FindLootType`. Each lookup includes both endpoints and clears its output on failure. A dragon record has base grants only.
4. Combine base rewards with the selected row in the consuming project. Each amount preserves the expression. Fixed amounts use the modifier alone. Dice amounts use dice count and die size, followed by multiplication and then the signed modifier. Quantities can reach zero. The host supplies dice, party level, and the publication for any unqualified table codes.

`CollectLootReferences` visits inline labels, nested labels, explicit item choices and reprints. Use `MatchSelector` for qualified reprints within the same category. Item choices retain source presence. Generic items, groups and rarity filters remain distinct so a host can consult its item catalog. A rarity filter alone identifies no individual record.

## Reflected fields

### FDnd5eLootAmount

| Field | C++ type and default |
| --- | --- |
| `Expression` | `FString` |
| `DiceCount` | `int32 = 0` |
| `DieSize` | `int32 = 0` |
| `Multiplier` | `int32 = 1` |
| `Modifier` | `int32 = 0` |

### FDnd5eLootCurrency

| Field | C++ type and default |
| --- | --- |
| `Coin` | `EDnd5eLootCoin = EDnd5eLootCoin::Unspecified` |
| `Amount` | `FDnd5eLootAmount` |

### FDnd5eLootTypeOption

| Field | C++ type and default |
| --- | --- |
| `Minimum` | `int32 = 0` |
| `Maximum` | `int32 = 0` |
| `Code` | `FString` |
| `Rarity` | `FString` |
| `Tier` | `FString` |

### FDnd5eLootGrant

| Field | C++ type and default |
| --- | --- |
| `Kind` | `EDnd5eLootKind = EDnd5eLootKind::Unspecified` |
| `Amount` | `FDnd5eLootAmount` |
| `TableCode` | `FString` |
| `TypeTable` | `TArray<FDnd5eLootTypeOption>` |

### FDnd5eLootChoice

| Field | C++ type and default |
| --- | --- |
| `Kind` | `EDnd5eLootChoiceKind = EDnd5eLootChoiceKind::None` |
| `Items` | `TArray<FDnd5eRecordSelector>` |
| `Rarity` | `FString` |

### FDnd5eLootEntry

| Field | C++ type and default |
| --- | --- |
| `Minimum` | `int32 = 0` |
| `Maximum` | `int32 = 0` |
| `Label` | `TArray<FDnd5eInlineContent>` |
| `SpellLevel` | `int32 = -1` |
| `Choice` | `FDnd5eLootChoice` |
| `Metadata` | `FDnd5eContentMetadata` |

### FDnd5eLootRow

| Field | C++ type and default |
| --- | --- |
| `Result` | `FDnd5eLootEntry` |
| `Coins` | `TArray<FDnd5eLootCurrency>` |
| `Grants` | `TArray<FDnd5eLootGrant>` |
| `Subtable` | `TArray<FDnd5eLootEntry>` |

### FDnd5eLootRecord

| Field | C++ type and default |
| --- | --- |
| `Header` | `FDnd5eRecordHeader` |
| `Identity` | `FDnd5eRecordSelector` |
| `Kind` | `EDnd5eLootKind = EDnd5eLootKind::Unspecified` |
| `CrMin` | `int32 = -1` |
| `CrMax` | `int32 = -1` |
| `ValueGp` | `int32 = 0` |
| `TableCode` | `FString` |
| `BaseCoins` | `TArray<FDnd5eLootCurrency>` |
| `BaseGrants` | `TArray<FDnd5eLootGrant>` |
| `Rows` | `TArray<FDnd5eLootRow>` |
| `Reprints` | `TArray<FDnd5eRecordSelector>` |
| `SourceRecordJson` | `FString` |
