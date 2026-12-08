#include "hd_font.h"

// The game can be launched directly, including from network shares on Windows.
static const uint8_t conduit[] = {
#embed "../../data/fonts/halo3.otf"
};
static const uint8_t tvnord[] = {
#embed "../../data/fonts/halo3_tvnord.otf"
};
static const uint8_t agency[] = {
#embed "../../data/fonts/halo3_agency.otf"
};

const uint8_t *port_hd_font_data(e_port_hd_font_family family, uint32_t *length)
{
    if (family == PORT_HD_FONT_CONDUIT) {
        *length = sizeof(conduit);
        return conduit;
    }
    if (family == PORT_HD_FONT_TVNORD) {
        *length = sizeof(tvnord);
        return tvnord;
    }
    if (family == PORT_HD_FONT_AGENCY) {
        *length = sizeof(agency);
        return agency;
    }
    *length = 0;
    return 0;
}
