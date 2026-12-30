/* msvc6_imports.h - S4R_IMPORT_SLOT and the slots of the DLL's own imports from MSVCRT and MSVCP60 (the .def files in main/imports;
 * those of the game's DLLs are declared next to their callers). A slot holds
 * the address of the function, so it is called through a cast that states the calling convention, or from inline asm
 * ("calll *%[x]" with [x] "m"(slot)). Included from msvc6.h. */
#ifndef S4R_MSVC6_IMPORTS_H
#define S4R_MSVC6_IMPORTS_H

#define S4R_IMPORT_SLOT(name) extern "C" void *s4r_slot_##name __asm__("__imp__s4r_" #name)

S4R_IMPORT_SLOT(crt_free);
S4R_IMPORT_SLOT(crt_new);
S4R_IMPORT_SLOT(crt_onexit);
S4R_IMPORT_SLOT(crt_exit);
S4R_IMPORT_SLOT(crt_throw);
S4R_IMPORT_SLOT(crt_purecall);
S4R_IMPORT_SLOT(crt_dynamic_cast);
S4R_IMPORT_SLOT(crt_ftol);
S4R_IMPORT_SLOT(crt_cipow);
S4R_IMPORT_SLOT(crt_controlfp);
S4R_IMPORT_SLOT(crt_set_app_type);
S4R_IMPORT_SLOT(crt_getmainargs);
S4R_IMPORT_SLOT(crt_acmdln); /* data: the slot holds the address of the variable */
S4R_IMPORT_SLOT(cp_concat);
S4R_IMPORT_SLOT(cp_concat_text);
S4R_IMPORT_SLOT(cp_concat_text_left);
S4R_IMPORT_SLOT(cp_concat_wide_text_left);
S4R_IMPORT_SLOT(cp_strstreambuf_dtor);
S4R_IMPORT_SLOT(cp_strstreambuf_overflow);
S4R_IMPORT_SLOT(cp_strstreambuf_pbackfail);
S4R_IMPORT_SLOT(cp_strstreambuf_showmanyc);
S4R_IMPORT_SLOT(cp_strstreambuf_underflow);
S4R_IMPORT_SLOT(cp_strstreambuf_uflow);
S4R_IMPORT_SLOT(cp_strstreambuf_xsgetn);
S4R_IMPORT_SLOT(cp_strstreambuf_xsputn);
S4R_IMPORT_SLOT(cp_strstreambuf_seekoff);
S4R_IMPORT_SLOT(cp_strstreambuf_seekpos);
S4R_IMPORT_SLOT(cp_strstreambuf_setbuf);
S4R_IMPORT_SLOT(cp_strstreambuf_sync);
S4R_IMPORT_SLOT(cp_strstreambuf_imbue);
S4R_IMPORT_SLOT(cp_strstreambuf_init);
S4R_IMPORT_SLOT(cp_locale_init);
S4R_IMPORT_SLOT(cp_locale_global); /* data */

S4R_IMPORT_SLOT(cp_ios_init);
S4R_IMPORT_SLOT(cp_ios_init_dtor);
S4R_IMPORT_SLOT(cp_winit);
S4R_IMPORT_SLOT(cp_winit_dtor);

/* what the game's code calls in these two runtimes; msvc6_crt.h and msvc6_msvcp.h name the signatures */
S4R_IMPORT_SLOT(crt_strcmpi);
S4R_IMPORT_SLOT(crt_itoa);
S4R_IMPORT_SLOT(crt_strnicmp);
S4R_IMPORT_SLOT(crt_stricmp);
S4R_IMPORT_SLOT(crt_toupper);
S4R_IMPORT_SLOT(crt_isxdigit);
S4R_IMPORT_SLOT(crt_wcscpy);
S4R_IMPORT_SLOT(crt_strstr);
S4R_IMPORT_SLOT(crt_fopen);
S4R_IMPORT_SLOT(crt_iob);  /* data */
S4R_IMPORT_SLOT(crt_printf);
S4R_IMPORT_SLOT(crt_bsearch);
S4R_IMPORT_SLOT(crt_qsort);
S4R_IMPORT_SLOT(crt_vsprintf);
S4R_IMPORT_SLOT(crt_fseek);
S4R_IMPORT_SLOT(crt_ftell);
S4R_IMPORT_SLOT(crt_fwrite);
S4R_IMPORT_SLOT(crt_fread);
S4R_IMPORT_SLOT(crt_fclose);
S4R_IMPORT_SLOT(crt_malloc);
S4R_IMPORT_SLOT(crt_gmtime);
S4R_IMPORT_SLOT(crt_getcwd);
S4R_IMPORT_SLOT(crt_chdir);
S4R_IMPORT_SLOT(crt_srand);
S4R_IMPORT_SLOT(crt_mbscmp);
S4R_IMPORT_SLOT(crt_strtol);
S4R_IMPORT_SLOT(crt_wcsncpy);
S4R_IMPORT_SLOT(crt_strrchr);
S4R_IMPORT_SLOT(crt_strchr);
S4R_IMPORT_SLOT(crt_mbsninc);
S4R_IMPORT_SLOT(crt_mbsncmp);
S4R_IMPORT_SLOT(crt_mbsdec);
S4R_IMPORT_SLOT(crt_mbsinc);
S4R_IMPORT_SLOT(crt_threadid);
S4R_IMPORT_SLOT(crt_memmove);
S4R_IMPORT_SLOT(crt_findnext);
S4R_IMPORT_SLOT(crt_mbsupr);
S4R_IMPORT_SLOT(crt_findfirst);
S4R_IMPORT_SLOT(crt_wcstombs);
S4R_IMPORT_SLOT(crt_findclose);
S4R_IMPORT_SLOT(crt_mbstowcs);
S4R_IMPORT_SLOT(crt_mbsstr);
S4R_IMPORT_SLOT(crt_strupr);
S4R_IMPORT_SLOT(crt_atof);
S4R_IMPORT_SLOT(crt_isprint);
S4R_IMPORT_SLOT(crt_strncpy);
S4R_IMPORT_SLOT(crt_splitpath);
S4R_IMPORT_SLOT(crt_memchr);
S4R_IMPORT_SLOT(crt_time);
S4R_IMPORT_SLOT(crt_localtime);
S4R_IMPORT_SLOT(crt_atoi);
S4R_IMPORT_SLOT(crt_snprintf);
S4R_IMPORT_SLOT(crt_vsnprintf);
S4R_IMPORT_SLOT(crt_wcscmp);
S4R_IMPORT_SLOT(crt_swprintf);
S4R_IMPORT_SLOT(crt_sprintf);
S4R_IMPORT_SLOT(crt_rand);
S4R_IMPORT_SLOT(crt_fpclass);
S4R_IMPORT_SLOT(crt_wcslen);
S4R_IMPORT_SLOT(cp_istringstream_vftable);  /* data */
S4R_IMPORT_SLOT(cp_stringbuf_ctor);
S4R_IMPORT_SLOT(cp_wstring_ctor);
S4R_IMPORT_SLOT(cp_string_find);
S4R_IMPORT_SLOT(cp_string_copy_ctor);
S4R_IMPORT_SLOT(cp_string_append);
S4R_IMPORT_SLOT(cp_istrstream_dtor);
S4R_IMPORT_SLOT(cp_wstring_dtor);
S4R_IMPORT_SLOT(cp_wstring_grow);
S4R_IMPORT_SLOT(cp_ostream_put_float);
S4R_IMPORT_SLOT(cp_string_c_str);
S4R_IMPORT_SLOT(cp_string_compare);
S4R_IMPORT_SLOT(cp_string_equals_cstr);
S4R_IMPORT_SLOT(cp_istringstream_vbtable);  /* data */
S4R_IMPORT_SLOT(cp_string_freeze);
S4R_IMPORT_SLOT(cp_string_substr_ctor);
S4R_IMPORT_SLOT(cp_wstring_append_chars);
S4R_IMPORT_SLOT(cp_string_nullstr);  /* data */
S4R_IMPORT_SLOT(cp_setw);
S4R_IMPORT_SLOT(cp_ostream_put_text);
S4R_IMPORT_SLOT(cp_ofstream_dtor);
S4R_IMPORT_SLOT(cp_ofstream_ctor);
S4R_IMPORT_SLOT(cp_string_differs_cstr);
S4R_IMPORT_SLOT(cp_string_substr);
S4R_IMPORT_SLOT(cp_wstring_equals_cstr);
S4R_IMPORT_SLOT(cp_wstring_assign);
S4R_IMPORT_SLOT(cp_xran);
S4R_IMPORT_SLOT(cp_string_append_substr);
S4R_IMPORT_SLOT(cp_wstring_copy);
S4R_IMPORT_SLOT(cp_string_differs);
S4R_IMPORT_SLOT(cp_string_equals);
S4R_IMPORT_SLOT(cp_wstring_erase);
S4R_IMPORT_SLOT(cp_string_default_ctor);
S4R_IMPORT_SLOT(cp_wstring_nullstr);  /* data */
S4R_IMPORT_SLOT(cp_wstring_tidy);
S4R_IMPORT_SLOT(cp_ostream_put_char);
S4R_IMPORT_SLOT(cp_ostream_put_ulong);
S4R_IMPORT_SLOT(cp_istream_ctor);
S4R_IMPORT_SLOT(cp_streambuf_pubseekoff);
S4R_IMPORT_SLOT(cp_fpz);  /* data */
S4R_IMPORT_SLOT(cp_istream_seekg);
S4R_IMPORT_SLOT(cp_stringbuf_vftable);  /* data */
S4R_IMPORT_SLOT(cp_stringbuf_tidy);
S4R_IMPORT_SLOT(cp_streambuf_dtor);
S4R_IMPORT_SLOT(cp_wstring_npos);  /* data */
S4R_IMPORT_SLOT(cp_wstring_assign_substr);
S4R_IMPORT_SLOT(cp_string_less);
S4R_IMPORT_SLOT(cp_istream_get_short);
S4R_IMPORT_SLOT(cp_ios_base_ctor);
S4R_IMPORT_SLOT(cp_string_dtor);
S4R_IMPORT_SLOT(cp_lockit_dtor);
S4R_IMPORT_SLOT(cp_lockit_ctor);
S4R_IMPORT_SLOT(cp_string_tidy);
S4R_IMPORT_SLOT(cp_istream_get_double);
S4R_IMPORT_SLOT(cp_string_erase);
S4R_IMPORT_SLOT(cp_string_eos);
S4R_IMPORT_SLOT(cp_string_grow);
S4R_IMPORT_SLOT(cp_string_split);
S4R_IMPORT_SLOT(cp_istream_get_bool);
S4R_IMPORT_SLOT(cp_string_npos);  /* data */
S4R_IMPORT_SLOT(cp_string_copy_buffer);
S4R_IMPORT_SLOT(cp_xlen);
S4R_IMPORT_SLOT(cp_string_max_size);
S4R_IMPORT_SLOT(cp_string_ctor);
S4R_IMPORT_SLOT(cp_string_assign);
S4R_IMPORT_SLOT(cp_istream_vftable);  /* data */
S4R_IMPORT_SLOT(cp_ostream_put_bool);
S4R_IMPORT_SLOT(cp_istream_get_ulong);
S4R_IMPORT_SLOT(cp_ostream_put_uint);
S4R_IMPORT_SLOT(cp_istream_get_ushort);
S4R_IMPORT_SLOT(cp_istream_get_uint);
S4R_IMPORT_SLOT(cp_istream_get_int);
S4R_IMPORT_SLOT(cp_ostream_put_int);
S4R_IMPORT_SLOT(cp_istream_read);
S4R_IMPORT_SLOT(cp_string_assign_substr);
S4R_IMPORT_SLOT(cp_ios_base_dtor);
S4R_IMPORT_SLOT(cp_ostream_put_short);
S4R_IMPORT_SLOT(cp_ios_base_clear);
S4R_IMPORT_SLOT(cp_istream_get_char);
S4R_IMPORT_SLOT(cp_ostrstream_dtor);
S4R_IMPORT_SLOT(cp_strstreambuf_freeze);
S4R_IMPORT_SLOT(cp_ostream_put_ushort);
S4R_IMPORT_SLOT(cp_ostream_put);
S4R_IMPORT_SLOT(cp_basic_ios_vftable);  /* data */
S4R_IMPORT_SLOT(cp_basic_ios_dtor);
S4R_IMPORT_SLOT(cp_ostrstream_ctor);

#endif
