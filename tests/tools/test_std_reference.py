"""Portable documentation inventory regressions (no compiler build needed)."""
import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location('std_reference', ROOT / 'tools/docs/export_std_reference.py')
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class InventoryTests(unittest.TestCase):
    def test_all_declaration_categories_and_owners(self):
        source = '''realm std { realm sample {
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
        self.assertEqual(hidden['owner'], 'std::sample::Box')
        self.assertEqual(hidden['visibility'], 'private')
        self.assertEqual(visible['visibility'], 'public')

    def test_comments_literals_and_function_bodies(self):
        source = '''// fn Fake();
        realm std {
          [Native, CppName("fn Nope() { }")]
          fn Read(value: fn(i32) -> i32) -> i32;
          fn Real() -> string { let local = "{ fn NotADeclaration(); }";
            /* } fn Other(); */ return local; }
        }'''
        items = MODULE.inventory(source, 'comments')
        self.assertEqual([x['name'] for x in items], ['std', 'Read', 'Real'])
        self.assertIn('CppName', items[1]['attributes'])

    def test_overload_identity_and_multiline(self):
        source = '''realm std {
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


if __name__ == '__main__':
    unittest.main()
