// args: <outfile> <start> <end> — functions in [start, end): entry, size, purge, callers outside the range
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;
public class Funcs extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs();
    PrintWriter out = new PrintWriter(new FileWriter(a[0]));
    Address lo = toAddr(a[1]), hi = toAddr(a[2]);
    for (Function f : currentProgram.getFunctionManager().getFunctions(lo, true)) {
      if (f.getEntryPoint().compareTo(hi) >= 0) break;
      Set<String> callers = new TreeSet<>();
      for (Reference r : getReferencesTo(f.getEntryPoint())) {
        Function c = getFunctionContaining(r.getFromAddress());
        callers.add(c == null ? r.getFromAddress().toString() : c.getEntryPoint().toString());
      }
      out.println(f.getEntryPoint() + " size=" + f.getBody().getNumAddresses() + " purge=" + f.getStackPurgeSize()
          + " " + f.getName() + " callers=" + callers);
    }
    out.close();
  }
}
