/* startup/ImportThunkPointers.hpp - the import thunks of S4_Main.exe ("jmp [import slot]") are reached through pointers
 * in its data: vtable slots and the destructors of thrown types. These pointers are changed to the imported function
 * itself, so that no thunk runs. */
#ifndef S4R_STARTUP_IMPORTTHUNKPOINTERS_HPP
#define S4R_STARTUP_IMPORTTHUNKPOINTERS_HPP

namespace startup {

/* every dword of .rdata and the initialised .data that is the address of an import thunk gets the slot's value */
void RedirectImportThunkPointers();

} /* namespace startup */

#endif
