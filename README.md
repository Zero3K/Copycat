# Copycat 1.0 build 17 — partial decompilation and native C++ reconstruction (stage 22)

Current revision: Stage 22. See `analysis/stage22-recovery.md` for the current changes, live TCP tests, and limitations. Earlier sections are historical; later stage notes supersede them.

**Current build status:** the portable C++ code and production transport implementation build and run on Linux, including real loopback TCP tests. The Windows GUI and Winsock adapter have not been compiled or executed. This is a behavioral reconstruction plus manually lifted reference code, not the original source or a finished byte-compatible decompilation.

On a Windows machine with Visual Studio C++ and CMake, run `build-win32.bat Win32 Release` (or `build-win32.bat x64 Release`). The included `.github/workflows/windows-build.yml` is an optional build/test workflow for a repository containing this directory's contents at its root. It has not been run here. The application starts paused; no automatic startup registration or original-installation changes occur. Use synthetic test text on an isolated private network. The original's exact wire encoding and VB6 settings serialization are still unverified.

Original author: Cliff Cawley, r2 Studios. The original installer describes the software as freeware and retains the copyright; this project does not assert that it was open source or that its copyright has expired. The original binary is included as a reference extracted from the supplied installer. No original VB6 source was available.

## What was recovered

- The uploaded 670,744-byte EXE is an NSIS 2.0b1 installer. The non-solid raw-DEFLATE blocks were extracted directly, without running the installer or any payload. Block 5 is the actual 81,920-byte Copycat.exe. Blocks 6 and 7 correspond to the installer-listed MSCOMCTL.OCX and MSWINSCK.OCX.
- Copycat.exe is a 32-bit PE GUI binary with a native-code Visual Basic 6 project header (`VB5!` at VA 0x402CE0) and MSVBVM60.DLL imports. The entry point at 0x401A60 pushes the project header and calls the VB runtime startup thunk. PE timestamp: 2002-06-09 09:22:45 UTC (not a verified release date).
- Object names recovered: frmMain, clsInTray, modintray, mdlWinScks, mdlRegistry. Form controls include chkAutoStart, chkAuth, chkGetHost, sckServer, sckClient, tmrCheck, and a checked ListView.
- The program mirrors text clipboard contents to checked IPv4 peers, listens on port 9159, optionally filters incoming machines by the peer list, supports reverse host lookup and has tray UI. Original settings.dat, debug.log.txt and registry references were recovered. The installer license and original names are retained in the evidence.

## Files

- `src/recovered_logic.cpp`: manually lifted, partial C++ representations of identified original routines. Template adapters stand in for the VB/ActiveX runtime. This is a reference source, not a complete translation.
- `src/main.cpp`: independent behavioral reconstruction using Win32 and Winsock, no VB runtime or ActiveX dependency. Includes editable peer list, checkboxes, reverse lookup, tray icon, explicit sharing control, and text send/receive.
- `src/core.hpp`: portable logic used by the reconstruction; `tests/core_test.cpp` tests basic IPv4 parsing, known-peer matching and clipboard loop prevention.
- `analysis/Copycat.x86.asm`: objdump linear disassembly. It includes embedded metadata/data interpreted as instructions; not every line represents executable code.
- `analysis/function-map.tsv`: candidate routine starts and verified byte-level string-address references. Names of handlers below are inferred from strings and dispatch operations, not original symbols.
- `analysis/pe-imports.txt`, `strings-*`, `function-candidates.txt`, `sha256.txt`: static analysis evidence.
- `extracted/Copycat.exe`: unmodified extracted binary.

## Recovered routine map (preferred image virtual addresses)

| Address | Likely purpose | Supporting evidence |
| --- | --- | --- |
| 00408760 | Form startup/settings | Port 0x23C7 written at 0040A73A and 0040A7F3; settings.dat read at 0040A93E onward |
| 0040B2A0 | Debug log | debug.log.txt address referenced at 0040B305 |
| 0040B580 | Settings save / autostart | AutoStart referenced at 0040BB36; settings.dat at 0040B625; __vbaPrintFile calls |
| 0040C390 | Client Connect | BSTR from [this+0x38] passed to dispatch 0x43 at 0040C454–0040C483 |
| 0040C4E0 | Client error | Client recoverable error and socket close path |
| 0040C620 | Client SendComplete | Log at 0040C66E; Close dispatch 0x46 |
| 0040C700 | Server Close | Close and Listen dispatches 0x46/0x41 |
| 0040C8A0 | Server ConnectionRequest | Accepting connection string; Accept dispatch 0x42 |
| 0040CA60 | Server DataArrival | GetData dispatch 0x44 with by-reference BSTR 0x4008; subsequent receive and local clipboard messages |
| 0040DFA0 | Clipboard timer | __vbaStrCmp at 0040E145; change logging, connection and sent/error status strings |

The form member at +0x38 is a BSTR shared by the send, receive and clipboard comparison routines. The +0x34 word gates logging. COM member names are inferred from their call sites. 45 candidate function starts were found by scanning for the usual x86 frame prologue; additional functions may use other prologues.

## Build

On Windows with Visual Studio and CMake:

```powershell
cmake -S . -B build -A Win32
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The expected reconstructed GUI output is `build/Release/Copycat.exe` (distinct from `extracted/Copycat.exe`). A 64-bit build can also be attempted; neither Windows configuration was tested here. On Linux, CMake builds the portable tests and reference source object only.

## Verification and differences

The portable C++17 core tests passed on Linux and the reference source compiled as an object. A full Windows build and a live comparison against the original application were not performed: the environment has no Windows compiler/SDK or Windows runtime. No automatic decompiler was available; the source is a manual partial semantic lift plus a new implementation, not the full original source.

The original passes a BSTR to the Winsock control and receives through its GetData event; exact byte encoding, frame boundaries, partial reads, peer authorization branches need more verification; sequential client behavior is now recovered. The new implementation assumes ANSI raw TCP bytes delimited by connection close, uses asynchronous sequential outgoing connections (Stage 3), limits messages to 1 MiB, suppresses retransmission of received text and requires explicit opt-in to start sharing. It defaults to accepting only known peers. Do not assume protocol interoperability with the original until packet captures verify it. IPv4 allowlisting is not cryptographic authentication. Clipboard text may contain passwords or other sensitive information; use only between trusted hosts on a private network and stop sharing when not needed.

The original settings structure has been recovered statically; the new program still uses a separate `Copycat-reconstruction.settings` file in LOCALAPPDATA, now with the inferred legacy layout and support for migrating its previous versioned format. Import/Export buttons allow explicit interoperability testing with a legacy settings.dat. Actual VB6 formatting and encoding remain unverified. The original startup registry registration, debug log writer, auto-update metadata, multiple-instance switches, uninstall path, full tray/menu behavior are not implemented (original application icon recovered). The GUI layout is newly written. The reconstructed polling interval (350 ms), 15-second connection timeout and connection limit are new implementation choices, not recovered constants. Reverse hostname lookup is synchronous and may briefly block the UI. Windows integration and compatibility remain untested.

## Next reverse-engineering step

Map the remaining VB object table and event tables to native method addresses, finish lifting the timer at 0040DFA0, and resolve the exact registry Run value and tray menu routines. Capture the original program's traffic using two isolated Windows test VMs and non-sensitive test text to determine encoding/framing; compare settings.dat created by the original against the inferred layout before claiming compatibility.

Stage 2 tests: `core_test` and `legacy_test` passed in Debug on Linux. Legacy fixtures are synthetic, not generated by VB6. The Windows GUI, resource compiler and socket behavior remain untested.

## Stage 3 changes

- Recovered the timer's checked-peer loop, single-client sequencing, error flag, terminal states and timer-disable/enable operations. `src/timer_reference.hpp` is the semantic lift; `src/send_batch.hpp` is the nonblocking production adaptation.
- Production polling waits for the current outgoing connection and queued peers; pending addresses are rechecked against the live selection. The payload is snapshotted rather than allowing receive callbacks to overwrite a send in progress.
- Recovered the registry helper call sequences and string/binary read branches; `src/registry_reference.cpp` provides bounded Win32 equivalents, compiled as reference objects on Windows, not invoked by the application. No automatic startup or registry changes are performed.
- Added regression tests for send-batch ordering, revocation, and the lifted timer's control flow. See `analysis/stage3-recovery.md` for exact addresses and uncertainties.
- Windows build and live network interoperability remain untested.

## Stage 4 changes

- Recovered clsInTray's ten-message dispatch table, notification icon record, callback message (0x405), AddIcon/ModifyIcon/RemoveIcon, hidden window setup and Explorer restart recovery. See `analysis/stage4-recovery.md`, `analysis/tray.x86.asm`, `src/tray_reference.hpp` and `src/tray_win32.hpp`.
- Integrated a native tray class, with separately tracked desired and successful registration, and restoration of the window if Explorer recreation fails. Uses the main HWND rather than the original hidden helper. Original menu labels and full form event mapping are still not recovered.
- Recovered the Winsock 1.1 startup, cleanup and reverse lookup helper; `src/winsocks_reference.hpp` lifts these operations into C++, with balanced startup/cleanup on all paths. The network transport retains its existing Winsock 2.2 implementation and unverified raw TCP encoding assumption.
- Five portable Debug tests pass, including the new tray lifecycle and message-mapping test. Windows build, live tray/hostname behavior and VB6 interoperability remain untested.

## Stage 5 changes

- Extracted 22 serialized form-control/menu records and resolved 23 native event callbacks through the original VB6 descriptor and thunk tables. See `analysis/stage5-recovery.md`, `analysis/extract_form.py`, `analysis/form-controls.tsv`, and `analysis/form-events.tsv`.
- Reconstructed the original Options and Clipboard Mirrors groups, Add Clipboard Mirror dialog, popup captions and separator ordering, authorization menu check, close-to-tray behavior, and one-second timer interval. Restores saved visibility only when a tray icon is present. Tray tooltip indicates sharing status. The original layout is not pixel-exact; AutoStart is intentionally not enabled, and explicit sharing consent is retained. The earlier 350 ms polling statement above refers to prior stages.
- Six C++ portable test suites and one Python metadata verification test pass. Windows build and original interoperability remain unverified. Next: resolve the initialization routine's command-line and registry branches and verify settings and network format on isolated Windows systems using non-sensitive text.

## Stage 6 changes

- Recovered the Form_Load duplicate-instance branch (`uninstall` exception, `multiinst` temporary caption, FindWindowA, ShowWindow, SetForegroundWindow) and most of the registry lifecycle. `analysis/stage6-recovery.md` separates binary-proven evidence from semantic interpretation; `analysis/startup.x86.asm`, `analysis/unload.x86.asm`, and `analysis/registry-delete-key.x86.asm` retain the original disassembly.
- `src/startup_reference.hpp` contains portable reference logic for command routing, legacy path construction, local update metadata, AutoStart and Run entries, and the uninstall operation sequence. Registry operations remain data-only, not executed. Exact VB ordinal semantics and Run command quoting remain unresolved.
- The Win32 reconstruction now tries to restore an existing instance when launched again, using its own class and named mutex. It recognizes the uninstall token but shows a non-destructive informational message rather than deleting files or registry entries. No automatic autostart or sharing is introduced. The previous 350 ms statement and earlier descriptions of missing features refer to historical stages.
- Seven portable C++ tests plus two binary verification scripts pass in Debug (9/9). Windows compilation, actual Win32 behavior, original settings serialization and wire interoperability remain unverified. The next step is to examine the original data-arrival and send-completion callbacks and validate TCP stream encoding and framing with isolated Windows test systems.

## Stage 7 — Winsock event handlers

Recovered semantic models of all seven Winsock callbacks in `src/network_reference.hpp`; see `analysis/stage7-recovery.md` for instruction addresses and limitations. The original passes one BSTR to SendData and one by-reference BSTR to GetData; no application-level message framing is shown. Exact OCX wire encoding and event boundaries are not verified. The native receiver now uses `src/receive_buffer.hpp` to commit nonempty bounded text only on orderly EOF, rejecting partial resets, NULs, and overflow. This intentional difference prevents empty connections from erasing the clipboard. Explicit sharing activation and peer authorization remain in effect. 12/12 portable and binary-metadata tests passed in a Linux Debug build (`analysis/test-results-stage7.txt`); Windows build and live protocol compatibility remain untested.

## Stage 8 changes

- Recovered Add Machine input gate and duplicate paths, ListView Delete and right-click event branches, selected-item removal, hostname lookup status transitions, and original About message. `src/machine_reference.hpp` models the semantics; `analysis/stage8-recovery.md` records evidence and uncertainties.
- Integrated Delete-key removal, checked selection bounds, full-input validation, selection restoration after add/lookup, hostname-query status text, and original About wording. Retained explicit sharing activation, unchecked new peers, strict IPv4 validation and visible IP labels. The original preliminary dot test and inferred checked property are reference evidence, not production policy.
- Linux Debug CTest: 14/14 passed, including two new tests. Windows build and live network compatibility remain untested. Older sections describe historical stages and are superseded by later stage notes.


## Stage 9 changes

- Lifted the original debug log routine, confirmed the disabled startup logging flag, resolved the machine-status Time calls, and recovered checkbox/menu authorization conversion. See `analysis/stage9-recovery.md` and `src/diagnostics_reference.hpp`.
- Parsed the actual PE import lookup table; all 120 imports now have labels, including 23 previously unresolved ordinal-only imports identified using a published VB6 export list. The direct IAT call map covers 1,035 syntactic call sites, not a full call graph.
- Native GUI updates now show local-time status prefixes. Optional local event-only diagnostics (`-DCOPYCAT_DIAGNOSTICS=ON`) use a separate log path and are disabled by default; clipboard text is not logged. Explicit sharing activation and other intentional safeguards remain unchanged.
- Linux Debug CTest: 16/16 passed. Windows-specific code is not compiled or tested here; exact original protocol and serialization compatibility remain unverified.

## Stage 10: settings and COM interface recovery

See `analysis/stage10-recovery.md` for the recovered Input # / Line Input #
distinction, original print descriptors, signed 16-bit registry decoder and
COM method evidence. `analysis/settings-com-members.tsv` maps 12 methods across
four interface GUIDs. `src/registry_decode.hpp` is used by the detached registry
reference helpers. The legacy settings parser now bounds allocation while reading
and rejects malformed inputs and broadcast peers. Added portable regression tests
and original-binary verification. Actual VB6 serialization and Windows execution
remain unverified; explicit sharing activation remains required.

## Stage 11: native routine and COM call index

`analysis/stage11-recovery.md` describes a reproducible, binary-checked static
call index covering 49 candidate routines, 25 API stubs, 152 HRESULT descriptor
contexts and 18 annotated late-bound call sites. The 49 include four frameless
helpers missed by the initial prologue scan. `src/tray_properties_reference.hpp`
models the icon/tooltip properties and supplies a bounded native tooltip buffer.
Linux Debug CTest: 22/22 passed. No original code executed; no Windows build or
live compatibility test performed. Candidate boundaries, indirect targets and
semantic labels are not authoritative VB symbols. Prior safeguards remain.

## Stage 12: project object and register-call recovery

`analysis/stage12-recovery.md` explains the five object descriptors, eleven
tray method jumps, five lifecycle interface entries, ten tray switch cases,
and 127 locally resolved register-indirect runtime call sites. Another 95
register calls remain unresolved by the local analysis. The C++ tray reference
now includes the original numeric RaiseEvent indices and a tested adapter.
Linux Debug CTest: 25/25 passed. No original program execution, Windows build,
or live protocol compatibility test was performed. Existing safeguards remain.

## Stage 13: cross-branch import and tray window recovery

See `analysis/stage13-recovery.md`. The normal-flow fixed-point analysis
reproduces all 127 previous register IAT mappings and maps 95 more, covering
all 222 indexed register-indirect call sites under stated ABI assumptions.
167 memory-indirect sites have matching HRESULT/IID evidence, plus two
separately verified shared tray error paths. The new portable tray window
reference models lazy message registration and default-window forwarding;
the native GUI retains its safe zero-message guard and existing architecture.
Linux Debug CTest: 28/28 passed. No Windows build or live compatibility tests.

## Stage 14: form method and control getter recovery

See `analysis/stage14-recovery.md`. All 22 resource control IDs match their
native descriptors, and 11 context anchors identify 87 control getter calls.
The 29-entry form method table contains 24 native jumps and five runtime
adapters. All 360 indexed memory-indirect sites now have a classification,
including 123 newly specific annotations and 68 generic IUnknown candidates;
this does not mean all concrete destinations are known. The portable form
reference models QueryUnload's cancel/hide versus tray cleanup branches.
The native window uses a shared visibility classifier and retains its existing
accessibility and sharing safeguards. Linux Debug CTest: 30/30 passed.
Windows compilation and runtime compatibility remain unverified.

## Stage 15: shared form state and native routine audit

The timer and network reference routines now share one portable UTF-16 `FormState`. Six original form fields are mapped, including the newly identified +3Ch persistence-suppression flag and +40h directory string. All five remaining form runtime adapters have identified import targets. See `analysis/stage15-recovery.md`, `analysis/form-state-fields.tsv`, `analysis/form-runtime-adapters.tsv` and `analysis/native-translation-audit.tsv` for evidence and remaining gaps across all 49 candidate functions. Debug CMake/CTest: 32/32 passed. The native GUI and its clipboard-sharing safeguards are unchanged; Windows compilation and protocol compatibility remain unverified.


## Stage 16 — lifecycle and compatibility corrections

See `analysis/stage16-recovery.md` for the recovered startup/unload order, quoted Run command, raw AutoStart checkbox handling, tray constructor/termination details and corrected offline receipt comparison. The native application continues to require explicit sharing activation and does not automatically modify startup registry entries.

Both Linux Debug and Release builds pass all 34 tests, including the new lifecycle test and original binary verification. Test assertions remain enabled in Release. To build the Windows x86 version, install Visual Studio with Desktop development with C++ and CMake, then run `build-win32.bat` in this directory. Windows compilation remains unverified here.

## Stage 17

See `analysis/stage17-recovery.md` for the original reverse lookup branches, duplicate machine warning text, registry call sequences and tooltip evidence. The native Add dialog now includes the duplicate peer's key and optional hostname. Registry references reject embedded NULs and changed query types; the original LenBstr count is separately modeled. New portable and original-binary tests bring Release CTest to 36/36. Windows compilation and runtime compatibility remain unverified.

## Stage 18 — original geometry and integration

See `analysis/stage18-recovery.md`. The original ListView's candidate twip dimensions are independently corroborated by the ActiveX HIMETRIC extent. The native application now consumes recovered ListView and Add Machine geometry at 96 DPI, with additional native controls retained. It consistently selects ANSI Windows APIs, adds keyboard traversal and checks for initialization/list refresh failures. Startup settings migration is consolidated in a bounded transactional parser, and repeated CMake test declarations are simplified. Linux Release CTest: 39/39 passed. Windows-specific code remains uncompiled and untested; original rendered layout and exact wire/settings compatibility remain unverified. Explicit sharing activation and the existing authorization safeguards remain unchanged.

## Stage 19 — form properties and native clipboard module

Recovered both frame sizes and all three checkbox rectangles from packed WORDs,
and an explicit Options-frame record consistent with 8.25-point bold MS Sans
Serif. The native GUI uses the recovered frame sizes and checkbox positions;
font inheritance, checkbox defaults and ActiveX styles remain unverified.
`src/clipboard_win32.cpp` separates CF_TEXT operations from main.cpp and
`src/clipboard_text.hpp` provides bounded text decoding and validation.
Linux Release CTest: 41/41 passed (23 C++, 18 Python). Windows compilation and
original application compatibility remain untested. No new native function
is claimed fully decompiled. See `analysis/stage19-recovery.md` for evidence
and intentional differences.

## Stage 20 — native Winsock transport and mirror list modules

The native controller now delegates socket ownership, asynchronous events,
timeouts and byte buffering to `transport_win32`, and ListView operations to
`mirror_list_win32`. Main.cpp is 276 lines (previously 358). Existing explicit
sharing, authorization, sequential transmission and local-only diagnostics
remain. Empty outbound payloads are skipped; incoming sockets are closed
before notifying the UI. Linux Release CTest: 42/42 passed (24 C++, 18 Python).
See `analysis/stage20-recovery.md` for scope, intentional differences and
remaining Windows build and protocol verification requirements. No new
original native routine is claimed fully decompiled in this stage.

## Stage 21 — native persistence, dialogs and controls

Settings I/O, modal dialogs and window-control creation now have independent
Win32 modules. Validated settings replacement uses a same-directory temporary
file; unreadable existing settings are protected against automatic overwrite
until the user explicitly confirms a valid import. Main.cpp is 250 lines
(previously 276). Linux Release CTest: 43/43 passed (25 C++, 18 Python).
A Windows-only settings integration test is included but not run. Native
Windows compilation, actual VB6 settings and wire compatibility remain
unverified. No additional original machine-code routine is claimed fully
decompiled. See `analysis/stage21-recovery.md` for details.

## Stage 22 — real transport verification and Windows build preparation

- Recovered candidate Form1 client geometry (6135 x 5055 twips) independently
  corroborated by the frame margins. The native application now requests its
  client area explicitly, including room for extra controls.
- Replaced WSAAsyncSelect with bounded nonblocking polling and added a narrow
  Windows/Linux socket adapter. Actual transport TCP integration is now tested
  on Linux. Explicit opt-in and the default known-peer receive policy remain.
- Improved send cancellation, incoming authorization rechecks, timeouts,
  shutdown, tray accessibility, clipboard baseline handling and settings-path
  failure behavior. Added a Windows GUI integration test and optional x86/x64
  GitHub Actions build workflow.
- GCC Debug, GCC Release and Clang ASan/UBSan Debug each passed 45/45 tests.
  Windows GUI, Winsock adapter and Windows-only integration tests remain
  uncompiled and untested. Original VB6 interoperability remains unverified.
  See `analysis/stage22-recovery.md` and `analysis/test-results-stage22.txt`.
