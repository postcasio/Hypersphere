#pragma once

#include "../JSEngine.h"
#include "Assimp/AiScene.h" // include for AiScene wrapper

namespace HS { class AsyncFileSystem; }

namespace HS::Script::Api {
    struct FileSystem {
        enum Slots { SlotCount };

        SCRIPT_OBJECT(FileSystem)

        static FileSystem* Create(JSContext* cx);
        static FileSystem* Create(JSContext* cx, JSObject* obj); // Overloaded Create method
        static bool InitPrivateData(JSContext* cx, JSObject* obj); // Method to initialize private data

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Async API
        static bool JSFuncReadText(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncReadBinary(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncWriteText(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncWriteBinary(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncReadImage(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncWriteImage(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncReadModel(JSContext* cx, u32 argc, JS::Value* vp); // read 3D model -> AiScene (owns Importer)

        // Sync API (std::filesystem)
        static bool JSFuncList(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncFileExists(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncIsDirectory(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncCreateDirectory(JSContext* cx, u32 argc, JS::Value* vp); // create directory (returns boolean)
        static bool JSFuncStat(JSContext* cx, u32 argc, JS::Value* vp); // stat single path -> returns same object shape as `list`
        static bool JSFuncPathRelativeTo(JSContext* cx, u32 argc, JS::Value* vp); // Returns a path to `path` relative to `relativeTo` (synchronous)

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("readText", JSFuncReadText, 1, 0),
            JS_FN("readBinary", JSFuncReadBinary, 1, 0),
            JS_FN("writeText", JSFuncWriteText, 2, 0),
            JS_FN("writeBinary", JSFuncWriteBinary, 2, 0),
            JS_FN("writeImage", JSFuncWriteImage, 2, 0),
            JS_FN("readImage", JSFuncReadImage, 1, 0),
            JS_FN("readModel", JSFuncReadModel, 1, 0),
            JS_FN("createDirectory", JSFuncCreateDirectory, 1, 0),
            JS_FN("list", JSFuncList, 1, 0),
            JS_FN("stat", JSFuncStat, 1, 0),
            JS_FN("pathRelativeTo", JSFuncPathRelativeTo, 2, 0),
            JS_FN("fileExists", JSFuncFileExists, 1, 0),
            JS_FN("isDirectory", JSFuncIsDirectory, 1, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = { JS_PS_END };
        static constexpr JSFunctionSpec StaticMethods[] = { JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = { JS_PS_END };
    };
}
