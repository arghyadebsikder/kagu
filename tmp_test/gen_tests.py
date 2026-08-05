import os

cases_dir = 'tests/cases'
errors_dir = 'tests/errors'
os.makedirs(cases_dir, exist_ok=True)
os.makedirs(errors_dir, exist_ok=True)

positive_cases = {
    '001_hello.bnl': 'dekhao("Hello World\n");',
    '002_shongkha_var.bnl': 'shongkha a = 10;\ndekhao(a);',
    '003_doshomik_var.bnl': 'doshomik b = 10.5;\ndekhao(b);',
    '004_lekha_var.bnl': 'lekha c = "test";\ndekhao(c);',
    '005_arithmetic.bnl': 'shongkha x = 10 + 5 * 2 - 4 / 2 % 3;\ndekhao(x);',
    '006_operators.bnl': 'shongkha y = 1 > 0 && 2 <= 3 || !(4 == 5);\ndekhao(y);',
    '007_if.bnl': 'shongkha x = 1;\njodi (x == 1) {\n    dekhao(x);\n}',
    '008_if_else.bnl': 'shongkha x = 0;\njodi (x == 1) {\n    dekhao(1);\n} nahole {\n    dekhao(0);\n}',
    '009_if_else_if.bnl': 'shongkha x = 2;\njodi (x == 1) {\n    dekhao(1);\n} nahole jodi (x == 2) {\n    dekhao(2);\n} nahole {\n    dekhao(3);\n}',
    '010_while.bnl': 'shongkha i = 0;\njotokkhon (i < 3) {\n    dekhao(i);\n    i = i + 1;\n}',
    '011_for.bnl': 'chalao (i = 0; i < 3; i = i + 1) {\n    dekhao(i);\n}',
    '012_nested_loops.bnl': 'chalao (i = 0; i < 2; i = i + 1) {\n    shongkha j = 0;\n    jotokkhon (j < 2) {\n        dekhao(i, j);\n        j = j + 1;\n    }\n}',
    '013_func_0_params.bnl': 'kaj shongkha nil() {\n    ferot 42;\n}\ndekhao(nil());',
    '014_func_1_param.bnl': 'kaj shongkha id(shongkha x) {\n    ferot x;\n}\ndekhao(id(5));',
    '015_func_2_params.bnl': 'kaj shongkha jog(shongkha a, shongkha b) {\n    ferot a + b;\n}\ndekhao(jog(2, 3));',
    '016_recursion.bnl': 'kaj shongkha fact(shongkha n) {\n    jodi (n <= 1) {\n        ferot 1;\n    }\n    ferot n * fact(n - 1);\n}\ndekhao(fact(5));',
    '017_mixed_print.bnl': 'shongkha age = 20;\ndoshomik gpa = 3.5;\nlekha name = "Rafi";\ndekhao("Name: ", name, " Age: ", age, " GPA: ", gpa, "\n");',
    '018_input.bnl': 'shongkha x;\nnao(x);\ndekhao(x);',
    '019_break.bnl': 'chalao (i = 0; i < 10; i = i + 1) {\n    jodi (i == 5) {\n        thamo;\n    }\n    dekhao(i);\n}',
    '020_multiple_func.bnl': 'kaj shongkha a() { ferot 1; }\nkaj shongkha b() { ferot 2; }\ndekhao(a() + b());',
}

error_cases = {
    'e01_missing_semi.bnl': 'shongkha a = 10\ndekhao(a);',
    'e02_missing_brace.bnl': 'jodi (1) {\n    dekhao(1);\n',
    'e03_missing_paren.bnl': 'jodi 1) {\n    dekhao(1);\n}',
    'e04_unterminated_string.bnl': 'lekha a = "unterminated;\ndekhao(a);',
    'e05_bad_number.bnl': 'doshomik x = 12.34.56;\ndekhao(x);',
    'e06_unknown_char.bnl': 'shongkha x = 10 ^ 2;\ndekhao(x);',
    'e07_multiple_errors.bnl': 'shongkha a = 10\nlekha b = "abc\nshongkha c = 20',
    'e08_empty.bnl': '',
    'e09_only_comments.bnl': '// just a comment\n// nothing else',
    'e10_deeply_nested.bnl': '{' * 100 + '}' * 100,
    'e11_garbage_input.bnl': 'asdfasdfasdf {}();!@#',
}

for name, content in positive_cases.items():
    with open(os.path.join(cases_dir, name), 'w') as f:
        f.write(content)

for name, content in error_cases.items():
    with open(os.path.join(errors_dir, name), 'w') as f:
        f.write(content)

print("Generated all files")
