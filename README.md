## Simple Regex Engine

A lightweight C++ project that implements a **basic regular expression engine**, including:

* Parsing regex into an **AST (Abstract Syntax Tree)**
* Building an **NFA (Non-deterministic Finite Automaton)**
* Matching strings using the NFA
* Optional **Mermaid diagram output**

---

### Notes

* The project provides two test examples:

  * `test1.cpp`:

    * Builds the **AST**
    * Exports the AST as a **Mermaid diagram** to a `.md` file

  * `test2.cpp`:

    * Builds the **NFA** from the AST
    * Matches a string using the NFA
    * Optionally exports the NFA as a Mermaid diagram

---

### Usage

**test1: Generate AST diagram**

```
test1.exe "your_regex" "path/to/md/file"
```

---

**test2: Match string using NFA**

```
test2.exe "your_regex" "match_string" ["path/to/md/file"]
```

---

### Example

```
test1.exe "a(b|c)*" "./ast.md"
test2.exe "a(b|c)*" "abcc" "./nfa.md"
```

---

### Known Issue

In `test2.cpp`, formatting a `uint64_t` with `%llX`:

* The output **does not include the `0X` prefix**
* This may cause issues in Mermaid diagrams

**Fix:**

Manually edit the generated `.md` file and add `0X` prefix where needed.

### P.S.

1. Syntaxes that are not supported by the regular expression engine can refer to the comments in test1.cpp, but can be simply extended to support (code modification is required)
2. The capture group function is a bit abnormal at present. A simple way to fix it is to process p_cap_stack in accordance with the way p_ctl_stack members are handled.