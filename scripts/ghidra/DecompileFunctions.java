// Decompile functions and write C, disassembly and call/data references per function.
// Arguments: <output dir> <address>[:<depth>] ...
//   depth > 0 also exports every function called from it, recursively up to depth.
// Output: <output dir>/<address>_<name>.c (decompiler C followed by a commented
// disassembly listing, callees and referenced strings).
// @category Export
import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.StringDataInstance;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class DecompileFunctions extends GhidraScript {

    private DecompInterface decomp;
    private final Set<Address> done = new HashSet<>();
    private File outDir;

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            printerr("usage: DecompileFunctions.java <outdir> <addr>[:depth] ...");
            return;
        }
        outDir = new File(args[0]);
        outDir.mkdirs();
        decomp = new DecompInterface();
        decomp.setOptions(new DecompileOptions());
        decomp.openProgram(currentProgram);
        for (int i = 1; i < args.length; i++) {
            String[] p = args[i].split(":");
            int depth = p.length > 1 ? Integer.parseInt(p[1]) : 0;
            export(toAddr(p[0]), depth);
        }
        decomp.dispose();
        println("Exported " + done.size() + " functions to " + outDir);
    }

    private void export(Address a, int depth) throws Exception {
        Function f = getFunctionAt(a);
        if (f == null) f = createFunction(a, null);
        if (f == null || done.contains(f.getEntryPoint()) || f.isThunk()) return;
        done.add(f.getEntryPoint());
        StringBuilder sb = new StringBuilder();
        DecompileResults res = decomp.decompileFunction(f, 120, monitor);
        sb.append("// ").append(f.getName(true)).append(" @ ").append(f.getEntryPoint())
          .append(" size ").append(f.getBody().getNumAddresses()).append("\n");
        if (res != null && res.decompileCompleted()) {
            sb.append(res.getDecompiledFunction().getC());
        } else {
            sb.append("// decompilation failed: ").append(res == null ? "" : res.getErrorMessage()).append("\n");
        }
        sb.append("\n/* callees:\n");
        Set<Function> callees = new TreeSet<>(Comparator.comparing(Function::getEntryPoint));
        callees.addAll(f.getCalledFunctions(monitor));
        for (Function c : callees) {
            sb.append("   ").append(c.getEntryPoint()).append(" ").append(c.getName(true))
              .append(c.isThunk() || c.isExternal() ? " (import)" : "").append("\n");
        }
        sb.append("   strings:\n");
        Listing listing = currentProgram.getListing();
        for (Instruction ins : listing.getInstructions(f.getBody(), true)) {
            for (Reference r : ins.getReferencesFrom()) {
                Data d = listing.getDataAt(r.getToAddress());
                if (d != null && d.hasStringValue()) {
                    sb.append("   ").append(ins.getAddress()).append(" -> ").append(r.getToAddress())
                      .append(" ").append(StringDataInstance.getStringDataInstance(d).getStringValue()).append("\n");
                }
            }
        }
        sb.append("   disassembly:\n");
        for (Instruction ins : listing.getInstructions(f.getBody(), true)) {
            sb.append("   ").append(ins.getAddress()).append("  ").append(ins).append("\n");
        }
        sb.append("*/\n");
        String safe = f.getName().replaceAll("[^A-Za-z0-9_]", "_");
        try (Writer w = new FileWriter(new File(outDir, f.getEntryPoint() + "_" + safe + ".c"))) {
            w.write(sb.toString());
        }
        if (depth > 0) {
            for (Function c : callees) {
                if (!c.isThunk() && !c.isExternal()) export(c.getEntryPoint(), depth - 1);
            }
        }
    }
}
