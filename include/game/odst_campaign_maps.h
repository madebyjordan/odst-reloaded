#ifndef GAME_ODST_CAMPAIGN_MAPS_H
#define GAME_ODST_CAMPAIGN_MAPS_H

// Halo 3: ODST's first campaign map, which the loader prefetches from the main menu and which the campaign setup
// defaults to (Halo 3's was levels\solo\005_intro, map id 0xbbd).
//   loading_get_campaign_map (ODST 0x82094488): li r11,1; li r10,0x1004 as the default campaign / map id.
//   loading_get_next_scenario_path (ODST 0x823745e0): 'levels\atlas\c100\c100' (0x82048f60), cmpwi map,0x1004.
#define k_campaign_intro_scenario_path "levels\\atlas\\c100\\c100"
enum
{
    k_campaign_intro_campaign_id = 1,
    k_campaign_intro_map_id = 0x1004,
};

#endif // GAME_ODST_CAMPAIGN_MAPS_H
