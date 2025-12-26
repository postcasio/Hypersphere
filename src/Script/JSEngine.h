#pragma once

#ifdef DEBUG
#define JSENGINE_PREV_DEBUG
#undef DEBUG
#endif

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#pragma clang diagnostic ignored "-Wunknown-warning-option"

#include <jsapi.h>
#include <js/Exception.h>
#include <js/Modules.h>
#include <js/Conversions.h>
#include <js/Class.h>
#include <js/CompilationAndEvaluation.h>
#include <jsfriendapi.h>
#include <js/PropertySpec.h>
#include <js/PropertyDescriptor.h>
#include <js/PropertyAndElement.h>
#include <js/TracingAPI.h>
#include <js/RootingAPI.h>

#pragma clang diagnostic pop

#ifdef JSENGINE_PREV_DEBUG
#define DEBUG
#undef JSENGINE_PREV_DEBUG
#endif

#define SCRIPT_OBJECT(className) \
        static void Finalize(JS::GCContext* gcx, JSObject* obj); \
\
        static void Trace(JSTracer* trc, JSObject* obj); \
\
        static constexpr JSClassOps ClassOps = { \
            .finalize = Finalize, \
            .trace = Trace \
        }; \
\
        static constexpr JSClass Clasp = { \
            .name = #className, \
            .flags = JSCLASS_HAS_RESERVED_SLOTS(SlotCount), \
            .cOps = &ClassOps \
        }; \
\
        static inline JS::PersistentRootedObject Proto{}; \
\
        static className* FromObject(JSObject* obj) \
        { \
            return reinterpret_cast<className*>(obj); \
        } \
\
        static JSObject* AsObject(className* custom) \
        { \
            return reinterpret_cast<JSObject*>(custom); \
        }

#define SCRIPT_DATA_METHODS(dataType) \
        dataType* GetData() \
        { \
                return static_cast<dataType*>(JS::GetReservedSlot(AsObject(this), DataSlot).toPrivate()); \
        } \
\
        void SetData(dataType* data) \
        { \
                JS::SetReservedSlot(AsObject(this), DataSlot, JS::PrivateValue(data)); \
        }