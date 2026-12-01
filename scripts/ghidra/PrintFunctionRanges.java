// Print the address ranges of functions (to inspect split/outlined code).
// Arguments: <address> ...
// @category Analysis
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressRange;
import ghidra.program.model.listing.Function;

public class PrintFunctionRanges extends GhidraScript {
    @Override
    public void run() throws Exception {
        for (String a : getScriptArgs()) {
            Function f = getFunctionAt(toAddr(a));
            if (f == null) { println(a + ": no function"); continue; }
            StringBuilder sb = new StringBuilder(f.getName() + " @ " + a + ":");
            for (AddressRange r : f.getBody()) {
                sb.append(" [").append(r.getMinAddress()).append("-").append(r.getMaxAddress()).append("]");
            }
            println(sb.toString());
        }
    }
}
