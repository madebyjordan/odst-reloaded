// Single source of truth for the current PC release version and its launch MOTD popup card.
// Shown once per version on interactive main-menu launch (set ODST_SHOW_UPDATE_TOAST=1 to preview again,
// or 0 to suppress).
#pragma once

#define PORT_RELEASE_VERSION "v0.1.0"
#define PORT_RELEASE_MOTD_HEADER "HALO 3: ODST"
#define PORT_RELEASE_MOTD_SUBTITLE "RELEASE NOTES"

typedef struct {
    const char *heading;
    const char *detail;
} port_release_note_item;

static const port_release_note_item k_port_release_notes[] = {
    { "Modern Display & Performance",
      "Uncapped frame rates, high-resolution and ultrawide support, FXAA/SMAA anti-aliasing, and aspect ratio options." },
    { "HD Assets & Visuals",
      "Enable HD Assets for crisp high-resolution fonts, logos, and on-screen keyboard and mouse prompts at up to 4K." },
    { "Controls & Input",
      "Full Mouse & Keyboard support alongside gamepads, with customizable bindings, sensitivity, and rumble under Game Controls." },
    { "Campaign, Firefight & Co-op",
      "Play Campaign and Firefight solo or with friends over LAN, System Link, and online matchmaking." },
};
