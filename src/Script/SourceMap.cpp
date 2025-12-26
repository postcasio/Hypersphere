#include "SourceMap.h"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>

#include <nlohmann/json.hpp>

#include "../FileSystem.h"

using json = nlohmann::json;

namespace HS::Script
{
    SourceMap::SourceMap(const std::string& mapPath) noexcept
    {
        try
        {
            std::string content = FileSystem::ReadTextFile(mapPath);
            if (content.empty()) return;

            auto j = json::parse(content);

            if (j.contains("file") && j["file"].is_string())
                m_File = j["file"].get<std::string>();

            if (j.contains("sourceRoot") && j["sourceRoot"].is_string())
                m_SourceRoot = std::filesystem::path(j["sourceRoot"].get<std::string>());

            if (j.contains("sources") && j["sources"].is_array())
            {
                for (const auto& s : j["sources"]) if (s.is_string()) m_Sources.push_back(s.get<std::string>());
            }

            if (j.contains("mappings") && j["mappings"].is_string())
            {
                ParseMappings(j["mappings"].get<std::string>());
            }
        }
        catch (...) { /* swallow errors, keep object empty */ }
    }

    // Helper: apply m_SourceRoot to a source entry.
    // If source is an absolute path, return as-is. Otherwise, join sourceRoot and source using std::filesystem::path and normalize.
    std::string SourceMap::ApplySourceRoot(const std::string& src) const noexcept
    {
        if (src.empty()) return src;

        // Strip webpack:/ prefix if present (handle extra slashes after the colon)
        const std::string webpackPrefix = "webpack:/";
        std::string sanitized = src;
        if (sanitized.size() >= webpackPrefix.size() && sanitized.compare(0, webpackPrefix.size(), webpackPrefix) == 0)
        {
            size_t pos = webpackPrefix.size();
            // remove any additional slashes after the prefix
            while (pos < sanitized.size() && sanitized[pos] == '/') ++pos;
            sanitized = sanitized.substr(pos);
            if (sanitized.empty()) return sanitized;
        }

        if (m_SourceRoot.empty()) return sanitized;

        std::filesystem::path srcPath(sanitized);
        if (srcPath.is_absolute())
            return srcPath.string();

        // join and normalize (lexical normalization)
        std::filesystem::path combined = m_SourceRoot / srcPath;
        auto normalized = combined.lexically_normal();
        return normalized.string();
    }

    std::optional<std::string> SourceMap::GetSourcePath() const noexcept
    {
        if (!m_File.empty()) return ApplySourceRoot(m_File);
        if (!m_Sources.empty()) return ApplySourceRoot(m_Sources.front());
        return std::nullopt;
    }

    std::optional<SourcePosition> SourceMap::TranslatePosition(size_t genLine, size_t genColumn) const noexcept
    {
        if (genLine == 0) return std::nullopt; // caller uses 1-based
        size_t gLineIdx = genLine - 1;
        if (gLineIdx >= m_MappingsByLine.size()) return std::nullopt;

        const auto& entries = m_MappingsByLine[gLineIdx];
        if (entries.empty()) return std::nullopt;

        // genColumn is 1-based externally; convert to 0-based for comparison
        size_t queryCol0 = (genColumn == 0) ? 0 : genColumn - 1;

        // Find the mapping with largest genColumn <= queryCol0
        const MappingEntry* best = nullptr;
        for (const auto& e : entries)
        {
            if (e.GenColumn <= queryCol0)
            {
                if (!best || e.GenColumn > best->GenColumn) best = &e;
            }
            else break; // entries are sorted by genColumn
        }

        if (!best) return std::nullopt;
        if (best->SourceIndex < 0 || static_cast<size_t>(best->SourceIndex) >= m_Sources.size()) return std::nullopt;

        SourcePosition out;
        out.Source = ApplySourceRoot(m_Sources[best->SourceIndex]);
        out.Line = best->SrcLine;
        out.Column = best->SrcColumn;
        return out;
    }

    // Decode a signed VLQ value from base64 VLQ as used by source maps.
    // Returns the value (signed), advances idx to after the decoded value, sets ok=false on error.
    int SourceMap::DecodeVLQ(const std::string& str, size_t& idx, bool& ok) noexcept
    {
        ok = false;
        const char* ptr = str.data();
        size_t len = str.size();
        // (int result/shift and continuation were unused; removed)

        auto fromBase64 = [](char c) -> int {
            if (c >= 'A' && c <= 'Z') return c - 'A';
            if (c >= 'a' && c <= 'z') return c - 'a' + 26;
            if (c >= '0' && c <= '9') return c - '0' + 52;
            if (c == '+') return 62;
            if (c == '/') return 63;
            return -1;
        };

        if (idx >= len) return 0;

        int value = 0;
        int shiftAmt = 0;
        bool more = true;
        while (idx < len && more)
        {
            int sextet = fromBase64(ptr[idx]);
            if (sextet < 0) return 0;
            ++idx;
            more = (sextet & 0x20) != 0;
            sextet &= 0x1F;
            value += (sextet << shiftAmt);
            shiftAmt += 5;
        }

        // The least significant bit is the sign
        bool negative = (value & 1) != 0;
        value >>= 1;
        int signedVal = negative ? -value : value;
        ok = true;
        return signedVal;
    }

    void SourceMap::ParseMappings(const std::string& mappingsStr) noexcept
    {
        // According to the source map spec, mappings use semicolons to separate generated lines
        // and commas to separate segments on a line. Each segment is a series of VLQ values:
        // [generatedColumn, sourceIndex, sourceLine, sourceColumn, nameIndex?]

        m_MappingsByLine.clear();
        m_MappingsByLine.reserve(64);

        size_t idx = 0;
        size_t len = mappingsStr.size();
        size_t genLine = 0;

        // State: previous values (they are relative)
        int prevGeneratedColumn = 0;
        int prevSourceIndex = 0;
        int prevSourceLine = 0;
        int prevSourceColumn = 0;

        while (idx <= len)
        {
            if (idx == len || mappingsStr[idx] == ';')
            {
                // advance to next generated line
                ++genLine;
                prevGeneratedColumn = 0;
                ++idx;
                continue;
            }

            // Ensure vector has space for this generated line
            if (genLine >= m_MappingsByLine.size())
                m_MappingsByLine.resize(genLine + 1);

            // Read segments separated by commas until ; or end
            while (idx < len && mappingsStr[idx] != ';')
            {
                if (mappingsStr[idx] == ',') { ++idx; continue; }

                size_t segStart = idx;
                bool ok = false;

                // 1) generatedColumn (relative)
                int genColDelta = DecodeVLQ(mappingsStr, idx, ok);
                if (!ok) { break; }
                prevGeneratedColumn += genColDelta;

                MappingEntry me;
                me.GenColumn = static_cast<size_t>(std::max(0, prevGeneratedColumn));
                me.SourceIndex = -1;
                me.SrcLine = 1;
                me.SrcColumn = 1;

                // If there are more fields, parse sourceIndex, srcLine, srcColumn
                // Next: sourceIndex (relative)
                if (idx < len && mappingsStr[idx] != ',' && mappingsStr[idx] != ';')
                {
                    int srcIdxDelta = DecodeVLQ(mappingsStr, idx, ok);
                    if (!ok) break;
                    prevSourceIndex += srcIdxDelta;
                    me.SourceIndex = prevSourceIndex;

                    // sourceLine
                    int srcLineDelta = DecodeVLQ(mappingsStr, idx, ok);
                    if (!ok) break;
                    prevSourceLine += srcLineDelta;
                    me.SrcLine = static_cast<size_t>(prevSourceLine + 1); // spec is 0-based

                    // sourceColumn
                    int srcColDelta = DecodeVLQ(mappingsStr, idx, ok);
                    if (!ok) break;
                    prevSourceColumn += srcColDelta;
                    me.SrcColumn = static_cast<size_t>(prevSourceColumn + 1); // spec is 0-based

                    // name index optional: we will ignore it if present
                    if (idx < len && mappingsStr[idx] != ',' && mappingsStr[idx] != ';')
                    {
                        int nameDelta = DecodeVLQ(mappingsStr, idx, ok);
                        // ignore ok and value
                    }
                }

                // push mapping
                auto& vec = m_MappingsByLine[genLine];
                // maintain sorted by genColumn
                auto it = std::lower_bound(vec.begin(), vec.end(), me.GenColumn, [](const MappingEntry& a, size_t c){ return a.GenColumn < c; });
                vec.insert(it, me);
            }

            // if we hit ; we'll loop outer and increment
        }
    }
}
