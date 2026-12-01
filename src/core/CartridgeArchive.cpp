#include "CartridgeArchive.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>
#include <utility>
#include <zlib.h>

namespace cipherlynx {
namespace fs = std::filesystem;
namespace {
constexpr std::size_t kMaxZipSize = 64u * 1024u * 1024u;
constexpr std::size_t kZipEndSize = 22;

bool inRange(std::size_t pos, std::size_t size, std::size_t total) {
    return pos <= total && size <= total - pos;
}
uint16_t le16(const std::vector<uint8_t>& v, std::size_t i) {
    return static_cast<uint16_t>(v[i] | (static_cast<uint16_t>(v[i+1])<<8));
}
uint32_t le32(const std::vector<uint8_t>& v, std::size_t i) {
    return static_cast<uint32_t>(v[i]) | (static_cast<uint32_t>(v[i+1])<<8) |
           (static_cast<uint32_t>(v[i+2])<<16) | (static_cast<uint32_t>(v[i+3])<<24);
}
std::string lower(std::string value) {
    for (char& c : value) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return value;
}
bool supportedRomName(const std::string& name) {
    // ZIP-internal paths are never written to disk; only a recognized ROM is read.
    if (name.empty() || name.back()=='/' || name.back()=='\\') return false;
    const std::size_t slash=name.find_last_of("/\\");
    const std::string basename=name.substr(slash==std::string::npos ? 0 : slash+1);
    if (basename.compare(0,2,"._")==0) return false; // macOS resource forks
    const auto dot=basename.rfind('.');
    if (dot==std::string::npos) return false;
    const auto ext=lower(basename.substr(dot));
    return ext==".lnx" || ext==".lyx" || ext==".rom" || ext==".bin" || ext==".o" || ext==".bll";
}
struct Entry {
    std::string name;
    uint16_t flags=0, method=0;
    uint32_t crc=0, compressed=0, uncompressed=0, localOffset=0;
};
Result parseZip(const std::vector<uint8_t>& archive,
                std::vector<uint8_t>& output,
                std::string& selectedEntry) {
    if (archive.size()<kZipEndSize) return Result::failure("ZIP archive is truncated.");
    // EOCD lies in the last 65535-byte comment + 22-byte record.
    const auto begin=archive.size()>65535u+kZipEndSize
        ? archive.size()-(65535u+kZipEndSize) : 0;
    std::size_t eocd=archive.size();
    for (std::size_t p=archive.size()-kZipEndSize;;--p) {
        if (le32(archive,p)==0x06054b50u &&
            inRange(p,kZipEndSize+le16(archive,p+20),archive.size()) &&
            p+kZipEndSize+le16(archive,p+20)==archive.size()) {
            eocd=p;break;
        }
        if (p==begin) break;
    }
    if (eocd==archive.size()) return Result::failure("ZIP central directory was not found.");
    const auto disk=le16(archive,eocd+4), dirDisk=le16(archive,eocd+6);
    const auto diskEntries=le16(archive,eocd+8), entryCount=le16(archive,eocd+10);
    const auto dirSize=le32(archive,eocd+12), dirOffset=le32(archive,eocd+16);
    if (disk || dirDisk || diskEntries!=entryCount)
        return Result::failure("Multi-disk ZIP archives are not supported.");
    if (entryCount==0xffff || dirSize==0xffffffffu || dirOffset==0xffffffffu)
        return Result::failure("ZIP64 archives are not supported for Lynx cartridges.");
    if (!inRange(dirOffset,dirSize,eocd))
        return Result::failure("ZIP central directory is damaged.");
    std::size_t pos=dirOffset;
    Entry chosen{};
    unsigned matches=0;
    for (unsigned i=0;i<entryCount;++i) {
        if (!inRange(pos,46,archive.size()) || le32(archive,pos)!=0x02014b50u)
            return Result::failure("ZIP directory entry is damaged.");
        const auto nameLength=le16(archive,pos+28);
        const auto extraLength=le16(archive,pos+30);
        const auto commentLength=le16(archive,pos+32);
        const std::size_t recordSize=46u+nameLength+extraLength+commentLength;
        if (!inRange(pos,recordSize,archive.size()) || recordSize>dirOffset+dirSize-pos)
            return Result::failure("ZIP directory entry extends outside directory.");
        const std::string name(reinterpret_cast<const char*>(archive.data()+pos+46),nameLength);
        if (supportedRomName(name)) {
            ++matches;
            if (matches>1)
                return Result::failure("ZIP contains multiple Lynx ROM files; select an archive containing one game.");
            chosen={name,le16(archive,pos+8),le16(archive,pos+10),
                    le32(archive,pos+16),le32(archive,pos+20),
                    le32(archive,pos+24),le32(archive,pos+42)};
            if (le16(archive,pos+34)!=0)
                return Result::failure("Multi-disk ZIP entries are not supported.");
        }
        pos+=recordSize;
    }
    if (pos!=static_cast<std::size_t>(dirOffset)+dirSize)
        return Result::failure("ZIP directory size does not match its entries.");
    if (!matches)
        return Result::failure("ZIP contains no supported Lynx cartridge (.lnx, .lyx, .rom, .bin, .o, .bll).");
    if (chosen.flags&0x0001u)
        return Result::failure("Encrypted ZIP entries cannot be loaded.");
    if (chosen.method!=0 && chosen.method!=8)
        return Result::failure("Lynx ZIP entry uses an unsupported compression method (use Store or Deflate).");
    if (!chosen.uncompressed || chosen.uncompressed>kMaxCartridgeSize)
        return Result::failure("ZIP cartridge must be nonempty and 16 MiB or smaller after decompression.");
    if (!inRange(chosen.localOffset,30,dirOffset) || le32(archive,chosen.localOffset)!=0x04034b50u)
        return Result::failure("ZIP local file header is missing or corrupt.");
    if (le16(archive,chosen.localOffset+8)!=chosen.method)
        return Result::failure("ZIP compression method differs between headers.");
    const std::size_t localNameLength=le16(archive,chosen.localOffset+26);
    const std::size_t localExtraLength=le16(archive,chosen.localOffset+28);
    const std::size_t dataOffset=static_cast<std::size_t>(chosen.localOffset)+30u+
                                 localNameLength+localExtraLength;
    if (!inRange(chosen.localOffset,30u+localNameLength+localExtraLength,dirOffset) ||
        !inRange(dataOffset,chosen.compressed,dirOffset))
        return Result::failure("ZIP compressed cartridge extends outside the local entry.");
    if (localNameLength!=chosen.name.size() ||
        !std::equal(chosen.name.begin(),chosen.name.end(),archive.begin()+chosen.localOffset+30,
                    [](char a,uint8_t b){return static_cast<uint8_t>(a)==b;}))
        return Result::failure("ZIP filename differs between headers.");
    if (chosen.method==0 && chosen.compressed!=chosen.uncompressed)
        return Result::failure("Stored ZIP entry has inconsistent sizes.");
    std::vector<uint8_t> decoded(chosen.uncompressed);
    if (chosen.method==0) {
        std::copy_n(archive.begin()+dataOffset,chosen.uncompressed,decoded.begin());
    } else {
        z_stream stream{};
        if (inflateInit2(&stream,-MAX_WBITS)!=Z_OK)
            return Result::failure("Could not initialize ZIP decompressor.");
        stream.next_in=const_cast<Bytef*>(archive.data()+dataOffset);
        stream.avail_in=chosen.compressed;
        stream.next_out=decoded.data();
        stream.avail_out=chosen.uncompressed;
        const int code=inflate(&stream,Z_FINISH);
        const bool correct=(code==Z_STREAM_END && stream.total_in==chosen.compressed &&
                            stream.total_out==chosen.uncompressed);
        inflateEnd(&stream);
        if (!correct) return Result::failure("ZIP cartridge decompression failed or file is truncated.");
    }
    const auto actualCrc=crc32(0L,decoded.data(),static_cast<uInt>(decoded.size()));
    if (actualCrc!=chosen.crc)
        return Result::failure("ZIP cartridge CRC-32 mismatch; archive may be corrupt.");
    output=std::move(decoded);
    selectedEntry=chosen.name;
    return Result::success("ZIP cartridge extracted in memory.");
}
} // namespace

Result readCartridgeImage(const fs::path& path,
                          std::vector<uint8_t>& output,
                          std::string& selectedEntry) {
    std::error_code ec;
    if (!fs::is_regular_file(path,ec) || ec)
        return Result::failure("Cartridge file does not exist.");
    const auto n=fs::file_size(path,ec);
    if (ec || n==0 || n>kMaxZipSize)
        return Result::failure("Cartridge file is empty or exceeds the 64 MiB ZIP input limit.");
    std::ifstream f(path,std::ios::binary);
    if (!f) return Result::failure("Could not open cartridge image.");
    std::vector<uint8_t> input(static_cast<std::size_t>(n));
    if (!f.read(reinterpret_cast<char*>(input.data()),input.size()))
        return Result::failure("Could not read full cartridge image.");
    const auto extension=lower(path.extension().string());
    const bool hasZipSignature=input.size()>=4 &&
        input[0]=='P' && input[1]=='K' &&
        ((input[2]==3 && input[3]==4) || (input[2]==5 && input[3]==6));
    if (extension==".zip" || hasZipSignature)
        return parseZip(input,output,selectedEntry);
    if (input.size()>kMaxCartridgeSize)
        return Result::failure("Cartridge must be nonempty and 16 MiB or smaller.");
    output=std::move(input);
    selectedEntry.clear();
    return Result::success("Uncompressed cartridge loaded.");
}
}
