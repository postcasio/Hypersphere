#include "UIToolbar.h"
#include "../../../ThirdParty/ImGui.h"
#include <js/Array.h>
#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    void UIToolbar::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        UIContainer::Finalize(gcx, obj);
    }

    void UIToolbar::Trace(JSTracer* trc, JSObject* obj)
    {
        UIContainer::Trace(trc, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, bool& outFloat, JS::Heap<JSObject*>& outChildren, std::string& outError)
    {
        outFloat = false;
        outError.clear();
        outChildren = JS::Heap<JSObject*>{nullptr};

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        // optional float bool
        bool tmp = false;
        if (JSHelper2::ReadPropOptionalBool(cx, opts, "float", tmp))
        {
            outFloat = tmp;
        }

        // optional children array
        if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", outChildren))
        {
            outError = "'children' must be an Array if provided";
            return false;
        }

        return true;
    }

    UIToolbar* UIToolbar::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIToolbar* UIToolbar::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UIToolbar::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->Float = false;
        return UIContainer::InitPrivateData(cx, obj);
    }

    bool UIToolbar::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIToolbar::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UIToolbar this object");
            return false;
        }

        // parse options object if provided
        if (argc > 0)
        {
            auto* data = FromObject(thisObj)->GetData();
            JS::RootedValue v(cx, args.get(0));
            bool fl = false;
            JS::Heap<JSObject*> childrenHeap{nullptr};
            std::string parseError;

            if (!ParseOptions(cx, v, fl, childrenHeap, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIToolbar: %s", parseError.c_str());
                return false;
            }

            data->Float = fl;

            if (childrenHeap)
            {
                auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                cdata->Children = JS::Heap<JSObject*>{childrenHeap};
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIToolbar::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIToolbar this object");
            return false;
        }

        auto* tdata = FromObject(thisObj)->GetData();

        // Get padding from ImGui style
        ImVec2 pad = ImGui::GetStyle().FramePadding;

        ImVec2 win_pos  = ImGui::GetWindowPos();
        ImVec2 win_size = ImGui::GetWindowSize();
        float  bar_h    = ImGui::GetFrameHeight() + pad.y * 2;


        if (tdata->Float)
        {
            ImGui::SetNextWindowPos(ImVec2(win_pos.x, win_pos.y + 32.0f));
            ImGui::SetNextWindowSize(ImVec2(win_size.x, bar_h));

            ImGui::BeginChild(
            "##toolbar", {win_size.x, bar_h}, false,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBackground);

            ImU32 baseCol = ImGui::GetColorU32(ImGuiCol_FrameBg);
            // apply 50% alpha to color using integer math to avoid float narrowing warnings
            ImU32 alphaByte = (baseCol >> 24) & 0xFFu;
            ImU32 halfAlpha = alphaByte / 2u; // integer division -> 50%
            ImU32 col = (baseCol & 0x00FFFFFFu) | (halfAlpha << 24);
            ImVec2 childWindowPos = ImGui::GetWindowPos();
            ImGui::GetWindowDrawList()->AddRectFilled(childWindowPos, ImVec2(childWindowPos.x + win_size.x, childWindowPos.y + bar_h), col);
            // Save current cursor screen position
            ImVec2 cursor = ImGui::GetCursorScreenPos();

            // Create initial padding before children
            ImGui::SetCursorScreenPos(ImVec2(cursor.x + pad.x, cursor.y + pad.y));
        }
        else
        {
            ImVec2 cursorPos = ImGui::GetCursorScreenPos();
            ImU32 col = ImGui::GetColorU32(ImGuiCol_FrameBg);
            ImGui::GetWindowDrawList()->AddRectFilled(cursorPos, ImVec2(cursorPos.x + win_size.x, cursorPos.y + bar_h), col);;
            ImVec2 cursor = ImGui::GetCursorScreenPos();
            ImGui::SetCursorScreenPos(ImVec2(cursor.x + pad.x, cursor.y + pad.y));
        }

        auto* cdata = UIContainer::FromObject(thisObj)->GetData();

        // Iterate children and render them inline on the same line
        JS::RootedObject childrenObj(cx, cdata->Children);

        uint32_t len = 0;
        if (!JS::GetArrayLength(cx, childrenObj, &len))
        {
            args.rval().setUndefined();
            return true;
        }

        bool first = true;
        for (uint32_t i = 0; i < len; ++i)
        {
            ImGui::AlignTextToFramePadding();
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, childrenObj, i, &elem)) continue;
            if (!elem.isObject()) continue;
            JS::RootedObject childObj(cx, &elem.toObject());

            if (!first)
            {
                // Place next widget on same line within the toolbar area
                // We need to set cursor to the toolbar vertical position before calling SameLine
                ImGui::SameLine();
            }
            else
            {
                // For first child, set cursor to toolbar start
                first = false;
            }

            JS::RootedValue rval(cx);
            JS::RootedValueArray<0> argv(cx);
            if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
            {
                return false;
            }
        }
        if (tdata->Float)
        {
            ImGui::EndChild();
        }

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{0.0f, 0.0f});
        ImGui::PopStyleVar();

        args.rval().setUndefined();
        return true;
    }

    void UIToolbar::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};
    }
}
