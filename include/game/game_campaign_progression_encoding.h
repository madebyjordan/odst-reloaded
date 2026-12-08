#ifndef GAME_GAME_CAMPAIGN_PROGRESSION_ENCODING_H
#define GAME_GAME_CAMPAIGN_PROGRESSION_ENCODING_H

class c_bitstream;
struct s_network_session_parameter_map_hub_return;

void game_options_encode_progression(c_bitstream *stream, const unsigned char (&progression)[0x80],
    const s_network_session_parameter_map_hub_return &hub_return);
bool game_options_decode_progression(c_bitstream *stream, unsigned char (&progression)[0x80],
    s_network_session_parameter_map_hub_return &hub_return);

#endif
