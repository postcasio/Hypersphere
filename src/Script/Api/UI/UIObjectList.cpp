#include "UIObjectList.h"

#include <imgui.h>
#include <js/Array.h>
#include <js/Conversions.h>
#include <algorithm>

#include "../../JSHelper2.h"
#include "UIObjectListItem.h"
#include "../Math/UVec2.h"

namespace HS::Script::Api::UI
{
    void UIObjectList::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIObjectList::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Id)
        {
            JS::TraceEdge(trc, &data->Id, "UIObjectList::Id");
        }
        UIContainer::Trace(trc, obj);
    }

    bool UIObjectList::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->IconSize = HS::uvec2{64, 64};
        return UIContainer::InitPrivateData(cx, obj);
    }

    UIObjectList* UIObjectList::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    UIObjectList* UIObjectList::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, JS::Heap<JSObject*>& outId, int& outMode,
                             HS::uvec2& outIconSize, std::vector<UIObjectList::Column>& outCols, std::string& outError)
    {
        outId = nullptr;
        outMode = 0;
        outIconSize = HS::uvec2{64, 64};
        outCols.clear();
        outError.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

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

        int mode = 0;
        if (JSHelper2::ReadPropOptionalInt32(cx, opts, "mode", mode))
        {
            outMode = mode;
        }

        HS::uvec2 sz{64, 64};
        if (JSHelper2::ReadPropOptionalUVec2(cx, opts, "iconSize", sz))
        {
            outIconSize = sz;
        }

        JS::RootedObject colsObj(cx);
        if (JSHelper2::ReadPropOptionalArray(cx, opts, "columns", &colsObj))
        {
            u32 len = 0;
            if (JS::GetArrayLength(cx, colsObj, &len))
            {
                for (u32 i = 0; i < len; ++i)
                {
                    JS::RootedObject co(cx);
                    if (!JSHelper2::ReadArrayElementObject(cx, colsObj, i, &co)) continue;
                    UIObjectList::Column c;

                    // use JSHelper2 property readers which perform validation/rooting
                    JSHelper2::ReadPropOptionalString(cx, co, "header", c.Header);
                    JSHelper2::ReadPropOptionalFloat(cx, co, "width", c.Width);

                    outCols.push_back(c);
                }
            }
        }

        return true;
    }

    bool UIObjectList::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIObjectList::Clasp, args))));

        if (argc > 0)
        {
            auto* data = FromObject(thisObj)->GetData();
            JS::RootedValue v(cx, args.get(0));
            JS::Heap<JSObject*> id{nullptr};
            int mode = 0;
            HS::uvec2 iconSize{64, 64};
            std::vector<UIObjectList::Column> cols;
            std::string parseError;

            if (!ParseOptions(cx, v, id, mode, iconSize, cols, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIObjectList: %s", parseError.c_str());
                return false;
            }

            data->Id = id;
            data->Mode = mode;
            data->IconSize = iconSize;
            data->Columns = cols;

            // optional children array
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UIObjectList: 'children' must be an Array if provided");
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

    bool UIObjectList::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIObjectList::JSSetId(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIObjectList::JSGetMode(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(data->Mode);
        return true;
    }

    bool UIObjectList::JSSetMode(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        int val = 0;
        if (!JSHelper2::ReadArgInt32(cx, args, 0, val))
        {
            JS_ReportErrorUTF8(cx, "mode must be an integer");
            return false;
        }
        data->Mode = val;
        args.rval().setUndefined();
        return true;
    }

    bool UIObjectList::JSGetIconSize(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        // create a UVec2 JS object to return
        UVec2* u = UVec2::Create(cx, data->IconSize);
        if (!u)
        {
            args.rval().setUndefined();
            return true;
        }

        JS::RootedObject obj(cx, UVec2::AsObject(u));
        args.rval().setObject(*obj);
        return true;
    }

    bool UIObjectList::JSSetIconSize(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        HS::uvec2 val;
        if (!JSHelper2::ReadArgUVec2(cx, args, 0, val))
        {
            JS_ReportErrorUTF8(cx, "iconSize must be a UVec2");
            return false;
        }
        data->IconSize = val;
        args.rval().setUndefined();
        return true;
    }

    bool UIObjectList::JSGetColumns(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        // create an array of column descriptors
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, static_cast<uint32_t>(data->Columns.size())));
        for (size_t i = 0; i < data->Columns.size(); ++i)
        {
            JS::RootedObject co(cx, JS_NewPlainObject(cx));
            // use JSHelper2 setters which handle rooting/validation
            JSHelper2::SetPropertyString(cx, co, "header", data->Columns[i].Header);
            JSHelper2::SetPropertyFloat(cx, co, "width", data->Columns[i].Width);
            JS::RootedValue objVal(cx, JS::ObjectValue(*co));
            JS_SetElement(cx, arr, static_cast<uint32_t>(i), objVal);
        }
        args.rval().setObject(*arr);
        return true;
    }

    bool UIObjectList::JSSetColumns(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        JS::RootedObject arrObj(cx);
        if (!JSHelper2::ReadArgArray(cx, args, 0, &arrObj))
        {
            JS_ReportErrorUTF8(cx, "columns must be an array");
            return false;
        }
        u32 len = 0;
        JS::GetArrayLength(cx, arrObj, &len);
        data->Columns.clear();
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedObject co(cx);
            if (!JSHelper2::ReadArrayElementObject(cx, arrObj, i, &co)) continue;
            UIObjectList::Column c;
            JSHelper2::ReadPropOptionalString(cx, co, "header", c.Header);
            JSHelper2::ReadPropOptionalFloat(cx, co, "width", c.Width);
            data->Columns.push_back(c);
        }
        args.rval().setUndefined();
        return true;
    }

    bool UIObjectList::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIObjectList this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        int mode = data->Mode;

        auto* cdata = UIContainer::FromObject(thisObj)->GetData();
        JS::RootedObject childrenObj(cx, cdata->Children);

        u32 len = 0;
        if (!JS::GetArrayLength(cx, childrenObj, &len))
        {
            args.rval().setUndefined();
            return true;
        }

        // Prepare a UVec2 wrapper for the icon size to pass as the second argument to child render methods.
        UVec2* sizeWrap = UVec2::Create(cx, data->IconSize);
        JS::RootedObject sizeObj(cx);
        if (sizeWrap)
        {
            sizeObj = UVec2::AsObject(sizeWrap);
        }
        else
        {
            sizeObj = nullptr;
        }

        if (mode == 0) // Icons
        {
            auto iconW = static_cast<float>(data->IconSize.x);
            float avail = ImGui::GetContentRegionAvail().x;
            const float desiredWidth = std::max(iconW + 80.0f, 120.0f);
            int cols = std::max(1, static_cast<int>(floor(avail / desiredWidth)));
            const float cellWidth = avail / static_cast<float>(cols);

            ImGui::SetNextItemWidth(avail);
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
            // Use a table to implement a grid of icons (row-major fill)
            if (cols > 0 && ImGui::BeginTable("objcols", cols,
                                              ImGuiTableFlags_SizingFixedSame | ImGuiTableFlags_NoSavedSettings))
            {
                // set all columns to be same width
                for (int i = 0; i < cols; ++i)
                {
                    const auto label = ("##col" + std::to_string(i));
                    ImGui::TableSetupColumn(label.c_str(), ImGuiTableColumnFlags_WidthFixed, cellWidth);
                }

                for (u32 i = 0; i < len; ++i)
                {
                    JS::RootedObject childObj(cx);
                    if (!JSHelper2::ReadArrayElementObject(cx, childrenObj, i, &childObj))
                    {
                        // still advance the logical cell
                        continue;
                    }

                    if ((i % cols) == 0)
                    {
                        ImGui::TableNextRow();
                    }
                    ImGui::TableSetColumnIndex(static_cast<int>(i % cols));

                    JS::RootedValueArray<2> argv(cx);
                    argv[0].setInt32(mode);
                    if (sizeWrap)
                    {
                        argv[1].setObject(*sizeObj);
                    }
                    else
                    {
                        argv[1].setUndefined();
                    }
                    JS::RootedValue rval(cx);
                    if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                    {
                        ImGui::EndTable();
                        ImGui::PopStyleVar(2);
                        return false;
                    }
                }
                ImGui::EndTable();
                ImGui::PopStyleVar(2);
            }
        }
        else if (mode == 1) // List
        {
            // Render as a grid of reasonably sized columns (each cell is an entry).
            // Compute number of columns based on available width and a minimum cell size.
            auto iconW = static_cast<float>(data->IconSize.x);
            float avail = ImGui::GetContentRegionAvail().x;
            const float minCell = std::max(iconW + 80.0f, 120.0f);
            int cols = std::max(1, static_cast<int>(floor(avail / minCell)));

            // Use a table to create a wrapping grid of entries. Fill row-major.
            if (cols > 0 && ImGui::BeginTable("objectListGrid", cols,
                                              ImGuiTableFlags_SizingFixedSame | ImGuiTableFlags_NoSavedSettings))
            {
                for (u32 i = 0; i < len; ++i)
                {
                    JS::RootedObject childObj(cx);
                    if (!JSHelper2::ReadArrayElementObject(cx, childrenObj, i, &childObj))
                    {
                        // advance cell
                        continue;
                    }

                    if ((i % cols) == 0)
                        ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(static_cast<int>(i % cols));

                    // Each cell is a separate entry; let the child render itself (icon + label via SameLine)
                    ImGui::BeginGroup();

                    JS::RootedValueArray<2> argv(cx);
                    argv[0].setInt32(mode);
                    if (sizeWrap)
                    {
                        argv[1].setObject(*sizeObj);
                    }
                    else
                    {
                        argv[1].setUndefined();
                    }
                    JS::RootedValue rval(cx);
                    if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                    {
                        ImGui::EndTable();
                        return false;
                    }

                    ImGui::EndGroup();
                }
                ImGui::EndTable();
            }
        }
        else // Details
        {
            int colsCount = std::max(1, static_cast<int>(data->Columns.size()));
            if (ImGui::BeginTable("objectListDetails", colsCount,
                                  ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_RowBg))
            {
                for (int c = 0; c < colsCount; ++c)
                {
                    ImGuiTableColumnFlags flags = (data->Columns[c].Width == 0.0f)
                                                      ? ImGuiTableColumnFlags_WidthStretch
                                                      : ImGuiTableColumnFlags_WidthFixed;
                    ImGui::TableSetupColumn(data->Columns[c].Header.c_str(), flags, data->Columns[c].Width);
                }

                for (u32 i = 0; i < len; ++i)
                {
                    JS::RootedObject childObj(cx);
                    if (!JSHelper2::ReadArrayElementObject(cx, childrenObj, i, &childObj)) continue;

                    JS::RootedValueArray<2> argv(cx);
                    argv[0].setInt32(mode);
                    if (sizeWrap)
                    {
                        argv[1].setObject(*sizeObj);
                    }
                    else
                    {
                        argv[1].setUndefined();
                    }
                    JS::RootedValue rval(cx);
                    if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                    {
                        ImGui::EndTable();
                        return false;
                    }
                }

                ImGui::EndTable();
            }
        }

        args.rval().setUndefined();
        return true;
    }

    void UIObjectList::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties,
                             Methods, StaticProperties, StaticMethods)
        };

        // Expose UIObjectListMode enum to JS
        JS::RootedObject modeObj(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyUint32(cx, modeObj, "Icons", static_cast<u32>(0));
        JSHelper2::SetPropertyUint32(cx, modeObj, "List", static_cast<u32>(1));
        JSHelper2::SetPropertyUint32(cx, modeObj, "Details", static_cast<u32>(2));
        JS::RootedValue mv(cx, JS::ObjectValue(*modeObj));
        JSHelper2::SetPropertyValue(cx, global, "UIObjectListMode", mv);
    }
}
