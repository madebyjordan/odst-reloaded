#ifndef HS_HS_ODST_TRANSLATION_H
#define HS_HS_ODST_TRANSLATION_H

// Halo 3: ODST scenarios number their scripts against ODST's HaloScript tables: 1688 functions, 1327 external
// globals, and value types with primary/secondary skull inserted at 65/66. The engine keeps Halo 3's tables and
// type numbering; hs_odst_translate_scenario rewrites a freshly loaded scenario's script data into them
// (port/probe/extra/hs_odst_translation.cpp, tables from port/tools/odstdelta/hs/gen.py).

#include "hs/hs_function_definition.h"
#include "hs/hs_odst_tables.inc"

// Same layout as hs_function_definition, with room for the formal parameters.
struct s_hs_odst_function_stub
{
    short return_type;
    unsigned short flags;
    hs_evaluate_function_definition evaluate;
    void *parse;
    short formal_parameter_count;
    short formal_parameters[HS_ODST_STUB_PARAMETER_MAX];
};

extern const s_hs_odst_function_stub hs_odst_function_stubs[HS_ODST_STUB_COUNT];

struct scenario;
void hs_odst_translate_scenario(scenario *scenario);

#endif // HS_HS_ODST_TRANSLATION_H
