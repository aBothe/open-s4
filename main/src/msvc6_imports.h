/* msvc6_imports.h - S4R_IMPORT_SLOT and the slots of the DLL's own imports from MSVCRT (the .def files in main/imports;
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


/* what the game's code calls in this runtime; msvc6_crt.h names the signatures */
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
S4R_IMPORT_SLOT(crt_strtoul);
S4R_IMPORT_SLOT(crt_errno);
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

#endif
