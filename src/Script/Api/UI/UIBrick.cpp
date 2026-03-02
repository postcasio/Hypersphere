// filepath: /Users/dominic/CLionProjects/Hypersphere/src/Script/Api/UI/UIBrick.cpp
#include "UIBrick.h"

#include <imgui_internal.h>
#include <js/Array.h>
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "UIPopup.h"
#include "../../JSHelper2.h"
#include "../../../Log.h"

namespace HS::Script::Api::UI
{
    void UIBrick::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIBrick::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Left)
        {
            JS::TraceEdge(trc, &data->Left, "UIBrick::Left");
        }
        if (data->Popup)
        {
            JS::TraceEdge(trc, &data->Popup, "UIBrick::Popup");
        }

        UIContainer::Trace(trc, obj);
    }

    UIBrick* UIBrick::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    UIBrick* UIBrick::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UIBrick::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->Left = JS::Heap<JSObject*>{nullptr};
        data->Popup = JS::Heap<JSObject*>{nullptr};
        data->Id.clear();
        data->Width = 0.0f;
        return UIContainer::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, UIBrick::Data* data, std::string& outError)
    {
        outError.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        // optional id
        if (!JSHelper2::ReadPropOptionalString(cx, opts, "id", data->Id))
        {
            outError = "id must be a string";
            return false;
        }

        // optional left widget
        JS::RootedObject leftObj(cx);
        if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "left", UIWidget::Proto, &leftObj))
        {
            outError = "left must be a UIWidget";
            return false;
        }

        if (leftObj)
        {
            data->Left = JS::Heap<JSObject*>{leftObj};
        }

        // optional popup
        JS::RootedObject popupObj(cx);
        if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "popup", UIPopup::Proto, &popupObj))
        {
            outError = "popup must be a UIPopup";
            return false;
        }

        if (popupObj)
        {
            data->Popup = JS::Heap<JSObject*>{popupObj};
        }

        // optional width (number)
        f32 width = 0.0f;
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "width", width))
        {
            outError = "width must be a number";
            return false;
        }
        data->Width = width;

        return true;
    }

    bool UIBrick::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIBrick::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UIBrick this object");
            return false;
        }

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            std::string parseError;

            auto* inst = FromObject(thisObj);
            auto* data = inst->GetData();

            if (!ParseOptions(cx, v, data, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIBrick: %s", parseError.c_str());
                return false;
            }

             // optional children array
             if (v.isObject())
             {
                 JS::RootedObject opts(cx, &v.toObject());
                 JS::Heap<JSObject*> childrenHeap{nullptr};
                 if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                 {
                     JS_ReportErrorUTF8(cx, "UIBrick: 'children' must be an Array if provided");
                     return false;
                 }

                 if (childrenHeap)
                 {
                     auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                     cdata->Children = JS::Heap<JSObject*>{childrenHeap};
                 }
             }
         }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIBrick::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setString(JSHelper2::CreateString(cx, data->Id));
        return true;
    }

    bool UIBrick::JSGetLeft(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (data->Left)
        {
            args.rval().setObject(*data->Left);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UIBrick::JSSetLeft(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject leftObj(cx);
        if (!JSHelper2::ReadArgOptionalWrapperObject(cx, args, 0, UIWidget::Proto, &leftObj))
        {
            JS_ReportErrorUTF8(cx, "left must be a UIWidget");
            return false;
        }

        if (leftObj)
        {
            data->Left = JS::Heap<JSObject*>{leftObj};
        }
        else
        {
            data->Left = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIBrick::JSGetPopup(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (data->Popup)
        {
            args.rval().setObject(*data->Popup);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UIBrick::JSSetPopup(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject popupObj(cx);
        if (!JSHelper2::ReadArgOptionalWrapperObject(cx, args, 0, UIPopup::Proto, &popupObj))
        {
            JS_ReportErrorUTF8(cx, "popup must be a UIPopup");
            return false;
        }

        if (popupObj)
        {
            data->Popup = JS::Heap<JSObject*>{popupObj};
        }
        else
        {
            data->Popup = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIBrick::JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(static_cast<double>(data->Width));
        return true;
    }

    bool UIBrick::JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        f32 width = 0.0f;
        if (!JSHelper2::ReadArgOptionalFloat(cx, args, 0, width))
        {
            JS_ReportErrorUTF8(cx, "width must be a number");
            return false;
        }

        data->Width = width;
        args.rval().setUndefined();
        return true;
    }

    bool UIBrick::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIBrick this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        const auto startPos = ImGui::GetCursorScreenPos();
        const auto startPosContent = ImGui::GetCursorPos();
        auto* drawList = ImGui::GetWindowDrawList();

        ImGui::PushID("uibrick");
        if (!data->Id.empty())
        {
            ImGui::PushID(data->Id.c_str());
        }

        ImDrawListSplitter splitter;
        splitter.Split(drawList, 2);
        splitter.SetCurrentChannel(drawList, 1);

        // If a fixed width was provided, pass it to BeginTable as cell size
        ImVec2 outer_size(0.0f, 0.0f);
        if (data->Width > 0.0f)
        {
            outer_size = ImVec2(data->Width, 0.0f);
        }

        ImGui::BeginGroup();
        if (!ImGui::BeginTable("uibrick_table", 2, ImGuiTableFlags_None, outer_size))
        {
            if (!data->Id.empty()) ImGui::PopID();
            ImGui::PopID();
            args.rval().setUndefined();
            return true;
        }

        ImGui::TableSetupColumn("Left", ImGuiTableColumnFlags_WidthFixed, 40.0);
        ImGui::TableSetupColumn("Main", ImGuiTableColumnFlags_WidthStretch);

        // Row
        ImGui::TableNextRow();

        // Left column
        ImGui::TableSetColumnIndex(0);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImColor(0,0,0,0));
        if (data->Left)
        {
            auto insetPos = ImGui::GetCursorScreenPos();
            insetPos.x += 6.0f;
            insetPos.y += 4.0f;

            ImGui::SetCursorScreenPos(insetPos);
            JS::RootedObject leftObj(cx, data->Left);
            JS::RootedValue rval(cx);
            JS::RootedValueArray<0> argv(cx);
            if (!JSHelper2::CallMethod(cx, leftObj, "render", argv, &rval))
            {
                ImGui::EndTable();
                ImGui::EndGroup();
                if (!data->Id.empty()) ImGui::PopID();
                ImGui::PopID();
                return false;
            }
        }

        // Main column - render children like UIContainer
        ImGui::TableSetColumnIndex(1);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImColor(0,0,0,0));
        auto insetPos = ImGui::GetCursorScreenPos();
        insetPos.y += 4.0f;
        ImGui::SetCursorScreenPos(insetPos);
        {
            auto* containerData = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
            JS::RootedObject childrenObj(cx, containerData->Children);
            u32 len = 0;
            if (childrenObj && JS::GetArrayLength(cx, childrenObj, &len))
            {
                for (u32 i = 0; i < len; ++i)
                {
                    JS::RootedValue elem(cx);
                    if (!JS_GetElement(cx, childrenObj, i, &elem) || !elem.isObject()) continue;

                    JS::RootedObject childObj(cx, &elem.toObject());
                    JS::RootedValue rval(cx);
                    JS::RootedValueArray<0> argv(cx);
                    if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                    {
                        ImGui::EndTable();
                        ImGui::EndGroup();
                        if (!data->Id.empty()) ImGui::PopID();
                        ImGui::PopID();
                        return false;
                    }
                }
            }
        }

        ImGui::EndTable();
        ImGui::EndGroup();

        // Compute hovered rect after table so the rect covers the full brick.
        const auto pMin = ImVec2(startPos.x, startPos.y);
        const auto pMax = ImVec2(startPos.x + (data->Width > 0 ? data->Width : ImGui::GetContentRegionAvail().x), startPos.y + 44.0f);
        const auto hovered = ImGui::IsMouseHoveringRect(pMin, pMax);

        // On click: open popup
        if (hovered && data->Popup && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            Log::Info("Brick clicked");
            JS::RootedObject popupObj(cx, data->Popup);
            JS::RootedValue openVal(cx, JS::BooleanValue(true));
            if (!JS_SetProperty(cx, popupObj, "open", openVal))
            {
                ImGui::PopID();
                if (!data->Id.empty()) ImGui::PopID();
                return false;
            }
        }

        if (!data->Id.empty()) ImGui::PopID();
        ImGui::PopID();

        const auto endPos = ImGui::GetCursorScreenPos();
        // Restore to first channel using splitter
        splitter.SetCurrentChannel(drawList, 0);
        drawList->AddRectFilled(
            pMin,
            pMax,
            ImColor(ImGui::GetStyle().Colors[hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button]),
            ImGui::GetStyle().FrameRounding, ImDrawFlags_RoundCornersAll
        );
        ImGui::RenderFrameBorder(pMin, pMax, ImGui::GetStyle().FrameRounding);
        // Merge using the splitter instance
        splitter.Merge(drawList);

        // Render popup (after splitter merge so it draws on top)
        if (data->Popup)
        {
            ImGui::SetNextWindowPos({pMin.x, pMax.y + ImGui::GetStyle().ItemSpacing.y}, ImGuiCond_Appearing);
            ImGui::SetNextWindowSize({pMax.x - pMin.x, 200.0f}, ImGuiCond_Appearing);
            JS::RootedObject popupObj(cx, data->Popup);
            JS::RootedValue rval(cx);
            JS::RootedValueArray<0> argv(cx);
            if (!JSHelper2::CallMethod(cx, popupObj, "render", argv, &rval))
            {
                return false;
            }
        }

        args.rval().setUndefined();
        return true;
    }

    void UIBrick::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                  StaticProperties, StaticMethods)};
    }
}
