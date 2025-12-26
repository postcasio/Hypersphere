#include "StackFormatter.h"

#include <string>
#include <sstream>
#include <vector>
#include <regex>
#include <filesystem>
#include <optional>
#include <algorithm>
#include <unordered_map>
#include <memory>

// SpiderMonkey helpers
#include <js/RootingAPI.h>

#include "js/UniquePtr.h"
#include "js/CharacterEncoding.h"

#include "SourceMap.h"

#include "../FileSystem.h"

using namespace std::literals;

namespace HS::Script
{
    // Helper: read a specific 0-based line from a file. Returns nullopt on error or if out-of-range.
    static std::optional<std::string> ReadFileLine(const std::string& path, size_t lineIndex) noexcept
    {
        try
        {
            // FileSystem::ReadTextFile expects an HS::path
            std::string content = HS::FileSystem::ReadTextFile(HS::path(path));

            size_t start = 0;
            size_t curLine = 0;
            while (start < content.size())
            {
                size_t end = content.find('\n', start);
                if (end == std::string::npos)
                    end = content.size();

                if (curLine == lineIndex)
                {
                    // Trim CR if present
                    size_t len = end - start;
                    if (len > 0 && content[start + len - 1] == '\r')
                        --len;

                    return std::string(content.data() + start, len);
                }

                ++curLine;
                start = end + 1;
            }

            return std::nullopt;
        }
        catch (...) { return std::nullopt; }
    }

    static std::string MakeArrowForColumn(const std::string& line, size_t columnOneBased, const size_t tabSize = 4) noexcept
    {
        if (columnOneBased == 0)
            columnOneBased = 1;

        size_t targetIndex = (columnOneBased > 0) ? (columnOneBased - 1) : 0; // 0-based
        if (targetIndex > line.size())
            targetIndex = line.size();

        // Build spaces taking tabs into account by expanding them to 4 spaces
        std::string spaces;
        // Reserve an estimated size: if every char up to targetIndex were tabs we'd need 4*targetIndex
        spaces.reserve(std::min(static_cast<size_t>(4) * targetIndex, static_cast<size_t>(1024)));
        for (size_t i = 0; i < targetIndex; ++i)
        {
            if (line[i] == '\t')
            {
                spaces.append(tabSize, ' ');
            }
            else
            {
                // For any other character (including multi-byte bytes), count it as a single column
                spaces.push_back(' ');
            }
        }

        return spaces + "^";
    }

    // Helper: look for a sourceMappingURL comment in the JS file and return the resolved .map path if found.
    // Returns std::nullopt if not present or unsupported (data: URIs).
    static std::optional<std::string> FindSourceMapForFile(const std::string& jsPath) noexcept
    {
        try
        {
            std::string content = HS::FileSystem::ReadTextFile(HS::path(jsPath));
            if (content.empty()) return std::nullopt;

            std::regex re(R"((?:\/\/[#@]\s*sourceMappingURL=)(\S+))");
            std::smatch m;
            // find the last occurrence (sourceMappingURL is usually at end)
            std::string found;
            for (std::sregex_iterator it(content.begin(), content.end(), re), end; it != end; ++it)
            {
                found = (*it)[1].str();
            }

            if (found.empty()) return std::nullopt;

            // ignore inline source maps (data:)
            if (found.rfind("data:", 0) == 0) return std::nullopt;

            std::filesystem::path foundPath(found);
            if (foundPath.is_absolute()) return foundPath.string();

            // Resolve relative to the JS file's directory
            std::filesystem::path parent = std::filesystem::path(jsPath).parent_path();
            std::filesystem::path resolved = (parent / foundPath).lexically_normal();
            return resolved.string();
        }
        catch (...) { return std::nullopt; }
    }

    // Expected input lines look like:
    // function@/abs/path/to/file.js:123:45
    // Or sometimes like: @/path:line:col (no function) or <anonymous>@/path:line:col

    std::string StackFormatter::Format(const char* rawStack) noexcept
    {
        if (!rawStack)
            return std::string("<no stack>");

        std::string input(rawStack);
        std::istringstream iss(input);
        std::string line;
        std::vector<std::string> outLines;

        // Regex to capture optional function, path, line, column
        // Examples matched:
        // 1) func@/path/file.js:12:34
        // 2) @/path/file.js:12:34
        // 3) /path/file.js:12:34
        std::regex re(R"((?:(.*?)@)?(.*?):(\d+):(\d+)$)" );
        std::smatch m;

        bool addedSourceContext = false;

        // Cache loaded SourceMap objects by map path to avoid re-reading/parsing repeatedly
        static std::unordered_map<std::string, std::shared_ptr<SourceMap>> s_mapCache;

        while (std::getline(iss, line))
        {
            // Trim whitespace
            auto start = line.find_first_not_of(" \t\r\n");
            if (start == std::string::npos) continue;
            auto end = line.find_last_not_of(" \t\r\n");
            std::string trimmed = line.substr(start, end - start + 1);

            if (std::regex_search(trimmed, m, re))
            {
                std::string func = m[1].str();
                std::string path = m[2].str();
                std::string lineNum = m[3].str();
                std::string colNum = m[4].str();

                // shorten path to be relative to project if possible
                std::string displayPath = path;
                // Keep the full path here; do not make it relative to the current working directory.

                if (func.empty()) func = "<anonymous>";

                size_t parsedLine = 0;
                size_t parsedCol = 0;
                try { parsedLine = static_cast<size_t>(std::stoul(lineNum)); } catch (...) { parsedLine = 0; }
                try { parsedCol = static_cast<size_t>(std::stoul(colNum)); } catch (...) { parsedCol = 1; }

                // Perform sourcemap translation for every frame (not just the first)
                try
                {
                    auto mapPathOpt = FindSourceMapForFile(path);
                    if (mapPathOpt)
                    {
                        // Load or reuse cached SourceMap
                        std::shared_ptr<SourceMap> smPtr;
                        auto it = s_mapCache.find(*mapPathOpt);
                        if (it != s_mapCache.end()) smPtr = it->second;
                        else
                        {
                            smPtr = std::make_shared<SourceMap>(*mapPathOpt);
                            s_mapCache.emplace(*mapPathOpt, smPtr);
                        }

                        if (smPtr)
                        {
                            auto mapped = smPtr->TranslatePosition(parsedLine, parsedCol);
                            if (mapped)
                            {
                                // Resolve mapped source path relative to the working directory (not the map file)
                                std::filesystem::path mappedSource(mapped->Source);
                                std::string resolvedSource;
                                try
                                {
                                    // Build an absolute resolved path: if mappedSource is absolute use it, otherwise resolve against cwd
                                    std::filesystem::path cwd = std::filesystem::current_path();
                                    std::filesystem::path resolved;
                                    if (mappedSource.is_absolute())
                                        resolved = mappedSource;
                                    else
                                        resolved = (cwd / mappedSource);

                                    resolved = resolved.lexically_normal();

                                    // Prefer showing a path relative to the working directory when possible
                                    try
                                    {
                                        std::filesystem::path rel = std::filesystem::relative(resolved, cwd);
                                        resolvedSource = rel.string();
                                    }
                                    catch (...) // if relative() fails, fall back to absolute
                                    {
                                        resolvedSource = resolved.string();
                                    }
                                }
                                catch (...) // any filesystem error -> fall back to raw mapped source
                                {
                                    resolvedSource = mapped->Source;
                                }

                                displayPath = resolvedSource;
                                lineNum = std::to_string(mapped->Line);
                                colNum = std::to_string(mapped->Column);
                                parsedLine = mapped->Line;
                                parsedCol = mapped->Column;
                            }
                        }
                    }
                }
                catch (...) { /* ignore sourcemap failures and fall back to generated positions */ }

                // For the first stack frame we successfully parsed, try to read the source (context)
                if (!addedSourceContext)
                {
                    addedSourceContext = true;
                    try
                    {
                        if (parsedLine > 0)
                        {
                            auto srcLineOpt = ReadFileLine(displayPath, parsedLine - 1);
                            if (srcLineOpt)
                            {
                                // Show the source line and an arrow under the column
                                std::string src = *srcLineOpt;

                                // If the source line is long, show only 120 characters around the problem column.
                                const size_t displayWidth = 120;
                                size_t adjustedColumnOneBased = parsedCol;

                                if (src.size() > displayWidth)
                                {
                                    size_t targetIndex = (parsedCol > 0) ? (parsedCol - 1) : 0; // 0-based
                                    if (targetIndex > src.size())
                                        targetIndex = src.size();

                                    // Center the window around the targetIndex when possible
                                    size_t start = 0;
                                    size_t half = displayWidth / 2;
                                    if (targetIndex > half)
                                        start = targetIndex - half;

                                    if (start + displayWidth > src.size())
                                    {
                                        if (src.size() > displayWidth)
                                            start = src.size() - displayWidth;
                                        else
                                            start = 0;
                                    }

                                    std::string window = src.substr(start, displayWidth);

                                    // Indicate trimming by replacing up to 3 chars at the edges with "..." (keeps length == displayWidth)
                                    if (start > 0)
                                    {
                                        if (displayWidth >= 3)
                                            window.replace(0, 3, "...");
                                    }
                                    if (start + displayWidth < src.size())
                                    {
                                        if (displayWidth >= 3)
                                            window.replace(displayWidth - 3, 3, "...");
                                    }

                                    adjustedColumnOneBased = static_cast<size_t>((targetIndex - start) + 1);
                                    src = std::move(window);
                                }

                                outLines.push_back(std::string("    ") + src);
                                outLines.push_back(std::string("    ") + MakeArrowForColumn(src, adjustedColumnOneBased));
                            }
                        }
                    }
                    catch (...) { /* ignore any failures while trying to read source */ }
                }

                std::ostringstream out;
                out << "  at " << func << " (" << displayPath << ":" << lineNum << ":" << colNum << ")";
                outLines.push_back(out.str());
            }
            else
            {
                // Line didn't match: output as-is but indented
                outLines.push_back(std::string("  ") + trimmed);
            }
        }

        // Join lines
        std::ostringstream finalOut;
        for (auto &l : outLines)
            finalOut << l << '\n';

        return finalOut.str();
    }

    std::string StackFormatter::Format(JSContext* cx, JSString* stackStr) noexcept
    {
        if (!stackStr || !cx)
            return std::string("<no stack>");

        JS::RootedString rootedStack(cx, stackStr);
        JS::UniqueChars stackUtf8 = JS_EncodeStringToUTF8(cx, rootedStack);
        if (!stackUtf8)
            return std::string("<failed to encode stack string>");

        return Format(stackUtf8.get());
    }
}
