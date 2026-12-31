// args: <output folder> — decompiles every function of the program to <folder>/<address>.c
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import java.io.*;

public class DecompileAll extends GhidraScript {
  public void run() throws Exception {
    File folder = new File(getScriptArgs()[0]);
    folder.mkdirs();
    DecompInterface d = new DecompInterface();
    d.openProgram(currentProgram);
    int n = 0;
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      if (f.isThunk() || f.isExternal()) continue;
      DecompileResults r = d.decompileFunction(f, 60, monitor);
      try (PrintWriter out = new PrintWriter(new File(folder, f.getEntryPoint().toString() + ".c"))) {
        out.println("/* " + f.getName() + " cc=" + f.getCallingConventionName() + " size=" + f.getBody().getNumAddresses() + " */");
        out.println(r != null && r.decompileCompleted() ? r.getDecompiledFunction().getC() : "/* decompile failed */");
      }
      n++;
    }
    println("DONE " + n + " functions");
  }
}
