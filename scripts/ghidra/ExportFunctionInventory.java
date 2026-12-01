// Export every function of the current program as a CSV inventory.
// Columns: entry, name, size, body_ranges, calling_convention, is_thunk,
//          thunk_target, source(namespace/symbol source), callers, callees, signature
// Output path: first script argument, or <program name>.functions.csv in the user home.
// @category Export
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;

public class ExportFunctionInventory extends GhidraScript {

    private static String csv(String s) {
        if (s == null) return "";
        if (s.contains(",") || s.contains("\"") || s.contains("\n")) {
            return "\"" + s.replace("\"", "\"\"") + "\"";
        }
        return s;
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String out = args.length > 0 ? args[0]
            : System.getProperty("user.home") + File.separator + currentProgram.getName() + ".functions.csv";
        FunctionManager fm = currentProgram.getFunctionManager();
        try (PrintWriter w = new PrintWriter(new BufferedWriter(new FileWriter(out)))) {
            w.println("entry,name,size,ranges,calling_convention,is_thunk,thunk_target,symbol_source,callers,callees,signature");
            int n = 0;
            for (Function f : fm.getFunctions(true)) {
                if (monitor.isCancelled()) break;
                Function thunk = f.isThunk() ? f.getThunkedFunction(false) : null;
                Symbol sym = f.getSymbol();
                w.println(String.join(",",
                    "0x" + f.getEntryPoint().toString(),
                    csv(f.getName(true)),
                    Long.toString(f.getBody().getNumAddresses()),
                    Integer.toString(f.getBody().getNumAddressRanges()),
                    csv(f.getCallingConventionName()),
                    Boolean.toString(f.isThunk()),
                    thunk == null ? "" : csv(thunk.getName(true)),
                    sym == null ? "" : sym.getSource().toString(),
                    Integer.toString(f.getCallingFunctions(monitor).size()),
                    Integer.toString(f.getCalledFunctions(monitor).size()),
                    csv(f.getPrototypeString(false, false))));
                n++;
            }
            println("Exported " + n + " functions to " + out);
        }
    }
}
