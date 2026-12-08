#ifndef CAMERA_CINEMATIC_TYPES_H
#define CAMERA_CINEMATIC_TYPES_H

#include <stddef.h>
#include "tag_files/tag_types.h"
#include "camera/cinematic_scene_reference_types.h"
enum e_cinematic_channel_type
{
    _cinematic_channel_letterbox,
    _cinematic_channel_briefing,
    _cinematic_channel_perspective,
    _cinematic_channel_bink_briefing,
    _cinematic_channel_cortana_effect
};

struct s_cinematic {
    int : 32;
    int : 32; // ODST: scenes expanded flags (TagTool Cinematic, Halo3ODST 0xb4)
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    short channel_type;
    short : 16;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    long tag_field;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    int : 32;
    s_tag_block scenes;
};
typedef char cinematic_channel_type_offset[(offsetof(s_cinematic, channel_type) == 0x2c) ? 1 : -1];
typedef char cinematic_tag_field_offset[(offsetof(s_cinematic, tag_field) == 0x68) ? 1 : -1];
typedef char cinematic_scenes_offset[(offsetof(s_cinematic, scenes) == 0x80) ? 1 : -1];

#endif // CAMERA_CINEMATIC_TYPES_H
