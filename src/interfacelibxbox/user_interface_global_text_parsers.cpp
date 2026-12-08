// interfacelibxbox/user_interface_global_text_parsers.obj: from the records 0x4e36e0 0x4e38d8 0x4e3a10 0x4e3a48 0x4e3aa8 0x4e3b08 0x4e3b68 0x4e3ed0 0x4e4000 0x4e4130 0x4e41a8 0x4e4228
// @flags /TP /O2 /Oc
#include "cseries/cseries_unicode.h"
#include "memory/static_arrays.h"
#include "shell/shell.h"
// @address 0x4e3a10 parse_empty_string
// @address 0x4e4130 parse_year
// @address 0x4e41a8 parse_time
// @address 0x4e4228 parse_short_time
// @address 0x4e36e0 user_interface_register_global_text_parsers
// @address 0x4e38d8 user_interface_unregister_global_text_parsers
// @address 0x4e3a48 ?parse_controller0_gamertag@@YA_NPAXPA_WJ@Z
// @address 0x4e3aa8 ?parse_controller1_gamertag@@YA_NPAXPA_WJ@Z
// @address 0x4e3b08 ?parse_controller2_gamertag@@YA_NPAXPA_WJ@Z
// @address 0x4e3b68 ?parse_controller3_gamertag@@YA_NPAXPA_WJ@Z
// @address 0x4e3ed0 ?parse_month_name@@YA_NPAXPA_WJ@Z
// @address 0x4e4000 ?parse_month@@YA_NPAXPA_WJ@Z
// @address 0x7c3508 g_html_comment_tag_parser
// @address 0x7c3514 g_html_line_break_tag_parser
#include "cseries/cseries.h"
#include "text/unicode.h"
#include "interface/game_tag_parser.h"
#include "interface/user_interface_html_text_parsers.h"
#include "interface/user_interface_text_parser.h"
#include "interface/user_interface_global_text_parsers.h"
#include "interface/user_interface_utilities.h"
#include "interface/controller_types.h"
#include "interface/controller_inline.h"
#include <time.h>

#if defined(HALO3_64BIT)
extern "C" unsigned int port_string_id_translate(unsigned int odst_string_id);
#endif

// ODST 0x825a6d10 registers these 23 parsers in this order (0x8284e6f0..0x8284e86c).
extern "C" void user_interface_register_global_text_parsers(void)
{
    g_parse_manager.register_parser(&g_html_comment_tag_parser, -1);
    g_parse_manager.register_parser(&g_html_line_break_tag_parser, -1);
    g_parse_manager.register_parser(&g_html_paragraph_tag_parser, -1);
    g_parse_manager.register_parser(&g_html_paragraph_close_tag_parser, -1);
    g_parse_manager.register_parser(&g_html_div_tag_parser, -1);
    g_parse_manager.register_parser(&g_html_div_close_tag_parser, -1);
    g_parse_manager.register_parser(&g_html_font_tag_parser, -1);
    g_parse_manager.register_parser(&g_html_font_close_tag_parser, -1);
    g_parse_manager.register_parser(&g_color_tag_parser, -1);
    g_parse_manager.register_parser(&g_color_close_tag_parser, -1);
    g_parse_manager.register_parser(&g_build_number_tag_parser, -1);
    g_parse_manager.register_parser(&g_version_number_tag_parser, -1);
    g_parse_manager.register_parser(&g_controller0_gamertag_tag_parser, -1);
    g_parse_manager.register_parser(&g_controller1_gamertag_tag_parser, -1);
    g_parse_manager.register_parser(&g_controller2_gamertag_tag_parser, -1);
    g_parse_manager.register_parser(&g_controller3_gamertag_tag_parser, -1);
    g_parse_manager.register_parser(&g_day_of_week_tag_parser, -1);
    g_parse_manager.register_parser(&g_day_tag_parser, -1);
    g_parse_manager.register_parser(&g_month_name_tag_parser, -1);
    g_parse_manager.register_parser(&g_month_tag_parser, -1);
    g_parse_manager.register_parser(&g_year_tag_parser, -1);
    g_parse_manager.register_parser(&g_time_hms_tag_parser, -1);
    g_parse_manager.register_parser(&g_time_hm_tag_parser, -1);
}

void user_interface_unregister_global_text_parsers(void)
{
    user_interface_text_parser_unregister(&g_html_comment_tag_parser, -1);
    user_interface_text_parser_unregister(&g_html_line_break_tag_parser, -1);
    user_interface_text_parser_unregister(&g_html_paragraph_tag_parser, -1);
    user_interface_text_parser_unregister(&g_html_paragraph_close_tag_parser, -1);
    user_interface_text_parser_unregister(&g_html_div_tag_parser, -1);
    user_interface_text_parser_unregister(&g_html_div_close_tag_parser, -1);
    user_interface_text_parser_unregister(&g_html_font_tag_parser, -1);
    user_interface_text_parser_unregister(&g_html_font_close_tag_parser, -1);
    user_interface_text_parser_unregister(&g_color_tag_parser, -1);
    user_interface_text_parser_unregister(&g_color_close_tag_parser, -1);
    user_interface_text_parser_unregister(&g_build_number_tag_parser, -1);
    user_interface_text_parser_unregister(&g_version_number_tag_parser, -1);
    user_interface_text_parser_unregister(&g_controller0_gamertag_tag_parser, -1);
    user_interface_text_parser_unregister(&g_controller1_gamertag_tag_parser, -1);
    user_interface_text_parser_unregister(&g_controller2_gamertag_tag_parser, -1);
    user_interface_text_parser_unregister(&g_controller3_gamertag_tag_parser, -1);
    user_interface_text_parser_unregister(&g_day_of_week_tag_parser, -1);
    user_interface_text_parser_unregister(&g_day_tag_parser, -1);
    user_interface_text_parser_unregister(&g_month_name_tag_parser, -1);
    user_interface_text_parser_unregister(&g_month_tag_parser, -1);
    user_interface_text_parser_unregister(&g_year_tag_parser, -1);
    user_interface_text_parser_unregister(&g_time_hms_tag_parser, -1);
    user_interface_text_parser_unregister(&g_time_hm_tag_parser, -1);
}


static bool parse_global_calendar_string(long string_id, wchar_t *buffer, long buffer_length)
{
    if (buffer_length <= 0)
        return false;

#if defined(HALO3_64BIT)
    // The PC cache loader translates the string IDs in the global string list.
    string_id = port_string_id_translate(string_id);
#endif
    c_static_wchar_string<1024> text;
    if (!user_interface_global_string_get(string_id, reinterpret_cast<unsigned short *>(text.m_string)))
        return false;

    ustrnzcpy(buffer, text.get_string(), MIN(buffer_length, (long)NUMBEROF(text.m_string)));
    return true;
}


// 0x4e3a10
extern "C" bool parse_empty_string(void *context, wchar_t *buffer, long buffer_length)
{
    usnzprintf(buffer, buffer_length, L"");
    return true;
}

static bool parse_controller_gamertag(e_controller_index controller_index, wchar_t *buffer, long buffer_length)
{
    c_controller_interface *controller = controller_get(controller_index);
    if (!controller->in_use() || buffer_length <= 0)
        return false;

    ustrnzcpy(buffer, controller->get_display_name(), buffer_length);
    return true;
}

// 0x4e3a48, ODST 0x825a7010
bool parse_controller0_gamertag(void *context, wchar_t *buffer, long buffer_length)
{
    return parse_controller_gamertag(_controller0, buffer, buffer_length);
}

// 0x4e3aa8, ODST 0x825a70a0
bool parse_controller1_gamertag(void *context, wchar_t *buffer, long buffer_length)
{
    return parse_controller_gamertag(_controller1, buffer, buffer_length);
}

// 0x4e3b08, ODST 0x825a7130
bool parse_controller2_gamertag(void *context, wchar_t *buffer, long buffer_length)
{
    return parse_controller_gamertag(_controller2, buffer, buffer_length);
}

// 0x4e3b68, ODST 0x825a71c0
bool parse_controller3_gamertag(void *context, wchar_t *buffer, long buffer_length)
{
    return parse_controller_gamertag(_controller3, buffer, buffer_length);
}

// ODST 0x825a7250. The string IDs run from Monday to Sunday.
static bool parse_day_of_week(void *context, wchar_t *buffer, long buffer_length)
{
    __time64_t current_time = _time64(NULL);
    struct tm local_time;
    if (_localtime64_s(&local_time, &current_time) != 0 || (unsigned int)local_time.tm_wday >= 7)
        return false;

    const long string_id = local_time.tm_wday == 0 ? 0x130 : 0x12a + local_time.tm_wday - 1;
    return parse_global_calendar_string(string_id, buffer, buffer_length);
}

// ODST 0x825a7320. The first numeric string ID represents day 1.
static bool parse_day_of_month(void *context, wchar_t *buffer, long buffer_length)
{
    __time64_t current_time = _time64(NULL);
    struct tm local_time;
    if (_localtime64_s(&local_time, &current_time) != 0 || local_time.tm_mday < 1 || local_time.tm_mday > 31)
        return false;

    return parse_global_calendar_string(0x13e + local_time.tm_mday - 1, buffer, buffer_length);
}

// 0x4e3ed0, ODST 0x825a7528
bool parse_month_name(void *context, wchar_t *buffer, long buffer_length)
{
    __time64_t current_time = _time64(NULL);
    struct tm local_time;
    if (_localtime64_s(&local_time, &current_time) != 0 || (unsigned int)local_time.tm_mon >= 12)
        return false;

    return parse_global_calendar_string(0x131 + local_time.tm_mon, buffer, buffer_length);
}

// 0x4e4000, ODST 0x825a7648
bool parse_month(void *context, wchar_t *buffer, long buffer_length)
{
    __time64_t current_time = _time64(NULL);
    struct tm local_time;
    if (_localtime64_s(&local_time, &current_time) != 0 || (unsigned int)local_time.tm_mon >= 12)
        return false;

    return parse_global_calendar_string(0x13e + local_time.tm_mon, buffer, buffer_length);
}

// 0x4e4130
extern "C" bool parse_year(void *context, wchar_t *buffer, long buffer_length)
{
    bool success = false;
    __time64_t current_time = _time64(NULL);
    struct tm local_time;
    if (_localtime64_s(&local_time, &current_time) == 0)
    {
        usnzprintf(buffer, buffer_length, L"%d", local_time.tm_year + 1900);
        success = buffer[0] != 0;
    }
    return success;
}

// 0x4e41a8
extern "C" bool parse_time(void *context, wchar_t *buffer, long buffer_length)
{
    bool success = false;
    __time64_t current_time = _time64(NULL);
    struct tm local_time;
    if (_localtime64_s(&local_time, &current_time) == 0)
    {
        usnzprintf(buffer, buffer_length, L"%02d:%02d:%02d", local_time.tm_hour, local_time.tm_min, local_time.tm_sec);
        success = buffer[0] != 0;
    }
    return success;
}

// 0x4e4228
extern "C" bool parse_short_time(void *context, wchar_t *buffer, long buffer_length)
{
    bool success = false;
    __time64_t current_time = _time64(NULL);
    struct tm local_time;
    if (_localtime64_s(&local_time, &current_time) == 0)
    {
        usnzprintf(buffer, buffer_length, L"%02d:%02d", local_time.tm_hour, local_time.tm_min);
        success = buffer[0] != 0;
    }
    return success;
}

__forceinline c_html_comment_game_tag_parser::c_html_comment_game_tag_parser() : c_simple_game_tag_parser(L"<!--") {}
__forceinline c_html_line_break_game_tag_parser::c_html_line_break_game_tag_parser() : c_simple_game_tag_parser(L"<br") {}
__forceinline c_html_paragraph_game_tag_parser::c_html_paragraph_game_tag_parser() : c_simple_game_tag_parser(L"<p") {}
__forceinline c_html_paragraph_close_game_tag_parser::c_html_paragraph_close_game_tag_parser() : c_simple_game_tag_parser(L"</p") {}
__forceinline c_html_div_game_tag_parser::c_html_div_game_tag_parser() : c_simple_game_tag_parser(L"<div") {}
__forceinline c_html_div_close_game_tag_parser::c_html_div_close_game_tag_parser() : c_simple_game_tag_parser(L"</div") {}
__forceinline c_html_font_game_tag_parser::c_html_font_game_tag_parser() : c_simple_game_tag_parser(L"<font") {}
__forceinline c_html_font_close_game_tag_parser::c_html_font_close_game_tag_parser() : c_simple_game_tag_parser(L"</font") {}
__forceinline c_color_game_tag_parser::c_color_game_tag_parser() : c_simple_game_tag_parser(L"<color") {}
__forceinline c_color_close_game_tag_parser::c_color_close_game_tag_parser() : c_simple_game_tag_parser(L"</color") {}

extern "C" {
c_html_comment_game_tag_parser g_html_comment_tag_parser;
c_html_line_break_game_tag_parser g_html_line_break_tag_parser;
c_html_paragraph_game_tag_parser g_html_paragraph_tag_parser;
c_html_paragraph_close_game_tag_parser g_html_paragraph_close_tag_parser;
c_html_div_game_tag_parser g_html_div_tag_parser;
c_html_div_close_game_tag_parser g_html_div_close_tag_parser;
c_html_font_game_tag_parser g_html_font_tag_parser;
c_html_font_close_game_tag_parser g_html_font_close_tag_parser;
c_color_game_tag_parser g_color_tag_parser;
c_color_close_game_tag_parser g_color_close_tag_parser;
}

c_magic_string_game_tag_parser g_build_number_tag_parser = c_magic_string_game_tag_parser(L"<build_number", NULL, parse_empty_string);
c_magic_string_game_tag_parser g_version_number_tag_parser = c_magic_string_game_tag_parser(L"<version_number", NULL, parse_empty_string);
c_magic_string_game_tag_parser g_controller0_gamertag_tag_parser = c_magic_string_game_tag_parser(L"<controller0_gamertag", NULL, parse_controller0_gamertag);
c_magic_string_game_tag_parser g_controller1_gamertag_tag_parser = c_magic_string_game_tag_parser(L"<controller1_gamertag", NULL, parse_controller1_gamertag);
c_magic_string_game_tag_parser g_controller2_gamertag_tag_parser = c_magic_string_game_tag_parser(L"<controller2_gamertag", NULL, parse_controller2_gamertag);
c_magic_string_game_tag_parser g_controller3_gamertag_tag_parser = c_magic_string_game_tag_parser(L"<controller3_gamertag", NULL, parse_controller3_gamertag);
c_magic_string_game_tag_parser g_day_of_week_tag_parser = c_magic_string_game_tag_parser(L"<day_of_week", NULL, parse_day_of_week);
c_magic_string_game_tag_parser g_day_tag_parser = c_magic_string_game_tag_parser(L"<day", NULL, parse_day_of_month);
c_magic_string_game_tag_parser g_month_name_tag_parser = c_magic_string_game_tag_parser(L"<month_name", NULL, parse_month_name);
c_magic_string_game_tag_parser g_month_tag_parser = c_magic_string_game_tag_parser(L"<month", NULL, parse_month);
c_magic_string_game_tag_parser g_year_tag_parser = c_magic_string_game_tag_parser(L"<year", NULL, parse_year);
c_magic_string_game_tag_parser g_time_hms_tag_parser = c_magic_string_game_tag_parser(L"<time_hms", NULL, parse_time);
c_magic_string_game_tag_parser g_time_hm_tag_parser = c_magic_string_game_tag_parser(L"<time_hm", NULL, parse_short_time);

