#pragma once

#include "HS.h"
#include "FileSystem.h"
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>

// Include Vulkan types for vk::Format used in the public API
#include "Render/Vulkan.h"

// Forward-declare Assimp scene to avoid including Assimp headers in this header
struct aiScene;

// Forward-declare Assimp Importer so we can keep a pointer in the header without including Assimp
namespace Assimp
{
    class Importer;
}

namespace HS
{
    // Forward declare Render::Image to avoid heavy includes in the header
    namespace Render
    {
        class Image;
    }

    class AsyncFileSystem
    {
    public:
        struct Unit
        {
        };

        enum class Status { Success, Error };

        template <typename T>
        struct Result
        {
            T Data{};
            HS::AsyncFileSystem::Status Status = HS::AsyncFileSystem::Status::Success;
            string ErrorDetail{};
            [[nodiscard]] bool Ok() const { return Status == HS::AsyncFileSystem::Status::Success; }
        };

        AsyncFileSystem();
        ~AsyncFileSystem();

        // Disable copy; allow move if needed later
        AsyncFileSystem(const AsyncFileSystem&) = delete;
        AsyncFileSystem& operator=(const AsyncFileSystem&) = delete;

        // Schedules reading a binary file. The callback runs on the main thread.
        // On success, result.Status is Success and Data contains the file contents.
        void ReadBinary(const path& p, function<void(Result<vector<u8>> result)> onComplete);

        // Schedules reading a text file. The callback runs on the main thread.
        void ReadText(const path& p, function<void(Result<string> result)> onComplete);

        // Schedules writing a binary file.
        void WriteBinary(const path& p, std::span<u8> data, function<void(Result<Unit> result)> onComplete);

        // Schedules writing a text file.
        void WriteText(const path& p, string content, function<void(Result<Unit> result)> onComplete);

        // Schedules writing an image. The provided Image will be downloaded (its pixel data
        // copied or read) and written to disk on a worker thread using stb_image_write.
        // The callback runs on the main thread.
        void WriteImage(const path& p, Ref<Render::Image> image, function<void(Result<Unit> result)> onComplete);

        // Load an image file asynchronously using stb_image on the worker thread,
        // then construct a Render::Image and upload the pixels on the main thread.
        // The callback runs on the main thread.
        // mipLevels: if 0, worker will compute appropriate mip level count based on image extent
        void ReadImage(const path& p, vk::Format format, i32 mipLevels, function<void(Result<Ref<Render::Image>> result)> onComplete);

        // Load a 3D model file using Assimp on the worker thread and return a freshly created Importer
        // which owns the loaded scene. The callback runs on the main thread. Ownership of the Importer
        // (and thus the scene) is transferred to the caller via Ref<Assimp::Importer> (shared ownership).
        void ReadModel(const path& p, function<void(Result<Ref<Assimp::Importer>> result)> onComplete);

        // Execute callbacks posted from worker. Call from the main thread each frame.
        void ExecutePending(size_t maxCount = static_cast<size_t>(-1));

        // Optional: flush and wait for all queued work (useful during shutdown)
        void Flush();

    private:
        struct Job
        {
            enum class Type { ReadBin, ReadText, WriteBin, WriteText, ReadImage, ReadModel, WriteImage } type;

            path p;
            std::span<u8> bin;
            string text;
            vk::Format format{}; // for ReadImage
            i32 mipLevels = -1; // requested mipLevels; -1 == compute default based on extent

            // For WriteImage we need an image reference to read pixels from
            Ref<Render::Image> image;

            // Owned pixel data for write-image jobs. Use this when the main thread downloads pixels
            // and needs to hand ownership to the worker thread for disk writing.
            vector<u8> ownedBin;
            u32 width = 0;
            u32 height = 0;

            std::function<void(Result<vector<u8>>)> onReadBin;
            std::function<void(Result<string>)> onReadText;
            std::function<void(Result<Unit>)> onWrite;
            std::function<void(Result<Ref<Render::Image>>)> onReadImage;
            std::function<void(Result<Ref<Assimp::Importer>>)> onReadModel;
            std::function<void(Result<Unit>)> onWriteImage;

            Job() : type(Type::ReadBin)
            {
            }

            // Non-copyable, but movable (pointer copies are fine)
            Job(const Job&) = delete;
            Job& operator=(const Job&) = delete;
            Job(Job&& other) noexcept = default;
            Job& operator=(Job&& other) noexcept = default;
        };

        void WorkerLoop();
        void PostToMain(function<void()> fn);

        std::thread m_Worker;
        std::mutex m_Mutex;
        std::condition_variable m_CV;
        std::queue<Job> m_JobQueue;
        std::atomic<bool> m_Stop{false};

        // Main-thread callback queue
        std::mutex m_CallbackMutex;
        std::queue<function<void()>> m_CallbackQueue;

        // Removed persistent importer; each ReadModel job now creates its own Importer instance.
    };
}
