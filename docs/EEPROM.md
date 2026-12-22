# CJSM2 EEPROM and ROM reading and decoding

[English](EEPROM.md) | [Deutsch](EEPROM.de.md)

The locally examined JSM/CJSM2 supports reading EEPROM through the R-net Parameter Object Protocol (POP). A 4,096-byte range, `0x0000–0x0FFF`, was read twice from the CJSM2 and compared against the recorded CAN replies. Part of its device identity, IR menu and network enrollment state can be decoded. The total EEPROM size and the location of the display graphics remain unknown. The ROM cursor request to the same CJSM2 was rejected.

These findings describe one local system examined on 2026-11-29. Offsets and interpretations are not a universal CJSM2 specification. The associated dumps, captures, identifiers and enrollment bytes remain private under the ignored `analysis/cjsm2/` directory. This document uses field names and placeholders instead of publishing those identifiers.

## Memory types and address spaces

| Data | Access or representation | Meaning |
| --- | --- | --- |
| CJSM2 EEPROM | POP memory objects, described below | Raw bytes read from the addressed JSM |
| Controller configuration repository | [`CanRepositoryReader`](../src/can/CanRepositoryReader.cpp), `.R-net` files | Versioned files with their own layout headers, sections and checksums |
| CJSM2 ROM | Separate POP memory class on the CJSM2 | Attempted firmware/resource access; the CJSM2 returned no ROM bytes |

A repository offset is not an EEPROM address or an MCU flash address. For example, the catalog's Bluetooth `Screen Graphic` selection is a one-byte enumeration in repository file `0x00010006`, version 22. Its Mouse 1 value is at payload offset `0x3D` in the examined repository layout. This does **not** locate a picture, or the same parameter, at raw EEPROM address `0x003D`.

The ordinary GUI's **Read controller** operation uses the configuration repository. The bounded raw-memory helper used for this investigation is a local analysis tool; no general EEPROM/ROM dump action was added to the application.

## Conditions for physical reading

Use the [connection and galvanic-isolation guide](../README.md#connecting-a-wheelchair-to-a-computer-or-raspberry-pi). Physical controller access requires explicit authorization and a stationary wheelchair. A read sends CAN requests and changes a volatile memory cursor, even though it does not program EEPROM contents.

The examined connection used classic CAN at **125,000 bit/s** on `can0`. Determine the current node assignment before addressing memory. The same JSM moved from node 0 to node 1 when the BGM was enrolled; a fixed node number would have addressed the wrong slot or timed out.

The local helper:

- Observed traffic for one second and required at least three neutral joystick frames. Non-neutral input stopped the attempt. This is an additional input check, not proof that the chair is physically stationary.
- Stopped on another programmer request using CAN ID `0x78F`. This does not detect every possible client or arbitrate shared cursor access; avoid concurrent programmers and configuration reads.
- Confirmed JSM product ID `2` before reading. The saved serial bytes were subsequently matched to the passive `0x00E` heartbeat and the earlier dump to confirm the same device.
- Used a fixed request allowlist, a 500-ms response timeout and a 3-ms pause after each four-byte read. It stopped on the first rejection, timeout or observed joystick input, without automatic retries.
- Read at most 4 KiB per invocation. It sent no EEPROM-data write, configuration commit, movement, reset, unlock or flash-programming command.

For the BGM emulator, the [original attendant module must remain disconnected](../qt_attendant/README.md). That operating requirement is separate from passive capture analysis.

## POP memory read protocol

The memory-object construction was checked against the locally installed original `DongleInterface.dll`. The DLL provides the reference for the requests sent over CAN to the CJSM2. Its `ReadData`/`QuickUpload` path uses a memory class plus an object offset. These details apply to that implementation; they are not inferred from the older LEDJSM ROM map.

| Object | CJSM2 EEPROM | CJSM2 ROM | Operation used here |
| --- | --- | --- | --- |
| Location | `0x000100` | `0x000130` | Set the volatile read cursor |
| Byte upload | `0x000102` | `0x000132` | Defined by the DLL mapping; not used for the successful dump |
| DWORD upload | `0x000104` | `0x000134` | Read four bytes; EEPROM succeeded, ROM never reached this step |

The location operation uses a POP download transfer code to select a cursor. It is not an EEPROM-data write. Do not replace it with a data-write object or treat other download operations as harmless.

For target node `n`, the programmer request CAN ID is `0x78F`. Each request has eight data bytes:

| Bytes | Set cursor | Upload four bytes |
| --- | --- | --- |
| `0` | `0x20 \| n` | `0x40 \| n` |
| `1–3` | Location ODI, 24-bit little endian | DWORD ODI, 24-bit little endian |
| `4–7` | Byte address, 32-bit little endian | Zero |

Replies use standard CAN ID `0x790 + n`, echo the three ODI bytes, and carry:

| Reply byte 0 | Meaning in this read sequence |
| --- | --- |
| `0x4F` | Cursor selection acknowledged |
| `0x2F` | Upload reply; bytes `4–7` contain the four raw EEPROM bytes |
| `0xCF` | Rejection; bytes `4–7` contain the little-endian error code |

An unexpected response is not data. Check the sender, ODI, transfer code, length and timeout before appending bytes. A DWORD is copied in wire order; do not reverse the four bytes when constructing the image. The probe explicitly selected each address before reading and therefore did not rely on automatic cursor advancement.

The successful 4-KiB read used 2,049 outgoing frames: one product-ID query and 1,024 cursor/upload pairs. It did not perform a repository acquisition, enrollment, takeover or parameter write.

## Device identification

The examined metadata reads used upload transfer code `0x40 | n` with a zero value:

| ODI | Meaning established from the original DLL | Local result |
| --- | --- | --- |
| `0xC0` | Product family | `0` |
| `0xC7` | Product ID | `2`, JSM |
| `0xC4` | Software version word | `0x020A`; retained as a raw word |

Product ID `2` identifies the JSM class; it does not independently establish every CJSM2 hardware revision. Node assignment and product identity are separate fields. The former can change after a power-on/device enrollment exchange.

## Decoded EEPROM regions

All offsets below are zero-based raw EEPROM offsets in the examined 4-KiB image. **Exact match** means the bytes match an independently recorded source. **Inferred** means the structure fits the captures/reference file but has not been confirmed in CJSM2 firmware. **Unknown** fields retain their raw bytes without an assigned meaning.

| Offset or range | Interpretation | Evidence and limit |
| --- | --- | --- |
| `0x0002–0x0009` | Eight identity/serial bytes | Exact match to the passive `0x00E` heartbeat; unchanged between the two complete reads |
| `0x0028–0x00C7` | Forty pairs of little-endian `uint16` values | Both columns strictly increase: first pair `(0,195)`, last `(16000,745)`; physical units, purpose and true table boundary are unknown |
| `0x0100–0x012F` | Forty-eight ASCII hexadecimal characters | Plausibly four MAC-like address slots of twelve characters; Bluetooth association is inferred, not a proven full pairing-record format |
| `0x01A8–0x01C3` | Network/enrollment-related area | Detailed comparison below; complete format and block boundary remain unknown |
| `0x0216–0x0255` | Eight candidate IR menu records, eight bytes each | Names, parent indices and folder bits correlate with a separate local `.RnIR3` file |
| `0x0A06–0x0A07` | Little-endian value `9` | Inferred count of eight string starts plus one end boundary |
| `0x0A08–0x0A09` | Unknown word | A checksum interpretation has not been established |
| `0x0A0A–0x0A12` | Nine one-byte string boundaries | Delimit eight names in the local text pool; all names match the reference `.RnIR3` |
| `0x0B0E–0x0B28` | IR menu text pool | One device/folder and seven commands in this local configuration; content is not bundled |

The words following the forty monotonic pairs are `18000, 1, 1, 0`. They are not silently included as more points in the same curve. No relationship to joystick calibration, temperature, sound or speed has been established.

In the first image, 3,577 of 4,096 bytes were `0xFF` (87.33%). This describes the byte distribution, not proof that every `0xFF` field is unused or that the EEPROM ends at `0x0FFF`.

### IR menu record interpretation

For each candidate record at `0x0216 + 8 × index`:

| Relative byte | Interpretation |
| --- | --- |
| `0` | Raw flags; bit `0x40` correlates with the folder entry |
| `1` | Parent reference; matches the local reference file |
| `2` | Text index; matches the corresponding indexed name |
| `3` | Unknown |
| `4` | Candidate signal index: `0–6` for the seven commands, `0xFF` for the folder |
| `5–7` | Unknown |

Native EEPROM flags differ from the Pronto `.RnIR3` representation; copying flags between the formats is not justified. None of the seven complete signal byte sequences from the separate reference file occurred verbatim in this 4-KiB dump. The offline decode did not insert those reference signals into the EEPROM result. Signal storage may use another area or encoding; this range does not settle that question.

## BGM enrollment comparison

The user identified the second successful read as the state with the BGM enrolled. Both images contain the same JSM serial. Eighteen bytes differ across six contiguous ranges:

`0x00D5`, `0x00DD–0x00DE`, `0x01A8–0x01AB`, `0x01AE`, `0x01B6–0x01BD`, `0x01BF–0x01C0`.

| Offset | Before → BGM enrolled | Interpretation |
| --- | --- | --- |
| `0x01A8–0x01A9` | Changed word | Unknown; no verified checksum algorithm |
| `0x01AA` | `0 → 1` | Own JSM slot; corroborated by product-ID queries and identity-bearing startup frames |
| `0x01AB` | `4 → 5` | Inferred network module count; matches the four/five identity slots in coherent startup batches |
| `0x01AE` | `2 → 3` | Power Module slot; corroborated by product ID `1` |
| `0x01B6–0x01BD` | Eight changed bytes | Exact match to the network announcement bytes in startup frames `F062` |
| `0x01BF` | `1 → 2` | Slot of the module with product ID `15`; no additional device-type label assigned |
| `0x01C0–0x01C1` | `0xFEEA → 0xFEE6` as little-endian words | Exact match to bytes `4–5` of the JSM's `F061` frame; the high byte did not change |

Before enrollment, the relevant `F060` batch contained slots `0–3`; with BGM it contained slots `0–4`, including BGM at slot 0 and JSM at slot 1. The BGM identity comes from that capture and the private enrollment profile. Its complete eight-byte identity was **not** found verbatim in either EEPROM image; no EEPROM serial-number offset is assigned to it.

The eight bytes at `0x01B6` matched **every** participating module's `1ECsF062` payload within each corresponding startup batch, where `s` is the slot. The second value also matched `announcement_keys` in the private BGM profile. These are shared network announcement bytes, not the BGM serial or a decoded BGM-only configuration. The matching logic can be inspected in [`module_enrollment.cpp`](../qt_attendant/ModuleEnrollment.cpp).

The word at `0x01C0` matched the JSM's `1ECsF061` payload at bytes `4–5` in both batches. Calling it a CRC, version counter or checksum would require evidence for that algorithm. The first word at `0x01A8`, the changed fields at `0x00D5`/`0x00DD–0x00DE`, and other raw fields remain unassigned.

Serial bytes, the MAC-like field, the forty value pairs, IR menu records, string index and text pool were unchanged. This comparison establishes changes within the captured 4-KiB range, not the contents of the BGM's own EEPROM or every effect of enrollment elsewhere in the system.

The optional `resume_reference.verify_jsm_registration` path uses these registration anchors at app restart: JSM product ID 2, its slot, module count, PM/vendor slots and network announcement bytes. It reads only `0x01A8–0x01C3` after strict peer identity, BGM flags and profile-8 checks. Unknown words remain uninterpreted. The two opaque POP readbacks may change; legacy profiles compare them strictly, while the opt-in profile requires independent EEPROM proof instead. See the [BGM restart documentation](../qt_attendant/README.md).

## ROM attempt on the CJSM2

On the same locally identified JSM, selecting ROM cursor object `0x000130` at address zero returned `CF 30 01 00 20 00 00 00`. This is rejection code `0x20` (32). The attempt stopped immediately, before a ROM data upload: **zero ROM bytes** were read.

A subsequent retry after fresh device identification at its current node 1 returned the same rejection and no ROM bytes. The current node address was therefore checked as well; the changed assignment does not explain the rejection.

That response does not distinguish an unsupported object, an access restriction, or another service-path requirement. No reset, unlock, erase, alternate-address sweep or flash command followed it. Successful EEPROM reading does not establish ROM readability or a location for display graphics.

## Graphics and catalog selectors

No PNG, JPEG, GIF, BMP, TIFF or WebP signature was found in the examined EEPROM range. A separate scan of 27 PCAP/PCAPNG captures and one Wireshark text export covered 420,445 CAN frames and found no decodable standard image file, including scans of assembled POP block candidates. A synthetic PNG fragmented across CAN frames was recovered as a positive check of the scanner. POP sequence assembly in that search did not verify transfer CRCs, and heuristic concatenation is not proof of a real transfer.

This does not exclude raw pixels, proprietary compression or resources outside the captured range. No CJSM2 firmware image was available for a bitmap-table analysis. LEDJSM/BTMouse memory maps must not be applied to this CJSM2 dump.

The pinned catalog defines graphic **selection**, separately from pixel storage:

- `Screen Graphic`: one-byte choices `0 = Computer`, `1 = Phone`, `2 = Tablet`. PIDs `2561/2562/2563/3035` map to section offsets `51/52/53/65` in repository `0x00010006`, version 22. With the examined ten-byte header, payload offsets are `61/62/63/75`.
- `FN_ICON_*`: 171 function-icon parameters, one byte with numeric range `0–255`. The symbol suffix identifies the assignable function, not a demonstrated bitmap index. The current catalog has no verified storage-item mapping for these parameters.
- ICS Seat Icon Display Order: editor choices Off (`0`) and positions `1–16`. This configures ordering/visibility, not pixel addresses. For example, PIDs `2020/2021` have section offsets `6/7` in repository `0x01025003`, version 2; examined payload offsets are `14/15`.
- The [seating-selection decoder](../qt_attendant/SeatingSelection.cpp) consumes logical function selectors `0x20–0x2F` in complete `0x0C180400/401` blocks. These selectors are not established bitmap offsets. Other captures contain different source/slot IDs.

The [CJSM2 technical manual SK81302-04](https://amylior.com/wp-content/uploads/bsk-pdf-manager/SK81302-04-R-net_CJSM2-manual-1.pdf), pages 58, 76 and 80, describes configurable screen symbols. It does not establish their binary storage format or flash addresses.

## Local evidence and reproducibility

The following paths are **local ignored artifacts**, not installed or distributed commands. They require the owner's original data and software. Decode/compare operations are offline and open no CAN sockets:

| Local path below `analysis/cjsm2/` | Purpose |
| --- | --- |
| `eeprom-attempt/jsm-eeprom-4k-01/` | First complete image, wire log and verification |
| `eeprom-attempt/jsm-eeprom-4k-02/` | Failed identity query at the old node; no EEPROM image |
| `eeprom-attempt/metadata-01/`, `metadata-02/` | Independent node/product metadata before and after |
| `eeprom-attempt/jsm-eeprom-4k-03/` | Second complete image, current wire log and byte/range comparison |
| `eeprom-attempt/dll-read-evidence.txt` | Original-DLL disassembly excerpts and its hash |
| `eeprom-decoded/` | Annotated bytes, decoded JSON, IR reference comparison and value-table plots |
| `bgm-eeprom/` | Field map, coherent startup-batch evidence and BGM interpretation |
| `rom-attempt/jsm-rom-prefix-01/` | Rejected ROM cursor request and verification |
| `rom-attempt/metadata-retry-01/`, `rom-attempt/jsm-rom-prefix-02/` | Fresh node identification and repeated ROM rejection at node 1 |
| `capture-images/` | Offline capture image-search report |
| `EEPROM-LOCAL.en.txt`, `EEPROM-LOCAL.de.txt` | Full private case record with source identities, exact changed bytes and hashes |

The first 64 bytes matched a separate initial read. Both 4-KiB images were independently reconstructed from recorded upload replies, with cursor order and the outgoing request allowlist checked. The annotated CSV reconstructs every byte of the first image exactly. BGM decoding requires coherent identity/marker/announcement batches rather than unrelated matching frames from different boots.

Example **offline** reproduction, when the private artifacts are present, from the repository root:

```bash
python3 analysis/cjsm2/eeprom-attempt/compare_reads.py \
  analysis/cjsm2/eeprom-attempt/jsm-eeprom-4k-01/eeprom-0000-0fff.bin \
  analysis/cjsm2/eeprom-attempt/jsm-eeprom-4k-03
MPLCONFIGDIR=/tmp/dfreernet-mpl \
  python3 analysis/cjsm2/eeprom-decoded/decode_eeprom.py
python3 analysis/cjsm2/bgm-eeprom/decode_bgm.py
```

Keep raw dumps, pairing addresses, complete device identities, announcement bytes, personal IR/configuration files and captures out of Git. Reading this documentation or running an offline decoder does not authorize a new physical controller operation. This documentation update performs no controller reads or writes.
