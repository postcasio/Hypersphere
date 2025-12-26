#include "AsyncFileSystem.h"

#include <fstream>
#include <fmt/format.h>
#include <chrono>

// stb_image for image decoding
#include <stb_image.h>

// stb_image_write for image encoding
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

// TinyEXR for high-precision EXR loading
#include <tinyexr.h>

// Render image for construction on main thread
#include "Render/Image.h"

// Assimp for model loading (only in cpp to avoid heavy headers in header)
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

namespace HS
{
    AsyncFileSystem::AsyncFileSystem()
    {
        // Start worker thread
        m_Worker = std::thread([this] { WorkerLoop(); });
    }

    AsyncFileSystem::~AsyncFileSystem()
    {
        {
            std::scoped_lock lock(m_Mutex);
            m_Stop = true;
        }
        m_CV.notify_one();
        if (m_Worker.joinable()) m_Worker.join();
    }

    void AsyncFileSystem::ReadBinary(const path& p, function<void(Result<vector<u8>> result)> onComplete)
    {
        Job j;
        j.type = Job::Type::ReadBin;
        j.p = p;
        j.onReadBin = std::function<void(Result<vector<u8>>)>(std::move(onComplete));
        {
            std::scoped_lock lock(m_Mutex);
            m_JobQueue.push(std::move(j));
        }
        m_CV.notify_one();
    }

    void AsyncFileSystem::ReadText(const path& p, function<void(Result<string> result)> onComplete)
    {
        Job j;
        j.type = Job::Type::ReadText;
        j.p = p;
        j.onReadText = std::function<void(Result<string>)>(std::move(onComplete));
        {
            std::scoped_lock lock(m_Mutex);
            m_JobQueue.push(std::move(j));
        }
        m_CV.notify_one();
    }

    void AsyncFileSystem::WriteBinary(const path& p, std::span<u8> data, function<void(Result<Unit> result)> onComplete)
    {
        Job j;
        j.type = Job::Type::WriteBin;
        j.p = p;
        j.bin = data;
        j.onWrite = std::function<void(Result<Unit>)>(std::move(onComplete));
        {
            std::scoped_lock lock(m_Mutex);
            m_JobQueue.push(std::move(j));
        }
        m_CV.notify_one();
    }

    void AsyncFileSystem::WriteText(const path& p, string content, function<void(Result<Unit> result)> onComplete)
    {
        Job j;
        j.type = Job::Type::WriteText;
        j.p = p;
        j.text = std::move(content);
        j.onWrite = std::function<void(Result<Unit>)>(std::move(onComplete));
        {
            std::scoped_lock lock(m_Mutex);
            m_JobQueue.push(std::move(j));
        }
        m_CV.notify_one();
    }

    void AsyncFileSystem::WriteImage(const path& p, Ref<Render::Image> image,
                                     function<void(Result<Unit> result)> onComplete)
    {
        if (!image)
        {
            Result<Unit> r;
            r.Status = Status::Error;
            r.ErrorDetail = "Null image passed to WriteImage";
            if (onComplete) onComplete(r);
            return;
        }

        // Download pixel data on the calling thread (expected to be main thread).
        // Image::Download returns a span referencing a staging buffer; we need to copy the data
        // into an owned vector before handing to the worker thread.
        std::span<u8> pixels = image->Download();
        if (pixels.size() == 0)
        {
            Result<Unit> r;
            r.Status = Status::Error;
            r.ErrorDetail = "Image::Download returned empty data";
            if (onComplete) onComplete(r);
            return;
        }

        Job j;
        j.type = Job::Type::WriteImage;
        j.p = p;
        j.image = std::move(image); // keep a reference so it stays alive while we have data
        j.ownedBin.assign(pixels.begin(), pixels.end());
        j.width = j.image->GetWidth();
        j.height = j.image->GetHeight();
        j.onWriteImage = std::function<void(Result<Unit>)>(std::move(onComplete));

        {
            std::scoped_lock lock(m_Mutex);
            m_JobQueue.push(std::move(j));
        }
        m_CV.notify_one();
    }

    void AsyncFileSystem::ReadImage(const path& p, vk::Format format,
                                    i32 mipLevels,
                                    function<void(Result<Ref<Render::Image>> result)> onComplete)
    {
        Job j;
        j.type = Job::Type::ReadImage;
        j.p = p;
        j.format = format;
        j.mipLevels = mipLevels;
        j.onReadImage = std::function<void(Result<Ref<Render::Image>>)>(std::move(onComplete));
        {
            std::scoped_lock lock(m_Mutex);
            m_JobQueue.push(std::move(j));
        }
        m_CV.notify_one();
    }

    void AsyncFileSystem::ReadModel(const path& p, function<void(Result<Ref<Assimp::Importer>> result)> onComplete)
    {
        Job j;
        j.type = Job::Type::ReadModel;
        j.p = p;
        j.onReadModel = std::function<void(Result<Ref<Assimp::Importer>>)>(std::move(onComplete));
        {
            std::scoped_lock lock(m_Mutex);
            m_JobQueue.push(std::move(j));
        }
        m_CV.notify_one();
    }

    void AsyncFileSystem::ExecutePending(size_t maxCount)
    {
        size_t executed = 0;
        for (;;)
        {
            function<void()> work;
            {
                std::scoped_lock lock(m_CallbackMutex);
                if (m_CallbackQueue.empty() || executed >= maxCount) break;
                work = std::move(m_CallbackQueue.front());
                m_CallbackQueue.pop();
            }
            if (work) work();
            ++executed;
        }
    }

    void AsyncFileSystem::Flush()
    {
        for (;;)
        {
            std::unique_lock lock(m_Mutex);
            if (m_JobQueue.empty()) break;
            lock.unlock();
            // Let the worker make progress.
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            // Also execute any callbacks posted to main thread if the caller is on main thread
            ExecutePending();
        }
    }

    void AsyncFileSystem::PostToMain(function<void()> fn)
    {
        if (!fn) return;
        std::scoped_lock lock(m_CallbackMutex);
        m_CallbackQueue.push(std::move(fn));
    }

    static std::string extension_lower(const path& p)
    {
        auto ext = p.extension().string();
        for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return ext;
    }

    void AsyncFileSystem::WorkerLoop()
    {
        for (;;)
        {
            Job job;
            {
                std::unique_lock lock(m_Mutex);
                m_CV.wait(lock, [&] { return m_Stop || !m_JobQueue.empty(); });
                if (m_Stop && m_JobQueue.empty()) return;
                job = std::move(m_JobQueue.front());
                m_JobQueue.pop();
            }

            switch (job.type)
            {
            case Job::Type::ReadBin:
                {
                    Result<vector<u8>> result;
                    try
                    {
                        result.Data = FileSystem::ReadBinaryFile(job.p);
                    }
                    catch (const std::exception& e)
                    {
                        result.Status = Status::Error;
                        result.ErrorDetail = e.what();
                    }
                    // Move the callback pointer into the lambda and delete after invocation
                    PostToMain([cb = std::move(job.onReadBin), result = std::move(result)]() mutable
                    {
                        if (cb) cb(result);
                    });
                    break;
                }
            case Job::Type::ReadText:
                {
                    Result<string> result;
                    try
                    {
                        result.Data = FileSystem::ReadTextFile(job.p);
                    }
                    catch (const std::exception& e)
                    {
                        result.Status = Status::Error;
                        result.ErrorDetail = e.what();
                    }
                    PostToMain([cb = std::move(job.onReadText), result = std::move(result)]
                    {
                        if (cb) cb(result);
                    });
                    break;
                }
            case Job::Type::WriteBin:
                {
                    Result<Unit> result;
                    try
                    {
                        std::ofstream file(job.p, std::ios::binary | std::ios::trunc);
                        if (!file.is_open())
                            throw std::runtime_error(
                                fmt::format("Can't open file for write: {}", job.p.string()));
                        if (!job.bin.empty())
                            file.write(reinterpret_cast<const char*>(job.bin.data()),
                                       static_cast<std::streamsize>(job.bin.size()));
                    }
                    catch (const std::exception& e)
                    {
                        result.Status = Status::Error;
                        result.ErrorDetail = e.what();
                    }
                    PostToMain([cb = std::move(job.onWrite), result] { if (cb) cb(result); });
                    break;
                }
            case Job::Type::WriteText:
                {
                    Result<Unit> result;
                    try
                    {
                        std::ofstream file(job.p, std::ios::trunc);
                        if (!file.is_open())
                            throw std::runtime_error(
                                fmt::format("Can't open file for write: {}", job.p.string()));
                        file << job.text;
                    }
                    catch (const std::exception& e)
                    {
                        result.Status = Status::Error;
                        result.ErrorDetail = e.what();
                    }
                    PostToMain([cb = std::move(job.onWrite), result] { if (cb) cb(result); });
                    break;
                }
            case Job::Type::ReadImage:
                {
                    // Decode on worker thread using stb_image or TinyEXR for high-precision EXR
                    struct Decoded
                    {
                        int w{0}, h{0}, comp{0};
                        vector<u8> pixels;
                    } decoded;
                    string error;
                    try
                    {
                        if (job.format == vk::Format::eR32G32B32A32Sfloat)
                        {
                            // Use TinyEXR to load float RGBA data
                            const char* err = nullptr;
                            float* rgba = nullptr;
                            int w = 0, h = 0;
                            int ret = LoadEXR(&rgba, &w, &h, job.p.string().c_str(), &err);
                            if (ret != TINYEXR_SUCCESS || !rgba)
                            {
                                if (err)
                                {
                                    error = fmt::format("TinyEXR failed to load '{}': {}", job.p.string(), err);
                                    FreeEXRErrorMessage(err);
                                }
                                else
                                {
                                    error = fmt::format("TinyEXR failed to load '{}': unknown error", job.p.string());
                                }
                            }
                            else
                            {
                                decoded.w = w;
                                decoded.h = h;
                                decoded.comp = 4; // RGBA
                                size_t count = static_cast<size_t>(w) * static_cast<size_t>(h) * 4;
                                decoded.pixels.resize(count * sizeof(float));
                                // Copy raw float bytes into the byte vector so Image::Upload can consume them
                                memcpy(decoded.pixels.data(), rgba, decoded.pixels.size());
                                // Free buffer allocated by TinyEXR
                                free(rgba);
                            }
                        }
                        else
                        {
                            stbi_set_flip_vertically_on_load(false);
                            int w, h, comp;
                            unsigned char* data = stbi_load(job.p.string().c_str(), &w, &h, &comp, 4); // force RGBA8
                            if (!data)
                            {
                                error = fmt::format("stb_image failed to load '{}': {}", job.p.string(),
                                                    stbi_failure_reason());
                            }
                            else
                            {
                                decoded.w = w;
                                decoded.h = h;
                                decoded.comp = 4; // RGBA8
                                decoded.pixels.assign(data, data + static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
                                stbi_image_free(data);
                            }
                        }
                    }
                    catch (const std::exception& e)
                    {
                        error = e.what();
                    }

                    if (!error.empty())
                    {
                        Result<Ref<Render::Image>> result;
                        result.Status = Status::Error;
                        result.ErrorDetail = std::move(error);
                        PostToMain([cb = std::move(job.onReadImage), result = std::move(result)]
                        {
                            if (cb) cb(result);
                        });
                    }
                    else
                    {
                        // Post to main: construct Image and upload pixels, then callback
                        PostToMain(
                            [cb = std::move(job.onReadImage), p = job.p, f = job.format, mipLevels = job.mipLevels,
                                decoded =
                                std::move(decoded)]() mutable
                            {
                                Result<Ref<Render::Image>> result;
                                try
                                {
                                    Render::ImageInfo info{};
                                    info.Name = p.filename().string();
                                    info.Extent = {static_cast<u32>(decoded.w), static_cast<u32>(decoded.h), 1};
                                    if (mipLevels == -1)
                                    {
                                        mipLevels = static_cast<i32>(std::floor(
                                                std::log2(static_cast<double>(std::max(info.Extent.x, info.Extent.y)))))
                                            +
                                            1;
                                    }
                                    info.MipLevels = static_cast<u32>(mipLevels);
                                    info.Layers = 1;
                                    info.Format = f; // expected vk::Format (e.g., eR8G8B8A8Srgb)
                                    info.Type = vk::ImageType::e2D;
                                    info.Usage = vk::ImageUsageFlagBits::eTransferDst |
                                        vk::ImageUsageFlagBits::eTransferSrc |
                                        vk::ImageUsageFlagBits::eSampled;

                                    auto image = Render::Image::Create(info);
                                    // Upload expects span<u8>
                                    image->Upload(std::span<u8>(decoded.pixels.data(), decoded.pixels.size()));
                                    result.Data = std::move(image);
                                }
                                catch (const std::exception& e)
                                {
                                    result.Status = Status::Error;
                                    result.ErrorDetail = e.what();
                                }
                                if (cb) cb(result);
                            });
                    }
                    break;
                }
            case Job::Type::ReadModel:
                {
                    // Load model on worker thread, creating a fresh Assimp::Importer per job.
                    string error;
                    // Create a shared Ref<Assimp::Importer> so ownership can be forwarded safely to the main thread.
                    Ref<Assimp::Importer> importerRef;
                    try
                    {
                        importerRef = CreateRef<Assimp::Importer>();
                        unsigned int flags = aiProcess_Triangulate | aiProcess_GenNormals |
                            aiProcess_ImproveCacheLocality | aiProcess_SortByPType |
                            aiProcess_CalcTangentSpace;
                        const ::aiScene* scene = importerRef->ReadFile(job.p.string(), flags);
                        if (!scene)
                        {
                            error = importerRef->GetErrorString();
                            importerRef.reset();
                        }
                    }
                    catch (const std::exception& e)
                    {
                        error = e.what();
                        importerRef.reset();
                    }

                    PostToMain(
                        [cb = std::move(job.onReadModel), importerRef = std::move(importerRef), error = std::move(error)
                        ]() mutable
                        {
                            Result<Ref<Assimp::Importer>> r;
                            if (!error.empty() || !importerRef)
                            {
                                r.Status = Status::Error;
                                r.ErrorDetail = !error.empty() ? error : string{"Model import failed"};
                            }
                            else
                            {
                                r.Data = std::move(importerRef);
                            }
                            if (cb) cb(std::move(r));
                        });

                    break;
                }
            case Job::Type::WriteImage:
                {
                    Result<Unit> result;
                    try
                    {
                        if (job.ownedBin.empty())
                            throw std::runtime_error("No pixel data for WriteImage");

                        // Choose format based on file extension. Default to PNG.
                        auto ext = extension_lower(job.p);
                        int comp = 4; // RGBA
                        int stride = static_cast<int>(job.width) * comp;

                        if (ext == ".png")
                        {
                            if (!stbi_write_png(job.p.string().c_str(), static_cast<int>(job.width),
                                                static_cast<int>(job.height), comp, job.ownedBin.data(), stride))
                                throw std::runtime_error(
                                    fmt::format("stb_image_write failed to write PNG: {}", job.p.string()));
                        }
                        else if (ext == ".jpg" || ext == ".jpeg")
                        {
                            // stbi_write_jpg requires quality param (0-100). Use 90.
                            if (!stbi_write_jpg(job.p.string().c_str(), static_cast<int>(job.width),
                                                static_cast<int>(job.height), comp, job.ownedBin.data(), 90))
                                throw std::runtime_error(
                                    fmt::format("stb_image_write failed to write JPG: {}", job.p.string()));
                        }
                        else if (ext == ".bmp")
                        {
                            if (!stbi_write_bmp(job.p.string().c_str(), static_cast<int>(job.width),
                                                static_cast<int>(job.height), comp, job.ownedBin.data()))
                                throw std::runtime_error(
                                    fmt::format("stb_image_write failed to write BMP: {}", job.p.string()));
                        }
                        else if (ext == ".tga")
                        {
                            if (!stbi_write_tga(job.p.string().c_str(), static_cast<int>(job.width),
                                                static_cast<int>(job.height), comp, job.ownedBin.data()))
                                throw std::runtime_error(
                                    fmt::format("stb_image_write failed to write TGA: {}", job.p.string()));
                        }
                        else
                        {
                            // Default to PNG
                            if (!stbi_write_png(job.p.string().c_str(), static_cast<int>(job.width),
                                                static_cast<int>(job.height), comp, job.ownedBin.data(), stride))
                                throw std::runtime_error(
                                    fmt::format("stb_image_write failed to write PNG: {}", job.p.string()));
                        }
                    }
                    catch (const std::exception& e)
                    {
                        result.Status = Status::Error;
                        result.ErrorDetail = e.what();
                    }
                    PostToMain([cb = std::move(job.onWriteImage), result] { if (cb) cb(result); });
                    break;
                }
            }
        }
    }
}
