if(UNIX)
    list(APPEND breakpadSources
        google-breakpad/src/client/minidump_file_writer.cc
        google-breakpad/src/common/convert_UTF.cc
        google-breakpad/src/common/string_conversion.cc
    )

    if(APPLE)
        list(APPEND breakpadSources
            google-breakpad/src/client/mac/crash_generation/crash_generation_client.cc
            google-breakpad/src/client/mac/crash_generation/crash_generation_server.cc
            # instead of google-breakpad/src/client/mac/handler/breakpad_nlist_64.cc (APSL-2.0); the stub
            # implements breakpad_nlist_64.h of the submodule (335e616): check it when bumping the submodule
            breakpad_nlist_stub.cc
            google-breakpad/src/client/mac/handler/dynamic_images.cc
            # patched, see below
            ${CMAKE_CURRENT_BINARY_DIR}/exception_handler.cc
            google-breakpad/src/client/mac/handler/minidump_generator.cc
            google-breakpad/src/client/mac/handler/protected_memory_allocator.cc
            google-breakpad/src/common/mac/file_id.cc
            google-breakpad/src/common/mac/macho_id.cc
            google-breakpad/src/common/mac/macho_utilities.cc
            google-breakpad/src/common/mac/macho_walker.cc
            google-breakpad/src/common/mac/string_utilities.cc
            google-breakpad/src/common/mac/macho_reader.cc
            google-breakpad/src/common/md5.cc
            google-breakpad/src/common/mac/MachIPC.mm
            google-breakpad/src/common/dwarf/dwarf2reader.cc
            google-breakpad/src/common/mac/bootstrap_compat.cc
            google-breakpad/src/common/dwarf_cfi_to_module.cc
        )
    else()
        list(APPEND breakpadSources
            google-breakpad/src/client/linux/crash_generation/crash_generation_client.cc
            google-breakpad/src/client/linux/handler/exception_handler.cc
            google-breakpad/src/client/linux/handler/minidump_descriptor.cc
            google-breakpad/src/client/linux/log/log.cc
            google-breakpad/src/client/linux/minidump_writer/linux_dumper.cc
            google-breakpad/src/client/linux/minidump_writer/linux_ptrace_dumper.cc
            google-breakpad/src/client/linux/minidump_writer/minidump_writer.cc
            google-breakpad/src/common/linux/elfutils.cc
            google-breakpad/src/common/linux/file_id.cc
            google-breakpad/src/common/linux/guid_creator.cc
            google-breakpad/src/common/linux/linux_libc_support.cc
            google-breakpad/src/common/linux/memory_mapped_file.cc
            google-breakpad/src/common/linux/safe_readlink.cc
        )
    endif()
endif()

if(WIN32)
    list(APPEND breakpadSources
        google-breakpad/src/client/windows/handler/exception_handler.cc
        google-breakpad/src/client/windows/crash_generation/crash_generation_client.cc
        google-breakpad/src/common/windows/guid_string.cc
    )
endif()


if(APPLE)
    # Breakpad's handler thread reads the ExceptionHandler (handler_port_) at the top of each loop.
    # It was detached, so ~ExceptionHandler() could free the object before the thread got to read
    # it, for a handler deleted soon after it was created. Joinable instead, and Teardown() joins it
    # after the shutdown message, on which it returns without touching the object again. Not fixed
    # upstream as of 5dea89f6 (2026-11): check this when bumping the submodule.
    set(_eh_source ${CMAKE_CURRENT_SOURCE_DIR}/google-breakpad/src/client/mac/handler/exception_handler.cc)
    set(_eh_output ${CMAKE_CURRENT_BINARY_DIR}/exception_handler.cc)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_eh_source})
    file(READ ${_eh_source} _eh)
    function(_eh_replace from to)
        string(FIND "${_eh}" "${from}" _pos)
        if(_pos EQUAL -1)
            message(FATAL_ERROR "breakpad exception_handler.cc: '${from}' not found; update the patch")
        endif()
        string(REPLACE "${from}" "${to}" _eh "${_eh}")
        set(_eh "${_eh}" PARENT_SCOPE)
    endfunction()
    _eh_replace("PTHREAD_CREATE_DETACHED" "PTHREAD_CREATE_JOINABLE")
    _eh_replace("  handler_thread_ = NULL;\n  handler_port_ = MACH_PORT_NULL;"
        "  // libcrashreporter-qt: wait until the handler thread has stopped reading this object.\n  if (handler_thread_ && !pthread_equal(handler_thread_, pthread_self()))\n    pthread_join(handler_thread_, NULL);\n  handler_thread_ = NULL;\n  handler_port_ = MACH_PORT_NULL;")
    # Rewritten only when it changes, so that a reconfigure does not rebuild it.
    set(_eh_current "")
    if(EXISTS ${_eh_output})
        file(READ ${_eh_output} _eh_current)
    endif()
    if(NOT _eh_current STREQUAL _eh)
        file(WRITE ${_eh_output} "${_eh}")
    endif()
    set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/exception_handler.cc PROPERTIES
        INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR}/google-breakpad/src/client/mac/handler)
endif()

add_library(crashreporter-breakpad STATIC ${breakpadSources} )
target_include_directories(crashreporter-breakpad PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/google-breakpad/src/>)
add_library(PkgConfig::BREAKPAD ALIAS crashreporter-breakpad)

if(NOT MSVC)
    target_link_libraries(crashreporter-breakpad pthread)
endif()

if(WIN32)
    target_compile_definitions(crashreporter-breakpad PRIVATE UNICODE _UNICODE)
    if(NOT MSVC)
        target_compile_options(crashreporter-breakpad PRIVATE -fshort-wchar)
        target_link_libraries(crashreporter-breakpad PRIVATE "mingwex")
    endif()
endif()

install(TARGETS crashreporter-breakpad EXPORT CrashReporterQtTargets ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
