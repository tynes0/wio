"""Fixtures and repository gate for the shared Std source profile."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools/style'))
from check_std import check, errors, INDENT, WIDTH


class StdStyleTests(unittest.TestCase):
    def test_std(self):
        self.assertEqual(list(errors()), [])

    def test_layout(self):
        self.assertEqual((WIDTH, INDENT), (140, 4))
        self.assertEqual(list(check('    // ' + 'ü' * 133 + '\n')), [])
        for text in ['// ' + 'x' * 138 + '\n', 'foo\r\n', 'foo \n', 'foo', 'foo\n\n', '\ufefffoo\n', '\tfoo\n', '  foo\n']:
            with self.subTest(text=text):
                self.assertTrue(list(check(text)))

    def test_non_block_braces(self):
        source = '''// if(false) { }
fn Print()
{
    /* fn Bad() {} */
    let x: Dict<string, i32> = {"}": 2};
    let text = $"value: ${Show("if(")}";
    if (x.Empty()) return;
}
'''
        self.assertEqual(list(check(source)), [])

    def test_declarations(self):
        source = '''object Example
{
    private a: i32;
    private b: i32;

    [Native]
    [CppName(example::Read)]
    public fn Read<T>(
        values: T[],
        action: fn(T) -> bool
    ) -> T;

    public fn Clear()
    {
        if (self.a == 0)
        {
            self.b = 0;
        }
        else
        {
            self.a = 0;
        }
    }
}
'''
        self.assertEqual(list(check(source)), [])
        for old, new in [('private a', 'a'), ('public fn Read', 'fn Read'), ('[Native]', '[native]'),
                         ('[Native]', '[Native]\n'), ('\n    public fn Read', ' public fn Read'),
                         ('\n        else', '\n\n        else'), ('\n    }\n}', '\n    }\n\n}'),
                         (';\n\n    [Native]', ';\n    [Native]')]:
            with self.subTest(new=new):
                self.assertTrue(list(check(source.replace(old, new))))

    def test_control_flow(self):
        for text in ['if(x) return;', 'if (x) break;', 'while (x) return;', 'if (x) a = 1;',
                     'fn Test() { return; }', 'if (x)\n{\n}\nCall();', 'if (x)\n{\n\n}',
                     'if (x)\n    Log();', 'if (x) return;\nelse\n{\n}', 'fn Test()\n{\nreturn;\n}']:
            with self.subTest(text=text):
                self.assertTrue(list(check(text + '\n')))


if __name__ == '__main__':
    unittest.main()
