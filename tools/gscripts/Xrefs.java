// args: <outfile> <addr>... — list callers / references to each address
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
public class Xrefs extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs();
    PrintWriter out = new PrintWriter(new FileWriter(a[0]));
    for (int i = 1; i < a.length; i++) {
      StringBuilder sb = new StringBuilder();
      int n = 0;
      for (Reference r : getReferencesTo(toAddr(a[i]))) {
        Function f = getFunctionContaining(r.getFromAddress());
        if (n++ < 12) sb.append(" ").append(r.getFromAddress()).append("(").append(f == null ? "?" : f.getName()).append(",").append(r.getReferenceType()).append(")");
      }
      out.println(a[i] + " refs=" + n + ":" + sb);
    }
    out.close();
  }
}
