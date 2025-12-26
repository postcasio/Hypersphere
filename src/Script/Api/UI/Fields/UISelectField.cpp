#include "./UISelectField.h"
#include <string>
#include <utility>
#include <vector>
#include <js/Array.h>
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../../JSHelper2.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <js/Equality.h>
#include "../../../../Application.h"

namespace HS::Script::Api::UI
{
    void UISelectField::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UISelectField::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnChangeIndexCb)
        {
            JS::TraceEdge(trc, &data->OnChangeIndexCb, "UISelectField::OnChangeIndexCb");
        }
        if (data->OnChangeValueCb)
        {
            JS::TraceEdge(trc, &data->OnChangeValueCb, "UISelectField::OnChangeValueCb");
        }
        // Trace stored JS values for options so GC keeps them alive
        for (auto &opt : data->Options)
        {
            if (!opt.first.isUndefined())
            {
                JS::TraceEdge(trc, &opt.first, "UISelectField::OptionValue");
            }
        }
        // Trace optional stored Value so GC keeps referenced objects alive (functions)
        if (!data->Value.isUndefined())
        {
            JS::TraceEdge(trc, &data->Value, "UISelectField::Value");
        }
    }

    UISelectField* UISelectField::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        auto* inst = Create(cx, obj);

        return inst;
    }

    UISelectField* UISelectField::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UISelectField::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);

        data->Id = "";
        data->Options.clear();
        data->SelectedIndex = -1;
        data->OnChangeIndexCb = JS::Heap<JSObject*>{nullptr};
        data->OnChangeValueCb = JS::Heap<JSObject*>{nullptr};
        data->Width = 0.0f;
        data->Value = JS::Heap<JS::Value>{JS::UndefinedValue()};

        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, vector<std::pair<JS::Heap<JS::Value>, string>>& outOptions,
                             int& outSelectedIndex, string& outId, JS::Heap<JSObject*>& outOnChangeIndex, JS::Heap<JSObject*>& outOnChangeValue, float& outWidth, JS::Heap<JS::Value>& outValue, string& outError)
    {
        outOptions.clear();
        outSelectedIndex = -1;
        outId.clear();
        outOnChangeIndex = JS::Heap<JSObject*>{nullptr};
        outOnChangeValue = JS::Heap<JSObject*>{nullptr};
        outWidth = 0.0f;
        outValue = JS::Heap<JS::Value>{JS::UndefinedValue()};
        // Width will be parsed by caller if needed; leave default unless provided
        // (we don't have a reference to Data here, so caller fills Data.Width separately)
        outError.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        if (!JSHelper2::ReadPropString(cx, opts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }

        // Read options: allow array of strings (back-compat) or array of [value, label] pairs
        JS::RootedValue vOpts(cx);
        if (!JS_GetProperty(cx, opts, "options", &vOpts) || !vOpts.isObject())
        {
            outError = "options is required and must be an array";
            return false;
        }

        JS::RootedObject optsArr(cx, &vOpts.toObject());
        uint32_t len = 0;
        if (!JS::GetArrayLength(cx, optsArr, &len))
        {
            outError = "options must be an array";
            return false;
        }

        outOptions.reserve(len);
        for (uint32_t i = 0; i < len; ++i)
        {
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, optsArr, i, &elem))
            {
                outError = "failed to read option element";
                return false;
            }

            // If element is a string -> label only, value = label (string value)
            if (elem.isString())
            {
                JS::RootedString s(cx, elem.toString());
                JS::RootedValue val(cx, JS::StringValue(s));
                std::string label;
                JS::RootedValue tmpVal(cx, JS::StringValue(s));
                if (!JSHelper2::ReadString(cx, tmpVal, label))
                {
                    outError = "failed to read option label";
                    return false;
                }
                outOptions.emplace_back(JS::Heap<JS::Value>{val}, label);
                continue;
            }

            // If element is object/array: expect [value, label]
            if (elem.isObject())
            {
                JS::RootedObject elemObj(cx, &elem.toObject());

                // If it's an array-like with length >=2, read index 0 and 1
                uint32_t subLen = 0;
                if (JS::GetArrayLength(cx, elemObj, &subLen) && subLen >= 2)
                {
                    JS::RootedValue val(cx);
                    JS::RootedValue labelVal(cx);
                    if (!JS_GetElement(cx, elemObj, 0, &val) || !JS_GetElement(cx, elemObj, 1, &labelVal))
                    {
                        outError = "invalid option tuple";
                        return false;
                    }
                    if (!labelVal.isString())
                    {
                        outError = "option label must be a string";
                        return false;
                    }
                    std::string label;
                    JS::RootedValue tmpLabelVal(cx, labelVal);
                    if (!JSHelper2::ReadString(cx, tmpLabelVal, label))
                    {
                        outError = "failed to read option label";
                        return false;
                    }
                    outOptions.emplace_back(JS::Heap<JS::Value>{val}, label);
                    continue;
                }

                // If it's an object with {value, label} properties
                JS::RootedValue tmpVal(cx);
                JS::RootedValue tmpLabel(cx);
                bool hasVal = JS_GetProperty(cx, elemObj, "value", &tmpVal) && !tmpVal.isUndefined();
                bool hasLabel = JS_GetProperty(cx, elemObj, "label", &tmpLabel) && tmpLabel.isString();
                if (hasVal && hasLabel)
                {
                    std::string label;
                    JS::RootedValue tmpLabelVal(cx, tmpLabel);
                    if (!JSHelper2::ReadString(cx, tmpLabelVal, label))
                    {
                        outError = "failed to read option label";
                        return false;
                    }
                    outOptions.emplace_back(JS::Heap<JS::Value>{tmpVal}, label);
                    continue;
                }
            }

            outError = "options must be array of strings or tuples [value, label]";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalInt32(cx, opts, "selectedIndex", outSelectedIndex))
        {
            outError = "selectedIndex must be a number";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onChangeIndex", outOnChangeIndex))
        {
            outError = "onChangeIndex must be a function";
            return false;
        }

        // optional value-based onChange
        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onChange", outOnChangeValue))
        {
            outError = "onChange must be a function";
            return false;
        }

        // optional width can be a float
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "width", outWidth))
        {
            outError = "width must be a number";
            return false;
        }

        // optional value: either a callable or a value; accept undefined/null as empty
        JS::RootedValue tmpValue(cx);
        if (JS_GetProperty(cx, opts, "value", &tmpValue))
        {
            if ((tmpValue.isObject() && JS::IsCallable(&tmpValue.toObject())) || tmpValue.isString() || tmpValue.isNumber() || tmpValue.isBoolean() || tmpValue.isNull() || tmpValue.isUndefined())
            {
                outValue = JS::Heap<JS::Value>{tmpValue};
            }
            else
            {
                outError = "value must be a string, number, boolean, null, undefined, or a function";
                return false;
            }
        }

        // If a value was provided, resolve it (call it if callable) and try to find
        // a matching option by strict equality. If found, override outSelectedIndex
        // with the matching option index. If not found, set to -1.
        if (!outValue.isUndefined())
        {
            JS::RootedValue storedVal(cx, outValue);
            JS::RootedValue resolved(cx);
            // ResolveValue will report exceptions to JS if it fails
            if (!JSHelper2::ResolveValue(cx, storedVal, &resolved))
            {
                return false;
            }

            int foundIndex = -1;
            for (size_t i = 0; i < outOptions.size(); ++i)
            {
                JS::RootedValue optVal(cx);
                optVal.set(outOptions[i].first);
                bool equal = false;
                if (JS::StrictlyEqual(cx, optVal, resolved, &equal) && equal)
                {
                    foundIndex = static_cast<int>(i);
                    break;
                }
            }

            outSelectedIndex = foundIndex;
        }

        return true;
    }

    bool UISelectField::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UISelectField::Clasp, args))));

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;
            if (!ParseOptions(cx, v, data->Options, data->SelectedIndex, data->Id, data->OnChangeIndexCb, data->OnChangeValueCb, data->Width, data->Value, parseError))
            {
                JS_ReportErrorUTF8(cx, "UISelectField: %s", parseError.c_str());
                return false;
            }

        }
        else
        {
            JS_ReportErrorUTF8(cx, "UISelectField: options argument is required");
            return false;
        }

        data->SelectedIndex = glm::clamp(data->SelectedIndex, 0, static_cast<i32>(data->Options.size() - 1));

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UISelectField::JSGetOptions(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        // Build a vector of labels and use helper to create JS array
        vector<string> labels;
        labels.reserve(data->Options.size());
        for (auto &opt : data->Options)
        {
            labels.push_back(opt.second);
        }

        JS::RootedObject arr(cx, JSHelper2::CreateStringArray(cx, labels));

        args.rval().setObject(*arr);
        return true;
    }

    bool UISelectField::JSSetOptions(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        // Expect a single argument: an array of option pairs (either [value, label] or {value, label})
        JS::RootedValue arg(cx, args.get(0));

        if (!arg.isObject())
        {
            JS_ReportErrorUTF8(cx, "UISelectField: options must be an array of option pairs");
            return false;
        }

        JS::RootedObject arr(cx, &arg.toObject());
        uint32_t len = 0;
        if (!JS::GetArrayLength(cx, arr, &len))
        {
            JS_ReportErrorUTF8(cx, "UISelectField: options must be an array");
            return false;
        }

        vector<std::pair<JS::Heap<JS::Value>, string>> newOptions;
        newOptions.reserve(len);

        for (uint32_t i = 0; i < len; ++i)
        {
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, arr, i, &elem))
            {
                JS_ReportErrorUTF8(cx, "UISelectField: failed to read option element");
                return false;
            }

            if (!elem.isObject())
            {
                JS_ReportErrorUTF8(cx, "UISelectField: each option must be an array [value, label] or an object {value, label}");
                return false;
            }

            JS::RootedObject elemObj(cx, &elem.toObject());

            // Array form: [value, label]
            uint32_t subLen = 0;
            if (JS::GetArrayLength(cx, elemObj, &subLen) && subLen >= 2)
            {
                JS::RootedValue val(cx);
                JS::RootedValue labelVal(cx);
                if (!JS_GetElement(cx, elemObj, 0, &val) || !JS_GetElement(cx, elemObj, 1, &labelVal))
                {
                    JS_ReportErrorUTF8(cx, "UISelectField: invalid option tuple");
                    return false;
                }

                if (!labelVal.isString())
                {
                    JS_ReportErrorUTF8(cx, "UISelectField: option label must be a string");
                    return false;
                }

                string label;
                JS::RootedValue tmpLabelVal(cx, labelVal);
                if (!JSHelper2::ReadString(cx, tmpLabelVal, label))
                {
                    JS_ReportErrorUTF8(cx, "UISelectField: failed to read option label");
                    return false;
                }

                newOptions.emplace_back(JS::Heap<JS::Value>{val}, label);
                continue;
            }
        }

        data->Options = std::move(newOptions);
        data->SelectedIndex = glm::clamp(data->SelectedIndex, 0, static_cast<i32>(data->Options.size() - 1));

        args.rval().setUndefined();
        return true;
    }

    bool UISelectField::JSGetSelectedIndex(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setInt32(data->SelectedIndex);
        return true;
    }

    bool UISelectField::JSSetSelectedIndex(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgInt32(cx, args, 0, data->SelectedIndex))
        {
            JS_ReportErrorUTF8(cx, "selectedIndex must be a number");
            return false;
        }

        data->SelectedIndex = glm::clamp(data->SelectedIndex, 0, static_cast<i32>(data->Options.size() - 1));

        args.rval().setUndefined();
        return true;
    }

    bool UISelectField::JSGetOnChangeIndex(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnChangeIndexCb)
        {
            args.rval().setObject(*data->OnChangeIndexCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UISelectField::JSSetOnChangeIndex(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnChangeIndexCb))
        {
            JS_ReportErrorUTF8(cx, "onChangeIndex must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UISelectField::JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnChangeValueCb)
        {
            args.rval().setObject(*data->OnChangeValueCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UISelectField::JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnChangeValueCb))
        {
            JS_ReportErrorUTF8(cx, "onChange must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UISelectField::JSGetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedValue outVal(cx);
        if (data->SelectedIndex >= 0 && data->SelectedIndex < static_cast<i32>(data->Options.size()))
        {
            outVal.set(data->Options[data->SelectedIndex].first);
        }
        else
        {
            outVal.setUndefined();
        }

        args.rval().set(outVal);
        return true;
    }

    bool UISelectField::JSSetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedValue v(cx, args.get(0));

        // Find the first option whose value strictly equals the provided value
        int foundIndex = -1;
        for (int i = 0; i < static_cast<int>(data->Options.size()); ++i)
        {
            JS::RootedValue optVal(cx);
            optVal.set(data->Options[i].first);
            // Use strict equality comparison provided by the JS API
            bool found = false;
            if (JS::StrictlyEqual(cx, optVal, v, &found) && found)
            {
                foundIndex = i;
                break;
            }
        }

        data->SelectedIndex = foundIndex;

        args.rval().setUndefined();
        return true;
    }

    bool UISelectField::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Id));
        return true;
    }

    bool UISelectField::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->Options.empty())
        {
            ImGui::TextDisabled("(no options)");
            args.rval().setUndefined();
            return true;
        }

        // If a stored Value exists, resolve it and update SelectedIndex silently
        if (!data->Value.isUndefined())
        {
            JS::RootedValue storedVal(cx, data->Value);
            JS::RootedValue resolved(cx);
            if (!JSHelper2::ResolveValue(cx, storedVal, &resolved))
            {
                return false; // ResolveValue reports exceptions
            }

            // Find matching option by strict equality with resolved
            int resolvedIndex = -1;
            for (int i = 0; i < static_cast<int>(data->Options.size()); ++i)
            {
                JS::RootedValue optVal(cx);
                optVal.set(data->Options[i].first);
                bool found = false;
                if (JS::StrictlyEqual(cx, optVal, resolved, &found) && found)
                {
                    resolvedIndex = i;
                    break;
                }
            }

            if (resolvedIndex != -1)
            {
                // Update selected index silently (do not call onChange callbacks)
                data->SelectedIndex = resolvedIndex;
            }
        }

        // Build a vector of const char* for ImGui using the labels
        vector<const char*> items;
        items.reserve(data->Options.size());
        for (auto& opt : data->Options) items.push_back(opt.second.c_str());

        // If a width is set (> 0), apply it to the next item
        if (data->Width > 0.0f)
        {
            ImGui::SetNextItemWidth(data->Width);
        }

        const auto& style = ImGui::GetStyle();

        const auto bgColor = style.Colors[ImGuiCol_Button];
        const auto bgHoveredColor = style.Colors[ImGuiCol_ButtonHovered];
        const auto bgActiveColor = style.Colors[ImGuiCol_FrameBgActive];
        const auto borderColor = style.Colors[ImGuiCol_Border];

        const auto transparent = ImVec4{0, 0, 0, 0};
        ImGui::PushStyleColor(ImGuiCol_FrameBg, transparent);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, transparent);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, transparent);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, transparent);
        ImGui::PushStyleColor(ImGuiCol_Button, transparent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, transparent);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, transparent);
        ImGui::PushStyleColor(ImGuiCol_Border, transparent);
        // Disable ImGui's built-in border by setting frame border size to 0 so we can draw a custom one
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {style.FramePadding.x * 4.0f, style.FramePadding.y});
        // Keep the popup rounding from the current style and preserve window border size override
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        const auto colorPopCount = 8;
        const auto stylePopCount = 3;

        // Build a stable label for ImGui (label must outlive the call)
        std::string label = std::string("##") + data->Id;

        // Determine preview value (currently selected item)
        const char* preview = "";
        if (data->SelectedIndex >= 0 && data->SelectedIndex < static_cast<i32>(data->Options.size()))
        {
            preview = data->Options[data->SelectedIndex].second.c_str();
        }

        bool changed = false;

        // Get the current window draw list and split channels so we can render
        // the combo in a separate channel. We'll render the combo in channel 1,
        // draw a rectangle on the same channel covering the combo bounds, then
        // merge the channels back.
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        // Use ImDrawListSplitter instead of deprecated Channels* API so we can
        // safely manage channel splitting without relying on global draw_list state.
        ImDrawListSplitter splitter;
        splitter.Split(draw_list, 2);
        splitter.SetCurrentChannel(draw_list, 1);

        // Compute the rect for the main control (the combo button) before opening
        // the popup. GetCursorScreenPos returns the top-left of the next item.
        ImVec2 ctrl_min = ImGui::GetCursorScreenPos();
        float ctrl_width = (data->Width > 0.0f) ? data->Width : ImGui::CalcItemWidth();
        float ctrl_height = ImGui::GetFrameHeight();
        ImVec2 ctrl_max = ImVec2(ctrl_min.x + ctrl_width, ctrl_min.y + ctrl_height);

        float borderThickness = 1.0f;
        // Draw a subtle border shadow offset by 1px to the bottom-right using ImGuiCol_BorderShadow
        // Draw shadow before the main border so it appears underneath.
        ImVec4 borderShadowColor = style.Colors[ImGuiCol_BorderShadow];
        ImVec2 shadowOffset = ImVec2(1.0f, 1.0f);
        // Draw only over the main control rectangle (ctrl_min/ctrl_max) with full rounding.
        float rounding = ImGui::GetStyle().FrameRounding;
        ImDrawFlags roundingFlags = ImDrawFlags_RoundCornersAll;

        bool open = ImGui::BeginCombo(label.c_str(), preview, ImGuiComboFlags_PopupAlignLeft);

        // Note: Don't rely on GetItemRectSize() to determine the popup window's size.
        // The popup is a separate window; query that window's position/size while
        // the popup is open instead. Also create a popup-local splitter so we can
        // render popup background in one channel and popup contents in another.
        if (open)
        {
            // Get popup window rect (position + size) while it's the current window
            ImVec2 popup_min = ImGui::GetWindowPos();
            ImVec2 popup_size = ImGui::GetWindowSize();
            ImVec2 popup_max = ImVec2(popup_min.x + popup_size.x, popup_min.y + popup_size.y);

            // Indent the background/border rectangles by the frame padding so they don't touch the
            // popup window edges. We pushed WindowPadding earlier to style.FramePadding, so use
            // the same FramePadding value here to match content inset.
            ImVec2 pad = style.FramePadding;
            popup_min.x += pad.x / 2.0f;
            popup_min.y += pad.y / 2.0f;
            popup_max.x -= pad.x / 2.0f;
            popup_max.y -= pad.y / 2.0f;

            ImVec4 popupColor = bgActiveColor;
            ImVec4 popupBorderColor = borderColor;

            // Use the style's popup rounding and round all corners on the popup
            float popupRounding = style.PopupRounding;
            ImDrawFlags popupRoundingFlags = ImDrawFlags_RoundCornersAll;

            ImDrawList* popupDrawList = ImGui::GetWindowDrawList();

            // Create a splitter local to the popup draw list so we can control
            // layering inside the popup window. We'll draw the popup background
            // and border in channel 0, then render the selectable items in
            // channel 1 so items appear on top of the background.
            ImDrawListSplitter popupSplitter;
            popupSplitter.Split(popupDrawList, 2);

            // Channel 0: background and border
            popupSplitter.SetCurrentChannel(popupDrawList, 0);
            popupDrawList->AddRectFilled(popup_min, popup_max, ImGui::GetColorU32(popupColor), popupRounding, popupRoundingFlags);

            // reuse outer shadowOffset declared earlier
            ImVec2 shadow_min = ImVec2(ctrl_min.x + shadowOffset.x, ctrl_min.y + shadowOffset.y);
            ImVec2 shadow_max = ImVec2(ctrl_max.x + shadowOffset.x, ctrl_max.y + shadowOffset.y);
            draw_list->AddRect(shadow_min, shadow_max, ImGui::GetColorU32(borderShadowColor), rounding, 0, borderThickness);
            popupDrawList->AddRect(popup_min, popup_max, ImGui::GetColorU32(popupBorderColor), popupRounding, popupRoundingFlags,
                                   1.0f);

            // Channel 1: popup contents (selectables). Set current channel so
            // subsequent ImGui draw calls for widgets end up in this channel.
            popupSplitter.SetCurrentChannel(popupDrawList, 1);

            for (int i = 0; i < static_cast<int>(data->Options.size()); ++i)
            {
                const bool is_selected = (data->SelectedIndex == i);
                if (ImGui::Selectable(data->Options[i].second.c_str(), is_selected, ImGuiSelectableFlags_NoPadWithHalfSpacing))
                {
                    if (data->SelectedIndex != i)
                    {
                        data->SelectedIndex = i;
                        changed = true;
                    }
                }
                if (is_selected)
                {
                    ImGui::SetItemDefaultFocus();
                }
            }

            // Merge the popup splitter so the popup draw list is back to normal
            popupSplitter.Merge(popupDrawList);

            ImGui::EndCombo();
        }

        // Capture the main-control hover/active state using the precomputed rect.
        // Use IsMouseHoveringRect so the state is tied to the control area rather
        // than the popup area which can be reported as hovered when open.
        bool itemHovered = ImGui::IsMouseHoveringRect(ctrl_min, ctrl_max);
        bool itemActive = ImGui::IsItemActive() || (ImGui::IsMouseDown(0) && itemHovered);

        ImGui::PopStyleColor(colorPopCount);
        ImGui::PopStyleVar(stylePopCount);

        // Restore to the first channel using splitter
        splitter.SetCurrentChannel(draw_list, 0);

        // Draw a rectangle covering the combo bounds in the same channel
        // Choose color based on the combo state: active > hovered > normal
        ImVec4 color = bgColor;
        if (open || itemActive)
        {
            color = bgActiveColor;
        }
        else if (itemHovered)
        {
            color = bgHoveredColor;
        }



        draw_list->AddRectFilled(ctrl_min, ctrl_max, ImGui::GetColorU32(color), rounding, roundingFlags);

        // Draw a custom border on top of the filled rect. Use the style's border color
        // (we set FrameBorderSize to 0 to suppress ImGui's default border rendering)

        ImVec2 shadow_min = ImVec2(ctrl_min.x + shadowOffset.x, ctrl_min.y + shadowOffset.y);
        ImVec2 shadow_max = ImVec2(ctrl_max.x + shadowOffset.x, ctrl_max.y + shadowOffset.y);
        draw_list->AddRect(shadow_min, shadow_max, ImGui::GetColorU32(borderShadowColor), rounding, 0, borderThickness);
        draw_list->AddRect(ctrl_min, ctrl_max, ImGui::GetColorU32(borderColor), rounding, 0, borderThickness);


        // Merge using the splitter instance
        splitter.Merge(draw_list);

        if (changed)
        {
            // First call index-based callback if present
            if (data->OnChangeIndexCb)
            {
                JS::RootedValueArray<1> argv(cx);
                argv[0].setInt32(data->SelectedIndex);
                JS::RootedValue rval(cx);

                if (!JSHelper2::CallFunction(cx, data->OnChangeIndexCb, argv, &rval))
                {
                    return false;
                }
            }

            // Then call value-based callback, passing the selected value
            if (data->OnChangeValueCb)
            {
                // Fetch the selected value from options
                if (data->SelectedIndex >= 0 && data->SelectedIndex < static_cast<i32>(data->Options.size()))
                {
                    JS::RootedValueArray<1> argv(cx);
                    JS::RootedValue val(cx);
                    val.set(data->Options[data->SelectedIndex].first);
                    argv[0].set(val);
                    JS::RootedValue rval(cx);

                    if (!JSHelper2::CallFunction(cx, data->OnChangeValueCb, argv, &rval))
                    {
                        return false;
                    }
                }
            }
        }

        args.rval().setUndefined();
        return true;
    }

    void UISelectField::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
