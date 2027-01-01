/**
 * @file CLibraryArchive_BuildLibrary.cpp
 * @brief io::archive::CLibraryArchive: the library builder (see CLibraryArchive.hpp)
 * @details
 *   BuildLibrary (0x59BFA0, thiscall, four stack arguments: libraryPath, comment, flags, readSize; ret 0x10) writes one
 *   library file from the roots in the object's list at +0 (ThreeStringNode: root path, file mask, prefix inside the
 *   library, flags; root flags 1 no subdirectories, 2 skip names that start with '!' or end in ".work", 4 files are
 *   packed, 8 files are encrypted). Each root starts a queue of relative directories (the first item is the root itself).
 *   For each queued item two scans run: pass 0 over the directories (the subdirectories are queued, their names are
 *   "rel\name") and pass 1 over the files (the mask). Before the scans the item's directory is registered in the list
 *   at +4 (TwoStringNode, not at the root) and a source descriptor (the root path and a "Root:" text) is prepended to a
 *   list kept for the build. A file gets the directory index of its item and the descriptor as its source (FileNode in
 *   the list at +8). A file name that is already in the list for the same directory is reported (result 4), and the
 *   file is added anyway.
 *   The file is then written: the comment with its NUL (a file path when bit 0 of flags is set: its text, or the
 *   "Comment File Not Found" text), the file data by WriteFileRecord (0x59CCF0; a failure gives its code, 5 with a
 *   message), the header (six dwords), the directory names, the file names, the record table (SArchiveRecord, 0x18 each)
 *   and the data end offset (4 bytes).
 *   Returns 1 when there is no root, 2 when a message box was cancelled, otherwise the result code (0 when written).
 *
 *   Not called by S4_Main.exe: no call, jump or absolute address in the image reaches 0x59BFA0 (scanned for E8/E9 and
 *   the 32-bit value). The port is therefore checked by reading the listing only; no game route runs it.
 *
 *   Kept from the original (each is the behaviour of the listing):
 *   - The first new directory and the first new file of a build replace the heads of the lists at +4 and +8 (the tails
 *     start as null), so entries left from an earlier build on this object are no longer in the lists and are not freed.
 *   - The data offset of the records starts at the value the pass counter left in its slot: 2 after the last queue item
 *     (the counter is not reset before the write). Only a build without any queue item starts from 0 here (the original
 *     reads an unset slot).
 *   - The write state's total (+0x08) is never set by the builder; it starts at 0 here (the original's stack value
 *     reaches no output).
 *   - An allocation failure is followed by the original's null access (no check), as in the original.
 */
#include "io/archive/CLibraryArchive.hpp"
#include "util/GameHeap.hpp"
#include "Win32Imports.h"
#include "msvc6_crt.h"
#include "util/BoundedText.hpp"

using io::archive::CLibraryArchive;
using io::archive::SArchiveRecord;
using io::archive::SArchiveWriteState;

static_assert(sizeof(CLibraryArchive::ThreeStringNode) == 0x14, "CLibraryArchive::ThreeStringNode size");
static_assert(offsetof(CLibraryArchive::ThreeStringNode, flags) == 0x0C, "ThreeStringNode::flags");
static_assert(offsetof(CLibraryArchive::ThreeStringNode, next) == 0x10, "ThreeStringNode::next");
static_assert(sizeof(CLibraryArchive::TwoStringNode) == 0x10, "CLibraryArchive::TwoStringNode size");
static_assert(offsetof(CLibraryArchive::TwoStringNode, index) == 0x08, "TwoStringNode::index");
static_assert(offsetof(CLibraryArchive::TwoStringNode, next) == 0x0C, "TwoStringNode::next");
static_assert(sizeof(CLibraryArchive::FileNode) == 0x18, "CLibraryArchive::FileNode size");
static_assert(offsetof(CLibraryArchive::FileNode, source) == 0x10, "FileNode::source");
static_assert(offsetof(CLibraryArchive::FileNode, next) == 0x14, "FileNode::next");
static_assert(sizeof(SArchiveRecord) == 0x18, "SArchiveRecord size");

namespace io {
namespace archive {

namespace {

constexpr uint32_t kNoDirectory = 0xFFFFFFFFu;
constexpr uint32_t kRootNoSubdirectories = 1;
constexpr uint32_t kRootSkipSpecialNames = 2;
constexpr uint32_t kRootPacked = 4;
constexpr uint32_t kRootEncrypted = 8;
constexpr uint32_t kBuildCommentIsFile = 1;
constexpr uint32_t kFileAttributeDirectory = 0x10;
constexpr uint32_t kFileAttributeNormal = 0x80;
constexpr uint32_t kGenericRead = 0x80000000u;
constexpr uint32_t kGenericReadWrite = 0xC0000000u;
constexpr uint32_t kCreateAlways = 2;
constexpr uint32_t kOpenExisting = 3;
constexpr uint32_t kMessageOkCancelWarning = 0x31;
constexpr uint32_t kMessageErrorStop = 0x10;
constexpr int32_t kMessageIdCancel = 2;
constexpr uint32_t kCommentReadBytes = 0xFFF;
constexpr size_t kPathBufferBytes = 0x104;
constexpr size_t kMessageBufferBytes = 0x800;
constexpr size_t kCommentBufferBytes = 0x1000;
constexpr uint32_t kHeaderBytes = 0x18;
constexpr uint32_t kTableEntryBytes = 0x18;
constexpr uint32_t kHeaderBlockSize = 0x1000;
constexpr uint32_t kBuildResultNoRoot = 1;
constexpr uint32_t kBuildResultCancelled = 2;
constexpr uint32_t kBuildResultCreateFailed = 3;
constexpr uint32_t kBuildResultDuplicate = 4;
constexpr uint32_t kWriteResultCopyShort = 5;

/* the file of the object's +8 list (see the FileNode comment in the header) */
CLibraryArchive::FileNode *&FileListHead(CLibraryArchive &self)
{
    return reinterpret_cast<CLibraryArchive::FileNode *&>(self.oneStringNodes);
}

/* a copy of the text on the game's heap (the original's new of strlen + 1 and the copy) */
char *CopyText(const char *text)
{
    const size_t bytes = strlen(text) + 1;
    char *copy = util::NewBytes<char>(bytes);
    memcpy(copy, text, bytes);
    return copy;
}

/* a node of 0x10 bytes with both strings null and the index -1 (the original's init) */
CLibraryArchive::TwoStringNode *NewTwoStringNode()
{
    CLibraryArchive::TwoStringNode *node = util::NewBytes<CLibraryArchive::TwoStringNode>(0x10);
    node->strings[0] = nullptr;
    node->strings[1] = nullptr;
    node->index = kNoDirectory;
    node->next = nullptr;
    return node;
}

/* a file node of 0x18 bytes: name and source are set by the caller */
CLibraryArchive::FileNode *NewFileNode()
{
    CLibraryArchive::FileNode *node = util::NewBytes<CLibraryArchive::FileNode>(kTableEntryBytes);
    node->name = nullptr;
    node->directoryIndex = kNoDirectory;
    node->flags = 0;
    node->size = 0;
    node->next = nullptr;
    return node;
}

} /* namespace */

/* 0x59bfa0 */
int CLibraryArchive::BuildLibrary(const char *libraryPath, const char *comment, uint32_t flags, uint32_t readSize)
{
    ThreeStringNode *root = threeStringNodes;
    if (root == nullptr)
        return kBuildResultNoRoot;

    /* the build's state: the original's frame slots, by meaning */
    bool aborted = false;                        /* [esp+0x13]: a cancelled message box */
    uint32_t resultCode = 0;                     /* [esp+0x28] */
    TwoStringNode *sourceDescriptors = nullptr;  /* [esp+0x38]: the descriptors of the build, freed at the end */
    uint32_t directoryCount = 0;                 /* [esp+0x44]: the directories added by this build */
    TwoStringNode *lastNewDirectory = nullptr;   /* [esp+0x48]: the tail of the directories added by this build */
    FileNode *lastNewFile = nullptr;             /* [esp+0x2c]: the tail of the files added by this build */
    uint32_t lastPassCounter = 0;                /* [esp+0x20] as it is left after the passes */

    char pathText[kPathBufferBytes];             /* [esp+0x88]: the root path, the descriptor text, a directory path */
    char pattern[kPathBufferBytes];              /* [esp+0x3d0] */
    char prefix[kPathBufferBytes];               /* [esp+0x2cc] */
    char sourcePath[kPathBufferBytes];           /* [esp+0x4d4] */
    char message[kMessageBufferBytes];           /* [esp+0x5d8] */
    char commentBuffer[kCommentBufferBytes];     /* [esp+0xdd8] */

    for (; root != nullptr && !aborted; root = root->next) {
        TwoStringNode *item = NewTwoStringNode();   /* the queue, the root is its first item */
        if (item == nullptr)
            continue;
        const uint32_t rootFlags = root->flags;     /* [esp+0x3c] */

        while (item != nullptr) {
            /* the prefix inside the library: one leading backslash and one trailing one are dropped */
            prefix[0] = '\0';
            if (root->strings[2] != nullptr) {
                const char *source = root->strings[2];
                if (*source == '\\')
                    ++source;
                util::CopyText(prefix, source);
                const size_t prefixLength = strlen(prefix);
                if (prefixLength >= 2 && prefix[prefixLength - 1] == '\\')
                    prefix[prefixLength - 1] = '\0';
            }

            lastPassCounter = 0;
            for (uint32_t pass = 0; pass < 2; ++pass) {
                if (aborted)
                    continue;

                uint32_t foundDirectoryIndex = kNoDirectory;  /* [esp+0x34] */
                bool atRoot = false;                          /* [esp+0x30] */

                /* pass 0 scans the directories ("root\rel\*"), pass 1 the files ("root\rel\mask") */
                if (pass == 1) {
                    if (item->strings[0] != nullptr) {
                        util::FormatText(pattern, "%s\\%s\\%s", root->strings[0], item->strings[0], root->strings[1]);
                    } else {
                        util::FormatText(pattern, "%s\\%s", root->strings[0], root->strings[1]);
                        atRoot = true;
                    }
                } else {
                    if (item->strings[0] != nullptr) {
                        util::FormatText(pattern, "%s\\%s\\*", root->strings[0], item->strings[0]);
                    } else {
                        util::FormatText(pattern, "%s\\*", root->strings[0]);
                        atRoot = true;
                    }
                }
                if (prefix[0] != '\0')
                    atRoot = false;

                WIN32_FIND_DATAA findData;
                void *find = winapi::kernel32::FindFirstFileA(pattern, &findData);
                if (find == reinterpret_cast<void *>(-1))
                    continue;

                /* the directory path of this scan (root\rel, or the root) and the descriptor of the root */
                if (item->strings[0] != nullptr)
                    util::FormatText(pathText, "%s\\%s", root->strings[0], item->strings[0]);
                else
                    util::FormatText(pathText, "%s", root->strings[0]);

                TwoStringNode *sourceDescriptor = NewTwoStringNode();   /* [esp+0x14] */
                sourceDescriptor->strings[0] = CopyText(pathText);
                if (item->strings[0] != nullptr)
                    util::FormatText(pathText, "Root: \"%s\"\n  Directory: \"\\%s\\%s\"", root->strings[0], prefix, item->strings[0]);
                else
                    util::FormatText(pathText, "Root: \"%s\"\n  Directory: \"\\%s\\\"", root->strings[0], prefix);
                sourceDescriptor->strings[1] = CopyText(pathText);
                sourceDescriptor->next = sourceDescriptors;
                sourceDescriptors = sourceDescriptor;

                /* the directory of this scan is registered in the directory list (not at the root) */
                if (!atRoot) {
                    if (item->strings[0] != nullptr) {
                        if (prefix[0] != '\0')
                            util::FormatText(pathText, "%s\\%s", prefix, item->strings[0]);
                        else
                            util::FormatText(pathText, "%s", item->strings[0]);
                    } else {
                        util::FormatText(pathText, "%s", prefix);
                    }

                    bool directoryKnown = false;
                    for (TwoStringNode *directory = twoStringNodes; directory != nullptr; directory = directory->next) {
                        if (crt_stricmp(pathText, directory->strings[0]) == 0) {
                            foundDirectoryIndex = directory->index;
                            directoryKnown = foundDirectoryIndex != kNoDirectory;
                            break;
                        }
                    }

                    if (!directoryKnown) {
                        TwoStringNode *newDirectory = NewTwoStringNode();
                        newDirectory->strings[0] = CopyText(pathText);
                        newDirectory->index = directoryCount;
                        if (lastNewDirectory == nullptr)
                            twoStringNodes = newDirectory;
                        else
                            lastNewDirectory->next = newDirectory;
                        lastNewDirectory = newDirectory;
                        foundDirectoryIndex = directoryCount;
                        directoryCount += 1;
                    }
                }

                /* the entries of the scan */
                for (;;) {
                    const bool isDirectory = (findData.dwFileAttributes & kFileAttributeDirectory) != 0;
                    const char *name = findData.cFileName;

                    if (isDirectory && pass == 0) {
                        bool skip = (rootFlags & kRootNoSubdirectories) != 0;
                        if ((rootFlags & kRootSkipSpecialNames) != 0 && name[0] == '!')
                            skip = true;
                        const size_t nameLength = strlen(name);
                        if (nameLength >= 6 && crt_strcmpi(name + nameLength - 5, ".work") == 0)
                            skip = true;
                        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
                            skip = true;

                        if (!skip) {
                            /* queued at the tail of the queue: "rel\name" */
                            TwoStringNode *tail = item;
                            while (tail->next != nullptr)
                                tail = tail->next;
                            if (item->strings[0] != nullptr)
                                util::FormatText(pathText, "%s\\%s", item->strings[0], name);
                            else
                                util::FormatText(pathText, "%s", name);
                            TwoStringNode *queued = NewTwoStringNode();
                            tail->next = queued;
                            queued->strings[0] = CopyText(pathText);
                        }
                    } else if (!isDirectory && pass == 1) {
                        const bool skip = (rootFlags & kRootSkipSpecialNames) != 0 && name[0] == '!';
                        if (!skip) {
                            /* a file of the same name in the same directory is reported; the file is added anyway */
                            for (FileNode *existing = FileListHead(*this); existing != nullptr; existing = existing->next) {
                                if (crt_stricmp(existing->name, name) == 0 && existing->directoryIndex == foundDirectoryIndex) {
                                    resultCode = kBuildResultDuplicate;
                                    util::FormatText(message,
                                            "The same file names were found:\n\n%s\n  File: \"%s\"\n\n%s\n  File: \"%s\"\n",
                                            existing->source->strings[1], existing->name, sourceDescriptor->strings[1], name);
                                    if (winapi::user32::MessageBoxA(nullptr, message, "Error Creating File Library",
                                                                    kMessageOkCancelWarning) == kMessageIdCancel)
                                        aborted = true;
                                    break;
                                }
                            }

                            FileNode *added = NewFileNode();
                            added->name = CopyText(name);
                            added->directoryIndex = foundDirectoryIndex;
                            added->flags = 0;
                            if ((rootFlags & kRootPacked) != 0)
                                added->flags = 1;
                            if ((rootFlags & kRootEncrypted) != 0)
                                added->flags |= 2;
                            added->size = findData.nFileSizeLow;
                            added->source = sourceDescriptor;

                            FileNode *&fileHead = FileListHead(*this);
                            if (lastNewFile == nullptr)
                                fileHead = added;
                            else
                                lastNewFile->next = added;
                            lastNewFile = added;
                        }
                    }

                    if (!winapi::kernel32::FindNextFileA(find, &findData))
                        break;
                    if (aborted)
                        break;
                }
                winapi::kernel32::FindClose(find);
            }
            lastPassCounter = 2;

            /* the queue item is done: its strings and the item are freed, the next item follows */
            TwoStringNode *next = item->next;
            if (item->strings[0] != nullptr)
                game_delete(item->strings[0]);
            if (item->strings[1] != nullptr)
                game_delete(item->strings[1]);
            game_delete(item);
            item = next;
        }
    }

    if (resultCode == 0 && !aborted) {
        /* the library file: created (or replaced) with read and write access */
        void *handle = winapi::kernel32::CreateFileA(libraryPath, kGenericReadWrite, 0, nullptr, kCreateAlways,
                                                     kFileAttributeNormal, nullptr);
        if (handle == reinterpret_cast<void *>(-1)) {
            util::FormatText(message, "Error Creating File Library file: \"%s\"", libraryPath);
            winapi::user32::MessageBoxA(nullptr, message, "Error Creating File Library", kMessageErrorStop);
            resultCode = kBuildResultCreateFailed;
        } else {
            /* the comment, with its NUL: the text of the file, or the given text */
            commentBuffer[0] = '\0';
            const char *commentText = comment != nullptr ? comment : commentBuffer;
            if ((flags & kBuildCommentIsFile) != 0) {
                commentText = commentBuffer;
                void *commentFile = winapi::kernel32::CreateFileA(comment, kGenericRead, 0, nullptr, kOpenExisting,
                                                                  kFileAttributeNormal, nullptr);
                if (commentFile != reinterpret_cast<void *>(-1)) {
                    uint32_t bytesRead = 0;
                    winapi::kernel32::ReadFile(commentFile, commentBuffer, kCommentReadBytes, &bytesRead, nullptr);
                    commentBuffer[bytesRead] = '\0';
                    winapi::kernel32::CloseHandle(commentFile);
                } else {
                    util::CopyText(commentBuffer, "\n\nComment File Not Found !!!!\n\n");
                }
            }

            uint32_t written = 0;
            winapi::kernel32::WriteFile(handle, commentText, static_cast<uint32_t>(strlen(commentText) + 1), &written, nullptr);

            /* the sizes of the tables: directories (count and name bytes), files (count, name bytes and the size sum) */
            uint32_t totalDirectories = 0;
            uint32_t directoryNameBytes = 0;
            for (TwoStringNode *directory = twoStringNodes; directory != nullptr; directory = directory->next) {
                totalDirectories += 1;
                directoryNameBytes += static_cast<uint32_t>(strlen(directory->strings[0]) + 1);
            }
            uint32_t totalFiles = 0;
            uint32_t fileNameBytes = 0;
            uint32_t fileSizeSum = 0;
            for (FileNode *file = FileListHead(*this); file != nullptr; file = file->next) {
                totalFiles += 1;
                fileNameBytes += static_cast<uint32_t>(strlen(file->name) + 1);
                fileSizeSum += file->size;
            }

            /* the header: the end of the tables, the block size, then the directory and file counts and name bytes */
            const uint32_t tablesEnd = directoryNameBytes + fileNameBytes + kHeaderBytes + kTableEntryBytes * totalFiles;
            const uint32_t header[6] = { tablesEnd, kHeaderBlockSize, directoryNameBytes, totalDirectories, fileNameBytes, totalFiles };

            /* the record table, every record first set to the values of the original's init */
            SArchiveRecord *records = util::NewBytes<SArchiveRecord>(static_cast<size_t>(kTableEntryBytes * totalFiles));
            if (records != nullptr) {
                for (uint32_t index = 0; index < totalFiles; ++index) {
                    SArchiveRecord &record = records[index];
                    record.offset = 0;
                    record.stored = 0;
                    record.unpacked = 0;
                    record.dirIndex = 0xFFFF;
                    record.flags = 0;
                    record.pad1 = 0;
                }
            }

            /* the file data: one WriteFileRecord per file, from the data offset the pass counter left */
            uint32_t dataOffset = lastPassCounter;
            SArchiveWriteState state{};
            state.count = 0;
            state.sizeSum = fileSizeSum;

            SArchiveRecord *record = records;
            for (FileNode *file = FileListHead(*this); file != nullptr; file = file->next) {
                record->offset = dataOffset;
                record->dirIndex = static_cast<uint16_t>(file->directoryIndex);
                record->flags = static_cast<uint16_t>(file->flags);
                record->pad1 = static_cast<uint16_t>(file->flags >> 16);

                util::FormatText(sourcePath, "%s\\%s", file->source->strings[0], file->name);
                state.fileSize = file->size;
                state.flags = file->flags;
                const int writeResult = WriteFileRecord(sourcePath, handle, readSize, &state);
                if (writeResult != 0) {
                    if (writeResult == static_cast<int>(kWriteResultCopyShort)) {
                        util::CopyText(message, "Error copying file data into a file library.\nThere is not enough space on the disk !!!!");
                        winapi::user32::MessageBoxA(nullptr, message, "Error Creating File Library", kMessageErrorStop);
                    }
                    resultCode = static_cast<uint32_t>(writeResult);
                    break;
                }

                record->unpacked = file->size;
                record->stored = state.lastWritten;
                record->extra = state.checksum;
                dataOffset += state.lastWritten;
                ++record;
            }

            /* the header, the directory names, the file names, the record table and the data end offset */
            winapi::kernel32::WriteFile(handle, header, kHeaderBytes, &written, nullptr);
            for (TwoStringNode *directory = twoStringNodes; directory != nullptr; directory = directory->next)
                winapi::kernel32::WriteFile(handle, directory->strings[0], static_cast<uint32_t>(strlen(directory->strings[0]) + 1), &written, nullptr);
            for (FileNode *file = FileListHead(*this); file != nullptr; file = file->next)
                winapi::kernel32::WriteFile(handle, file->name, static_cast<uint32_t>(strlen(file->name) + 1), &written, nullptr);
            winapi::kernel32::WriteFile(handle, records, kTableEntryBytes * totalFiles, &written, nullptr);
            game_delete(records);
            winapi::kernel32::WriteFile(handle, &dataOffset, 4, &written, nullptr);
            winapi::kernel32::CloseHandle(handle);
        }
    }

    /* the descriptors of the build are freed in every case */
    while (sourceDescriptors != nullptr) {
        TwoStringNode *next = sourceDescriptors->next;
        if (sourceDescriptors->strings[0] != nullptr)
            game_delete(sourceDescriptors->strings[0]);
        if (sourceDescriptors->strings[1] != nullptr)
            game_delete(sourceDescriptors->strings[1]);
        game_delete(sourceDescriptors);
        sourceDescriptors = next;
    }

    return aborted ? static_cast<int>(kBuildResultCancelled) : static_cast<int>(resultCode);
}

/* the hook entry point (in io::archive, as declared in the header) */
int CC_THISCALL S4R_CLibraryArchive_BuildLibrary(CLibraryArchive *self, const char *libraryPath, const char *comment, uint32_t flags, uint32_t readSize)
{
    const int result = self->BuildLibrary(libraryPath, comment, flags, readSize);
    S4R_NO_TAIL_JUMP();
    return result;
}

}
}
