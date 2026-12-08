#ifndef SCENARIO_SCENARIO_OBJECT_NAME_TYPES_H
#define SCENARIO_SCENARIO_OBJECT_NAME_TYPES_H

#include "objects/object_type_enums.h"

struct s_scenario_object_name
{
    char name[32];
    c_odst_tag_object_type<short> object_type;
    short placement_index;
};

typedef char s_scenario_object_name_size_assert[(sizeof(s_scenario_object_name) == 0x24) ? 1 : -1];

#endif // SCENARIO_SCENARIO_OBJECT_NAME_TYPES_H
