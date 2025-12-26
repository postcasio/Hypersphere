#include "SwapChain.h"

#include "../../../Application.h"
#include "Image.h"
#include "ImageView.h"
#include "../Math/UVec2.h"
#include "../../JSHelper.h"
#include "../../../Render/Context.h"
#include "../../../Render/SwapChain.h"

namespace HS::Script::Api
{
    void SwapChain::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void SwapChain::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        // Trace callback to keep it alive
        JS::TraceEdge(trc, &data->OnInvalidatedCb, "SwapChain::OnInvalidatedCb");
    }

    SwapChain* SwapChain::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    SwapChain* SwapChain::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool SwapChain::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{JS::Heap<JSObject*>{nullptr}};
        FromObject(obj)->SetData(data);
        return true;
    }

    bool SwapChain::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "SwapChain cannot be constructed");
        return false;
    }

    bool SwapChain::JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        args.rval().setInt32(static_cast<i32>(sc.GetWidth()));
        return true;
    }

    bool SwapChain::JSGetHeight(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        args.rval().setInt32(static_cast<i32>(sc.GetHeight()));
        return true;
    }

    bool SwapChain::JSGetMaxImageCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        args.rval().setInt32(static_cast<i32>(sc.GetMaxImageCount()));
        return true;
    }

    bool SwapChain::JSGetImageCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        args.rval().setInt32(static_cast<i32>(sc.GetImageCount()));
        return true;
    }

    bool SwapChain::JSGetCurrentImageIndex(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        args.rval().setInt32(static_cast<i32>(sc.GetCurrentImageIndex()));
        return true;
    }

    bool SwapChain::JSGetFormat(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        args.rval().setNumber(static_cast<u32>(sc.GetFormat()));
        return true;
    }

    bool SwapChain::JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        const auto extent = sc.GetExtent(); // uvec2 { width, height }
        // Create a Vec2 instance and set x=width, y=height as doubles
        JS::RootedObject vecObj(cx, UVec2::AsObject(UVec2::Create(cx, extent)));
        HS_JS_ASSERT(cx, vecObj, "SwapChain.extent: failed to create UVec2");
        args.rval().setObject(*vecObj);
        return true;
    }

    bool SwapChain::JSFuncGetImage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        // Require at least 1 argument
        HS_JS_ASSERT(cx, args.length() >= 1, "getImage(index): missing required index argument");

        u32 index = 0;
        HS_JS_ASSERT(cx, JS::ToUint32(cx, args[0], &index), "getImage(index): index must be a number");

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        const u32 count = sc.GetImageCount();
        HS_JS_ASSERT(cx, index < count, "getImage(index): index out of range (0..%u)", count ? (count - 1) : 0);

        auto imageRef = sc.GetImage(index);
        auto* image = Image::Create(cx, imageRef);
        HS_JS_ASSERT(cx, image != nullptr, "getImage(index): failed to wrap image");

        args.rval().setObject(*Image::AsObject(image));
        return true;
    }

    bool SwapChain::JSFuncGetImageView(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        // Require at least 1 argument
        HS_JS_ASSERT(cx, args.length() >= 1, "getImageView(index): missing required index argument");

        u32 index = 0;
        HS_JS_ASSERT(cx, JS::ToUint32(cx, args[0], &index), "getImageView(index): index must be a number");

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        const u32 count = sc.GetImageCount();
        HS_JS_ASSERT(cx, index < count, "getImageView(index): index out of range (0..%u)", count ? (count - 1) : 0);

        // Wrap underlying Image first so ImageView can hold a reference to it on the JS side
        auto imageRef = sc.GetImage(index);
        auto* image = Image::Create(cx, imageRef);
        HS_JS_ASSERT(cx, image != nullptr, "getImageView(index): failed to wrap image");
        JS::RootedObject imageObj(cx, Image::AsObject(image));

        auto viewRef = sc.GetImageView(index);
        auto* view = ImageView::Create(cx, viewRef, imageObj);
        HS_JS_ASSERT(cx, view != nullptr, "getImageView(index): failed to wrap image view");

        args.rval().setObject(*ImageView::AsObject(view));
        return true;
    }

    bool SwapChain::JSFuncGetCurrentImage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        auto imageRef = sc.GetCurrentImage();
        auto* image = Image::Create(cx, imageRef);
        HS_JS_ASSERT(cx, image != nullptr, "getCurrentImage(): failed to wrap image");
        args.rval().setObject(*Image::AsObject(image));
        return true;
    }

    bool SwapChain::JSFuncGetCurrentImageView(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto& sc = Application::Instance().GetRenderContext().GetSwapChain();
        auto imageRef = sc.GetCurrentImage();
        auto* image = Image::Create(cx, imageRef);
        HS_JS_ASSERT(cx, image != nullptr, "getCurrentImageView(): failed to wrap image");
        JS::RootedObject imageObj(cx, Image::AsObject(image));

        auto viewRef = sc.GetCurrentImageView();
        auto* view = ImageView::Create(cx, viewRef, imageObj);
        HS_JS_ASSERT(cx, view != nullptr, "getCurrentImageView(): failed to wrap image view");

        args.rval().setObject(*ImageView::AsObject(view));
        return true;
    }

    bool SwapChain::JSFuncOnInvalidated(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 1)) return false;

        if (!args[0].isObject() || !JS::IsCallable(&args[0].toObject()))
        {
            JS_ReportErrorUTF8(cx, "onInvalidated expects a function");
            return false;
        }

        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject fn(cx, &args[0].toObject());
        data->OnInvalidatedCb = fn; // keep alive

        // Wire into native SwapChain
        // Need non-const access; context provides GetSwapChain() const only, so capture via Instance and const_cast
        auto& nativeSwapChain = const_cast<Render::SwapChain&>(Application::Instance().GetRenderContext().
            GetSwapChain());
        nativeSwapChain.OnInvalidated([cx, fn = JS::Heap<JSObject*>{fn.get()}]() mutable
        {
            JS::RootedObject fnRoot(cx, fn);
            JS::RootedValue rval(cx);
            JS::RootedValue fval(cx, JS::ObjectValue(*fnRoot));
            JS::RootedValueArray<0> argv(cx);
            if (!JS_CallFunctionValue(cx, nullptr, fval, argv, &rval))
            {
                Application::Instance().GetScriptHost().ReportAndClearException();
            }
        });

        args.rval().setUndefined();
        return true;
    }

    void SwapChain::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
