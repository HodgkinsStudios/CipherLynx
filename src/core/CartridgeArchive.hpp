#pragma once
#include "CipherLynxCore.hpp"
#include <filesystem>
#include <string>
#include <vector>

namespace cipherlynx {
// Reads a cartridge image from a plain file or a single-ROM ZIP archive.
// ZIP entries are decompressed in memory only; no archive path is extracted.
// On failure, output bytes are unchanged. This is intentionally a private
// core helper; the public 34-function C ABI remains unchanged.
Result readCartridgeImage(const std::filesystem::path& path,
                          std::vector<uint8_t>& output,
                          std::string& selectedEntry);
}
