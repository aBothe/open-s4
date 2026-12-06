import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;
public class Info extends GhidraScript {
  public void run() throws Exception {
    Program p = currentProgram;
    println("INFO analyzed=" + p.getOptions(Program.PROGRAM_INFO).getBoolean(Program.ANALYZED_OPTION_NAME, false));
    println("INFO functions=" + p.getFunctionManager().getFunctionCount());
    for (Address a : p.getSymbolTable().getExternalEntryPointIterator()) {
      Function f = getFunctionAt(a);
      println("INFO entry " + a + " " + (f == null ? "?" : f.getName()));
    }
    SymbolIterator it = p.getSymbolTable().getSymbols("WinMain");
    while (it.hasNext()) println("INFO WinMain " + it.next().getAddress());
    for (Symbol s : p.getSymbolTable().getSymbols("entry")) println("INFO entry-sym " + s.getAddress());
  }
}
