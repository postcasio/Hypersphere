#include "UIPropertyList.h"

#include "../../../ThirdParty/ImGui.h"
#include <js/Array.h>
#include <js/Conversions.h>
#include "../../JSHelper2.h"
#include "UIPropertyItem.h"
#include "UIUtils.h"
#include "../../../ThirdParty/IconsMaterialDesign.h"

namespace HS::Script::Api::UI
{
    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, std::string& outHeading, JS::Heap<JSObject*>& outId,
                             JS::Heap<JSObject*>& outOnChange, JS::Heap<JSObject*>& outFieldWidget,
                             bool& outExpanded,
                             std::string& outError)
    {
        outHeading.clear();
        outId = nullptr;
        outOnChange = JS::Heap<JSObject*>{nullptr};
        outFieldWidget = JS::Heap<JSObject*>{nullptr};
        outExpanded = false;
        outError.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        if (!JSHelper2::ReadPropOptionalString(cx, opts, "heading", outHeading))
        {
            outError = "heading must be a string";
            return false;
        }

        JS::RootedObject idObj(cx);
        if (!JSHelper2::ReadPropOptionalObject(cx, opts, "id", &idObj))
        {
            outError = "id must be a UIID";
            return false;
        }

        if (idObj)
        {
            outId = JS::Heap<JSObject*>{idObj};
        }

        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onChange", outOnChange))
        {
            outError = "onChange must be a function";
            return false;
        }

        // optional boolean expanded
        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "expanded", outExpanded))
        {
            outError = "expanded must be a boolean";
            return false;
        }

        // fieldWidget can be any object (widget) or a function; read as object if present
        JS::RootedObject fwObj(cx);
        if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "fieldWidget", UIWidget::Proto, &fwObj))
        {
            outError = "fieldWidget must be an object";
            return false;
        }

        if (fwObj)
        {
            outFieldWidget = JS::Heap<JSObject*>{fwObj};
        }

        return true;
    }

    void UIPropertyList::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIPropertyList::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Id)
        {
            JS::TraceEdge(trc, &data->Id, "UIPropertyList::Id");
        }
        if (data->OnChangeCb)
        {
            JS::TraceEdge(trc, &data->OnChangeCb, "UIPropertyList::OnChangeCb");
        }
        if (data->FieldWidget)
        {
            JS::TraceEdge(trc, &data->FieldWidget, "UIPropertyList::FieldWidget");
        }
        UIContainer::Trace(trc, obj);
    }

    bool UIPropertyList::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->OnChangeCb = JS::Heap<JSObject*>{nullptr};
        data->FieldWidget = JS::Heap<JSObject*>{nullptr};
        return UIContainer::InitPrivateData(cx, obj);
    }

    UIPropertyList* UIPropertyList::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    UIPropertyList* UIPropertyList::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    bool UIPropertyList::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIPropertyList::Clasp, args))));

        if (argc > 0)
        {
            auto* data = FromObject(thisObj)->GetData();
            JS::RootedValue v(cx, args.get(0));
            std::string heading;
            JS::Heap<JSObject*> id{nullptr};
            JS::Heap<JSObject*> onChange{nullptr};
            JS::Heap<JSObject*> fieldWidget{nullptr};
            bool expanded = false;
            std::string parseError;

            if (!ParseOptions(cx, v, heading, id, onChange, fieldWidget, expanded, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIPropertyList: %s", parseError.c_str());
                return false;
            }

            data->Heading = heading;
            data->Id = id;
            data->OnChangeCb = onChange;
            data->FieldWidget = fieldWidget;
            data->Expanded = expanded;

            // optional children
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UIPropertyList: 'children' must be an Array if provided");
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

    bool UIPropertyList::JSGetHeading(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        JS::RootedString str(cx, JS_NewStringCopyZ(cx, data->Heading.c_str()));
        args.rval().setString(str);
        return true;
    }

    bool UIPropertyList::JSSetHeading(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgString(cx, args, 0, data->Heading))
        {
            JS_ReportErrorUTF8(cx, "heading must be a string");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIPropertyList::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIPropertyList::JSSetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject idObj(cx);
        if (!JSHelper2::ReadArgObject(cx, args, 0, &idObj))
        {
            JS_ReportErrorUTF8(cx, "id must be a UIID");
            return false;
        }

        data->Id = JS::Heap<JSObject*>{idObj};
        args.rval().setUndefined();
        return true;
    }

    bool UIPropertyList::JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnChangeCb)
        {
            args.rval().setObject(*data->OnChangeCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UIPropertyList::JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnChangeCb))
        {
            JS_ReportErrorUTF8(cx, "onChange must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIPropertyList::JSGetFieldWidget(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (data->FieldWidget)
        {
            args.rval().setObject(*data->FieldWidget);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UIPropertyList::JSSetFieldWidget(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        // allow setting to an object (widget) or undefined/null
        JS::RootedObject fwObj(cx);
        if (!JSHelper2::ReadArgOptionalObject(cx, args, 0, &fwObj))
        {
            JS_ReportErrorUTF8(cx, "fieldWidget must be an object");
            return false;
        }

        if (fwObj)
        {
            data->FieldWidget = JS::Heap<JSObject*>{fwObj};
        }
        else
        {
            data->FieldWidget = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIPropertyList::JSGetExpanded(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->Expanded);
        return true;
    }

    bool UIPropertyList::JSSetExpanded(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->Expanded))
        {
            JS_ReportErrorUTF8(cx, "expanded must be a boolean");
            return false;
        }

        return true;
    }

    bool UIPropertyList::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIPropertyList this object");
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

        bool ownTable = depth == 0;

        ImGuiID pushId = 0;
        UIID::Data* idData = nullptr;
        if (data->Id)
        {
            auto* idInst = UIID::FromObject(data->Id);
            if (idInst)
            {
                idData = idInst->GetData();
                pushId = idData->GetID();
            }
        }

        if (pushId != 0)
        {
            ImGui::PushID(static_cast<int>(pushId));
        }

        if (ownTable)
        {
            if (ImGui::BeginTable("propertyTable", 2, ImGuiTableFlags_BordersInnerV |
                                                     ImGuiTableFlags_RowBg))
            {
                ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, 228.0f);
            }
            else
            {
                if (pushId != 0)
                {
                    ImGui::PopID();
                }
                args.rval().setUndefined();
                return true;
            }
        }

        if (!data->Heading.empty())
        {
            ImGui::TableNextRow();

            float restore_x = 0.0f;
            bool fullRowActive = false;

            if (data->FieldWidget)
            {
                ImGui::TableSetColumnIndex(0);
            }
            else
            {
                // expand the first column to cover the entire row when there's no field widget
                restore_x = UIUtils::TableFullRowBegin();
                fullRowActive = true;
            }

            // Render a +/- before the heading and make the whole first column clickable to toggle expand
            ImGui::Dummy({ImGui::GetStyle().FramePadding.x * static_cast<float>(depth) * 4.0f, 0.0f}); // indent according to depth
             ImGui::SameLine();
             ImGui::AlignTextToFramePadding();
            // build visible label and unique id: visible part is "+/- heading"; suffix after "##" is hidden id
            std::string visible = std::string(reinterpret_cast<const char*>(data->Expanded ? ICON_MD_INDETERMINATE_CHECK_BOX : ICON_MD_ADD_BOX)) + std::string(" ") + data->Heading;
            std::string uniqueSuffix = "##ui_proplist";
            std::string selectableLabel = visible + uniqueSuffix;

            // make the selectable span the full width of the first column so clicks anywhere toggle
            float colWidth = ImGui::GetContentRegionAvail().x;
            if (ImGui::Selectable(selectableLabel.c_str(), false, ImGuiSelectableFlags_None, ImVec2(colWidth, 0)))
            {
                bool wasExpanded = data->Expanded;
                data->Expanded = !data->Expanded;

                if (data->OnChangeCb && wasExpanded != data->Expanded)
                {
                    JS::RootedValueArray<1> argv(cx);
                    argv[0].setBoolean(data->Expanded);
                    JS::RootedValue rval(cx);
                    if (!JSHelper2::CallFunction(cx, data->OnChangeCb, argv, &rval))
                    {
                        if (fullRowActive)
                        {
                            UIUtils::TableFullRowEnd(restore_x);
                        }
                         return false;
                    }
                }
            }

            // Render field widget in the second column of the heading row if present
            if (data->FieldWidget)
            {
                ImGui::TableSetColumnIndex(1);
                JS::RootedObject fwObj(cx, data->FieldWidget);
                JS::RootedValue rval(cx);
                JS::RootedValueArray<0> fwArgs(cx);

                ImGui::SetNextItemWidth(-1);
                if (!JSHelper2::CallMethod(cx, fwObj, "render", fwArgs, &rval))
                {
                    return false;
                }
            }
            else
            {
                // close the full-row mode if we opened it
                UIUtils::TableFullRowEnd(restore_x);
            }
        }

        auto* cdata = UIContainer::FromObject(thisObj)->GetData();

        JS::RootedObject childrenObj(cx, cdata->Children);

        u32 len = 0;
        if (!JS::GetArrayLength(cx, childrenObj, &len))
        {
            args.rval().setUndefined();
            return true;
        }

        // Only render children when expanded
        if (data->Expanded)
        {
            for (u32 i = 0; i < len; ++i)
            {
                JS::RootedValue elem(cx);
                if (!JS_GetElement(cx, childrenObj, i, &elem)) continue;
                if (!elem.isObject()) continue;
                JS::RootedObject childObj(cx, &elem.toObject());

                if (JSHelper2::InstanceOf(cx, childObj, UIPropertyList::Proto))
                {
                    JS::RootedValueArray<1> argv(cx);
                    JS::RootedValue depthVal(cx);
                    depthVal.setInt32(depth + 1);
                    argv[0].set(depthVal);

                    JS::RootedValue rval(cx);

                    if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                    {
                        if (ownTable)
                        {
                            ImGui::EndTable();
                        }

                        if (pushId != 0)
                        {
                            ImGui::PopID();
                        }

                        return false;
                    }
                }
                else
                {
                    // Pass depth + 1 to non-list children so UIPropertyItem (and others) can indent
                    JS::RootedValueArray<1> argv(cx);
                    JS::RootedValue depthVal(cx);
                    depthVal.setInt32(depth + 1);
                    argv[0].set(depthVal);

                    JS::RootedValue rval(cx);

                    if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                    {
                        if (ownTable)
                        {
                            ImGui::EndTable();
                        }

                        if (pushId != 0)
                        {
                            ImGui::PopID();
                        }

                        return false;
                    }
                }
            }
        }

        if (ownTable)
        {
            ImGui::EndTable();
        }
        if (pushId != 0)
        {
            ImGui::PopID();
        }

        args.rval().setUndefined();
        return true;
    }

    void UIPropertyList::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties,
                                   Methods, StaticProperties, StaticMethods)};
    }
}
