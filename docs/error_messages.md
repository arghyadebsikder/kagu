# Error Messages

This document lists all error messages produced by the BNLang compiler, their trigger conditions, and examples.

### 1. MSG_ERR_UNDECLARED
**Message:** `Line %d: "%s" declare kora hoy nai.`
**Condition:** A variable is used before it is declared.
**Example:**
```bangalish
dekhao(x); // x is not declared
```

### 2. MSG_SUGGEST_KEYWORD
**Message:** `Tumi ki "%s" bolte cheyecho?`
**Condition:** An undeclared identifier closely matches a language keyword.
**Example:**
```bangalish
jod (a > 5) {} // suggest "jodi"
```

### 3. MSG_ERR_REDECLARED
**Message:** `Line %d: "%s" agei declare kora hoyeche (line %d).`
**Condition:** A variable or function is declared more than once in the same scope.
**Example:**
```bangalish
shongkha x = 1;
shongkha x = 2;
```

### 4. MSG_ERR_ASSIGN_STR_TO_NUM
**Message:** `Line %d: "shongkha"-te "lekha" rakha jabe na.`
**Condition:** Assigning a string value to a numeric variable typed `shongkha` (int) or `doshomik` (float).
**Example:**
```bangalish
shongkha a = "hello";
```

### 5. MSG_ERR_ASSIGN_NUM_TO_STR
**Message:** `Line %d: "lekha"-te "shongkha" rakha jabe na.`
**Condition:** Assigning a numeric value to a variable typed `lekha` (string).
**Example:**
```bangalish
lekha s = 5;
```

### 6. MSG_ERR_TYPE_MIX_STR
**Message:** `Line %d: "lekha" er shathe onno data meshano jabe na.`
**Condition:** Attempting arithmetic operations mixing a string and another type.
**Example:**
```bangalish
lekha s = "a" + 5;
```

### 7. MSG_ERR_COMPARE_STR
**Message:** `Line %d: "lekha" diye shudhu "==" ba "!=" check kora jabe.`
**Condition:** Using relational operators like `<`, `>`, `<=`, `>=` on strings.
**Example:**
```bangalish
jodi ("a" > "b") {}
```

### 8. MSG_WARN_COND_JODI
**Message:** `Line %d: "jodi()" er bhitore tulona (comparison) lagbe.`
**Condition:** Using a non-comparison expression in an `if` condition.
**Example:**
```bangalish
jodi (5) {}
```

### 9. MSG_WARN_COND_JOTOKKHON
**Message:** `Line %d: "jotokkhon()" er bhitore tulona (comparison) lagbe.`
**Condition:** Using a non-comparison expression in a `while` condition.
**Example:**
```bangalish
jotokkhon (1) {}
```

### 10. MSG_WARN_COND_CHALAO
**Message:** `Line %d: "chalao()" er bhitore tulona (comparison) lagbe.`
**Condition:** Using a non-comparison expression in a `for` loop condition.
**Example:**
```bangalish
chalao(shongkha i = 0; i; i = i + 1) {}
```

### 11. MSG_ERR_ARG_COUNT
**Message:** `Line %d: "%s" e %d ta argument lage, tumi %d ta diyecho.`
**Condition:** Calling a function with an incorrect number of arguments.
**Example:**
```bangalish
jog(1); // 'jog' takes 2 arguments
```

### 12. MSG_ERR_ARG_TYPE
**Message:** `Line %d: "%s" er %d number argument e "%s" lagbe.`
**Condition:** Passing an argument of the wrong type to a function.
**Example:**
```bangalish
kaj shongkha printNum(shongkha a) { ferot a; }
printNum("hello");
```

### 13. MSG_ERR_UNDEF_FUNC
**Message:** `Line %d: "%s" naame kono kaj nai.`
**Condition:** Calling a function that has not been defined.
**Example:**
```bangalish
ojanaKaj();
```

### 14. MSG_ERR_MISSING_RETURN
**Message:** `Line %d: "%s" theke kichu ferot dewa hoy nai.`
**Condition:** A function definition does not contain a `ferot` (return) statement on all paths.
**Example:**
```bangalish
kaj shongkha jog(shongkha a, shongkha b) { a + b; }
```

### 15. MSG_ERR_TOP_LEVEL_RETURN
**Message:** `Line %d: "ferot" shudhu kaj (function) er bhitore dewa jabe.`
**Condition:** Using a `ferot` statement outside of a function body.
**Example:**
```bangalish
ferot 5;
```

### 16. MSG_ERR_EMPTY_RETURN
**Message:** `Line %d: "ferot" er sathe kono man (value) dewa hoy nai.`
**Condition:** Using `ferot;` without providing a value.
**Example:**
```bangalish
kaj shongkha jog(shongkha a) { ferot; }
```

### 17. MSG_ERR_BREAK_OUTSIDE_LOOP
**Message:** `Line %d: "thamo" shudhu loop er bhitore kaj kore.`
**Condition:** Using a `thamo` (break) statement outside of a loop.
**Example:**
```bangalish
jodi (1 == 1) { thamo; }
```
