"""Portable documentation inventory regressions (no compiler build needed)."""
import importlib.util
import hashlib
import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
VERSION = json.loads((ROOT / 'release-manifest.json').read_text(encoding='utf-8'))['version']
SPEC = importlib.util.spec_from_file_location('std_reference', ROOT / 'tools/docs/export_std_reference.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
sys.path.insert(0, str(ROOT / 'tools/docs'))
from build_std_reference import parameters, return_contract


class InventoryTests(unittest.TestCase):
    def test_wrapping_keeps_published_anchors_and_literal_contents(self):
        def identity(decl):
            return MODULE.inventory(decl, 'Example')[0]['id']

        self.assertEqual(identity('fn Read(x: i32) -> bool;'), identity('fn Read(\n    x: i32\n) -> bool;'))
        self.assertNotEqual(identity('fn Read(x: string = "( )");'), identity('fn Read(x: string = "()");'))
        data = json.loads((ROOT / 'docs/reference/std/Async.json').read_bytes())
        self.assertIn('5c40210a22f53d11', {item['id'] for item in data['entries']})

    def test_generated_inventory_is_complete_source_aligned_and_bilingual(self):
        index = json.loads((ROOT / 'docs/reference/std/index.json').read_text(encoding='utf-8'))
        expected = {path.stem for path in (ROOT / 'std').glob('*.wio')}
        self.assertEqual({item['name'] for item in index['modules']}, expected)
        count = 0
        for module in index['modules']:
            source = (ROOT / 'std' / (module['name'] + '.wio')).read_text(encoding='utf-8-sig')
            data = json.loads((ROOT / 'docs/reference/std' / (module['name'] + '.json')).read_text(encoding='utf-8'))
            self.assertEqual(data['sourceSha256'], hashlib.sha256(source.encode()).hexdigest())
            actual = MODULE.inventory(source, module['name'])
            self.assertEqual({item['id'] for item in actual}, {item['id'] for item in data['entries']})
            self.assertEqual(data['baseline'], VERSION)
            self.assertEqual(len(data['examples']), 1)
            self.assertTrue(data['examples'][0]['sourcePath'].startswith('docs/reference/examples/'))
            for entry in data['entries']:
                self.assertTrue(entry['description']['en'])
                self.assertTrue(entry['description']['tr'])
                self.assertTrue(entry['usage'])
                if entry['kind'] in {'function', 'method'}:
                    self.assertTrue(entry['returnType'])
                    self.assertTrue(entry['returnContract']['tr'])
                    for parameter in entry['parameters']:
                        self.assertTrue(parameter['name'])
                        self.assertTrue(parameter['type'])
            count += len(data['entries'])
        self.assertEqual(index['declarations'], count)

    def test_known_unqualified_apis_are_not_advertised_without_markers(self):
        for name in ('Tuple',):
            data = json.loads((ROOT / f'docs/reference/std/{name}.json').read_text(encoding='utf-8'))
            self.assertTrue(data['development']['en'].startswith('*'))
            self.assertTrue(data['development']['tr'].startswith('*'))
        resource = json.loads((ROOT / 'docs/reference/std/Resource.json').read_text(encoding='utf-8'))
        self.assertNotIn('KI-022', json.dumps(resource))
        self.assertNotIn('development', resource)
        data = json.loads((ROOT / 'docs/reference/std/Attribute.json').read_text(encoding='utf-8'))
        self.assertTrue(next(item for item in data['entries'] if item['kind'] == 'attribute' and item['name'] == 'Worker')['development'])

    def test_module_state_and_component_operator_classification(self):
        items = MODULE.inventory('realm Std { mut count: i32 = 0; component Value { public fn operator==(other: Value) -> bool { return true; } } }', 'state')
        self.assertEqual(next(item for item in items if item['name'] == 'count')['kind'], 'variable')
        self.assertEqual(next(item for item in items if item['name'] == 'operator')['kind'], 'method')

    def test_parameter_attributes_nested_callables_and_literal_parentheses(self):
        params, result = parameters('async fn Run<T>([attribute::NativeCallback("retained", "any")] action: fn(i32) -> T, label: string = "(") -> T')
        self.assertEqual(params[0]['name'], 'action')
        self.assertEqual(params[0]['type'], 'fn(i32) -> T')
        self.assertEqual(params[0]['attributes'], ['[attribute::NativeCallback("retained", "any")]'])
        self.assertEqual(params[1]['default'], '"("')
        self.assertEqual(result, 'T')

    def test_operator_parameter_and_default_callable_generic(self):
        self.assertEqual(parameters('fn operator<(other: Version) -> bool')[1], 'bool')
        self.assertEqual(parameters('fn Call<T = fn(i32) -> i32>(action: T) -> i32')[0][0]['name'], 'action')

    def test_async_return_does_not_advertise_an_immediate_value(self):
        self.assertIn('coroutine<i32>', return_contract('i32', True)[0])

    def test_all_declaration_categories_and_owners(self):
        source = '''realm Std { realm Sample {
        const Limit: i32 = 4;
        type Count = usize;
        enum Mode { first = 7, second = 9 };
        flag Marker;
        flagset Bits { a = 1, b = 2 };
        opaque Handle;
        interface Readable { fn Read() -> i32; }
        attribute Note(value: string) for method;
        component Value { public number: i32; }
        object Box { hidden: i32; public visible: i32;
            OnConstruct(value: i32) { self.hidden = value; }
            public fn Read() -> i32 { return self.hidden; }
        }
        extension Ops for Value { public view fn Get() -> i32 { return self.number; } }
        fn Free() -> i32 { return 1; }
        } }'''
        items = MODULE.inventory(source, 'sample')
        kinds = {item['kind'] for item in items}
        self.assertTrue({'realm', 'const', 'type', 'enum', 'enum_case', 'flag',
                         'flagset', 'flagset_case', 'opaque', 'interface',
                         'attribute', 'component', 'object', 'constructor',
                         'field', 'method', 'extension', 'function'} <= kinds)
        hidden = next(item for item in items if item['name'] == 'hidden')
        visible = next(item for item in items if item['name'] == 'visible')
        self.assertEqual(hidden['owner'], 'Std::Sample::Box')
        self.assertEqual(hidden['visibility'], 'private')
        self.assertEqual(visible['visibility'], 'public')

    def test_comments_literals_and_function_bodies(self):
        source = '''// fn Fake();
        realm Std {
          [Native, CppName("fn Nope() { }")]
          fn Read(value: fn(i32) -> i32) -> i32;
          fn Real() -> string { let local = "{ fn NotADeclaration(); }";
            #* } fn Other(); *# return local; }
          # fn Hidden();
        }'''
        items = MODULE.inventory(source, 'comments')
        self.assertEqual([x['name'] for x in items], ['Std', 'Read', 'Real'])
        self.assertIn('CppName', items[1]['attributes'])

    def test_wio_comments_do_not_invent_members_or_end_quoted_literals(self):
        source = '''#* realm Wrong { fn Fake(); } *#
        realm Actual {
            const Mark: string = "#* not a comment *# // neither";
            # fn Hidden();
            fn Read() -> string { return "#"; }
        }'''
        items = MODULE.inventory(source, 'comments')
        self.assertEqual([item['name'] for item in items], ['Actual', 'Mark', 'Read'])

    def test_cli_option_snapshot_has_reviewed_translations_and_compiler_boundary(self):
        from build_cli_reference import options
        from cli_translations import TURKISH
        data = json.loads((ROOT / 'docs/reference/cli.json').read_text(encoding='utf-8'))
        self.assertEqual(data['baseline'], VERSION)
        self.assertEqual(len({row['name'] for row in data['commands']}), len(data['commands']))
        rows = [row for command in data['commands'] for row in command['options']] + data['compilerOptions']
        for row in rows:
            self.assertTrue(TURKISH[row['description']])
        self.assertTrue(any('--target' in row['spelling'] for row in data['compilerOptions']))
        parsed = options('  -o <value>, --output <value>    Output path.\n      [Multi-value]\n')
        self.assertEqual(parsed, [{'spelling': '-o <value>, --output <value>', 'description': 'Output path.', 'repeatable': True}])

    def test_overload_identity_and_multiline(self):
        source = '''realm Std {
          fn Read(value: i32) -> i32;
          fn Read(
            value: string,
            fallback: i32
          ) -> i32;
        }'''
        items = MODULE.inventory(source, 'overloads')[1:]
        self.assertEqual(len(items), 2)
        self.assertNotEqual(items[0]['id'], items[1]['id'])
        self.assertEqual(items[1]['line'], 3)
        self.assertNotIn('\n', items[1]['signature'])

    def test_full_std_has_no_duplicate_identities(self):
        for path in (ROOT / 'std').glob('*.wio'):
            items = MODULE.inventory(path.read_text(encoding='utf-8-sig'), path.stem)
            ids = [item['id'] for item in items]
            self.assertEqual(len(ids), len(set(ids)), path.name)
            self.assertTrue(items, path.name)

    def test_async_receiver_and_function_style_lifecycle_are_preserved(self):
        source = '''object Worker {
          public fn OnConstruct() {}
          public async fn Run() -> i32 { return 1; }
        }
        extension Ops for Worker { public view fn Read() -> i32 { return 1; } }'''
        items = MODULE.inventory(source, 'modifiers')
        self.assertEqual(next(x for x in items if x['name'] == 'OnConstruct')['kind'], 'constructor')
        self.assertTrue(next(x for x in items if x['name'] == 'Run')['signature'].startswith('async fn'))
        self.assertTrue(next(x for x in items if x['name'] == 'Read')['signature'].startswith('view fn'))

    def test_postfix_native_metadata_is_not_a_return_type(self):
        items = MODULE.inventory('realm Std { fn Wait() -> coroutine<void> with native, cpp::name(runtime::Wait); }', 'postfix')
        self.assertEqual(items[1]['signature'], 'fn Wait() -> coroutine<void>')
        self.assertIn('native, cpp::name(runtime::Wait)', items[1]['attributes'])


if __name__ == '__main__':
    unittest.main()
