// Apply a reviewed function map without changing code bytes or signatures.
//@category UHARC
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.SourceType;

public class ApplyFunctionNames extends GhidraScript {
    private String memoryHash() throws Exception {
        MessageDigest digest = MessageDigest.getInstance("SHA-256");
        byte[] buffer = new byte[65536];
        for (MemoryBlock block : currentProgram.getMemory().getBlocks()) {
            if (!block.isInitialized()) continue;
            Address address = block.getStart();
            long remaining = block.getSize();
            while (remaining > 0) {
                int count = (int)Math.min(buffer.length, remaining);
                int read = currentProgram.getMemory().getBytes(address, buffer, 0, count);
                if (read != count) throw new IllegalStateException("Short memory read at " + address);
                digest.update(buffer, 0, count);
                remaining -= count;
                if (remaining > 0) address = address.add(count);
            }
        }
        return java.util.HexFormat.of().formatHex(digest.digest());
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new IllegalArgumentException("Expected function-map.tsv");
        List<String> lines = Files.readAllLines(new File(args[0]).toPath(), StandardCharsets.UTF_8);
        List<String[]> rows = new ArrayList<>();
        HashSet<String> names = new HashSet<>();
        for (int i = 1; i < lines.size(); i++) {
            if (lines.get(i).isBlank()) continue;
            String[] row = lines.get(i).split("\t", -1);
            if (row.length != 7) throw new IllegalArgumentException("Expected 7 columns at line " + (i + 1));
            Function function = currentProgram.getFunctionManager().getFunctionAt(toAddr(row[0]));
            if (function == null) throw new IllegalStateException("No function at " + row[0]);
            if (!function.getName().equals(row[1]) && !function.getName().equals(row[2]))
                throw new IllegalStateException("Unexpected existing name at " + row[0] + ": " + function.getName());
            if (!names.add(row[2])) throw new IllegalStateException("Duplicate name: " + row[2]);
            rows.add(row);
        }
        String before = memoryHash();
        int renamed = 0;
        for (String[] row : rows) {
            monitor.checkCancelled();
            Function function = currentProgram.getFunctionManager().getFunctionAt(toAddr(row[0]));
            if (!function.getName().equals(row[2])) {
                function.setName(row[2], SourceType.USER_DEFINED);
                renamed++;
            }
            String old = function.getComment();
            if (old == null) old = "";
            old = old.replaceAll("(?s)\\[UHARC function map\\].*?\\[/UHARC function map\\]\\s*", "").strip();
            String note = "[UHARC function map]\nOriginal: " + row[1] + " @ " + row[0]
                + "\nResponsibility: " + row[5] + "\nModule: " + row[3]
                + "\nConfidence: " + row[4] + "\nEvidence: " + row[6]
                + "\n[/UHARC function map]";
            function.setComment(old.isEmpty() ? note : old + "\n\n" + note);
        }
        String after = memoryHash();
        if (!before.equals(after)) throw new IllegalStateException("Program memory changed");
        println("UHARC_FUNCTION_MAP checked=" + rows.size() + " renamed=" + renamed
            + " memory_sha256=" + after + " memory_unchanged=true");
    }
}
