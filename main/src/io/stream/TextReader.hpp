/* io/stream/TextReader.hpp - the reader of the text chunks of a savegame: the values and characters of a text, one after
 * the other. It reads as the std::istringstream / std::istrstream of MSVCP60 that the original uses, with
 * exceptions(badbit | failbit): a read that fails throws std::ios_base::failure and leaves the value as it is.
 *
 *   - Blanks before a value are skipped. A number is an optional sign and decimal digits.
 *   - A read that reaches the end of the text sets the end state without throwing; the next read fails.
 *   - An unsigned value accepts "-N" and stores its two's complement; a bool is 0 or 1.
 *   - There is no thousands separator: a number ends at the first character that is not a digit.
 *
 * The text is not copied: it has to live as long as the reader. */
#ifndef S4R_IO_STREAM_TEXTREADER_HPP
#define S4R_IO_STREAM_TEXTREADER_HPP

#include "msvc6.h"

namespace io::stream {

class TextReader {
public:
    TextReader(const char *text, size_t length) : text_(text), length_(length) {}
    TextReader(const TextReader &) = delete;
    TextReader &operator=(const TextReader &) = delete;

    /* one character; blanks before it are skipped unless SetSkipBlanks(false) */
    TextReader &ReadCharacter(char &value);
    /* count characters as they are; a shorter rest is copied and then the read fails */
    TextReader &Read(char *destination, int count);

    void ReadValue(bool &value);
    void ReadValue(short &value);
    void ReadValue(uint16_t &value);
    void ReadValue(int &value);
    void ReadValue(unsigned &value);
    void ReadValue(unsigned long &value);

    /* the read position; -1 after a failed read and for an empty text */
    long Position() const;
    /* back to a position that Position() returned; ignored after a failed read and outside the text */
    void Seek(long position);

    /* true after a failed read */
    bool Failed() const { return (state_ & (kFail | kBad)) != 0; }
    /* the text is not what the caller expects: the reader fails and throws */
    void SetFailed() { AddState(kFail); }

    bool SkipsBlanks() const { return skipBlanks_; }
    void SetSkipBlanks(bool skip) { skipBlanks_ = skip; }

    /* std::ios_base::iostate */
    static constexpr int kEnd = 1;
    static constexpr int kFail = 2;
    static constexpr int kBad = 4;
    int State() const { return state_; }

private:
    static constexpr size_t kNumberCapacity = 32;

    void AddState(int bits);
    bool StartRead(bool skipBlanks);
    bool AtEnd() const { return position_ >= length_; }
    void ReadNumberText(char (&number)[kNumberCapacity]);
    long ReadSigned(bool &converted);
    uint32_t ReadUnsigned(uint32_t maximum, bool negates, bool &converted);
    void FinishNumber(bool converted);

    const char *text_;
    size_t length_;
    size_t position_ = 0;
    int state_ = 0;
    bool skipBlanks_ = true;
};

inline TextReader &operator>>(TextReader &reader, bool *value) { reader.ReadValue(*value); return reader; }
inline TextReader &operator>>(TextReader &reader, short *value) { reader.ReadValue(*value); return reader; }
inline TextReader &operator>>(TextReader &reader, uint16_t *value) { reader.ReadValue(*value); return reader; }
inline TextReader &operator>>(TextReader &reader, int *value) { reader.ReadValue(*value); return reader; }
inline TextReader &operator>>(TextReader &reader, unsigned *value) { reader.ReadValue(*value); return reader; }
inline TextReader &operator>>(TextReader &reader, unsigned long *value) { reader.ReadValue(*value); return reader; }

/* any other type is an error: the value's type decides how it is read */
template <class T> TextReader &operator>>(TextReader &reader, T *value) = delete;

}

#endif
