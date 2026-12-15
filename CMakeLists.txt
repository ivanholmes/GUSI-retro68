cmake_minimum_required(VERSION 3.13)
project(GUSI2 CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

find_program(NOTANGLE_EXECUTABLE notangle REQUIRED
    DOC "noweb notangle tool used to generate GUSI sources from .nw files")

set(GUSI_WEB_SOURCES
    GUSIBasics GUSIBuffer GUSIConfig GUSIContext GUSIContextQueue
    GUSIDCon GUSIDescriptor GUSIDevice GUSIDiag GUSIFactory
    GUSIFSWrappers GUSIFileSpec GUSIInet GUSIMacFile GUSIMTInet
    GUSIMTNetDB GUSIMTTcp GUSIMTUdp GUSINetDB GUSINull
    GUSIOTInet GUSIOTNetDB GUSIOpenTransport GUSIPOSIX GUSIPPC
    GUSIPThread GUSIPipe GUSISignal GUSISocket GUSISocketMixins
    GUSISpecific GUSITimer
)

set(GUSI_GEN_SRC ${CMAKE_CURRENT_BINARY_DIR}/generated/src)
set(GUSI_GEN_INC ${CMAKE_CURRENT_BINARY_DIR}/generated/include)
set(GUSI_NOWEB_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/cmake/Notangle.cmake)

set(GUSI_GENERATED_SOURCES)
set(GUSI_GENERATED_HEADERS)
foreach(name IN LISTS GUSI_WEB_SOURCES)
    set(src_out ${GUSI_GEN_SRC}/${name}.cp)
    set(hdr_out ${GUSI_GEN_INC}/${name}.h)
    set(nw_in ${CMAKE_CURRENT_SOURCE_DIR}/src/${name}.nw)

    add_custom_command(
        OUTPUT ${src_out}
        COMMAND ${CMAKE_COMMAND}
            -DNOTANGLE=${NOTANGLE_EXECUTABLE}
            -DCHUNK=${name}.cp
            -DINPUT=${nw_in}
            -DOUTPUT=${src_out}
            -P ${GUSI_NOWEB_SCRIPT}
        DEPENDS ${nw_in}
        VERBATIM
    )
    add_custom_command(
        OUTPUT ${hdr_out}
        COMMAND ${CMAKE_COMMAND}
            -DNOTANGLE=${NOTANGLE_EXECUTABLE}
            -DCHUNK=${name}.h
            -DINPUT=${nw_in}
            -DOUTPUT=${hdr_out}
            -P ${GUSI_NOWEB_SCRIPT}
        DEPENDS ${nw_in}
        VERBATIM
    )
    list(APPEND GUSI_GENERATED_SOURCES ${src_out})
    list(APPEND GUSI_GENERATED_HEADERS ${hdr_out})
endforeach()

# Extra generated headers from literate sources.
add_custom_command(
    OUTPUT ${GUSI_GEN_SRC}/GUSIInternal.h
    COMMAND ${CMAKE_COMMAND}
        -DNOTANGLE=${NOTANGLE_EXECUTABLE}
        -DCHUNK=GUSIInternal.h
        -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/src/GUSIBasics.nw
        -DOUTPUT=${GUSI_GEN_SRC}/GUSIInternal.h
        -P ${GUSI_NOWEB_SCRIPT}
    DEPENDS src/GUSIBasics.nw
    VERBATIM
)
add_custom_command(
    OUTPUT ${GUSI_GEN_INC}/pthread.h
    COMMAND ${CMAKE_COMMAND}
        -DNOTANGLE=${NOTANGLE_EXECUTABLE}
        -DCHUNK=pthread.h
        -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/src/GUSIPThread.nw
        -DOUTPUT=${GUSI_GEN_INC}/pthread.h
        -P ${GUSI_NOWEB_SCRIPT}
    DEPENDS src/GUSIPThread.nw
    VERBATIM
)
add_custom_command(
    OUTPUT ${GUSI_GEN_INC}/sched.h
    COMMAND ${CMAKE_COMMAND}
        -DNOTANGLE=${NOTANGLE_EXECUTABLE}
        -DCHUNK=sched.h
        -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/src/GUSIPThread.nw
        -DOUTPUT=${GUSI_GEN_INC}/sched.h
        -P ${GUSI_NOWEB_SCRIPT}
    DEPENDS src/GUSIPThread.nw
    VERBATIM
)
add_custom_command(
    OUTPUT ${GUSI_GEN_INC}/sys/ppc.h
    COMMAND ${CMAKE_COMMAND}
        -DNOTANGLE=${NOTANGLE_EXECUTABLE}
        -DCHUNK=sys/ppc.h
        -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/src/GUSIPPC.nw
        -DOUTPUT=${GUSI_GEN_INC}/sys/ppc.h
        -P ${GUSI_NOWEB_SCRIPT}
    DEPENDS src/GUSIPPC.nw
    VERBATIM
)
list(APPEND GUSI_GENERATED_HEADERS
    ${GUSI_GEN_SRC}/GUSIInternal.h
    ${GUSI_GEN_INC}/pthread.h
    ${GUSI_GEN_INC}/sched.h
    ${GUSI_GEN_INC}/sys/ppc.h
)

add_custom_target(GUSI_GENERATED ALL
    DEPENDS ${GUSI_GENERATED_SOURCES} ${GUSI_GENERATED_HEADERS})

set(GUSI_HAND_SOURCES
    src/GUSICompat.cp
    src/GUSIRetro68.cp
)

set_source_files_properties(
    ${GUSI_GENERATED_SOURCES} ${GUSI_HAND_SOURCES}
    PROPERTIES LANGUAGE CXX)

add_library(GUSI STATIC ${GUSI_GENERATED_SOURCES} ${GUSI_HAND_SOURCES})
add_dependencies(GUSI GUSI_GENERATED)
target_include_directories(GUSI PUBLIC
    ${GUSI_GEN_INC}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
    ${GUSI_GEN_SRC}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_compile_options(GUSI PRIVATE -Wno-write-strings -Wno-deprecated-declarations)
target_link_libraries(GUSI PUBLIC
    OpenTransportAppPPC OpenTransportLib OpenTptInetPPC
    OpenTptInternetLib ThreadsLib InterfaceLib)

option(GUSI_BUILD_EXAMPLES "Build the minimal Retro68 example application" ON)
if(GUSI_BUILD_EXAMPLES AND CMAKE_SYSTEM_NAME MATCHES RetroPPC AND COMMAND add_application)
    set_source_files_properties(Examples/smoke.cp PROPERTIES LANGUAGE CXX)
    add_application(GUSISmoke Examples/smoke.cp CONSOLE)
    target_link_libraries(GUSISmoke GUSI)

    set_source_files_properties(tests/GUSITests.cp PROPERTIES LANGUAGE CXX)
    add_application(GUSITests tests/GUSITests.cp CONSOLE)
    target_link_libraries(GUSITests GUSI)
endif()
