#include "HidEncode.hpp"
#include "BootstrapFile.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

static void WriteFile(const fs::path& path, const std::string& content) {
    std::ofstream(path, std::ios::binary) << content;
}

// The loader must only ever use bootstrap.bas next to the NRO, and report an
// error with no text to type otherwise.
static void TestLoadBootstrap() {
    assert(ezbasic::BootstrapPathFor("sdmc:/switch/ezBasic/ezBasic.nro") == "sdmc:/switch/ezBasic/bootstrap.bas");
    assert(ezbasic::BootstrapPathFor("sdmc:/ezBasic.nro") == "sdmc:/bootstrap.bas");
    assert(ezbasic::BootstrapPathFor("ezBasic.nro").empty());

    const fs::path dir = fs::temp_directory_path() / "ezbasic_asset_smoke";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const std::string nro = (dir / "ezBasic.nro").string();
    const fs::path bas = dir / "bootstrap.bas";

    const auto fails = [&](const std::string& path, const std::string& expected) {
        const auto result = ezbasic::LoadBootstrap(path);
        return result.text.empty() && result.error.find(expected) != std::string::npos;
    };

    assert(fails("", "Could not determine"));
    assert(fails(nro, bas.string()));
    WriteFile(bas, "");
    assert(fails(nro, "no code"));
    WriteFile(bas, "' only a comment");
    assert(fails(nro, "no code"));
    WriteFile(bas, "' header\n\nVAR X\nPRINT \"\xC3\xA9\"\n");
    assert(fails(nro, "line 4"));

    WriteFile(bas, "' header\r\nPRINT 1");
    const auto ok = ezbasic::LoadBootstrap(nro);
    assert(ok.error.empty());
    assert(ok.text == "PRINT 1");

    fs::remove_all(dir);
}

int main(int argc, char** argv) {
    assert(argc == 2);
    TestLoadBootstrap();

    // Letters use standard shift: uppercase needs Left Shift, lowercase none.
    ezbasic::HidStroke up, lo;
    assert(ezbasic::HidEncode('A', up) && up.key == 4 && up.mods == 2);
    assert(ezbasic::HidEncode('a', lo) && lo.key == 4 && lo.mods == 0);

    const std::string sample = "' header one\r\n  \t\r\n  ' header two\n\nVAR X=1\r\n' keep later comments\n";
    const std::string stripped = ezbasic::StripLeadingComments(sample);
    assert(stripped == "VAR X=1\r\n' keep later comments\n");
    assert(ezbasic::StripLeadingComments("' only comment\n\n") == "");
    assert(ezbasic::StripLeadingComments("' no trailing newline") == "");
    assert(ezbasic::StripLeadingComments("VAR X=1\n' not leading\n") == "VAR X=1\n' not leading\n");

    const auto file = ezbasic::LoadFile(argv[1]);
    assert(file.has_value());
    const std::string raw(file->data.begin(), file->data.end());
    const std::optional<std::string> text = ezbasic::StripLeadingComments(raw);
    assert(!text->empty());
    assert(text->rfind("VAR NSR", 0) == 0);

    std::size_t strokes = 0;
    std::size_t lines = 0;
    for (std::size_t i = 0; i < text->size(); ++i) {
        if ((*text)[i] == '\r' && i + 1 < text->size() && (*text)[i + 1] == '\n') continue;
        ezbasic::HidStroke stroke;
        if (!ezbasic::HidEncode((*text)[i], stroke)) {
            std::cerr << "untypable byte at offset " << i << ": 0x"
                      << std::hex << static_cast<unsigned int>(static_cast<unsigned char>((*text)[i]))
                      << '\n';
            return 1;
        }
        ++strokes;
        if ((*text)[i] == '\n') ++lines;
    }

    std::cout << "asset smoke test passed; bytes=" << text->size()
              << " strokes=" << strokes << " lines=" << lines << '\n';
    return 0;
}
