import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import java.io.*;
public class DumpAll extends GhidraScript {
  public void run() throws Exception {
    DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
    PrintWriter c = new PrintWriter(new FileWriter(getScriptArgs()[0] + "/c2.c"));
    PrintWriter ix = new PrintWriter(new FileWriter(getScriptArgs()[0] + "/index.txt"));
    int n = 0, bad = 0;
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      if (f.isExternal()) continue;
      DecompileResults r = di.decompileFunction(f, 30, monitor);
      n++;
      ix.println(f.getEntryPoint() + " " + f.getBody().getNumAddresses() + " " + f.getName());
      if (r != null && r.decompileCompleted()) c.println("//// " + f.getEntryPoint() + r.getDecompiledFunction().getC()); else bad++;
    }
    c.close(); ix.close(); println("DUMPED " + n + " bad " + bad);
  }
}
