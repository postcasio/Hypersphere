#include "FileSystem.h"

#include "../../Application.h"
#include "../JSHelper.h"
#include "../JSHelper2.h"
#include "../../AsyncFileSystem.h"
#include <js/ArrayBuffer.h>
#include <js/Promise.h>
#include "Render/Image.h"
#include <assimp/Importer.hpp>
#include <filesystem>
#include <js/Array.h>
#include <chrono>

namespace HS::Script::Api
{
    void FileSystem::Finalize(JS::GCContext* /*gcx*/, JSObject* /*obj*/)
    {
    }

    void FileSystem::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    bool FileSystem::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        return true;
    }

    FileSystem* FileSystem::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    FileSystem* FileSystem::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));

        return Create(cx, obj);
    }

    bool FileSystem::Constructor(JSContext* cx, unsigned /*argc*/, JS::Value* /*vp*/)
    {
        JS_ReportErrorUTF8(cx, "AsyncFileSystem cannot be constructed");
        return false;
    }

    bool FileSystem::JSFuncReadText(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject promise(cx, JS::NewPromiseObject(cx, nullptr));

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        path p(pathStr);

        auto& native = Application::Instance().GetAsyncFileSystem();

        auto* promiseRoot = new JS::PersistentRootedObject(cx, promise);

        native.ReadText(p, [cx, promiseRoot](const AsyncFileSystem::Result<std::string>& result) mutable
        {
            JS::RootedObject promise(cx, *promiseRoot);

            if (result.Ok())
            {
                JS::RootedValue v(cx, JS::StringValue(JSHelper2::CreateString(cx, result.Data)));
                JS::ResolvePromise(cx, promise, v);
            }
            else
            {
                JS::RootedValue errVal(cx, JS::StringValue(JSHelper2::CreateString(cx, result.ErrorDetail)));
                JS::RejectPromise(cx, promise, errVal);
            }
            delete promiseRoot;
        });

        args.rval().setObject(*promise);
        return true;
    }

    bool FileSystem::JSFuncReadBinary(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject promise(cx, JS::NewPromiseObject(cx, nullptr));

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        path p(pathStr);

        auto& native = Application::Instance().GetAsyncFileSystem();
        auto* promiseRoot = new JS::PersistentRootedObject(cx, promise);
        native.ReadBinary(p, [cx, promiseRoot](const AsyncFileSystem::Result<std::vector<u8>>& result) mutable
        {
            JS::RootedObject promise(cx, *promiseRoot);

            if (result.Ok())
            {
                size_t n = result.Data.size();
                void* buf = JS_malloc(cx, n);

                memcpy(buf, result.Data.data(), n);
                JS::RootedObject ab(
                    cx, JS::NewArrayBufferWithContents(cx, n, buf,
                                                       JS::NewArrayBufferOutOfMemory::CallerMustFreeMemory));

                JS::RootedValue v(cx, JS::ObjectValue(*ab));
                JS::ResolvePromise(cx, promise, v);
            }
            else
            {
                JS::RootedValue errVal(cx, JS::StringValue(JSHelper2::CreateString(cx, result.ErrorDetail)));
                JS::RejectPromise(cx, promise, errVal);
            }
            delete promiseRoot;
        });

        args.rval().setObject(*promise);
        return true;
    }

    bool FileSystem::JSFuncWriteText(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject promise(cx, JS::NewPromiseObject(cx, nullptr));

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        path p(pathStr);

        std::string content;
        if (!JSHelper2::ReadArgString(cx, args, 1, content))
        {
            JS_ReportErrorUTF8(cx, "content is required and must be a string");
            return false;
        }

        auto& native = Application::Instance().GetAsyncFileSystem();
        auto* promiseRoot = new JS::PersistentRootedObject(cx, promise);
        native.WriteText(p, std::move(content),
                         [cx, promiseRoot](const AsyncFileSystem::Result<AsyncFileSystem::Unit>& result) mutable
                         {
                             JS::RootedObject promise(cx, *promiseRoot);

                             if (result.Ok())
                             {
                                 JS::RootedValue undefinedVal(cx, JS::UndefinedValue());
                                 JS::ResolvePromise(cx, promise, undefinedVal);
                             }
                             else
                             {
                                 JS::RootedValue errVal(
                                     cx, JS::StringValue(JSHelper2::CreateString(cx, result.ErrorDetail)));
                                 JS::RejectPromise(cx, promise, errVal);
                             }
                             delete promiseRoot;
                         });

        args.rval().setObject(*promise);
        return true;
    }

    bool FileSystem::JSFuncWriteBinary(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject promise(cx, JS::NewPromiseObject(cx, nullptr));

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        path p(pathStr);

        std::span<u8> bytes;
        if (!JSHelper2::ReadArrayBufferOrView(cx, args[1], bytes))
        {
            JS_ReportErrorUTF8(cx, "data is required and must be ArrayBuffer or TypedArray");
            return false;
        }

        auto& native = Application::Instance().GetAsyncFileSystem();
        auto* promiseRoot = new JS::PersistentRootedObject(cx, promise);
        native.WriteBinary(p, bytes,
                           [cx, promiseRoot](const AsyncFileSystem::Result<AsyncFileSystem::Unit>& result) mutable
                           {
                               JS::RootedObject promise(cx, *promiseRoot);

                               if (result.Ok())
                               {
                                   JS::RootedValue undefinedVal(cx, JS::UndefinedValue());
                                   JS::ResolvePromise(cx, promise, undefinedVal);
                               }
                               else
                               {
                                   JS::RootedValue errVal(
                                       cx, JS::StringValue(JSHelper2::CreateString(cx, result.ErrorDetail)));
                                   JS::RejectPromise(cx, promise, errVal);
                               }

                               delete promiseRoot;
                           });

        args.rval().setObject(*promise);
        return true;
    }

    bool FileSystem::JSFuncWriteImage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject promise(cx, JS::NewPromiseObject(cx, nullptr));

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        if (args.length() < 2 || !args[1].isObject())
        {
            JS_ReportErrorUTF8(cx, "image is required and must be an Image object");
            return false;
        }

        // Extract native Render::Image from the JS Image wrapper
        auto* imgWrap = Image::FromObject(&args[1].toObject());
        if (!imgWrap || !imgWrap->GetData() || !imgWrap->GetData()->Native)
        {
            JS_ReportErrorUTF8(cx, "invalid Image object passed to writeImage");
            return false;
        }

        path p(pathStr);

        auto& native = Application::Instance().GetAsyncFileSystem();
        auto* promiseRoot = new JS::PersistentRootedObject(cx, promise);

        // Pass a copy of the Ref<Render::Image> to keep the image alive while writing
        Ref<Render::Image> nativeImg = imgWrap->GetData()->Native;
        native.WriteImage(p, nativeImg,
                          [cx, promiseRoot](const AsyncFileSystem::Result<AsyncFileSystem::Unit>& result) mutable
                          {
                              JS::RootedObject promise(cx, *promiseRoot);
                              if (result.Ok())
                              {
                                  JS::RootedValue undefinedVal(cx, JS::UndefinedValue());
                                  JS::ResolvePromise(cx, promise, undefinedVal);
                              }
                              else
                              {
                                  JS::RootedValue errVal(
                                      cx, JS::StringValue(JSHelper2::CreateString(cx, result.ErrorDetail)));
                                  JS::RejectPromise(cx, promise, errVal);
                              }
                              delete promiseRoot;
                          });

        args.rval().setObject(*promise);
        return true;
    }

    bool FileSystem::JSFuncReadImage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject promise(cx, JS::NewPromiseObject(cx, nullptr));

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        path p(pathStr);

        // Default format: sRGB RGBA8
        u32 fmtU32 = static_cast<u32>(vk::Format::eR8G8B8A8Srgb);
        // -1 indicates "not provided" and worker will compute default mip levels
        i32 mipLevels = -1;

        JS::RootedValue optVal(cx, args[1].get());

        if (args.length() >= 2)
        {
            if (!optVal.isObject())
            {
                JS_ReportErrorUTF8(cx, "options must be an object");
                return false;
            }

            JS::RootedObject options(cx, &args[1].toObject());

            // Read optional numeric format property (overrides any numeric arg)
            if (!JSHelper2::ReadPropOptionalUint32(cx, options, "format", fmtU32))
            {
                JS_ReportErrorUTF8(cx, "format must be a valid ImageFormat");
                return false;
            }

            // Read optional miplevels property
            if (!JSHelper2::ReadPropOptionalInt32(cx, options, "mipLevels", mipLevels))
            {
                JS_ReportErrorUTF8(cx, "mipLevels must be a number");
                return false;
            }
        }

        auto& native = Application::Instance().GetAsyncFileSystem();
        auto* promiseRoot = new JS::PersistentRootedObject(cx, promise);

        native.ReadImage(p, static_cast<vk::Format>(fmtU32), mipLevels,
                         [cx, promiseRoot](const AsyncFileSystem::Result<Ref<Render::Image>>& result) mutable
                         {
                             JS::RootedObject promise(cx, *promiseRoot);

                             if (result.Ok())
                             {
                                 Image* imgWrapper = Image::Create(cx, result.Data);

                                 JS::RootedValue v(cx, JS::ObjectValue(*Image::AsObject(imgWrapper)));
                                 JS::ResolvePromise(cx, promise, v);
                             }
                             else
                             {
                                 JS::RootedValue errVal(
                                     cx, JS::StringValue(JSHelper2::CreateString(cx, result.ErrorDetail)));
                                 JS::RejectPromise(cx, promise, errVal);
                             }
                             delete promiseRoot;
                         });

        args.rval().setObject(*promise);
        return true;
    }

    bool FileSystem::JSFuncReadModel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject promise(cx, JS::NewPromiseObject(cx, nullptr));

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        path p(pathStr);

        auto& native = Application::Instance().GetAsyncFileSystem();
        auto* promiseRoot = new JS::PersistentRootedObject(cx, promise);
        native.ReadModel(p, [cx, promiseRoot](AsyncFileSystem::Result<Ref<Assimp::Importer>> result) mutable
        {
            JS::RootedObject promise(cx, *promiseRoot);

            if (result.Ok())
            {
                // Wrap importer & its scene
                AiScene* sceneWrap = AiScene::Create(cx, result.Data);

                JS::RootedValue v(cx, JS::ObjectValue(*AiScene::AsObject(sceneWrap)));
                JS::ResolvePromise(cx, promise, v);
            }
            else
            {
                JS::RootedValue errVal(cx, JS::StringValue(JSHelper2::CreateString(cx, result.ErrorDetail)));
                JS::RejectPromise(cx, promise, errVal);
            }
            delete promiseRoot;
        });

        args.rval().setObject(*promise);
        return true;
    }

    // Sync methods using std::filesystem
    bool FileSystem::JSFuncList(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        std::filesystem::path p(pathStr);
        if (!std::filesystem::exists(p))
        {
            JS_ReportErrorUTF8(cx, "path does not exist");
            return false;
        }

        if (!std::filesystem::is_directory(p))
        {
            JS_ReportErrorUTF8(cx, "path is not a directory");
            return false;
        }

        // Create JS array and populate it directly while iterating directory entries
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, 0));
        u32 idx = 0;
        for (const auto& entry : std::filesystem::directory_iterator(p))
        {
            JS::RootedObject obj(cx, JS_NewPlainObject(cx));
            std::string itemPath = entry.path().string();
            std::string filename = entry.path().filename().string();
            bool isDir = entry.is_directory();
            uint64_t size = 0;
            if (!isDir)
            {
                std::error_code ec;
                size = std::filesystem::file_size(entry.path(), ec);
                if (ec) size = 0;
            }

            JSHelper2::SetPropertyString(cx, obj, "path", itemPath);
            JSHelper2::SetPropertyString(cx, obj, "filename", filename);
            JSHelper2::SetPropertyUint64(cx, obj, "size", size);
            JSHelper2::SetPropertyBool(cx, obj, "isDirectory", isDir);

            // Get last write time as unix timestamp (seconds since epoch). If an error occurs, set 0.
            uint64_t modified = 0;
            std::error_code msec;
            auto ftime = std::filesystem::last_write_time(entry.path(), msec);
            if (!msec)
            {
                using fs_time = std::filesystem::file_time_type;
                // Convert file_time_type to system_clock::time_point safely
                auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                    ftime - fs_time::clock::now() + std::chrono::system_clock::now());
                std::time_t tt = std::chrono::system_clock::to_time_t(sctp);
                if (tt >= 0)
                    modified = static_cast<uint64_t>(tt);
                else
                    modified = 0;
            }

            JSHelper2::SetPropertyUint64(cx, obj, "modified", modified);

            // Push object into array
            JS::RootedValue objVal(cx, JS::ObjectValue(*obj));
            JS_SetElement(cx, arr, idx, objVal);
            ++idx;
        }

        args.rval().setObject(*arr);
        return true;
    }

    // Return a single stat-like object matching the shape used in `list`
    bool FileSystem::JSFuncStat(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        std::filesystem::path p(pathStr);
        if (!std::filesystem::exists(p))
        {
            JS_ReportErrorUTF8(cx, "path does not exist");
            return false;
        }

        JS::RootedObject obj(cx, JS_NewPlainObject(cx));

        std::string itemPath = p.string();
        std::string filename = p.filename().string();
        bool isDir = std::filesystem::is_directory(p);
        uint64_t size = 0;
        if (!isDir)
        {
            std::error_code ec;
            size = std::filesystem::file_size(p, ec);
            if (ec) size = 0;
        }

        JSHelper2::SetPropertyString(cx, obj, "path", itemPath);
        JSHelper2::SetPropertyString(cx, obj, "filename", filename);
        JSHelper2::SetPropertyUint64(cx, obj, "size", size);
        JSHelper2::SetPropertyBool(cx, obj, "isDirectory", isDir);

        uint64_t modified = 0;
        std::error_code msec;
        auto ftime = std::filesystem::last_write_time(p, msec);
        if (!msec)
        {
            using fs_time = std::filesystem::file_time_type;
            auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                ftime - fs_time::clock::now() + std::chrono::system_clock::now());
            std::time_t tt = std::chrono::system_clock::to_time_t(sctp);
            if (tt >= 0)
                modified = static_cast<uint64_t>(tt);
            else
                modified = 0;
        }

        JSHelper2::SetPropertyUint64(cx, obj, "modified", modified);

        args.rval().setObject(*obj);
        return true;
    }

    bool FileSystem::JSFuncIsDirectory(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        try
        {
            std::filesystem::path p(pathStr);
            bool isDir = std::filesystem::is_directory(p);
            args.rval().setBoolean(isDir);
            return true;
        }
        catch (...)
        {
            args.rval().setBoolean(false);
            return true;
        }
    }

    bool FileSystem::JSFuncFileExists(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        try
        {
            std::filesystem::path p(pathStr);
            bool exists = std::filesystem::exists(p);
            args.rval().setBoolean(exists);
            return true;
        }
        catch (...)
        {
            args.rval().setBoolean(false);
            return true;
        }
    }

    bool FileSystem::JSFuncCreateDirectory(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        try
        {
            std::filesystem::path p(pathStr);
            // If it already exists and is a directory, return true
            if (std::filesystem::exists(p) && std::filesystem::is_directory(p))
            {
                args.rval().setBoolean(true);
                return true;
            }

            bool created = std::filesystem::create_directories(p);
            args.rval().setBoolean(created);
            return true;
        }
        catch (...)
        {
            args.rval().setBoolean(false);
            return true;
        }
    }

    // Returns a path to `path` relative to `relativeTo` (synchronous)
    bool FileSystem::JSFuncPathRelativeTo(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        std::string pathStr;
        if (!JSHelper2::ReadArgString(cx, args, 0, pathStr))
        {
            JS_ReportErrorUTF8(cx, "path is required and must be a string");
            return false;
        }

        std::string relativeToStr;
        if (!JSHelper2::ReadArgString(cx, args, 1, relativeToStr))
        {
            JS_ReportErrorUTF8(cx, "relativeTo is required and must be a string");
            return false;
        }

        try
        {
            std::filesystem::path p(pathStr);
            std::filesystem::path base(relativeToStr);

            // std::filesystem::relative may throw if paths are on different roots (Windows)
            std::filesystem::path rel = std::filesystem::relative(p, base);

            std::string out = rel.string();
            // If relative produced an empty path (same path), return "."
            if (out.empty()) out = ".";

            args.rval().setString(JSHelper2::CreateString(cx, out));
            return true;
        }
        catch (const std::filesystem::filesystem_error&)
        {
            // Fallback: return the original path string (best-effort)
            args.rval().setString(JSHelper2::CreateString(cx, pathStr));
            return true;
        }
        catch (...)
        {
            JS_ReportErrorUTF8(cx, "failed to compute relative path");
            return false;
        }
    }

    void FileSystem::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        JS::RootedValue val(cx, JS::ObjectValue(*AsObject(Create(cx))));
        JSHelper2::SetPropertyValue(cx, global, "fs", val);
    }
}
