#ifndef CACHE_CACHE_FILES_WINDOWS_DEPENDENCIES_H
#define CACHE_CACHE_FILES_WINDOWS_DEPENDENCIES_H

#include "cache/cache_files_globals_types.h"
#include "cache/cache_file_runtime_globals.h"
// ODST (0x82032408, 7 x 16 bytes): one record per cache size class (s_cache_file_header::size_class), with the
// utility-drive slots that class may use and the slot size. Halo 3's was 5 x 12 bytes, keyed by scenario type.
struct cache_files_windows_range {
  long size_class;
  long minimum;
  long maximum;
  long value;
};
enum { k_cache_file_size_class_count = 7 };
static_assert(sizeof(cache_files_windows_range) == 0x10, "cache_files_windows_range (ODST 16-byte records)");
extern "C" const cache_files_windows_range k_cache_file_ranges[k_cache_file_size_class_count];
extern "C" void lruv_complete_request(int, int, int);

#endif // CACHE_CACHE_FILES_WINDOWS_DEPENDENCIES_H
