// args: <outfile> <maxDepth> <maxFuncs> <addr>...  — BFS over callees, decompile each to one C file
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.io.*;
import java.util.*;
public class Decomp extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs();
    PrintWriter out = new PrintWriter(new FileWriter(a[0]));
    int maxDepth = Integer.parseInt(a[1]);
    int maxFuncs = Integer.parseInt(a[2]);
    DecompInterface d = new DecompInterface();
    d.openProgram(currentProgram);
    Deque<Object[]> q = new ArrayDeque<>();
    Set<Function> seen = new LinkedHashSet<>();
    for (int i = 3; i < a.length; i++) {
      Function f = getFunctionContaining(toAddr(a[i]));
      if (f != null) { q.add(new Object[]{f, 0}); seen.add(f); }
    }
    int n = 0;
    while (!q.isEmpty() && n < maxFuncs) {
      Object[] e = q.poll();
      Function f = (Function) e[0]; int depth = (Integer) e[1];
      if (f.isThunk() || f.isExternal()) continue;
      n++;
      DecompileResults r = d.decompileFunction(f, 120, monitor);
      List<String> callees = new ArrayList<>();
      for (Function c : f.getCalledFunctions(monitor)) {
        callees.add(c.getName() + "@" + c.getEntryPoint());
        if (depth + 1 <= maxDepth && !c.isExternal() && !c.isThunk() && seen.add(c)) q.add(new Object[]{c, depth + 1});
      }
      out.println("/* ==== " + f.getName() + " @ " + f.getEntryPoint() + "  depth=" + depth
          + "  size=" + f.getBody().getNumAddresses() + "  cc=" + f.getCallingConventionName() + " */");
      out.println("/* calls: " + String.join(", ", callees) + " */");
      if (r != null && r.decompileCompleted()) out.println(r.getDecompiledFunction().getC());
      else out.println("/* decompile failed: " + (r == null ? "null" : r.getErrorMessage()) + " */\n");
    }
    out.close();
    println("DONE " + n + " functions");
  }
}
