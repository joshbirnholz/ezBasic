#include "BootstrapFile.hpp"
#include "HidEncode.hpp"
#include "Utils.hpp"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace ezbasic {

std::optional<LoadedFile> LoadFile(const std::string& path) {
    std::FILE* fp = std::fopen(path.c_str(), "rb");
    if (!fp) {
        return std::nullopt;
    }

    // Determine file size
    if (std::fseek(fp, 0, SEEK_END) != 0) {
        std::fclose(fp);
        return std::nullopt;
    }
    long sizeLong = std::ftell(fp);
    if (sizeLong < 0) {
        std::fclose(fp);
        return std::nullopt;
    }
    if (std::fseek(fp, 0, SEEK_SET) != 0) {
        std::fclose(fp);
        return std::nullopt;
    }

    std::size_t size = static_cast<std::size_t>(sizeLong);
    std::vector<uint8_t> buffer(size);
    if (size > 0) {
        std::size_t read = std::fread(buffer.data(), 1, size, fp);
        if (read != size) {
            std::fclose(fp);
            return std::nullopt;
        }
    }
    std::fclose(fp);

    LoadedFile result;
    result.data = std::move(buffer);
    result.size = size;
    result.sha256 = Sha256ToString(CalculateSha256(result.data.data(), result.size));
    return result;
}

std::string StripLeadingComments(const std::string& text) {
    std::size_t pos = 0;
    while (pos < text.size()) {
        // Find the end of the current line
        std::size_t lineEnd = text.find('\n', pos);
        if (lineEnd == std::string::npos) {
            lineEnd = text.size();
        }
        
        // Check if this line is a comment line (starts with ' after optional whitespace)
        std::size_t firstNonSpace = pos;
        while (firstNonSpace < lineEnd && 
               (text[firstNonSpace] == ' ' || text[firstNonSpace] == '\t' || text[firstNonSpace] == '\r')) {
            firstNonSpace++;
        }
        
        // If the line starts with ', it's a comment — skip it
        if (firstNonSpace < lineEnd && text[firstNonSpace] == '\'') {
            pos = lineEnd + 1;
            continue;
        }
        
        // If the line is blank (only whitespace), skip it too
        if (firstNonSpace == lineEnd) {
            pos = lineEnd + 1;
            continue;
        }
        
        // Found the first non-comment, non-blank line
        break;
    }
    
    // pos is one past the end when the last line has no trailing newline.
    return pos < text.size() ? text.substr(pos) : std::string();
}

std::string BootstrapPathFor(const std::string& nroPath) {
    const std::size_t slash = nroPath.rfind('/');
    if (slash == std::string::npos) {
        return "";
    }
    return nroPath.substr(0, slash + 1) + "bootstrap.bas";
}

BootstrapResult LoadBootstrap(const std::string& nroPath) {
    BootstrapResult result;

    const std::string path = BootstrapPathFor(nroPath);
    if (path.empty()) {
        result.error = "Could not determine the folder ezBasic was launched from.";
        return result;
    }

    auto file = LoadFile(path);
    if (!file) {
        result.error = "bootstrap.bas could not be found or read.\nExpected at:\n" + path;
        return result;
    }

    const std::string raw(file->data.begin(), file->data.end());
    std::string text = StripLeadingComments(raw);
    if (text.empty()) {
        result.error = "bootstrap.bas contains no code to type.";
        return result;
    }

    // Only a prefix is stripped, so line numbers can be counted in the raw file.
    const std::size_t stripped = raw.size() - text.size();
    std::size_t line = 1 + std::count(raw.begin(), raw.begin() + stripped, '\n');
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') continue;
        HidStroke stroke;
        if (!HidEncode(text[i], stroke)) {
            result.error = "bootstrap.bas has a character that cannot be typed\non line "
                + std::to_string(line) + ".";
            return result;
        }
        if (text[i] == '\n') ++line;
    }

    result.text = std::move(text);
    result.sha256 = file->sha256;
    result.size = file->size;
    return result;
}

} // namespace ezbasic
