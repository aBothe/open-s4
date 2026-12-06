// args: <outfile> <addr>...  — exact instruction listing (with resolved references) of each containing function
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.data.*;
import java.io.*;
public class Listing extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs();
    PrintWriter out = new PrintWriter(new FileWriter(a[0]));
    for (int i = 1; i < a.length; i++) {
      Function f = getFunctionContaining(toAddr(a[i]));
      if (f == null) { out.println("; no function at " + a[i]); continue; }
      out.println("\n; ======== " + f.getName() + " @ " + f.getEntryPoint() + "  purge=" + f.getStackPurgeSize());
      for (Instruction ins : currentProgram.getListing().getInstructions(f.getBody(), true)) {
        Symbol s = getSymbolAt(ins.getAddress());
        if (s != null && s.getSymbolType() == SymbolType.LABEL) out.println(s.getName() + ":");
        StringBuilder sb = new StringBuilder();
        for (Reference r : ins.getReferencesFrom()) {
          Address to = r.getToAddress();
          if (!to.isMemoryAddress() && !to.isExternalAddress()) continue;
          Symbol ts = getSymbolAt(to);
          String nm = ts != null ? ts.getName(true) : to.toString();
          Data d = getDataAt(to);
          if (d != null && d.hasStringValue()) nm += " \"" + String.valueOf(d.getValue()).replace("\n","\n").replace("\r","\r") + "\"";
          Function tf = getFunctionAt(to);
          if (tf == null && to.isExternalAddress()) tf = null;
          sb.append("  ; -> ").append(nm);
        }
        out.printf("%s  %-40s%s%n", ins.getAddress(), ins.toString(), sb);
      }
    }
    out.close();
    println("DONE");
  }
}
