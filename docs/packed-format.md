# Packed format

The packed records of game.lib and gfx.lib (flag bit 0 of the library record) and the save-file chunks use one custom compressor. It is not DEFLATE (raw and zlib both fail on the records), and the archive key does not apply to the records (the decrypted bytes look random). Both sides are rebuilt.

## Encoder (`common/io/PackedEncoder.cpp`)
A 64 KB window, a hash of five bytes with one candidate per hash, lazy matching, and blocks of 0x1000 symbols each with a header (the code lengths as unary deltas). Its state 0x5891C0 / 0x59F300 / 0x59F390 / 0x589210, the block writer 0x59F410 (through the wrapper 0x5891F0), the literal and match emitters 0x5A0620 / 0x5A06F0, the bit writer 0x5A0A00, the header 0x5A04F0, the code assignment 0x5A01F0 and the final flush 0x5A0A70.

Checked against the original's compressor on 177 inputs (sizes 0 to 4000001 bytes, five kinds of data): all packed bytes equal (`build.cmd test`, `S4REBUILD_ENCTEST=1`, `S4REBUILD_SKIP=chunk pack`).

## Decoder (`common/io/PackedDecoder.cpp`)
The object 0x589230 / 0x5A0C10 (window, counts, the 16 groups of bit count and first index, the sorted symbols, the bit buffer), the core 0x5A0CE0 (through the wrapper 0x589250, with its out-parameters: the remainders of the room and the input), the driver 0x59DD00 (the archive key first when the record is encrypted) and the object's destructor 0x589270. The record's checksum 0x59EA20 is the same CRC-16 as the chunk records (`S4R_RecordChecksum`).

Checked against the original's decoder on 292 cases (`build.cmd test`, `S4REBUILD_DECTEST=1`, `S4REBUILD_SKIP=packed decode driver,packed decode core,packed decoder new,packed decoder delete`): round trips with and without the archive key, damaged and truncated records (the same result and the same bytes), and the wrapper's loop over the blocks of a 4000001-byte record. The save written by the original game loads in the rebuilt game through the rebuilt decoder (Romans 1).

## Still original
- The per-file read of the archive 0x59DB70 (`common/io/archive`, it calls the driver).
- The shared tables (0x667260, 0x667B60, 0x667BE0, 0x6675C8, 0x667E48 and 0x6676A8, 0x667760) are read from the binary.

## Writer side (rebuilt)
- The record writer 0x404AF0 (`S4R_CMapFile_WriteChunk`), its packing loop 0x404BE0 (`S4R_PackedCompress`, which calls the rebuilt encoder), the worst-case size 0x5891E0, the record's encryption 0x404C90 and checksum 0x404DA0.
- The chunk header is 0x405020 (32 bytes: "!!!!" and the name padded to 20 characters, chunk 0xFA; it goes through the same record writer, packed when the file's flag is set).

Test plan (done): the encoder and decoder oracles above, then the save and load tests in the game (Romans 1 and Vikings 1 with saves of both sides).
