# examples/CMakeLists.txt - Example programs for treecc

find_program(YACC_EXECUTABLE NAMES bison yacc)
find_program(LEX_EXECUTABLE NAMES flex lex)

if(YACC_EXECUTABLE AND LEX_EXECUTABLE)
    
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/gram_c.c ${CMAKE_CURRENT_BINARY_DIR}/gram_c.h
        COMMAND ${YACC_EXECUTABLE} -d -o ${CMAKE_CURRENT_BINARY_DIR}/gram_c.c ${CMAKE_CURRENT_SOURCE_DIR}/gram_c.y
        DEPENDS gram_c.y
        COMMENT "Generating C parser"
    )
    
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/scan_c.c
        COMMAND ${LEX_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scan_c.l
        COMMAND ${CMAKE_COMMAND} -E copy lex.yy.c ${CMAKE_CURRENT_BINARY_DIR}/scan_c.c
        DEPENDS scan_c.l
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "Generating C lexer"
    )
    
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/expr_c.c ${CMAKE_CURRENT_BINARY_DIR}/expr_c.h
        COMMAND $<TARGET_FILE:treecc> -o ${CMAKE_CURRENT_BINARY_DIR}/expr_c.c -h ${CMAKE_CURRENT_BINARY_DIR}/expr_c.h ${CMAKE_CURRENT_SOURCE_DIR}/expr_c.tc
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/expr_c.tc treecc
        COMMENT "Generating C AST files from expr_c.tc"
    )
    
    add_executable(expr_c
        ${CMAKE_CURRENT_BINARY_DIR}/gram_c.c
        ${CMAKE_CURRENT_BINARY_DIR}/scan_c.c
        ${CMAKE_CURRENT_BINARY_DIR}/expr_c.c
        ${CMAKE_CURRENT_BINARY_DIR}/expr_c.h
    )
    
    target_include_directories(expr_c PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
    
    find_library(MATH_LIBRARY m)
    if(MATH_LIBRARY)
        target_link_libraries(expr_c ${MATH_LIBRARY})
    endif()
    
    option(BUILD_CPP_EXAMPLE "Build C++ example" OFF)
    if(BUILD_CPP_EXAMPLE)
        add_custom_command(
            OUTPUT gram_cpp.cc gram_cpp.h
            COMMAND ${YACC_EXECUTABLE} -d -o gram_cpp.cc ${CMAKE_CURRENT_SOURCE_DIR}/gram_cpp.yy
            DEPENDS gram_cpp.yy
            COMMENT "Generating C++ parser"
        )
        
        add_custom_command(
            OUTPUT scan_cpp.cc
            COMMAND ${LEX_EXECUTABLE} -o scan_cpp.cc ${CMAKE_CURRENT_SOURCE_DIR}/scan_cpp.ll
            DEPENDS scan_cpp.ll
            COMMENT "Generating C++ lexer"
        )
        
        add_custom_command(
            OUTPUT expr_cpp.cc expr_cpp.h
            COMMAND $<TARGET_FILE:treecc> -o expr_cpp.cc -h expr_cpp.h ${CMAKE_CURRENT_SOURCE_DIR}/expr_cpp.tc
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/expr_cpp.tc treecc
            COMMENT "Generating C++ AST files from expr_cpp.tc"
        )
        
        add_executable(expr_cpp
            gram_cpp.cc
            scan_cpp.cc
            expr_cpp.cc
            expr_cpp.h
        )
        
        target_include_directories(expr_cpp PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
        set_target_properties(expr_cpp PROPERTIES LINKER_LANGUAGE CXX)
    endif()
    
else()
    message(STATUS "Yacc and/or Lex not found - skipping examples")
endif()

include(CheckLanguage)
find_package(BISON 3.2 QUIET)
find_package(FLEX QUIET)
check_language(CXX)
if(CMAKE_CXX_COMPILER)
    enable_language(CXX)
endif()

if(NOT BISON_FOUND)
    message(STATUS "Bison 3.2 or later not found - skipping the C++17 example")
elseif(NOT FLEX_FOUND)
    message(STATUS "Flex not found - skipping the C++17 example")
elseif(NOT "cxx_std_17" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
    message(STATUS "C++17 compiler not found - skipping the C++17 example")
else()
    function(add_cpp17_example TARGET DIRECTORY OWNERSHIP)
        file(MAKE_DIRECTORY ${DIRECTORY})

        add_custom_command(
            OUTPUT ${DIRECTORY}/gram_cpp17.cc ${DIRECTORY}/gram_cpp17.hh
            COMMAND ${BISON_EXECUTABLE} -d -o ${DIRECTORY}/gram_cpp17.cc ${CMAKE_CURRENT_SOURCE_DIR}/gram_cpp17.yy
            DEPENDS gram_cpp17.yy
            COMMENT "Generating the C++17 parser of ${TARGET}"
        )

        add_custom_command(
            OUTPUT ${DIRECTORY}/scan_cpp17.cc
            COMMAND ${FLEX_EXECUTABLE} -o ${DIRECTORY}/scan_cpp17.cc ${CMAKE_CURRENT_SOURCE_DIR}/scan_cpp17.ll
            DEPENDS scan_cpp17.ll
            COMMENT "Generating the C++17 lexer of ${TARGET}"
        )

        add_custom_command(
            OUTPUT ${DIRECTORY}/expr_cpp17.cc ${DIRECTORY}/expr_cpp17.h
            COMMAND $<TARGET_FILE:treecc> -O ownership=${OWNERSHIP} -o ${DIRECTORY}/expr_cpp17.cc -h ${DIRECTORY}/expr_cpp17.h ${CMAKE_CURRENT_SOURCE_DIR}/expr_cpp17.tc
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/expr_cpp17.tc treecc
            COMMENT "Generating the C++17 AST files of ${TARGET}"
        )

        add_executable(${TARGET}
            ${DIRECTORY}/gram_cpp17.cc
            ${DIRECTORY}/gram_cpp17.hh
            ${DIRECTORY}/scan_cpp17.cc
            ${DIRECTORY}/expr_cpp17.cc
            ${DIRECTORY}/expr_cpp17.h
        )

        target_include_directories(${TARGET} PRIVATE ${DIRECTORY})
        target_compile_features(${TARGET} PRIVATE cxx_std_17)
    endfunction()

    add_cpp17_example(expr_cpp17 ${CMAKE_CURRENT_BINARY_DIR} unique)
    add_cpp17_example(expr_cpp17_shared ${CMAKE_CURRENT_BINARY_DIR}/shared shared)
    add_cpp17_example(expr_cpp17_arena ${CMAKE_CURRENT_BINARY_DIR}/arena arena)

    add_test(
        NAME cpp17_example
        COMMAND ${CMAKE_COMMAND} -E env
            srcdir=${CMAKE_CURRENT_SOURCE_DIR}
            PROGRAMS=$<TARGET_FILE_DIR:expr_cpp17>
            ${CMAKE_CURRENT_SOURCE_DIR}/run_cpp17_example
    )
endif()

install(FILES 
    expr_c.tc expr_cpp.tc expr_cpp17.tc expr_cpp17.in expr_java.tc expr_cs.tc expr_ruby.tc expr_python.tc
    gram_c.y gram_cpp.yy gram_cpp17.yy scan_c.l scan_cpp.ll scan_cpp17.ll
    eval_value.java mkjava mkcsharp README
    DESTINATION ${CMAKE_INSTALL_DOCDIR}/examples)