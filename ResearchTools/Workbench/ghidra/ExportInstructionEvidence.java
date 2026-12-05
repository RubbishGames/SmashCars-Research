// Export a bounded set of function listings from an existing Ghidra project.
// @category SmashCars
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.util.ArrayList;
import java.util.HexFormat;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;

public class ExportInstructionEvidence extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2 || currentProgram == null) {
            throw new IllegalArgumentException("Supply an output CSV followed by function entry addresses.");
        }
        var functions = new ArrayList<Function>();
        for (int i = 1; i < args.length; i++) {
            var address = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(args[i]);
            var function = currentProgram.getFunctionManager().getFunctionAt(address);
            if (function == null) {
                throw new IllegalArgumentException("No function at " + args[i]);
            }
            functions.add(function);
        }
        try (var out = Files.newBufferedWriter(Path.of(args[0]), StandardCharsets.UTF_8,
                                                StandardOpenOption.CREATE_NEW)) {
            out.write("function_entry,address,bytes,mnemonic,flow,operands\n");
            for (var function : functions) {
                var instructions = currentProgram.getListing().getInstructions(function.getBody(), true);
                while (instructions.hasNext()) {
                    monitor.checkCancelled();
                    var instruction = instructions.next();
                    var operands = new ArrayList<String>();
                    for (int i = 0; i < instruction.getNumOperands(); i++) {
                        operands.add(instruction.getDefaultOperandRepresentation(i));
                    }
                    row(out, function.getEntryPoint().toString(), instruction.getAddress().toString(),
                        HexFormat.of().formatHex(instruction.getBytes()), instruction.getMnemonicString(),
                        instruction.getFlowType().toString(), String.join(", ", operands));
                }
            }
        }
        println("Exported instruction evidence for " + functions.size() + " functions.");
    }

    private void row(BufferedWriter out, String... fields) throws Exception {
        for (int i = 0; i < fields.length; i++) {
            if (i != 0) out.write(',');
            out.write("\"" + fields[i].replace("\"", "\"\"") + "\"");
        }
        out.write('\n');
    }
}
