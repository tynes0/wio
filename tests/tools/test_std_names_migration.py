"""Pure migration tests: no repository source is changed by these tests."""
import importlib.util
from pathlib import Path, PureWindowsPath
import sys
import unittest

path = Path(__file__).resolve().parents[2] / 'tools/migration/std_names.py'
spec = importlib.util.spec_from_file_location('std_names', path)
migration = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = migration
spec.loader.exec_module(migration)
sys.path.insert(0, str(path.parent))
import cpp_wio_sources
import migrate_std_021
import std_consumer_references


class StdMigrationTests(unittest.TestCase):
    def test_names_and_type_identity_paths(self):
        source = 'use std::span as span; let x: std::span::Span = span::Full(values);'
        expected = 'use Std::Span as Spans; let x: Std::Span = Spans::Full(values);'
        self.assertEqual(migration.migrate_wio(source), expected)

    def test_literals_comments_native_names(self):
        source = ('// std::span::Span\nconst text = "std::span::Span"; '
                  '[CppName(std::span<int>)] fn Native(); '
                  '[cpp::name(std::vector<float>)] fn Other();')
        self.assertEqual(migration.migrate_wio(source), source)

    def test_nested_interpolation(self):
        source = '$"std::math ${std::math::Abs(StdFn("std::math"))} ${$"${std::math::Abs(1)}"}"'
        expected = '$"std::math ${Std::Math::Abs(StdFn("std::math"))} ${$"${Std::Math::Abs(1)}"}"'
        self.assertEqual(migration.migrate_wio(source), expected)

    def test_alias_does_not_rename_values(self):
        source = 'use std::result as result; let result = result::Ok(3); return result.Value();'
        expected = 'use Std::Result as Results; let result = Results::Ok(3); return result.Value();'
        self.assertEqual(migration.migrate_wio(source), expected)

    def test_foreign_modules_untouched(self):
        source = 'use math; realm math { fn Abs(); } fn Entry() { math::Abs(); }'
        self.assertEqual(migration.migrate_wio(source), source)

    def test_internal_std_realms_and_box(self):
        source = 'realm std { realm heap { object box<T> {} } type Box<T> = heap::box<T>; }'
        expected = 'realm Std { realm Heap { object Box<T> {} } type Box<T> = Heap::Box<T>; }'
        self.assertEqual(migration.migrate_wio(source, standard=True), expected)

    def test_vector_function_realms_do_not_shadow_component_names(self):
        source = 'realm std { component Vector2 {} realm vector2 { fn Zero(); } }'
        self.assertEqual(migration.migrate_wio(source, standard=True),
                         'realm Std { component Vector2 {} realm Vector2Math { fn Zero(); } }')
        self.assertEqual(migration.migrate_wio('Std::vector2::Zero();'), 'Std::Vector2Math::Zero();')
        self.assertEqual(migration.migrate_wio('Foreign::std::SomeType();'), 'Foreign::std::SomeType();')

    def test_tool_paths_are_explicit(self):
        source = 'use project_manifest; use main;'
        self.assertEqual(migration.migrate_wio(source), source)
        self.assertEqual(migration.migrate_wio(source, tool_stems={'project_manifest': 'ProjectManifest', 'main': 'Main'}),
                         'use ProjectManifest; use Main;')

    def test_facade_no_duplicate_and_idempotence(self):
        source = 'realm Std { realm Spans { component Span {} } type Span = Spans::Span; }'
        self.assertEqual(migration.add_facade(source, 'span'), source)
        source = 'realm Std { realm Stream { object StringWriter {} object StringReader {} } }'
        facade = migration.add_facade(source, 'stream')
        self.assertIn('type StringWriter = Stream::StringWriter;', facade)
        self.assertEqual(migration.add_facade(facade, 'stream'), facade)

    def test_idempotent_code(self):
        source = 'use std::builders as b; let b = b::ByteWriter();'
        once = migration.migrate_wio(source)
        self.assertEqual(once, 'use Std::Builders as b; let b = Std::ByteWriter();')
        self.assertEqual(migration.migrate_wio(once), once)

    def test_invalid_encoding_fixture_bytes_survive(self):
        original = b'use std::console; const message = "\xe7";'
        source = original.decode('utf-8', errors='surrogateescape')
        updated = migration.migrate_wio(source).encode('utf-8', errors='surrogateescape')
        self.assertEqual(updated, b'use Std::Console; const message = "\xe7";')

    def test_cpp_namespace_and_native_header_are_not_wio(self):
        source = '#include <vector>\nstd::vector<int> v; auto cpp = "std::vector<int>";'
        self.assertEqual(cpp_wio_sources.migrate_cpp(source), source)

    def test_cpp_raw_wio_and_comments(self):
        source = '// "std::span::Span"\nauto source = R"wio(use std::span; fn Entry() { let x: std::span::Span; })wio";'
        result = cpp_wio_sources.migrate_cpp(source)
        self.assertIn('// "std::span::Span"', result)
        self.assertIn('R"wio(use Std::Span; fn Entry() { let x: Std::Span; })wio"', result)

    def test_cpp_adjacent_literals_share_wio_context(self):
        source = 'Lexer input("realm std {" /* keep */ " realm math { fn Abs(); } }" "fn Entry() { std::math::Abs(); }");'
        expected = 'Lexer input("realm Std {" /* keep */ " realm Math { fn Abs(); } }" "fn Entry() { Std::Math::Abs(); }");'
        self.assertEqual(cpp_wio_sources.migrate_cpp(source), expected)

    def test_cpp_escaped_wio_literal_payload_is_unchanged(self):
        source = r'auto code = "use std::console; fn Entry() { std::console::PrintLine!(\"std::math\"); }";'
        expected = r'auto code = "use Std::Console; fn Entry() { Std::Console::PrintLine!(\"std::math\"); }";'
        self.assertEqual(cpp_wio_sources.migrate_cpp(source), expected)

    def test_cpp_split_identifier_keeps_literals(self):
        source = 'Lexer input("use std::span; fn Entry() { let x: std::span::" "Span; }");'
        expected = 'Lexer input("use Std::Span; fn Entry() { let x: Std::Span" "; }");'
        self.assertEqual(cpp_wio_sources.migrate_cpp(source), expected)

    def test_cpp_semantic_identity_not_standard_cpp_types(self):
        source = 'auto a = "std::Option<i32>"; auto b = "_WS_std_tuple_Tuple"; auto c = "std::span::element_type";'
        expected = 'auto a = "Std::Option<i32>"; auto b = "_WS_Std_Tuples_Tuple"; auto c = "std::span::element_type";'
        self.assertEqual(cpp_wio_sources.migrate_cpp(source), expected)

    def test_windows_case_only_moves_are_not_path_equality(self):
        old, new = PureWindowsPath('std/math.wio'), PureWindowsPath('std/Math.wio')
        self.assertEqual(old, new)
        self.assertTrue(migration.different_spelling(old, new))
        self.assertEqual(migrate_std_021.planned_renames(Path('.'), ['std/math.wio']),
                         {'std/math.wio': 'std/Math.wio'})

    def test_native_cpp_runtime_names_are_not_wio_identities(self):
        source = '"wio::runtime::std_heap::box" "std::vector<int>" "foreign::std::Option"'
        self.assertEqual(cpp_wio_sources.migrate_cpp(source), source)

    def test_large_unchanged_literal_has_no_identity_edits(self):
        source = 'std::vector<int> value; ' * 10000
        self.assertEqual(cpp_wio_sources.identity_edits(source), [])
        self.assertEqual(cpp_wio_sources.migrate_cpp('R"cpp(' + source + ')cpp"'),
                         'R"cpp(' + source + ')cpp"')

    def test_python_fstring_fixture_keeps_python_substitutions(self):
        source = '''code = f\"\"\"use std::console as console;
fn Entry() -> i32 {{{{ console::PrintLine!(\"{prefix}\"); return 0; }}}}
\"\"\"'''
        expected = source.replace('use std::console as console;', 'use Std::Console as Console;')
        expected = expected.replace('console::PrintLine', 'Console::PrintLine')
        self.assertEqual(migrate_std_021.python_source(source), expected)

    def test_web_template_escaped_newline_imports(self):
        source = r'`${print}\nuse std::async as tasks;\nstd::vector<int> values;`'
        self.assertEqual(std_consumer_references.migrate_references(source),
                         r'`${print}\nuse Std::Async as tasks;\nstd::vector<int> values;`')

    def test_negative_spelling_fixture_is_not_a_migration_candidate(self):
        self.assertTrue(migrate_std_021.excluded(Path('tests/tools/test_std_import_spelling.py')))


if __name__ == '__main__':
    unittest.main()
