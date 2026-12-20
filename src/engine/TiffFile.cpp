#include "engine/TiffFile.h"

#include "engine/ColorManagement.h"
#include "engine/ColorMath.h"
#include "engine/Image.h"

#include <QByteArray>
#include <QFile>
#include <QSaveFile>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace TiffFile {

// A TIFF file is a small header, then the pixel data and other blocks, then a
// directory (the IFD) of 12-byte entries: tag, type, count, and either the value itself
// (if it fits in 4 bytes) or the offset of the block that holds it.

enum Tag : uint16_t {
    kImageWidth = 256, kImageLength = 257, kBitsPerSample = 258, kCompression = 259,
    kPhotometric = 262, kStripOffsets = 273, kSamplesPerPixel = 277, kRowsPerStrip = 278,
    kStripByteCounts = 279, kXResolution = 282, kYResolution = 283, kPlanarConfig = 284,
    kResolutionUnit = 296, kSoftware = 305, kExtraSamples = 338, kSampleFormat = 339,
    kIccProfile = 34675,
};
enum Type : uint16_t { kByte = 1, kAscii = 2, kShort = 3, kLong = 4, kRational = 5, kUndefined = 7 };

static bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

// ---- Writing (always little-endian, "II") ------------------------------------------

// Appends little-endian integers to a byte buffer.
static void put16(QByteArray &b, uint16_t v) { b.append(char(v & 0xff)).append(char(v >> 8)); }
static void put32(QByteArray &b, uint32_t v)
{
    put16(b, uint16_t(v & 0xffff));
    put16(b, uint16_t(v >> 16));
}

// C++ idiom: a struct with no methods is exactly a C struct.
struct Entry {
    uint16_t tag;
    uint16_t type;
    uint32_t count;
    uint32_t value;   // the value itself, left-aligned, or an offset
};

bool write16(const Image &image, const QString &path, QString *error)
{
    if (image.isNull())
        return fail(error, QStringLiteral("There is no image to export."));

    const uint32_t width = uint32_t(image.width());
    const uint32_t height = uint32_t(image.height());
    const uint32_t rowBytes = width * 3 * 2;
    // Strips of about 1 MB: small enough for every reader, few enough to list cheaply.
    const uint32_t rowsPerStrip = std::max(1u, (1u << 20) / rowBytes);
    const uint32_t strips = (height + rowsPerStrip - 1) / rowsPerStrip;
    const uint64_t pixelBytes = uint64_t(rowBytes) * height;
    if (pixelBytes > 0xF0000000u)
        return fail(error, QStringLiteral("The image is too large for a TIFF file."));

    // The blocks after the pixels, each starting on an even offset as TIFF requires.
    QByteArray extra;
    const uint32_t extraStart = 8 + uint32_t(pixelBytes);
    // Lambdas, like blocks; [&extra] captures `extra` by reference, so they can change it.
    auto align = [&extra] { if (extra.size() % 2) extra.append('\0'); };
    auto offset = [&] { return extraStart + uint32_t(extra.size()); };

    const QByteArray icc = ColorManagement::proPhotoProfile();
    const uint32_t iccOffset = offset();
    extra.append(icc);
    align();
    const uint32_t bitsOffset = offset();
    put16(extra, 16), put16(extra, 16), put16(extra, 16);
    const uint32_t resolutionOffset = offset();
    put32(extra, 300), put32(extra, 1);   // 300 pixels per inch, a rational 300/1
    // Longer than 4 bytes, so it goes in this block rather than in its directory entry.
    const QByteArray software = QByteArrayLiteral("PX photo editor\0");
    const uint32_t softwareOffset = offset();
    extra.append(software);
    align();
    const uint32_t stripOffsetsOffset = offset();
    for (uint32_t s = 0; s < strips; ++s)
        put32(extra, 8 + s * rowsPerStrip * rowBytes);
    const uint32_t stripCountsOffset = offset();
    for (uint32_t s = 0; s < strips; ++s)
        put32(extra, std::min(rowsPerStrip, height - s * rowsPerStrip) * rowBytes);
    align();
    const uint32_t ifdOffset = offset();

    // The directory, its entries in increasing tag order as TIFF requires. A single
    // strip's offset and count fit in the entry itself.
    const std::vector<Entry> entries = {
        {kImageWidth, kLong, 1, width},
        {kImageLength, kLong, 1, height},
        {kBitsPerSample, kShort, 3, bitsOffset},
        {kCompression, kShort, 1, 1},             // none
        {kPhotometric, kShort, 1, 2},             // RGB
        {kStripOffsets, kLong, strips, strips == 1 ? 8 : stripOffsetsOffset},
        {kSamplesPerPixel, kShort, 1, 3},
        {kRowsPerStrip, kLong, 1, rowsPerStrip},
        {kStripByteCounts, kLong, strips, strips == 1 ? uint32_t(pixelBytes) : stripCountsOffset},
        {kXResolution, kRational, 1, resolutionOffset},
        {kYResolution, kRational, 1, resolutionOffset},
        {kPlanarConfig, kShort, 1, 1},            // r g b interleaved
        {kResolutionUnit, kShort, 1, 2},          // inches
        {kSoftware, kAscii, uint32_t(software.size()), softwareOffset},
        {kIccProfile, kUndefined, uint32_t(icc.size()), iccOffset},
    };
    QByteArray ifd;
    put16(ifd, uint16_t(entries.size()));
    for (const Entry &e : entries) {   // a for-each loop over the vector
        put16(ifd, e.tag);
        put16(ifd, e.type);
        put32(ifd, e.count);
        if (e.type == kShort && e.count == 1)
            put16(ifd, uint16_t(e.value)), put16(ifd, 0);   // a short sits in the first 2 bytes
        else
            put32(ifd, e.value);
    }
    put32(ifd, 0);   // no further directory

    // QSaveFile writes to a temporary file and renames it over `path` only when all
    // went well, so a failed export never leaves half a file.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return fail(error, file.errorString());
    QByteArray header;
    header.append("II", 2);
    put16(header, 42);
    put32(header, ifdOffset);
    file.write(header);

    std::vector<unsigned char> row(rowBytes);
    for (uint32_t y = 0; y < height; ++y) {
        const float *in = image.row(int(y));
        for (uint32_t i = 0; i < width * 3; ++i) {
            const float v = ColorMath::prophotoEncode(std::clamp(in[i], 0.0f, 1.0f));
            const uint16_t s = uint16_t(std::lround(v * 65535.0f));
            row[2 * i] = uint8_t(s & 0xff);
            row[2 * i + 1] = uint8_t(s >> 8);
        }
        file.write(reinterpret_cast<const char *>(row.data()), rowBytes);
    }
    file.write(extra);
    file.write(ifd);
    if (!file.commit())
        return fail(error, file.errorString());
    return true;
}

// ---- Reading ---------------------------------------------------------------------------

// A view of the file's bytes that reads integers in the file's byte order and never
// reads past the end: a read out of bounds gives 0 and marks the reader bad.
class Reader
{
public:
    explicit Reader(const QByteArray &bytes) : m_bytes(bytes) {}

    bool bigEndian = false;
    bool bad = false;

    uint32_t u8(uint64_t at) { return check(at, 1) ? uint8_t(m_bytes[qsizetype(at)]) : 0; }
    uint32_t u16(uint64_t at)
    {
        if (!check(at, 2))
            return 0;
        const uint32_t a = u8(at), b = u8(at + 1);
        return bigEndian ? (a << 8 | b) : (b << 8 | a);
    }
    uint32_t u32(uint64_t at)
    {
        if (!check(at, 4))
            return 0;
        const uint32_t a = u16(at), b = u16(at + 2);
        return bigEndian ? (a << 16 | b) : (b << 16 | a);
    }
    bool check(uint64_t at, uint64_t length)
    {
        if (at + length > uint64_t(m_bytes.size()))
            bad = true;
        return !bad;
    }
    const char *at(uint64_t offset) const { return m_bytes.constData() + offset; }

private:
    const QByteArray &m_bytes;
};

struct Field {
    uint16_t type = 0;
    uint32_t count = 0;
    uint64_t valueAt = 0;   // where the value starts in the file
};

// The values of a SHORT or LONG field, as a list of integers.
static std::vector<uint32_t> values(Reader &r, const Field &f)
{
    std::vector<uint32_t> out;
    const uint64_t size = f.type == kShort ? 2 : 4;
    if (f.count > 1u << 24 || !r.check(f.valueAt, size * f.count))
        return out;
    for (uint32_t i = 0; i < f.count; ++i)
        out.push_back(f.type == kShort ? r.u16(f.valueAt + i * 2) : r.u32(f.valueAt + i * 4));
    return out;
}

bool read(const QString &path, Image &out, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return fail(error, file.errorString());
    const QByteArray bytes = file.readAll();
    Reader r(bytes);

    if (bytes.startsWith("MM"))
        r.bigEndian = true;
    else if (!bytes.startsWith("II"))
        return fail(error, QStringLiteral("This is not a TIFF file."));
    if (r.u16(2) != 42)
        return fail(error, QStringLiteral("This is not a TIFF file (or it is a BigTIFF)."));

    // Read the first directory into a list of (tag, field) pairs. std::pair is a
    // two-member struct, its members called first and second.
    const uint32_t ifd = r.u32(4);
    const uint32_t count = r.u16(ifd);
    std::vector<std::pair<uint16_t, Field>> fields;
    for (uint32_t i = 0; i < count && !r.bad; ++i) {
        const uint64_t e = uint64_t(ifd) + 2 + 12 * i;
        Field f;
        f.type = uint16_t(r.u16(e + 2));
        f.count = r.u32(e + 4);
        const uint64_t unit = f.type == kShort ? 2 : f.type == kLong ? 4 : f.type == kRational ? 8 : 1;
        f.valueAt = unit * f.count <= 4 ? e + 8 : r.u32(e + 8);
        fields.push_back({uint16_t(r.u16(e)), f});
    }
    if (r.bad)
        return fail(error, QStringLiteral("The TIFF file is damaged."));

    auto find = [&fields](uint16_t tag) -> const Field * {
        for (const auto &[t, f] : fields)   // "structured binding": unpack the pair
            if (t == tag)
                return &f;
        return nullptr;
    };
    auto number = [&](uint16_t tag, uint32_t fallback) {
        const Field *f = find(tag);
        if (!f)
            return fallback;
        const std::vector<uint32_t> v = values(r, *f);
        return v.empty() ? fallback : v[0];
    };

    const uint32_t width = number(kImageWidth, 0);
    const uint32_t height = number(kImageLength, 0);
    const uint32_t bits = number(kBitsPerSample, 1);
    const uint32_t samples = number(kSamplesPerPixel, 1);
    const uint32_t rowsPerStrip = std::min(number(kRowsPerStrip, height), height);
    if (width == 0 || height == 0 || width > 100000 || height > 100000)
        return fail(error, QStringLiteral("The TIFF file has no usable image size."));
    if (number(kCompression, 1) != 1)
        return fail(error, QStringLiteral("PX reads only uncompressed TIFF files so far. "
                                          "Save it with Image Compression: None."));
    if (number(kPhotometric, 0) != 2 || samples < 3 || samples > 4 || (bits != 8 && bits != 16)
        || number(kPlanarConfig, 1) != 1 || number(kSampleFormat, 1) != 1)
        return fail(error, QStringLiteral("PX reads only 8- and 16-bit RGB TIFF files so far."));
    const Field *offsetsField = find(kStripOffsets);
    const Field *countsField = find(kStripByteCounts);
    if (!offsetsField || !countsField || rowsPerStrip == 0)
        return fail(error, QStringLiteral("The TIFF file is not in strips."));
    const std::vector<uint32_t> offsets = values(r, *offsetsField);
    const std::vector<uint32_t> counts = values(r, *countsField);

    // Gather the strips into rows of r g b, native byte order, dropping any alpha.
    const uint32_t bytesPerSample = bits / 8;
    const uint64_t inRow = uint64_t(width) * samples * bytesPerSample;
    const uint64_t outRow = uint64_t(width) * 3 * bytesPerSample;
    std::vector<unsigned char> pixels(outRow * height);
    for (uint32_t y = 0; y < height; ++y) {
        const uint32_t s = y / rowsPerStrip;
        if (s >= offsets.size() || s >= counts.size())
            return fail(error, QStringLiteral("The TIFF file is damaged."));
        const uint64_t start = uint64_t(offsets[s]) + (y % rowsPerStrip) * inRow;
        if (!r.check(start, inRow))
            return fail(error, QStringLiteral("The TIFF file is damaged."));
        const unsigned char *in = reinterpret_cast<const unsigned char *>(r.at(start));
        unsigned char *dst = pixels.data() + y * outRow;
        for (uint32_t x = 0; x < width; ++x) {
            for (uint32_t c = 0; c < 3; ++c) {
                const unsigned char *sample = in + (uint64_t(x) * samples + c) * bytesPerSample;
                unsigned char *d = dst + (uint64_t(x) * 3 + c) * bytesPerSample;
                if (bytesPerSample == 1) {
                    d[0] = sample[0];
                } else {
                    const uint16_t v = r.bigEndian ? uint16_t(sample[0] << 8 | sample[1])
                                                   : uint16_t(sample[1] << 8 | sample[0]);
                    std::memcpy(d, &v, 2);   // native order, whatever the machine
                }
            }
        }
    }

    QByteArray icc;
    if (const Field *f = find(kIccProfile); f && r.check(f->valueAt, f->count))
        icc = QByteArray(r.at(f->valueAt), qsizetype(f->count));

    return ColorManagement::toWorking(pixels.data(), int(width), int(height), qsizetype(outRow),
                                      int(bits), icc, out, error);
}

} // namespace TiffFile
