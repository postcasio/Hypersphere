#define HS_TPL_STRUCT_NAME HS_CONCAT3(UI, HS_TPL_TYPE, Field)
#define HS_TPL_STRUCT_NAME_STR STR(HS_TPL_STRUCT_NAME)

namespace HS::Script::Api::UI
{
    struct HS_TPL_STRUCT_NAME
    {
        struct Data
        {
            string Id = "";
            // value can be either a wrapper object (e.g. Vec2) or a function returning one.
            JS::Heap<JS::Value> Value{JS::UndefinedValue()};
            HS_TPL_COMPONENT_TYPE Min = 0u;
            HS_TPL_COMPONENT_TYPE Max = UINT_MAX;
            HS_TPL_COMPONENT_TYPE Step = 1u;
            JS::Heap<JSObject*> OnChangeCb{nullptr};
            bool Drag = false;
            // Optional width for layout (0 = unset)
            float Width = 0.0f;
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        static void Finalize(JS::GCContext* gcx, JSObject* obj);

        static void Trace(JSTracer* trc, JSObject* obj);

        static constexpr JSClassOps ClassOps = {
            .finalize = Finalize,
            .trace = Trace
        };

        static constexpr JSClass Clasp = {
            .name = HS_TPL_STRUCT_NAME_STR,
            .flags = JSCLASS_HAS_RESERVED_SLOTS(SlotCount),
            .cOps = &ClassOps
        };

        static inline JS::PersistentRootedObject Proto{};

        static HS_TPL_STRUCT_NAME* FromObject(JSObject* obj)
        {
            return reinterpret_cast<HS_TPL_STRUCT_NAME*>(obj);
        }

        static JSObject* AsObject(HS_TPL_STRUCT_NAME* custom)
        {
            return reinterpret_cast<JSObject*>(custom);
        }

        Data* GetData()
        {
            return static_cast<Data*>(JS::GetReservedSlot(AsObject(this), DataSlot).toPrivate());
        }

        void SetData(Data* data)
        {
            JS::SetReservedSlot(AsObject(this), DataSlot, JS::PrivateValue(data));
        }

        static HS_TPL_STRUCT_NAME* Create(JSContext* cx);
        static HS_TPL_STRUCT_NAME* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool ParseOptions(JSContext* cx, JS::HandleValue arg, JS::Heap<JS::Value>& outValueHeap, string& outId,
                                 HS_TPL_COMPONENT_TYPE& outMin, HS_TPL_COMPONENT_TYPE& outMax,
                                 HS_TPL_COMPONENT_TYPE& outStep, JS::Heap<JSObject*>& outOnChange, bool& outDrag,
                                 float& outWidth, string& outError);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetValue(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetValue(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetMin(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetMin(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMax(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetMax(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetStep(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetStep(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetDrag(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDrag(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("value", JSGetValue, JSSetValue, JSPROP_ENUMERATE),
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PSGS("width", JSGetWidth, JSSetWidth, JSPROP_ENUMERATE),
            JS_PSGS("min", JSGetMin, JSSetMin, JSPROP_ENUMERATE),
            JS_PSGS("max", JSGetMax, JSSetMax, JSPROP_ENUMERATE),
            JS_PSGS("step", JSGetStep, JSSetStep, JSPROP_ENUMERATE),
            JS_PSGS("drag", JSGetDrag, JSSetDrag, JSPROP_ENUMERATE),
            JS_PSGS("onChange", JSGetOnChange, JSSetOnChange, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

#undef HS_TPL_STRUCT_NAME
