#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ezbasic {

/**
 * Represents a file loaded from disk with its raw bytes, size, and SHA-256 hash.
 */
struct LoadedFile {
    std::vector<uint8_t> data;
    std::size_t size = 0;
    std::string sha256;
};

/**
 * Result of loading the user's bootstrap. When error is non-empty nothing may
 * be typed: text is empty and error holds a message suitable for the screen.
 */
struct BootstrapResult {
    std::string text;
    std::string sha256;
    std::size_t size = 0;
    std::string error;
};

/**
 * Load a file by path. Returns std::nullopt if it cannot be opened or read.
 */
std::optional<LoadedFile> LoadFile(const std::string& path);

/**
 * Path of bootstrap.bas in the same directory as the running NRO, given the
 * NRO's own path (argv[0]). Returns an empty string if nroPath has no directory.
 */
std::string BootstrapPathFor(const std::string& nroPath);

/**
 * Load bootstrap.bas from the NRO's directory, strip its leading comments, and
 * check that every remaining character can be typed. There is no fallback.
 */
BootstrapResult LoadBootstrap(const std::string& nroPath);

/**
 * Strip leading comment lines (lines starting with ') from the text.
 * Also strips any blank lines immediately preceding the first code line.
 */
std::string StripLeadingComments(const std::string& text);

} // namespace ezbasic
