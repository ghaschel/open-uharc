// Export the analyzed program and a function index without changing symbols.
//@category UHARC
import java.io.File;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.util.List;
import ghidra.app.script.GhidraScript;
import ghidra.app.util.Option;
import ghidra.app.util.exporter.CppExporter;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;

public class ExportUharc extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new IllegalArgumentException("Expected output directory");
        File dir = new File(args[0]);
        CppExporter exporter = new CppExporter();
        exporter.setOptions(List.of(
            new Option(CppExporter.CREATE_C_FILE, true),
            new Option(CppExporter.CREATE_HEADER_FILE, true),
            new Option(CppExporter.EMIT_TYPE_DEFINITONS, true),
            new Option(CppExporter.EMIT_REFERENCED_GLOBALS, true)
        ));
        boolean ok = exporter.export(new File(dir, "uharc-unpacked-decomp.c"), currentProgram, null, monitor);
        println("C_EXPORT_OK=" + ok);
        println(exporter.getMessageLog().toString());
        if (!ok) throw new IllegalStateException("C export failed");
        int internal = 0, external = 0, thunks = 0;
        try (PrintWriter out = new PrintWriter(new File(dir, "uharc-unpacked-functions.tsv"), StandardCharsets.UTF_8)) {
            out.println("address\tname\tbody_bytes\texternal\tthunk\tsignature");
            FunctionIterator functions = currentProgram.getFunctionManager().getFunctions(true);
            while (functions.hasNext()) {
                monitor.checkCancelled();
                Function f = functions.next();
                if (f.isExternal()) external++; else internal++;
                if (f.isThunk()) thunks++;
                out.println(f.getEntryPoint() + "\t" + f.getName() + "\t" + f.getBody().getNumAddresses() + "\t" + f.isExternal() + "\t" + f.isThunk() + "\t" + f.getSignature());
            }
        }
        println("FUNCTION_INDEX internal=" + internal + " external=" + external + " thunks=" + thunks);
        println("COMPILER=" + currentProgram.getCompiler() + " SPEC=" + currentProgram.getCompilerSpec().getCompilerSpecID());
    }
}
