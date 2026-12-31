/* ChunkCodec.cpp - 0x410E30 and 0x410F10. */
#include "tools/ChunkCodec.hpp"

#include <stdlib.h>
#include <string.h>

#include "io/Cipher.hpp"
#include "io/PackedDecoder.hpp"
#include "io/PackedEncoder.hpp"
#include "tools/ChunkHeader.hpp"
#include "util/Crc32.hpp"

namespace editor {
namespace tools {

namespace {

/* the encoder takes the data in blocks of this size */
constexpr uint32_t kEncodeBlockBytes = 4000000;

} // namespace

uint32_t CC_CDECL ChunkCodec::Checksum(const void *data, int32_t length) {
    util::Crc32::InitTable();
    return util::Crc32::Checksum16(data, length);
}

int32_t CC_CDECL ChunkCodec::Decode(uint8_t *buffer, int32_t inputSize, int32_t decodedSize) {
    int32_t larger = inputSize > decodedSize ? inputSize : decodedSize;
    uint8_t *input = static_cast<uint8_t *>(malloc(static_cast<size_t>(larger)));
    if (input == nullptr) {
        return 0;
    }
    /* as the original: the larger of the two sizes is copied, also when that is more than the input */
    memcpy(input, buffer, static_cast<size_t>(larger));

    io::PackedDecoder *decoder = S4R_PackedDecoder_New();
    uint8_t *inputEnd = input + inputSize;
    uint8_t *outputEnd = buffer + decodedSize;
    int inputLeft = inputSize;
    int outputLeft = decodedSize;
    int result = S4R_PackedDecoder_Core(decoder, buffer, &outputLeft, input, &inputLeft);
    while (inputLeft != 0 && result != 0) {
        result = S4R_PackedDecoder_Core(decoder, outputEnd - outputLeft, &outputLeft, inputEnd - inputLeft, &inputLeft);
    }
    S4R_PackedDecoder_Delete(decoder);
    free(input);
    return result != 0 ? 1 : 0;
}

uint32_t CC_CDECL ChunkCodec::Encode(uint32_t type, uint32_t secondary, uint32_t byteCount, uint8_t *buffer, uint32_t count) {
    /* 0x430090: the size bound of the packed data */
    uint32_t bound = (byteCount >> 1) + byteCount + 0x20;
    uint8_t *packed = static_cast<uint8_t *>(malloc(bound + sizeof(ChunkHeader)));
    if (packed == nullptr) {
        return 0;
    }
    io::PackedEncoder *encoder = io::PackedEncoder::New();
    uint32_t packedSize = 0;
    for (uint32_t offset = 0; offset < byteCount; offset += kEncodeBlockBytes) {
        uint32_t blockSize = byteCount - offset;
        if (blockSize > kEncodeBlockBytes) {
            blockSize = kEncodeBlockBytes;
        }
        packedSize += encoder->Block(packed + packedSize, buffer + offset, blockSize);
    }
    if (encoder != nullptr) {
        io::PackedEncoder::Delete(encoder);
    }

    ChunkHeader header;
    header.checksum = Checksum(packed, static_cast<int32_t>(packedSize));
    header.type = static_cast<uint16_t>(type);
    header.secondary = static_cast<uint16_t>(secondary);
    header.storedSize = packedSize;
    header.decodedSize = byteCount;
    header.unknown10 = 0;
    header.count = count;
    S4R_ArchiveDecrypt(&header, sizeof(header)); /* 0x411080: the same cipher and key; it also encrypts */
    memcpy(buffer, &header, sizeof(header));
    memcpy(buffer + sizeof(header), packed, packedSize);
    free(packed);
    return packedSize + sizeof(header);
}

} // namespace tools
} // namespace editor
