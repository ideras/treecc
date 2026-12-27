TESTS = run_tests cpp17/run_tests input_files/run_tests
TEST_ENVIRONMENT = $(SHELL)

EXTRA_DIST= run_tests \
			input1.out \
			input1.tst \
			input2.out \
			input2.tst \
			input3.out \
			input3.tst \
			input4.out \
			input4.tst \
			input5.out \
			input5.tst \
			input6.out \
			input6.tst \
			input7.out \
			input7.tst \
			input8.out \
			input8.tst \
			input9.out \
			input9.tst \
			input10.out \
			input10.tst \
			output1.out \
			output1.tst \
			output2.out \
			output2.tst \
			output3.out \
			output3.tst \
			output4.out \
			output4.tst \
			output5.out \
			output5.tst \
			output6.out \
			output6.tst \
			output7.out \
			output7.tst \
			output8.out \
			output8.tst \
			output9.out \
			output9.tst \
			output10.out \
			output10.tst \
			output11.out \
			output11.tst \
			output12.out \
			output12.tst \
			output13.out \
			output13.tst \
			output14.out \
			output14.tst \
			output15.out \
			output15.tst \
			output16.out \
			output16.tst \
			output17.out \
			output17.tst \
			output18.out \
			output18.tst \
			output19.out \
			output19.tst \
			output20.out \
			output20.tst \
			parse1.out \
			parse1.tst \
			parse2.out \
			parse2.tst \
			parse3.out \
			parse3.tst \
			parse4.out \
			parse4.tst \
			parse5.out \
			parse5.tst \
			parse6.out \
			parse6.tst \
			parse7.out \
			parse7.tst \
			parse8.out \
			parse8.tst \
			parse9.out \
			parse9.tst \
			parse10.out \
			parse10.tst \
			parse11.out \
			parse11.tst \
			parse12.out \
			parse12.tst \
			test_list \
			cpp17/arena_command_line.err \
			cpp17/arena_command_line.tc \
			cpp17/c_arrays.err \
			cpp17/c_arrays.tc \
			cpp17/case_coverage.err \
			cpp17/case_coverage.tc \
			cpp17/case_errors.tc \
			cpp17/field_types.cc \
			cpp17/field_types.out \
			cpp17/field_types.tc \
			cpp17/foreign.h \
			cpp17/function_declarators.err \
			cpp17/function_declarators.tc \
			cpp17/incomplete_fields.err \
			cpp17/incomplete_fields.tc \
			cpp17/incomplete_operations.err \
			cpp17/incomplete_operations.tc \
			cpp17/invalid_uses.cc \
			cpp17/invalid_uses.tc \
			cpp17/kinds.cc \
			cpp17/kinds.out \
			cpp17/kinds.tc \
			cpp17/lang_after_enum.err \
			cpp17/lang_after_enum.tc \
			cpp17/lang_after_node.err \
			cpp17/lang_after_node.tc \
			cpp17/lang_changed_after_node.err \
			cpp17/lang_changed_after_node.tc \
			cpp17/lang_command_line.tc \
			cpp17/lang_option.tc \
			cpp17/literal_errors.tc \
			cpp17/literals.cc \
			cpp17/literals.out \
			cpp17/literals.tc \
			cpp17/locations.cc \
			cpp17/locations.out \
			cpp17/locations.tc \
			cpp17/member_names.cc \
			cpp17/member_names.out \
			cpp17/member_names.tc \
			cpp17/missing_operation_names.err \
			cpp17/missing_operation_names.tc \
			cpp17/modifiers.cc \
			cpp17/modifiers.out \
			cpp17/modifiers.tc \
			cpp17/no_locations.cc \
			cpp17/no_locations.out \
			cpp17/no_locations.tc \
			cpp17/node_by_value.err \
			cpp17/node_by_value.tc \
			cpp17/operation_types.cc \
			cpp17/operation_types.out \
			cpp17/operation_types.tc \
			cpp17/operations.cc \
			cpp17/operations.out \
			cpp17/operations.tc \
			cpp17/ownership_other_language.err \
			cpp17/ownership_other_language.tc \
			cpp17/ownership_values.err \
			cpp17/ownership_values.tc \
			cpp17/prefixes.cc \
			cpp17/prefixes.out \
			cpp17/prefixes.tc \
			cpp17/print_error.h \
			cpp17/printable.h \
			cpp17/probe.h \
			cpp17/run_tests \
			cpp17/shared_children.cc \
			cpp17/shared_children.out \
			cpp17/shared_children.tc \
			cpp17/split_files.cc \
			cpp17/split_files.out \
			cpp17/split_files.tc \
			cpp17/test_list \
			cpp17/tree.cc \
			cpp17/tree.out \
			cpp17/tree.tc \
			cpp17/trigger_combinations.cc \
			cpp17/trigger_combinations.out \
			cpp17/trigger_combinations.tc \
			cpp17/trigger_types.err \
			cpp17/trigger_types.tc \
			cpp17/unfinished_raw_string.err \
			cpp17/unfinished_raw_string.tc \
			cpp17/unsupported_command_line.err \
			cpp17/unsupported_command_line.tc \
			cpp17/unsupported_options.err \
			cpp17/unsupported_options.tc \
			cpp17/virtual_operations.cc \
			cpp17/virtual_operations.out \
			cpp17/virtual_operations.tc \
			input_files/cpp17_type.err \
			input_files/cpp17_type.tc \
			input_files/cpp17_type_included.tc \
			input_files/first_invalid.err \
			input_files/first_invalid.tc \
			input_files/missing.err \
			input_files/nested_include.err \
			input_files/nested_include.tc \
			input_files/nested_include_inner.tc \
			input_files/nested_include_middle.tc \
			input_files/readonly_absent.tc \
			input_files/readonly_common.tc \
			input_files/readonly_include.err \
			input_files/readonly_include.tc \
			input_files/readonly_later.tc \
			input_files/readonly_nested.tc \
			input_files/readonly_nested_middle.tc \
			input_files/run_tests \
			input_files/second_valid.tc \
			input_files/third_valid.tc \
			input_files/unknown_trigger.err \
			input_files/unknown_trigger.tc \
			input_files/valid_include.tc
	
noinst_PROGRAMS = test_input test_parse test_output normalize

test_input_SOURCES = test_input.c
test_input_LDADD = $(top_builddir)/libtreecc.a

test_parse_SOURCES = test_parse.c
test_parse_LDADD = $(top_builddir)/libtreecc.a

test_output_SOURCES = test_output.c
test_output_LDADD = $(top_builddir)/libtreecc.a

normalize_SOURCES = normalize.c

AM_CFLAGS = -I$(top_srcdir)

MAINTAINERCLEANFILES = Makefile.in
