cmake_minimum_required(VERSION 3.20)
project(FLIGHT CXX C)

# Matching builds require the Visual C++ 2010 SP1 toolset (cl 16.00.40219.01).
# Configure from a VS2010 "vcvars32" environment with the Ninja generator, see
# notes/toolchain.md. Other compilers can build the sources but never match.
if(MSVC AND NOT MSVC_VERSION EQUAL 1600)
    message(WARNING "Compiler is MSVC ${MSVC_VERSION}; matching requires MSVC 1600 (VS2010 SP1)")
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/reccmp.cmake")

# Unicode MFC application using the shared MFC/CRT DLLs (mfc100u.dll, msvcr100.dll).
add_executable(FLIGHT WIN32
    src/flight/FlightApp.cpp
    src/engine/Application.cpp
    src/stubs/Placeholders.cpp
    src/engine/AppServices.h
    src/engine/Application.h
    src/engine/ComPtr.h
    src/engine/Config.h
    src/engine/EtwTrace.h
    src/engine/Localization.h
    src/engine/Memory.h
    src/engine/Modules.h
    src/engine/Services.h
    src/flight/FlightApp.h
)
target_compile_definitions(FLIGHT PRIVATE UNICODE _UNICODE _AFXDLL WIN32 _WINDOWS NDEBUG)

if(MSVC)
    # Flags inferred from the original image (see notes/flight.exe/overview.md).
    # /GL + /LTCG are confirmed (Rich Utc1600_LTCG_CPP, EDI-based custom calling
    # conventions). /O2 with /Ob2 and /Oy- are confirmed by matching experiments
    # (notes/flight.exe/flightapp.md).
    target_compile_options(FLIGHT PRIVATE /O2 /Oy- /arch:SSE2 /GL /GS /EHsc /Zi /MD /W3)
    target_link_options(FLIGHT PRIVATE
        /LTCG /DEBUG /LARGEADDRESSAWARE /DYNAMICBASE /NXCOMPAT /SAFESEH
        /STACK:0x40000 /OPT:REF /OPT:ICF
        /ENTRY:wWinMainCRTStartup)
endif()

if(MSVC)
    target_link_libraries(FLIGHT PRIVATE version gdiplus winmm)
    # Placeholders must stay opaque to link-time code generation (/GL-) and keep distinct addresses (/Gy-: no COMDATs, so /OPT:ICF cannot fold them).
    set_source_files_properties(src/stubs/Placeholders.cpp PROPERTIES COMPILE_OPTIONS "/GL-;/Gy-")
endif()

reccmp_add_target(FLIGHT ID FLIGHT)
set_property(TARGET FLIGHT PROPERTY OUTPUT_NAME "Flight")

reccmp_configure()
