#ifndef PORT_DATA_STRING_ID_MAP_H
#define PORT_DATA_STRING_ID_MAP_H

#include <stdint.h>

#ifndef PORT_MS_ABI
#include "../sdk/runtime/port_abi.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Halo 3: ODST string ids in Halo 3's numbering.
 *
 * Halo 3 code compares tag string ids with compiled-in constants: namespace set in bits 16-23, index within the set in
 * the low 16 bits. An ODST cache numbers the same strings differently (larger, reordered sets), so the loader renumbers
 * them: port_string_id_map_build reads the cache's string table (its index and text, as the file stores them) and maps
 * every ODST string id whose text Halo 3 knows (its sets and the set-0 strings all its caches share,
 * string_id_h3_table.inc) to Halo 3's id. Unknown strings use set 0. The first 0x8000 table entries retain
 * 0x8000 + their table index. Larger campaign caches use the unused 0x4000..0x7fff range for the rest.
 *
 * port_cache_swap_tags renumbers every StringId field it converts while a map is installed; script data goes through
 * port_string_id_translate (hs_odst_translation.cpp).
 */
int PORT_MS_ABI port_string_id_map_build(const void *indices_be, uint32_t count, const char *text, uint32_t text_size);
void PORT_MS_ABI port_string_id_map_clear(void);
uint32_t PORT_MS_ABI port_string_id_translate(uint32_t odst_string_id);
uint32_t PORT_MS_ABI port_string_id_from_name(const char *name);

/* Counts from the last build: strings, those Halo 3 knows. */
void PORT_MS_ABI port_string_id_map_stats(uint32_t *count, uint32_t *known);

#ifdef __cplusplus
}
#endif

#endif
