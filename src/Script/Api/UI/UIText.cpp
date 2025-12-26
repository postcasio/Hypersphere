#include "UIText.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../JSHelper2.h"
#include "../../../ThirdParty/ImGui.h"
#include "../Math/Vec4.h"

namespace HS::Script::Api::UI
{
    void UIText::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIText::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->ColorObj) JS::TraceEdge(trc, &data->ColorObj, "UIText::ColorObj");
    }

    UIText* UIText::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIText* UIText::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UIText::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);

        data->Text = "";
        data->ColorObj = nullptr;
        data->AlignToFrame = false;
        data->FontSize = 0.0f;

        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, string& outText, string& outError, JS::Heap<JSObject*>& outColorObj, float& outFontSize)
    {
        outText.clear();
        outFontSize = 0.0f;

        // If options is an object, try to read the optional "text" property.
        if (arg.isObject())
        {
            JS::RootedObject opts(cx, &arg.toObject());
            // ReadPropOptionalString returns true on success and leaves exception pending on failure.
            if (!JSHelper2::ReadPropOptionalString(cx, opts, "text", outText) && JS_IsExceptionPending(cx))
            {
                outError = "text must be a string";
                return false;
            }

            // Optional color property: must be a Vec4 instance. Use ReadPropOptionalVec4 which accepts Vec4 wrappers or arrays.
            if (!JSHelper2::ReadPropOptionalVec4(cx, opts, "color", outColorObj) && JS_IsExceptionPending(cx))
            {
                outError = "color must be a Vec4 instance";
                return false;
            }

            // Optional fontSize property: must be a number
            if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "fontSize", outFontSize) && JS_IsExceptionPending(cx))
            {
                outError = "fontSize must be a number";
                return false;
            }
            if (outFontSize < 0.0f)
            {
                outError = "fontSize must be non-negative";
                return false;
            }
        }

        return true;
    }

    // New getters/setters for alignToFrame
    bool UIText::JSGetAlignToFrame(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->AlignToFrame);
        return true;
    }

    bool UIText::JSSetAlignToFrame(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        bool val = false;
        if (!JSHelper2::ReadArgBool(cx, args, 0, val))
        {
            JS_ReportErrorUTF8(cx, "alignToFrame must be a boolean");
            return false;
        }

        data->AlignToFrame = val;
        args.rval().setUndefined();
        return true;
    }

    // fontSize getters/setters
    bool UIText::JSGetFontSize(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setNumber(data->FontSize);
        return true;
    }

    bool UIText::JSSetFontSize(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedValue v(cx, args.get(0));
        if (v.isNull() || v.isUndefined())
        {
            // Clear font size
            data->FontSize = 0.0f;
            args.rval().setUndefined();
            return true;
        }

        float val = 0.0f;
        if (!JSHelper2::ReadArgFloat(cx, args, 0, val))
        {
            JS_ReportErrorUTF8(cx, "fontSize must be a number");
            return false;
        }

        if (val < 0.0f)
        {
            JS_ReportErrorUTF8(cx, "fontSize must be non-negative");
            return false;
        }

        data->FontSize = val;
        args.rval().setUndefined();
        return true;
    }

    bool UIText::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIText::Clasp, args))));

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError = "";

            if (!ParseOptions(cx, v, data->Text, parseError, data->ColorObj, data->FontSize))
            {
                JS_ReportErrorUTF8(cx, "Failed to parse UIText options");
                return false;
            }
            // Parse alignToFrame separately (since ParseOptions couldn't set it)
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                bool tmpAlign = false;
                if (JSHelper2::ReadPropOptionalBool(cx, opts, "alignToFrame", tmpAlign))
                {
                    data->AlignToFrame = tmpAlign;
                }
                else if (JS_IsExceptionPending(cx))
                {
                    JS_ReportErrorUTF8(cx, "alignToFrame must be a boolean");
                    return false;
                }
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIText::JSGetText(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Text));
        return true;
    }

    bool UIText::JSSetText(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->Text))
        {
            JS_ReportErrorUTF8(cx, "text must be a string");
            return false;
        }

        return true;
    }

    bool UIText::JSGetColor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        // Return the stored Vec4 JS object (or undefined)
        if (data->ColorObj)
        {
            args.rval().setObject(*data->ColorObj);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UIText::JSSetColor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        // Accept a Vec4 instance
        JS::RootedValue v(cx, args.get(0));
        if (v.isNull() || v.isUndefined())
        {
            // Clear the color object (revert to default white?) - keep null to indicate none
            data->ColorObj = nullptr;
            args.rval().setUndefined();
            return true;
        }

        if (!v.isObject())
        {
            JS_ReportErrorUTF8(cx, "color must be a Vec4 instance");
            return false;
        }

        JS::Heap<JSObject*> o{nullptr};
        if (!JSHelper2::ReadArgVec4(cx, args, 0, o))
        {
            JS_ReportErrorUTF8(cx, "color must be a Vec4 instance");
            return false;
        }

        data->ColorObj = o;

        args.rval().setUndefined();
        return true;
    }

    bool UIText::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIText this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (data->AlignToFrame)
        {
            ImGui::AlignTextToFramePadding();
        }

         bool pushedColor = false;
         bool pushedFont = false;
         if (data->ColorObj)
         {
             auto* cdata = Vec4::FromObject(data->ColorObj)->GetData();
             ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(cdata->Value.x, cdata->Value.y, cdata->Value.z, cdata->Value.w));
             pushedColor = true;
         }

         if (data->FontSize > 0.0f)
         {
             // Use ImGui PushFont with NULL to change font size temporarily. Newer ImGui requires a size parameter when pushing font.
             ImGui::PushFont(nullptr, data->FontSize);
             pushedFont = true;
         }

         ImGui::TextUnformatted(data->Text.c_str());

         if (pushedFont)
         {
             ImGui::PopFont();
         }
         if (pushedColor)
         {
             ImGui::PopStyleColor();
         }

         args.rval().setUndefined();
         return true;
     }

    void UIText::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
