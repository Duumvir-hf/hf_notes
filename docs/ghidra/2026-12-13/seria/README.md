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
  `SCR_HALL`, ...): 30 `SCR_*` arms, each calling `Scene_RequestLevelLoad`
  (`0x14025afd0`, 27 call sites, 13 distinct `.seria` names) and initialising
  scene/fleet/GUI. Earlier notes called the callee `SetLevelSeriaToLoad_`.
* Early return when `SeriaToLoad.length` (`0x1403c13a0`) is non-zero
  (`0x1402aca1d`: `CMP qword [0x1403c13a0],RAX; JNZ 0x1402c7562`).
* A second dispatch reads the shared scene key `g_sceneState` (`DAT_147fc6fc4`,
  `int`; cases `0..7`, `9`, `10`, `0xb`, `0x14..0x17`, `0x1e`, `100`), the
  state-machine half of the function.
* The function exits through a shared path that increments `g_sceneState` at
  `0x1402c755c` (`INC dword [0x147fc6fc4]`), not a constant reset to 1. The
  `state == 0` (`SCR_CREDITS`) path sets it to 1.
* Ghidra function-body coverage is fragmented: the defined body is 29,456 bytes
  in 18 chunks over the 109,658-byte span `0x1402ac970..0x1402c75c9` (`0x1ac5a`),
  with 17 gaps (80,202 bytes) holding 16,415 instructions and 2,813 `CALL`
  instructions (2,415 address-operand + 398 indirect; 214 direct targets). About
  105-106 direct targets are missing this function from `getCallingFunctions`;
  trust raw xrefs over caller lists for gap callees until the body coverage is
  fixed. The gaps are unowned MSVC switch-case blocks (all 17 checked with
  `getFunctionsOverlapping`: 0 overlapping functions). The cached 11,166-line
  decompile **already includes gap code** (Ghidra's decompiler follows control
  flow outside `getBody()`; calls to `GUI_initializeFleetMapGui` at line 6504 and
  `SCR_MISSILE_SpawnDefenders` at line 5390 are in gaps), so repairing the body
  fixes caller edges/stray `UndefinedFunction_` artifacts rather than decompile
  size. **2026-12-17 update:** the 17 gaps were verified unowned and fully
  instruction-covered, then unioned via `Function.setBody`; the body is now one
  contiguous 109,658-byte range (`missingCaller=0`, function count unchanged at
  5,719). Function renamed `Scene_UpdateLevelScript`.
