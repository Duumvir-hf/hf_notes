# Screen_UpdateLevelSeria: first full decompile (1.163)

Date: 2026-12-13. Program: `Highfleet.exe.unpacked.exe v1.163` (`HighfleetServer`).

`Screen_UpdateLevelSeria` at `0x1402ac970` is the SCR_* scenario dispatcher. It was called
`SomethingWithLevelSerias` when this decompile was taken; the current Ghidra name is
`Screen_UpdateLevelSeria` (verified with `get_function_by_address`, not by re-reading the
body). Earlier notes (`hf_notes/docs/findings/strategy/level-seria-dispatcher.md`) recorded
only names, addresses and string references because the body had never been decompiled.

**Do not re-run this decompile casually.** It is 11,166 lines / 529 KB and takes 350 s;
the rename above is a name check only. The output file keeps its original
`SomethingWithLevelSerias_1.163.c` name because that is what the recorded SHA-256 covers.

## Result

| | |
|---|---|
| output | `SomethingWithLevelSerias_1.163.c` (same directory) |
| size | 529,098 bytes, 11,166 lines |
| decompile time | 350 s |
| `decompileCompleted()` | `true`, empty error |
| decompiler payload cap | `DecompileOptions.setMaxPayloadMBytes(2000)` |
| body | 29,456 defined bytes; Ghidra body span `0x1402ac970..0x1402c75c9` includes gaps |
| SCR_* string references | 50 occurrences in the C output |

`sha256 956512a41ef1a1364e0b2e5cab19504990aa82e3f94d4b97157a865d8bf9bc12`

## Why `decompile_function` fails and this route works

`tools.ghidra.decompile_function` caps its MCP response buffer, so a ~0.5 MB C body
fails with "Response buffer size exceeded". The fix is to skip the MCP response
entirely: build a `DecompInterface` in an inline Java script, raise
`setMaxPayloadMBytes`, and write the C to a server-side file. The script below also
runs the decompile on its own `Thread` and returns immediately, so the
`AWT-EventQueue-0` thread is not blocked for the whole six minutes (a long inline
script is what makes the GUI look frozen/crashed).

## Recipe

```java
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.util.task.TaskMonitor;
import java.io.*;

final Program prog = currentProgram;
final Address entry = prog.getAddressFactory().getDefaultAddressSpace().getAddress(0x1402ac970L);
final Function fn = prog.getFunctionManager().getFunctionAt(entry);
final File outDir = new File("/tmp/opencode/seria_decompile");
outDir.mkdirs();
final File statusFile = new File(outDir, "status.txt");
final File cFile = new File(outDir, "SomethingWithLevelSerias_1.163.c");

Thread t = new Thread(new Runnable() {
  public void run() {
    PrintWriter st = null;
    try {
      st = new PrintWriter(new FileWriter(statusFile), true);
      st.println("START " + new java.util.Date());
      DecompInterface di = new DecompInterface();
      DecompileOptions opts = new DecompileOptions();
      opts.setMaxPayloadMBytes(2000);
      di.setOptions(opts);
      di.toggleCCode(true);
      di.toggleSyntaxTree(true);
      st.println("openProgram=" + di.openProgram(prog));
      DecompileResults res = di.decompileFunction(fn, 1800, TaskMonitor.DUMMY);
      st.println("completed=" + res.decompileCompleted());
      st.println("error=" + res.getErrorMessage());
      String c = res.getDecompiledFunction() == null ? null : res.getDecompiledFunction().getC();
      if (c != null) {
        Writer w = new OutputStreamWriter(new FileOutputStream(cFile), "UTF-8");
        try { w.write(c); } finally { w.close(); }
        st.println("wrote_chars=" + c.length());
      }
      di.dispose();
      st.println("DONE " + new java.util.Date());
    } catch (Throwable e) {
      if (st != null) { st.println("EXCEPTION " + e); }
    } finally {
      if (st != null) st.close();
    }
  }
}, "seria-decompile");
t.setDaemon(true);
t.start();
println("started");
```

A client-side timeout of `run_script_inline` is harmless here: the thread keeps
running in the JVM and keeps appending to `status.txt`, so poll that file instead of
re-running the script.

## Shape of the function

* Strings are compared with `memcmp`/`stringCompLengthAndContent` against
  `g_levelScriptName` (`SCR_EMPTY`, `SCR_START`, `SCR_TITLE`, `SCR_INTERMEDIA_01..03`,
  `SCR_HALL`, ...), each arm setting the seria via `SetLevelSeriaToLoad_` and
  initialising scene/fleet/GUI.
* A second dispatch reads the global screen key `DAT_147fc6fc4` (cases `0..7`, `9`,
  `10`, `0xb`, `0x14..0x17`, `0x1e`, `100`), which is the GUI/state machine half of
  the function.
* The function ends by resetting `DAT_147fc6fc4 = 1`, which is why it is called on
  every screen change.
