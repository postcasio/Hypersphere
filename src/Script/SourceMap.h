#pragma once

#include <string>
#include <vector>
#include <optional>
#include <filesystem>

namespace HS::Script
{
    struct SourcePosition
    {
        std::string Source; // original source path
        size_t Line;        // 1-based
        size_t Column;      // 1-based
    };

    // Lightweight SourceMap parser for V3 source maps.
    // - Constructor reads and parses the .map file (silent on errors).
    // - GetSourcePath() returns the top-level "file" or first "sources" entry if present.
    // - TranslatePosition(genLine, genColumn) maps a generated position (1-based) to an original SourcePosition.
    class SourceMap
    {
    public:
        explicit SourceMap(const std::string& mapPath) noexcept;

        // Returns the mapped "file" or first source if available.
        std::optional<std::string> GetSourcePath() const noexcept;

        // Translate a generated (line, column) -> original SourcePosition.
        // Both inputs are 1-based. Returns std::nullopt if no mapping exists.
        std::optional<SourcePosition> TranslatePosition(size_t genLine, size_t genColumn) const noexcept;

    private:
        struct MappingEntry
        {
            size_t GenColumn; // 0-based
            int SourceIndex;  // index into m_Sources
            size_t SrcLine;   // 1-based
            size_t SrcColumn; // 1-based
        };

        std::string m_File;
        std::vector<std::string> m_Sources;
        std::vector<std::vector<MappingEntry>> m_MappingsByLine; // index = generated line (0-based)
        std::filesystem::path m_SourceRoot; // optional sourceRoot from the source map (filesystem path)

        // Apply m_SourceRoot to a source entry (observing absolute paths).
        std::string ApplySourceRoot(const std::string& src) const noexcept;

        void ParseMappings(const std::string& mappingsStr) noexcept;
        static int DecodeVLQ(const std::string& str, size_t& idx, bool& ok) noexcept;
    };
}
