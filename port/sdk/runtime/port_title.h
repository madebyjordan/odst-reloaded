// port/sdk/runtime/port_title.h: the identity of the title this port runs, in one place. Every SDK file that needs
// the title id (content package directories, the SPA resource section, Live title servers, invites, the disc
// volume serial) takes it from here.
//
// Halo 3: ODST, Disc 1 (Campaign): atlas_cache_release.exe, 13895.09.04.27.2201.atlas_relea, XDK 2.0.7978.3.
// Title and media id read from the XEX execution-id header of local/odst/default.xex (Phase 0,
// local/odst/phase0_report.md).
#ifndef PORT_TITLE_H
#define PORT_TITLE_H

#define PORT_TITLE_ID 0x4D530877u       // Halo 3: ODST
#define PORT_TITLE_ID_TEXT "4D530877"   // PORT_TITLE_ID in upper-case hexadecimal (XEX resource and SPA names)
#define PORT_MEDIA_ID 0x2299898Fu       // ODST Disc 1 (Campaign)
#define PORT_DISC_NUMBER 1u
#define PORT_DISC_COUNT 1u              // the XEX says "disc 1 of 1": Disc 2 (Halo 3 multiplayer) is another title

// Halo 3 itself, for the content the ODST discs carry for it (the Mythic map pack SPA on Disc 2, which Halo 3 reads).
#define PORT_HALO3_TITLE_ID 0x4D5307E6u
#define PORT_HALO3_TITLE_ID_TEXT "4D5307E6"

#endif
