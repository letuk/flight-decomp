# General
- Suggest tooling that can be provided by the user if useful to accomplish a certain task.
- Do not use the computer skill. Ask the user to open applications like the sim or to perform actions like creating a new project or build if they are not directly controllable by via an API or MCP and deemed necessary for progression
- If asked to perform actions using the computer skill, note that clicking in sim has no effect because the in game mouse hides and only appears again when the user moves it.
- Keep only one project folder and its corresponding files. Do not create iteration specific files and folders. Perform iterations within the same project. Exceptions are only allowed when performing tests in which case they shall be kept separate from the main project.
- Keep the naming of scripts and other tooling that gets reused for other binaries general.
- Write documentation always in english

# Analysis
- Keep the found parts like functions, types and structures in an inventory where they are linked with their respective adresses

# Source reconstruction

- Aim for readable, idiomatic C or C++ that a developer using the original toolchain could plausibly have written. Use structured control flow, descriptive names and types supported by the evidence. Recover operations, ownership and error handling from the observed behavior. Treat inferred names and source structure as reconstructions.
- Annotate each reconstructed function definition with its verified original binary and entry VA, for example `// Original: fsx.exe 0x010019e0`. Label reconstruction-only helpers and wrappers explicitly. If one source definition represents multiple original entry points, list the verified addresses and identify their roles.
- Use C++ classes when the evidence supports instance state, ownership, inheritance or virtual dispatch. Express abstract interfaces with virtual and pure virtual members where supported by the evidence, and model construction and destruction with C++ lifetime semantics. Reserve C-style structs and explicit function tables for verified C interfaces or concrete ABI constraints. Document any such constraint and verify vtable layout, slot signatures and target signatures separately.
- Organize new source into cohesive translation units where clear subsystem or ownership boundaries are supported by the evidence. Keep closely related functions and small helpers together with their owning code. Preserve source layout and linkage where verified build evidence shows they affect matching.
- Keep inline assembly and `goto` out of reconstructed source. Avoid instruction-by-instruction translations, artificial temporary variables, opaque macros and casts used solely to reproduce register allocation. Use supported intrinsics or calling-convention annotations where the behavior or ABI warrants them.
- Pursue byte matches through plausible source forms and supported build options. Exclude hard-coded machine-code bytes, binary patching and dummy operations added solely to force a match.
- Look out for possible use of known libraries that might have been statically linked when analyzing the original. Use these libraries instead of trying to reconstruct the entire source of it.

# Tooling
- Use reccmp to generate html reports