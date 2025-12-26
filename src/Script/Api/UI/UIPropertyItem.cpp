#include "UIPropertyItem.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <js/Conversions.h>

#include "UIUtils.h"
#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, std::string& outLabel, JS::Heap<JSObject*>& outId,
                             bool& outFullWidth, bool& outSelectable, JS::Heap<JS::Value>& outSelected,
                             JS::Heap<JSObject*>& outOnSelect, std::string& outError)
    {
        outLabel.clear();
        outId = nullptr;
        outFullWidth = false;
        outSelectable = false;
        outSelected = JS::Heap<JS::Value>{JS::BooleanValue(false)};
        outOnSelect = JS::Heap<JSObject*>{nullptr};
        outError.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        if (!JSHelper2::ReadPropString(cx, opts, "label", outLabel))
        {
            outError = "label is required and must be a string";
            return false;
        }

        JS::RootedObject idObj(cx);
        if (!JSHelper2::ReadPropWrapperObject(cx, opts, "id", UIID::Proto, &idObj))
        {
            outError = "id is required and must be a UIID instance";
            return false;
        }

        if (idObj)
        {
            outId = JS::Heap<JSObject*>{idObj};
        }

        // optional fullWidth bool
        bool tmpFull = false;
        if (JSHelper2::ReadPropOptionalBool(cx, opts, "fullWidth", tmpFull))
        {
            outFullWidth = tmpFull;
        }

        // optional selectable bool
        bool tmpSel = false;
        if (JSHelper2::ReadPropOptionalBool(cx, opts, "selectable", tmpSel))
        {
            outSelectable = tmpSel;
        }

        // 'selected' can be boolean or function
        JS::RootedValue tmpVal(cx);
        if (JS_GetProperty(cx, opts, "selected", &tmpVal))
        {
            if ((tmpVal.isObject() && JS::IsCallable(&tmpVal.toObject())) || tmpVal.isBoolean())
            {
                outSelected = JS::Heap<JS::Value>{tmpVal};
            }
            else if (tmpVal.isUndefined() || tmpVal.isNull())
            {
                outSelected = JS::Heap<JS::Value>{JS::BooleanValue(false)};
            }
            else
            {
                outError = "selected must be a boolean or a function";
                return false;
            }
        }

        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onSelect", outOnSelect))
        {
            outError = "onSelect must be a function";
            return false;
        }

        return true;
    }

    void UIPropertyItem::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIPropertyItem::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Id)
        {
            JS::TraceEdge(trc, &data->Id, "UIPropertyItem::Id");
        }
        if (!data->Selected.isUndefined())
        {
            JS::TraceEdge(trc, &data->Selected, "UIPropertyItem::Selected");
        }
        if (data->OnSelectCb)
        {
            JS::TraceEdge(trc, &data->OnSelectCb, "UIPropertyItem::OnSelectCb");
        }
        UIContainer::Trace(trc, obj);
    }

    bool UIPropertyItem::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        // defaults for new fields
        data->Selectable = false;
        data->Selected = JS::Heap<JS::Value>{JS::BooleanValue(false)};
        data->OnSelectCb = JS::Heap<JSObject*>{nullptr};
        return UIContainer::InitPrivateData(cx, obj);
    }

    UIPropertyItem* UIPropertyItem::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    UIPropertyItem* UIPropertyItem::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    bool UIPropertyItem::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIPropertyItem::Clasp, args))));

        if (argc > 0)
        {
            auto* data = FromObject(thisObj)->GetData();
            JS::RootedValue v(cx, args.get(0));
            std::string label;
            JS::Heap<JSObject*> id{nullptr};
            bool fw = false;
            bool selectable = false;
            JS::Heap<JS::Value> selected{JS::BooleanValue(false)};
            JS::Heap<JSObject*> onSelect{nullptr};
            std::string parseError;

            if (!ParseOptions(cx, v, label, id, fw, selectable, selected, onSelect, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIPropertyItem: %s", parseError.c_str());
                return false;
            }

            data->Label = label;
            data->Id = id;
            data->FullWidth = fw;
            data->Selectable = selectable;
            data->Selected = selected;
            data->OnSelectCb = onSelect;

            // optional children array
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UIPropertyItem: 'children' must be an Array if provided");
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

    bool UIPropertyItem::JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        JS::RootedString str(cx, JS_NewStringCopyZ(cx, data->Label.c_str()));
        args.rval().setString(str);
        return true;
    }

    bool UIPropertyItem::JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgString(cx, args, 0, data->Label))
        {
            JS_ReportErrorUTF8(cx, "label must be a string");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIPropertyItem::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (data->Id)
        {
            args.rval().setObject(*data->Id);
        }
        else
        {
            args.rval().setNull();
        }
        return true;
    }

    bool UIPropertyItem::JSGetFullWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->FullWidth);
        return true;
    }

    bool UIPropertyItem::JSSetFullWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        bool val = false;
        if (!JSHelper2::ReadArgBool(cx, args, 0, val))
        {
            JS_ReportErrorUTF8(cx, "fullWidth must be a boolean");
            return false;
        }
        data->FullWidth = val;
        args.rval().setUndefined();
        return true;
    }

    // New getters/setters
    bool UIPropertyItem::JSGetSelectable(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->Selectable);
        return true;
    }

    bool UIPropertyItem::JSSetSelectable(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        bool val = false;
        if (!JSHelper2::ReadArgBool(cx, args, 0, val))
        {
            JS_ReportErrorUTF8(cx, "selectable must be a boolean");
            return false;
        }
        data->Selectable = val;
        args.rval().setUndefined();
        return true;
    }

    bool UIPropertyItem::JSGetSelected(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        JS::RootedValue outVal(cx);
        outVal.set(data->Selected);
        args.rval().set(outVal);
        return true;
    }

    bool UIPropertyItem::JSSetSelected(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        JS::RootedValue v(cx, args.get(0));
        if ((v.isObject() && JS::IsCallable(&v.toObject())) || v.isBoolean())
        {
            data->Selected = v;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "selected must be a boolean or a function");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UIPropertyItem::JSGetOnSelect(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (data->OnSelectCb)
        {
            args.rval().setObject(*data->OnSelectCb);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UIPropertyItem::JSSetOnSelect(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnSelectCb))
        {
            JS_ReportErrorUTF8(cx, "onSelect must be a function");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UIPropertyItem::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIPropertyItem this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        int depth = 0;
        if (argc > 0)
        {
            if (!JSHelper2::ReadArgInt32(cx, args, 0, depth))
            {
                JS_ReportErrorUTF8(cx, "depth must be an integer");
                return false;
            }
        }

        ImGui::TableNextRow();

        float restore_x = 0.0f;

        if (data->FullWidth)
        {
            // begin full row: moves column index to first visible and expands work rect; we still need to ensure
            // column index is set for matching behavior, but we'll skip label rendering below.
            restore_x = UIUtils::TableFullRowBegin();
        }
        else
        {
            ImGui::TableSetColumnIndex(0);
        }

        // Indent according to depth using a dummy + SameLine (matches UIPropertyList style)
        if (depth > 0)
        {
            ImGui::Dummy({ImGui::GetStyle().FramePadding.x * depth * 4, 0.0f});
            ImGui::SameLine();
        }

        std::string label = data->Label;
        ImGui::AlignTextToFramePadding();
        // If using fullWidth, skip rendering the label column (content should cover the full row)
        if (!data->FullWidth && !data->Selectable)
        {
            ImGui::TextUnformatted(label.c_str());
            ImGui::TableSetColumnIndex(1);
        }

        JS::RootedValueArray<0> superArgs(cx);
        JS::RootedValue rval(cx);

        auto* udata = UIID::FromObject(data->Id)->GetData();

        ImGui::PushID(udata->GetID());
        ImGui::SetNextItemWidth(-ImGui::GetStyle().FramePadding.x);
        ImGui::AlignTextToFramePadding();

        // Handle selectable behavior: resolve selected value if necessary and use ImGui::Selectable when enabled
        bool isSelected = false;
        JS::RootedValue selVal(cx);
        if (data->Selectable)
        {
            // resolve selected which may be a function or boolean
            JS::RootedValue storedSel(cx, data->Selected);
            if (!JSHelper2::ResolveValue(cx, storedSel, &selVal))
            {
                ImGui::PopID();
                if (data->FullWidth)
                {
                    UIUtils::TableFullRowEnd(restore_x);
                }
                return false; // ResolveValue reports exceptions
            }

            if (selVal.isBoolean())
            {
                isSelected = selVal.toBoolean();
            }
            else if (selVal.isNumber())
            {
                isSelected = selVal.toNumber() != 0.0;
            }
            else
            {
                isSelected = false;
            }

            // create unique label for selectable (visible label + hidden id)
            std::string selectableLabel = std::string(label) + "##selectable" + std::to_string(udata->GetID());
            ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, 0);
            bool clicked = ImGui::Selectable(selectableLabel.c_str(), isSelected, ImGuiSelectableFlags_None, size);

            if (clicked)
            {
                // toggle selection state
                bool newSelected = !isSelected;

                // If Selected is a boolean value, update the stored value
                if (data->Selected.isBoolean())
                {
                    data->Selected = JS::BooleanValue(newSelected);
                }

                // Call onSelect callback if present
                if (data->OnSelectCb)
                {
                    JS::RootedValueArray<1> argv(cx);
                    argv[0].setBoolean(newSelected);
                    JS::RootedValue cbRval(cx);
                    if (!JSHelper2::CallFunction(cx, data->OnSelectCb, argv, &cbRval))
                    {
                        ImGui::PopID();
                        if (data->FullWidth)
                        {
                            UIUtils::TableFullRowEnd(restore_x);
                        }
                        return false;
                    }
                }
            }

            ImGui::TableSetColumnIndex(1);
        }

        if (!JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", superArgs, &rval))
        {
            ImGui::PopID();
            if (data->FullWidth)
            {
                UIUtils::TableFullRowEnd(restore_x);
            }
             return false;
        }

        ImGui::PopID();

        if (data->FullWidth)
        {
            UIUtils::TableFullRowEnd(restore_x);
        }
        args.rval().setUndefined();
        return true;
    }

    void UIPropertyItem::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties,
                                   Methods, StaticProperties, StaticMethods)};
    }
}
