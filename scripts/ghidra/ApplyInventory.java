// Apply names from the project inventory CSVs to the current program.
// Reads inventory/<module>/functions.csv, globals.csv and types.csv (columns va, name, ...)
// and, for every row with a name: creates the function if missing (functions.csv only),
// renames it / labels the address, and places C++ scopes ("A::B::f") into namespaces.
// The inventory directory is the first script argument; default:
// <repo>/inventory/<program name in lower case>.
// Comments: the `note` column is written as a plate comment when the address has none.
// @category Import
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

public class ApplyInventory extends GhidraScript {

    /** Minimal RFC 4180 CSV line splitter (quoted fields, doubled quotes). */
    private static List<String> split(String line) {
        List<String> out = new ArrayList<>();
        StringBuilder cur = new StringBuilder();
        boolean quoted = false;
        for (int i = 0; i < line.length(); i++) {
            char c = line.charAt(i);
            if (quoted) {
                if (c == '"' && i + 1 < line.length() && line.charAt(i + 1) == '"') { cur.append('"'); i++; }
                else if (c == '"') quoted = false;
                else cur.append(c);
            } else if (c == '"') quoted = true;
            else if (c == ',') { out.add(cur.toString()); cur.setLength(0); }
            else cur.append(c);
        }
        out.add(cur.toString());
        return out;
    }

    private List<Map<String, String>> read(File f) throws IOException {
        List<Map<String, String>> rows = new ArrayList<>();
        if (!f.exists()) return rows;
        try (BufferedReader r = new BufferedReader(new InputStreamReader(new FileInputStream(f), StandardCharsets.UTF_8))) {
            List<String> header = split(r.readLine());
            String line;
            while ((line = r.readLine()) != null) {
                List<String> v = split(line);
                Map<String, String> row = new HashMap<>();
                for (int i = 0; i < header.size(); i++) row.put(header.get(i), i < v.size() ? v.get(i) : "");
                rows.add(row);
            }
        }
        return rows;
    }

    /** Splits "A::B<C::D>::f" at top-level "::" only. */
    private static List<String> scopes(String name) {
        List<String> parts = new ArrayList<>();
        int depth = 0, start = 0;
        for (int i = 0; i < name.length(); i++) {
            char c = name.charAt(i);
            if (c == '<' || c == '(') depth++;
            else if (c == '>' || c == ')') depth--;
            else if (depth == 0 && c == ':' && i + 1 < name.length() && name.charAt(i + 1) == ':') {
                parts.add(name.substring(start, i)); start = i + 2; i++;
            }
        }
        parts.add(name.substring(start));
        return parts;
    }

    private Namespace namespaceFor(List<String> parts) throws Exception {
        Namespace ns = currentProgram.getGlobalNamespace();
        SymbolTable st = currentProgram.getSymbolTable();
        for (int i = 0; i < parts.size() - 1; i++) {
            Namespace next = st.getNamespace(parts.get(i), ns);
            ns = next != null ? next : st.createNameSpace(ns, parts.get(i), SourceType.USER_DEFINED);
        }
        return ns;
    }

    private int apply(List<Map<String, String>> rows, boolean functions) throws Exception {
        int n = 0;
        Listing listing = currentProgram.getListing();
        for (Map<String, String> row : rows) {
            if (monitor.isCancelled()) break;
            String name = row.getOrDefault("name", "").trim();
            String note = row.getOrDefault("note", "").trim();
            if (name.isEmpty() && note.isEmpty()) continue;
            Address a = toAddr(row.get("va"));
            if (a == null || !currentProgram.getMemory().contains(a)) continue;
            if (!name.isEmpty()) try {
                List<String> parts = scopes(name);
                Namespace ns = namespaceFor(parts);
                // Ghidra symbol names cannot contain spaces (e.g. `scalar deleting destructor').
                String leaf = parts.get(parts.size() - 1).replace(' ', '_');
                if (functions) {
                    Function f = getFunctionAt(a);
                    if (f == null) f = createFunction(a, null);
                    if (f != null) {
                        f.setParentNamespace(ns);
                        f.setName(leaf, SourceType.USER_DEFINED);
                    }
                } else {
                    Symbol s = currentProgram.getSymbolTable().createLabel(a, leaf, ns, SourceType.USER_DEFINED);
                    s.setPrimary();
                }
            } catch (Exception e) {
                printerr("Skipping " + row.get("va") + " '" + name + "': " + e.getMessage());
            }
            if (!note.isEmpty() && listing.getComment(CommentType.PLATE, a) == null) {
                listing.setComment(a, CommentType.PLATE, note);
            }
            n++;
        }
        return n;
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        File dir;
        if (args.length > 0) {
            dir = new File(args[0]);
        } else {
            File repo = getSourceFile().getFile(false).getParentFile().getParentFile().getParentFile();
            dir = new File(new File(repo, "inventory"), currentProgram.getName().toLowerCase());
        }
        println("Inventory: " + dir);
        int f = apply(read(new File(dir, "functions.csv")), true);
        int g = apply(read(new File(dir, "globals.csv")), false);
        int t = apply(read(new File(dir, "types.csv")), false);
        println("Applied " + f + " function, " + g + " global and " + t + " type rows");
    }
}
