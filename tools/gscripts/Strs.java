// args: <outfile> <addr>... — print C-string at each address
import ghidra.app.script.GhidraScript;
import ghidra.program.model.mem.*;
import java.io.*;
public class Strs extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs();
    PrintWriter out = new PrintWriter(new FileWriter(a[0]));
    Memory m = currentProgram.getMemory();
    for (int i = 1; i < a.length; i++) {
      StringBuilder sb = new StringBuilder();
      long p = Long.parseLong(a[i], 16);
      for (int k = 0; k < 512; k++) {
        int b = m.getByte(toAddr(p + k)) & 0xff;
        if (b == 0) break;
        if (b == '\') sb.append("\\\\"); else if (b == '"') sb.append("\\\"");
        else if (b == '\n') sb.append("\n"); else if (b == '\r') sb.append("\r"); else if (b == '\t') sb.append("\t");
        else if (b < 0x20 || b > 0x7e) sb.append(String.format("\x%02x\"\"", b)); else sb.append((char) b);
      }
      out.println(a[i] + " \"" + sb + "\"");
    }
    out.close();
  }
}
