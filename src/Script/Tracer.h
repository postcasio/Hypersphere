#pragma once

#include "JSEngine.h"
#include "../HS.h"

namespace HS::Script
{
    class Tracer
    {
    public:
        explicit Tracer(JSTracer* tracer) : m_Tracer(tracer) {}
        ~Tracer() = default;

        template <typename T>
        void TraceEdge(JS::Heap<T>* heapThing, string name)
        {
            JS::TraceEdge(m_Tracer, heapThing, name.c_str());
        }

    private:
        JSTracer* m_Tracer{};
    };
}