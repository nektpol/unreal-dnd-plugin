# Books and adventures

## Open the browser

1. Choose **Tools → Dnd5e → Rules and Publications → Books and Adventures → Open Browser** and open **Dataset settings**.
2. Set **Dataset Root** to the directory containing `books.json`, `adventures.json`, `book/` and `adventure/`. Set **Artwork Root** to the local image directory containing the relative paths described by the records. Use a stable **Dataset Namespace**, such as `local-volume`.
3. Click **Load books and adventures**. Filter publications by title, source or alias on the left. The middle pane shows chapters and the current chapter's index headings. Type in **Search this publication** to find headings or text across chapters.
4. Choose **Read** for the chapter body. Buttons under linked passages and the **Links** view open indexed destinations. Use **Previous chapter**, **Next chapter**, or **Back** to navigate. The table of contents locates exact headings first. For unmatched headings it accepts limited punctuation normalization, known map caption suffixes, authored lead references and supported monster ranges. A chapter that is only a publication redirect can also open a matching heading in the linked volume. A unique matching chapter title can open that chapter. Unlocated or ambiguous headings remain visible with navigation disabled. In the 2.39.0 snapshot, 15,106 of the 15,141 entries have navigable destinations.
5. The **Images** view shows the cover and a list of illustrations for the selected chapter. The **Maps** view lists map and player map records. Choose a map to inspect it. Click a region on the image or choose an area name below it to open the corresponding passage. **Open parent map** is available for linked maps.

The native catalog and Blueprint catalog object expose `FindIndexHeading` with the publication ID and zero-based chapter and heading indices. The result names the actual destination publication, chapter, node and optional image. Use that result for navigation and back history.

Artwork is read from the configured local directory as needed. A missing file leaves its path visible and keeps area-list navigation available. The map viewer uses the native image coordinates for hit testing, scaled to the displayed image. Grid sizes, units, offsets, scale and parent transforms are reflected as data for consumers. The preview displays a grid type label when supplied.

## Reader and catalog

`FDnd5eJsonVolumeReader::ReadDirectory` joins each index row to its matching body, validates document code and source, and verifies that the chapter count matches the contents index. It reads the bodies one at a time. The shared per-file limit is 16 MiB and the volume load accepts up to 128 MiB of source files. A missing indexed file or malformed record rejects the batch. The editor retains the previous successful catalog.

`ReadDocuments` accepts in-memory indexes and their dataset-relative body paths. `UDnd5eJsonVolumeLibrary` offers the corresponding Blueprint load and build functions. The result uses one `UDnd5eVolumeCatalogObject` with the existing book and adventure kind tags. The two kinds can reuse the same document code. Document lookup uses namespace, kind and code. Publication records retain their own source and identity independently of link codes.

Use `QueryIds`, `TryGetRecord` or `TryGetChapter` to access records. `FindDocument` locates a book or adventure by source document code. `FindArea` resolves a source anchor within one volume. Exact matches take precedence. One unambiguous case-insensitive match is allowed for differently capitalized references. `FollowLink` takes the source record ID and a link occurrence. It can select a chapter or repeated heading in another volume in the same namespace. The chapter and heading occurrence indices are zero-based. `SearchChapters` finds bounded matches in chapter headings and passage text.

Use `FindMapParent` to locate the source parent image. Pass a point in source image pixels to `UDnd5eVolumeLibrary::HitTestVolumeMap`. It returns the first matching polygon in source order. The returned area code can be resolved with `FindArea`.

## Chapter representation

The index retains chapter titles, ordinal information, and heading qualifiers. Chapter bodies include an ordered tree represented by nodes with parent indices, paths and source anchors. The browser projects this tree as an indented reading view. It previews inline text with the shared formatter and exposes book, adventure and area destinations. The raw chapter JSON preserves source details that the current presentation does not specialize, including stat-block placeholders, layout hints and table styling. Embedded stat-block references display their names and supplied source context. The source index JSON and chapter JSON remain available to C++ and Blueprints.

## Models

### FDnd5eVolumeHeading

| Field | C++ type and default |
| --- | --- |
| `Text` | `FString` |
| `Depth` | `int32 = 0` |
| `Index` | `int32 = -1` |
| `bStatblock` | `bool = false` |
| `Tag` | `FString` |
| `Uid` | `FString` |
| `Source` | `FString` |
| `Node` | `int32 = -1` |

### FDnd5eVolumeRegion

| Field | C++ type and default |
| --- | --- |
| `Area` | `FString` |
| `Points` | `TArray<FVector2D>` |

### FDnd5eVolumeImage

| Field | C++ type and default |
| --- | --- |
| `Resource` | `FDnd5eMediaReference` |
| `Thumbnail` | `FDnd5eMediaReference` |
| `ImageType` | `FString` |
| `Title` | `FString` |
| `Credit` | `FString` |
| `AltText` | `FString` |
| `MapName` | `FString` |
| `Anchor` | `FString` |
| `Width` | `int32 = 0` |
| `Height` | `int32 = 0` |
| `Node` | `int32 = -1` |
| `GridType` | `FString` |
| `GridSize` | `int32 = 0` |
| `GridOffsetX` | `double = 0.0` |
| `GridOffsetY` | `double = 0.0` |
| `GridScale` | `double = 1.0` |
| `GridDistance` | `double = 0.0` |
| `GridUnits` | `FString` |
| `ParentId` | `FString` |
| `bAutoScale` | `bool = false` |
| `OffsetX` | `double = 0.0` |
| `OffsetY` | `double = 0.0` |
| `ScaleX` | `double = 1.0` |
| `ScaleY` | `double = 1.0` |
| `Regions` | `TArray<FDnd5eVolumeRegion>` |

### FDnd5eVolumeNode

| Field | C++ type and default |
| --- | --- |
| `Kind` | `FString` |
| `Field` | `FString` |
| `Anchor` | `FString` |
| `Page` | `FString` |
| `Title` | `FString` |
| `Text` | `FString` |
| `JsonPointer` | `FString` |
| `Parent` | `int32 = -1` |
| `Depth` | `int32 = 0` |
| `ImageIndex` | `int32 = -1` |

### FDnd5eVolumeLink

| Field | C++ type and default |
| --- | --- |
| `Node` | `int32 = -1` |
| `Label` | `FString` |
| `DocumentKind` | `FGameplayTag` |
| `DocumentId` | `FString` |
| `ChapterIndex` | `int32 = -1` |
| `SectionName` | `FString` |
| `SectionIndex` | `int32 = -1` |
| `Area` | `FString` |
| `SourceReference` | `FString` |

### FDnd5eVolumeChapter

| Field | C++ type and default |
| --- | --- |
| `Title` | `FString` |
| `OrdinalType` | `FString` |
| `Identifier` | `FString` |
| `Headings` | `TArray<FDnd5eVolumeHeading>` |
| `Nodes` | `TArray<FDnd5eVolumeNode>` |
| `Images` | `TArray<FDnd5eVolumeImage>` |
| `Links` | `TArray<FDnd5eVolumeLink>` |
| `JsonPointer` | `FString` |
| `SourceJson` | `FString` |

### FDnd5eVolumeRecord

| Field | C++ type and default |
| --- | --- |
| `Header` | `FDnd5eRecordHeader` |
| `Identity` | `FDnd5eRecordSelector` |
| `DocumentId` | `FString` |
| `Group` | `FString` |
| `Author` | `FString` |
| `Published` | `FString` |
| `Revised` | `FString` |
| `ParentSource` | `FString` |
| `CoverCredit` | `FString` |
| `Storyline` | `FString` |
| `PublishedOrder` | `int32 = -1` |
| `StartLevel` | `int32 = -1` |
| `EndLevel` | `int32 = -1` |
| `Aliases` | `TArray<FString>` |
| `Cover` | `FDnd5eMediaReference` |
| `Chapters` | `TArray<FDnd5eVolumeChapter>` |
| `BodyFile` | `FString` |
| `SourceRecordJson` | `FString` |

### FDnd5eVolumeLocation

| Field | C++ type and default |
| --- | --- |
| `RecordId` | `FDnd5eRecordId` |
| `ChapterIndex` | `int32 = -1` |
| `NodeIndex` | `int32 = -1` |
| `ImageIndex` | `int32 = -1` |
