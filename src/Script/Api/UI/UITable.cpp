#include "UITable.h"

#include <js/Array.h>
#include <js/Conversions.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, std::vector<UITable::Column>& outColumns,
                             ImGuiTableFlags& outFlags, std::string& outError)
    {
        outColumns.clear();
        outFlags = 0;
        outError.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        // flags (optional number)
        int32_t flags = 0;
        if (!JSHelper2::ReadPropOptionalInt32(cx, opts, "flags", flags))
        {
            outError = "flags must be a number";
            return false;
        }
        outFlags = static_cast<ImGuiTableFlags>(flags);

        // columns: required array of { heading: string, flags?: number }
        JS::RootedObject colsObj(cx);
        if (!JSHelper2::ReadPropArray(cx, opts, "columns", &colsObj))
        {
            outError = "columns is required and must be an array";
            return false;
        }

        uint32_t len = 0;
        if (!JS::GetArrayLength(cx, colsObj, &len))
        {
            outError = "failed to read columns length";
            return false;
        }

        for (uint32_t i = 0; i < len; ++i)
        {
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, colsObj, i, &elem))
            {
                outError = "failed to read columns element";
                return false;
            }

            if (!elem.isObject())
            {
                outError = "each column must be an object";
                return false;
            }

            JS::RootedObject colObj(cx, &elem.toObject());

            UITable::Column col;
            if (!JSHelper2::ReadPropString(cx, colObj, "heading", col.Heading))
            {
                outError = "column heading must be a string";
                return false;
            }

            int32_t colFlags = 0;
            if (!JSHelper2::ReadPropOptionalInt32(cx, colObj, "flags", colFlags))
            {
                outError = "column flags must be a number";
                return false;
            }
            col.Flags = static_cast<ImGuiTableColumnFlags>(colFlags);

            // optional width (number)
            double width = 0.0;
            if (!JSHelper2::ReadPropOptionalDouble(cx, colObj, "width", width))
            {
                outError = "column width must be a number";
                return false;
            }
            col.Width = static_cast<float>(width);

            outColumns.push_back(std::move(col));
        }

        if (outColumns.empty())
        {
            outError = "columns array must not be empty";
            return false;
        }

        return true;
    }

    void UITable::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UITable::Trace(JSTracer* trc, JSObject* obj)
    {
        UIContainer::Trace(trc, obj);
    }

    bool UITable::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return UIContainer::InitPrivateData(cx, obj);
    }

    UITable* UITable::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    UITable* UITable::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    bool UITable::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UITable::Clasp, args))));

        if (argc > 0)
        {
            auto* data = FromObject(thisObj)->GetData();
            JS::RootedValue v(cx, args.get(0));
            std::string parseError;

            if (!ParseOptions(cx, v, data->Columns, data->Flags, parseError))
            {
                JS_ReportErrorUTF8(cx, "UITable: %s", parseError.c_str());
                return false;
            }

            // optional children
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UITable: 'children' must be an Array if provided");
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

    bool UITable::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UITable this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        auto* cdata = UIContainer::FromObject(thisObj)->GetData();

        JS::RootedObject childrenObj(cx, cdata->Children);

        const int columnCount = static_cast<int>(data->Columns.size());
        if (columnCount <= 0)
        {
            args.rval().setUndefined();
            return true;
        }

        if (!ImGui::BeginTable("UITable", columnCount, data->Flags))
        {
            args.rval().setUndefined();
            return true;
        }

        for (const auto& col : data->Columns)
        {
            // pass the optional width to TableSetupColumn; if Width == 0.0f it will be ignored by ImGui
            ImGui::TableSetupColumn(col.Heading.c_str(), col.Flags, col.Width);
        }

        // Optional header row if any heading is non-empty
        bool hasHeader = false;
        for (const auto& col : data->Columns)
        {
            if (!col.Heading.empty())
            {
                hasHeader = true;
                break;
            }
        }
        if (hasHeader)
        {
            ImGui::TableHeadersRow();
        }

        uint32_t len = 0;
        if (!childrenObj || !JS::GetArrayLength(cx, childrenObj, &len))
        {
            ImGui::EndTable();
            args.rval().setUndefined();
            return true;
        }

        for (uint32_t rowIndex = 0; rowIndex < len; ++rowIndex)
        {
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, childrenObj, rowIndex, &elem)) continue;
            if (!elem.isObject()) continue;
            JS::RootedObject childObj(cx, &elem.toObject());

            JS::RootedValueArray<1> argv(cx);
            JS::RootedValue idxVal(cx);
            idxVal.setInt32(static_cast<int32_t>(rowIndex));
            argv[0].set(idxVal);

            JS::RootedValue rval(cx);
            if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
            {
                ImGui::EndTable();
                return false;
            }
        }

        ImGui::EndTable();

        args.rval().setUndefined();
        return true;
    }

    static void DefineUITableFlags(JSContext* cx, const JS::RootedObject& global)
    {
        JS::RootedObject obj(cx, JS_NewPlainObject(cx));
        if (!obj) return;

        auto defineFlag = [&](const char* name, ImGuiTableFlags value) {
            JS_DefineProperty(cx, obj, name, static_cast<uint32_t>(value), JSPROP_ENUMERATE | JSPROP_READONLY);
        };

        defineFlag("None", ImGuiTableFlags_None);
        defineFlag("Resizable", ImGuiTableFlags_Resizable);
        defineFlag("Reorderable", ImGuiTableFlags_Reorderable);
        defineFlag("Hideable", ImGuiTableFlags_Hideable);
        defineFlag("Sortable", ImGuiTableFlags_Sortable);
        defineFlag("NoSavedSettings", ImGuiTableFlags_NoSavedSettings);
        defineFlag("ContextMenuInBody", ImGuiTableFlags_ContextMenuInBody);
        defineFlag("RowBg", ImGuiTableFlags_RowBg);
        defineFlag("BordersInnerH", ImGuiTableFlags_BordersInnerH);
        defineFlag("BordersOuterH", ImGuiTableFlags_BordersOuterH);
        defineFlag("BordersInnerV", ImGuiTableFlags_BordersInnerV);
        defineFlag("BordersOuterV", ImGuiTableFlags_BordersOuterV);
        defineFlag("BordersH", ImGuiTableFlags_BordersH);
        defineFlag("BordersV", ImGuiTableFlags_BordersV);
        defineFlag("BordersInner", ImGuiTableFlags_BordersInner);
        defineFlag("BordersOuter", ImGuiTableFlags_BordersOuter);
        defineFlag("Borders", ImGuiTableFlags_Borders);
        defineFlag("NoBordersInBody", ImGuiTableFlags_NoBordersInBody);
        defineFlag("NoBordersInBodyUntilResize", ImGuiTableFlags_NoBordersInBodyUntilResize);
        defineFlag("SizingFixedFit", ImGuiTableFlags_SizingFixedFit);
        defineFlag("SizingFixedSame", ImGuiTableFlags_SizingFixedSame);
        defineFlag("SizingStretchProp", ImGuiTableFlags_SizingStretchProp);
        defineFlag("SizingStretchSame", ImGuiTableFlags_SizingStretchSame);
        defineFlag("NoHostExtendX", ImGuiTableFlags_NoHostExtendX);
        defineFlag("NoHostExtendY", ImGuiTableFlags_NoHostExtendY);
        defineFlag("NoKeepColumnsVisible", ImGuiTableFlags_NoKeepColumnsVisible);
        defineFlag("PreciseWidths", ImGuiTableFlags_PreciseWidths);
        defineFlag("NoClip", ImGuiTableFlags_NoClip);
        defineFlag("PadOuterX", ImGuiTableFlags_PadOuterX);
        defineFlag("NoPadOuterX", ImGuiTableFlags_NoPadOuterX);
        defineFlag("NoPadInnerX", ImGuiTableFlags_NoPadInnerX);
        defineFlag("ScrollX", ImGuiTableFlags_ScrollX);
        defineFlag("ScrollY", ImGuiTableFlags_ScrollY);
        defineFlag("SortMulti", ImGuiTableFlags_SortMulti);
        defineFlag("SortTristate", ImGuiTableFlags_SortTristate);

        JS_DefineProperty(cx, global, "UITableFlags", obj, JSPROP_ENUMERATE | JSPROP_READONLY);
    }

    static void DefineUITableColumnFlags(JSContext* cx, const JS::RootedObject& global)
    {
        JS::RootedObject obj(cx, JS_NewPlainObject(cx));
        if (!obj) return;

        auto defineFlag = [&](const char* name, ImGuiTableColumnFlags value) {
            JS_DefineProperty(cx, obj, name, static_cast<uint32_t>(value), JSPROP_ENUMERATE | JSPROP_READONLY);
        };

        defineFlag("None", ImGuiTableColumnFlags_None);
        defineFlag("Disabled", ImGuiTableColumnFlags_Disabled);
        defineFlag("DefaultHide", ImGuiTableColumnFlags_DefaultHide);
        defineFlag("DefaultSort", ImGuiTableColumnFlags_DefaultSort);
        defineFlag("WidthStretch", ImGuiTableColumnFlags_WidthStretch);
        defineFlag("WidthFixed", ImGuiTableColumnFlags_WidthFixed);
        defineFlag("NoResize", ImGuiTableColumnFlags_NoResize);
        defineFlag("NoClip", ImGuiTableColumnFlags_NoClip);
        defineFlag("NoSort", ImGuiTableColumnFlags_NoSort);
        defineFlag("NoSortAscending", ImGuiTableColumnFlags_NoSortAscending);
        defineFlag("NoSortDescending", ImGuiTableColumnFlags_NoSortDescending);
        defineFlag("NoHeaderLabel", ImGuiTableColumnFlags_NoHeaderLabel);
        defineFlag("NoHeaderWidth", ImGuiTableColumnFlags_NoHeaderWidth);
        defineFlag("PreferSortAscending", ImGuiTableColumnFlags_PreferSortAscending);
        defineFlag("PreferSortDescending", ImGuiTableColumnFlags_PreferSortDescending);
        defineFlag("IndentEnable", ImGuiTableColumnFlags_IndentEnable);
        defineFlag("IndentDisable", ImGuiTableColumnFlags_IndentDisable);

        JS_DefineProperty(cx, global, "UITableColumnFlags", obj, JSPROP_ENUMERATE | JSPROP_READONLY);
    }

    void UITable::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties,
                                   Methods, StaticProperties, StaticMethods)};

        DefineUITableFlags(cx, global);
        DefineUITableColumnFlags(cx, global);
    }
}

