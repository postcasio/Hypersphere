#pragma once

namespace HS::Script::Api::UI
{
    class UIUtils
    {
    public:
        static float TableFullRowBegin();
        static void TableFullRowEnd(float restore_x);
    };
}
