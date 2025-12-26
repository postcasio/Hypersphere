#include "UITexture.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../JSHelper2.h"
#include "../Render/ImGUITexture.h"
#include "../Math/Vec2.h"

namespace HS::Script::Api::UI
{
    void UITexture::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UITexture::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Texture) JS::TraceEdge(trc, &data->Texture, "UITexture::Texture");
        if (data->ExtentObj) JS::TraceEdge(trc, &data->ExtentObj, "UITexture::ExtentObj");
    }

    UITexture* UITexture::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        return inst;
    }

    UITexture* UITexture::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UITexture::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{
            .ExtentObj = JS::Heap<JSObject*>{UVec2::AsObject(UVec2::Create(cx, {0, 0}))},
            .Rounding = 0.0f,
            .Border = false,
            .Label = {}
        });

        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, JS::Heap<JSObject*>& outTexture,
                             JS::Heap<JSObject*>& outExtent, string& outError, float& outRounding,
                             bool& outBorder, std::string& outLabel)
    {
        outError.clear();
        outRounding = 0.0f;
        outBorder = false;
        outLabel.clear();

        if (!arg.isObject()) return true;
        JS::RootedObject opts(cx, &arg.toObject());

        JS::RootedValue tv(cx);
        if (JS_GetProperty(cx, opts, "texture", &tv))
        {
            if (tv.isUndefined() || tv.isNull())
            {
                outTexture = nullptr;
            }
            else
            {
                JS::RootedObject o(cx, &tv.toObject());
                if (!JSHelper2::InstanceOf(cx, o, ImGUITexture::Proto))
                {
                    outError = "texture must be an ImGUITexture object";
                    return false;
                }
                outTexture = o;
            }
        }

        JSHelper2::ReadPropOptionalUVec2(cx, opts, "extent", outExtent);

        // optional rounding property (number)
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "rounding", outRounding))
        {
            outError = "rounding must be a number";
            return false;
        }

        // optional border property (bool)
        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "border", outBorder))
        {
            outError = "border must be a boolean";
            return false;
        }

        // optional label property (string)
        if (!JSHelper2::ReadPropOptionalString(cx, opts, "label", outLabel))
        {
            outError = "label must be a string";
            return false;
        }

        return true;
    }

    bool UITexture::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UITexture::Clasp, args))));

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;
            float parsedRounding = 0.0f;
            bool parsedBorder = false;
            std::string parsedLabel;
            if (!ParseOptions(cx, v, data->Texture, data->ExtentObj, parseError, parsedRounding, parsedBorder,
                              parsedLabel))
            {
                JS_ReportErrorUTF8(cx, "UITexture: %s", parseError.c_str());
                return false;
            }

            data->Rounding = parsedRounding;
            data->Border = parsedBorder;
            data->Label = parsedLabel;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "UITexture: options argument is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UITexture::JSGetRounding(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(static_cast<double>(data->Rounding));
        return true;
    }

    bool UITexture::JSSetRounding(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Rounding))
        {
            JS_ReportErrorUTF8(cx, "rounding must be a float");
            return false;
        }

        if (data->Rounding < 0.0f) data->Rounding = 0.0f;
        args.rval().setUndefined();
        return true;
    }

    bool UITexture::JSGetBorder(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->Border);
        return true;
    }

    bool UITexture::JSSetBorder(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->Border))
        {
            JS_ReportErrorUTF8(cx, "border must be a boolean");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UITexture::JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->Label.empty())
        {
            args.rval().setNull();
            return true;
        }

        JS::RootedString s(cx, JS_NewStringCopyZ(cx, data->Label.c_str()));
        if (!s) return false;
        args.rval().setString(s);
        return true;
    }

    bool UITexture::JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedValue v(cx, args.get(0));
        if (v.isNull() || v.isUndefined())
        {
            data->Label.clear();
            args.rval().setUndefined();
            return true;
        }

        std::string tmp;
        if (!JSHelper2::ReadArgString(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "label must be a string");
            return false;
        }

        data->Label = tmp;
        args.rval().setUndefined();
        return true;
    }

    bool UITexture::JSGetTexture(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (data->Texture)
        {
            args.rval().setObject(*data->Texture);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UITexture::JSSetTexture(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        JS::RootedValue v(cx, args.get(0));
        JS::RootedObject o(cx, &v.toObject());

        if (v.isNull() || v.isUndefined())
        {
            auto* data = FromObject(thisObj)->GetData();
            data->Texture = nullptr;
            return true;
        }

        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, ImGUITexture::Proto, &o))
        {
            JS_ReportErrorUTF8(cx, "texture must be a UITexture instance");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Texture = o;
        return true;
    }

    bool UITexture::JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->ExtentObj)
        {
            args.rval().setObject(*data->ExtentObj);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UITexture::JSSetExtent(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgUVec2(cx, args, 0, data->ExtentObj))
        {
            JS_ReportErrorUTF8(cx, "extent must be a UVec2 object");
            return false;
        }

        return true;
    }

    bool UITexture::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UITexture this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // If no texture, nothing to render
        if (!data->Texture)
        {
            args.rval().setUndefined();
            return true;
        }

        // Check for optional Vec2 override argument (accept either a Vec2 wrapper or a plain [x,y]/object)
        bool hasOverride = false;
        ImVec2 sizeOverride(0.0f, 0.0f);
        if (argc > 0)
        {
            uvec2 tmp;

            // Try reading as native vec2-like value (e.g. array or plain object)
            if (JSHelper2::ReadArgUVec2(cx, args, 0, tmp))
            {
                sizeOverride = ImVec2(tmp.x, tmp.y);
                hasOverride = true;
            }
            else
            {
                JS_ReportErrorUTF8(cx, "render: extent override must be a UVec2 or [x,y]");
                return false;
            }
        }

        auto* texData = ImGUITexture::FromObject(data->Texture)->GetData();

        auto* extentData = UVec2::FromObject(data->ExtentObj)->GetData();
        float width = static_cast<float>(extentData->Value.x);
        float height = static_cast<float>(extentData->Value.y);
        ImVec2 extentFP(width, height);

        if (hasOverride)
        {
            extentFP = sizeOverride;
            width = extentFP.x;
            height = extentFP.y;
        }

        // We use a custom draw-list path when we need overlays (border/label) or rounding.
        const bool wantOverlay = data->Border || !data->Label.empty() || data->Rounding > 0.0f;

        if (wantOverlay)
        {
            ImVec2 p_min = ImGui::GetCursorScreenPos();
            ImVec2 p_max = ImVec2(p_min.x + extentFP.x, p_min.y + extentFP.y);
            ImVec2 uv0 = ImVec2(0.0f, 0.0f);
            ImVec2 uv1 = ImVec2(1.0f, 1.0f);
            ImU32 tint_col = ImColor(255, 255, 255, 255);

            auto* dl = ImGui::GetWindowDrawList();
            if (data->Rounding > 0.0f)
            {
                dl->AddImageRounded(texData->Native->GetDescriptorSet(), p_min, p_max, uv0, uv1, tint_col,
                                    data->Rounding, 0);
            }
            else
            {
                dl->AddImage(texData->Native->GetDescriptorSet(), p_min, p_max, uv0, uv1, tint_col);
            }

            if (data->Border)
            {
                // Use current style border color if available.
                ImU32 col = ImGui::GetColorU32(ImGuiCol_Border);
                float thickness = 1.0f;
                dl->AddRect(p_min, p_max, col, data->Rounding, 0, thickness);
            }

            if (!data->Label.empty())
            {
                // Top-left padding like other ImGui widgets.
                const ImVec2 pad = ImGui::GetStyle().FramePadding;
                ImU32 textCol = ImGui::GetColorU32(ImGuiCol_Text);
                ImGui::PushFont(nullptr, 14.0f);
                dl->AddText(ImVec2(p_min.x + pad.x, p_min.y + pad.y), textCol, data->Label.c_str());
                ImGui::PopFont();
            }

            // Advance cursor.
            ImGui::Dummy(ImVec2(width, height));
        }
        else
        {
            ImGui::Image(texData->Native->GetDescriptorSet(), extentFP);
        }


        args.rval().setUndefined();
        return true;
    }

    void UITexture::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
