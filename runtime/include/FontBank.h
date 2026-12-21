#pragma once

#include <cstdint>
#include <unordered_map>
#include <string>
#include <memory>
#include <vector>

class PakFile;

struct FontInfo {
    unsigned int Handle;

    std::string FontName;
    std::string FontFileName; // empty if the font isn't bundled
    std::string FallbackFontFileName;

    int Width;
    int Height;

    int Escapment;
    int Orientation;
    int Weight;
    bool Italic;
    bool Underline;
    bool Strikeout;

    FontInfo(unsigned int handle, const std::string& fontName, const std::string& fontFileName, const std::string& fallbackFontFileName, int width, int height, int escapment, int orientation, int weight, bool italic, bool underline, bool strikeout)
        : Handle(handle), FontName(fontName), FontFileName(fontFileName), FallbackFontFileName(fallbackFontFileName), Width(width), Height(height), Escapment(escapment), Orientation(orientation), Weight(weight), Italic(italic), Underline(underline), Strikeout(strikeout) {}
};

class FontBank {
public:
    static FontBank& Instance() {
        return instance;
    }
    
    FontInfo* GetFont(unsigned int handle) const {
        auto it = Fonts.find(handle);
        if (it != Fonts.end()) {
            return it->second;
        }
        return nullptr;
    }

    std::vector<uint8_t> LoadFontData(const FontInfo& fontInfo, PakFile& pakFile) const;
    
private:
    FontBank();
    
    std::unordered_map<unsigned int, FontInfo*> Fonts;

    static FontBank instance;
};

inline FontBank FontBank::instance;