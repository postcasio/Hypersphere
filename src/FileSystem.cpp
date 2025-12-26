#include "FileSystem.h"

#include <fstream>
#include <fmt/format.h>
#include "glob/glob.h"

namespace HS
{
    vector<u8> FileSystem::ReadBinaryFile(const path& path)
    {
        std::ifstream file(path, std::ios::ate | std::ios::binary);

        if (!file.is_open())
        {
            throw std::runtime_error(fmt::format("Can't open file: {}", path.string()));
        }

        const u32 fileSize = (u32)file.tellg();
        std::vector<u8> buffer(fileSize);

        file.seekg(0);
        file.read(reinterpret_cast<char*>(buffer.data()), fileSize);

        file.close();

        return buffer;
    }

    string FileSystem::ReadTextFile(const path& path)
    {
        std::ifstream file(path);

        if (!file.is_open())
        {
            throw std::runtime_error(fmt::format("Can't open file: {}", path.string()));
        }

        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        file.close();

        return content;
    }

    // json FileSystem::ReadJsonFile(const path& path)
    // {
    //     string content = ReadTextFile(path);
    //
    //     return json::parse(content);
    // }
    //
    // void FileSystem::WriteJsonFile(const path& path, json::const_reference json)
    // {
    //     std::ofstream file(path);
    //     file << json.dump(4);
    //     file.close();
    // }

    vector<FileSystem::Entry> FileSystem::GetDirectoryContents(const path& path)
    {
        vector<Entry> entries;

        for (const auto& entry : std::filesystem::directory_iterator(path))
        {
            Entry e;

            e.Name = entry.path().filename().string();
            e.Path = entry.path().string();
            e.Extension = entry.path().extension().string();
            e.IsDirectory = entry.is_directory();

            entries.push_back(e);
        }

        return entries;
    }

    void FileSystem::CreateDirectory(const path& path)
    {
        std::filesystem::create_directory(path);
    }

    bool FileSystem::FileExists(const path& path)
    {
        return std::filesystem::exists(path);
    }

    bool FileSystem::IsDirectory(const path& path)
    {
        return std::filesystem::is_directory(path);
    }

    vector<FileSystem::Entry> FileSystem::Glob(const string& pattern)
    {
        vector<Entry> entries;

        for (auto& p : glob::glob(pattern))
        {
            // e.g., .bash_history, .bashrc
            Entry e;

            e.Name = p.filename().string();
            e.Path = p.string();
            e.Extension = p.extension().string();
            e.IsDirectory = FileSystem::IsDirectory(p);

            entries.push_back(e);
        }

        return entries;
    }
}
