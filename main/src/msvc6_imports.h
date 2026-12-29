/* msvc6_imports.h - the import slots of the DLL's own imports from MSVCRT and MSVCP60 (main/imports/*.def). A slot holds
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

#undef S4R_IMPORT_SLOT

#endif
