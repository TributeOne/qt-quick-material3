#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Checks that every way through a function that Qt has compiled from QML sets what it reads.

    check_compiled_qml.py <build directory or generated file>...
    check_compiled_qml.py --self-test

qmlcachegen of Qt 6.11.3 compiles `condition ? { a: 1 } : { a: 2 }` wrongly: where the condition is
true, the object goes into one variable and what comes next reads another that nobody has set. The
value is undefined then, without a message, and only in the compiled code: with the interpreter
(QML_DISABLE_DISK_CACHE=1) it is right. qmllint says nothing of it. CONTRIBUTING.md has the forms
that are safe.

This reads the C++ that qmlcachegen writes. A function there keeps its values in the members of a
struct, s.v2_20, and goes its ways by goto and labels alone, forward and back. Along them it is
noted which members are set; one that is read where a way comes in without it is a finding,
whatever QML it was made from. In a build directory the files are those that the lists of Qt's
CMake functions name (.rcc/qmlcache/*_loader_file_list.rsp), those of the module, the gallery and
the tools; a file that is left from a QML file that is gone is not read. Build first: it does not
see that a QML file is newer.

Exit code 0: every function was read and has nothing. 1: a finding, with the QML file, the line and
the name of the function. 2: it cannot say, because there are no generated files, some are not
built yet, there is no function in them, or they are not in the form that is known here, that of
Qt 6.11.

--self-test checks the check, with small pieces of generated code in a temporary directory.
"""

import os
import pathlib
import re
import sys
import tempfile

OTHER_QT = "another version of Qt?"
LIST_END = "_loader_file_list.rsp"
CODE_END = "_loader.cpp"
# What begins a function, and the comment that names it, without a name for a signal's handler or
# an arrow function
ENTRY = "(const QQmlPrivate::AOTCompiledContext *aotContext, void **argv) {"
HEAD = re.compile(r"// (?:expression for )?(.*) at line (\d+), column \d+$")
# All there is of a function that does nothing
EMPTY = ["Q_UNUSED(aotContext)", "Q_UNUSED(argv)", "}"]
STEP = "// generate_"
LABEL = re.compile(r"(label_\d+):")
GOTO = re.compile(r"goto (\w+);")
# A member of the struct, declared and used. a1, a2 are the arguments, which are always set.
MEMBER = re.compile(r".*?[ *&](\w+)(?: = .*)?;$")
USE = re.compile(r"\bs\.(\w+)")
SET = re.compile(r"\s*s\.(\w+) = ")
FILLED = re.compile(r"&s\.(\w+)")
# A call that fills its last argument
GET = re.compile(r"aotContext->(?:load|get)\w*\(.*&s\.(\w+)\)\) \{$")
KNOWN = re.compile(r"[vc]\d+_\d+$|a\d+$")


class Unreadable(Exception):
    """Why nothing can be said."""


def generated_files(directory):
    """The generated files of a build directory that belong to the build as it is."""
    lists = []
    for folder, below, names in os.walk(directory):
        if os.path.basename(folder) == "qmlcache":
            lists += [pathlib.Path(folder) / name for name in names if name.endswith(LIST_END)]
            below.clear()
        else:
            below[:] = [name for name in below if name not in ("CMakeFiles", ".qt", "qml")]
    if not lists:
        raise Unreadable(f"{directory}: no code that qmlcachegen has generated; build first")
    files = []
    for folder in sorted({path.parent for path in lists}):
        wanted = set()
        for path in lists:
            if path.parent == folder:
                lines = path.read_text(encoding="utf-8").splitlines()
                wanted |= {line for line in lines if re.search(r"\.(?:qml|js|mjs)$", line)}
        for path in sorted(folder.glob("*.cpp")):
            if path.name.endswith(CODE_END):
                continue
            with path.open(encoding="utf-8", errors="replace") as code:
                origin = code.readline().strip().removeprefix("// ")
            if origin in wanted:
                wanted.remove(origin)
                files.append(path)
        if wanted:
            raise Unreadable(f"{folder}: nothing generated from {sorted(wanted)[0]}; build first")
    return files


def functions_of(path):
    """The place, the name, the first line and the lines of each function of a generated file."""
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    known = "QmlCacheGeneratedCode" in "".join(lines[:60])
    if not known or not lines[0].startswith("// "):
        raise Unreadable(f"{path}: not a file that qmlcachegen of Qt 6.11 has generated")
    origin = lines[0][3:].strip()
    starts = [i for i, line in enumerate(lines) if ENTRY in line]
    for start, end in zip(starts, starts[1:] + [len(lines)]):
        head, at = None, start
        while at < min(end, start + 6) and not head:
            at += 1
            head = HEAD.match(lines[at]) if at < len(lines) else None
        if not head and lines[start + 1:start + 4] == EMPTY:
            continue
        if not head:
            raise Unreadable(f"{path}:{start + 1}: a function without its place; {OTHER_QT}")
        name = head[1] or "a function without a name"
        yield f"{origin}:{head[2]}", name, at + 1, lines[at:end]


def unset_reads(path, name, first, lines):
    """The members that a function reads where a way comes in without them, with the line."""
    declared, steps, last = set(), 0, None
    state, before = set(), None  # what is set here, None behind a goto; the same before an if
    coming, passed, found = {}, set(), {}
    in_struct = False
    step = ""
    for number, line in enumerate(lines, first):
        if line.startswith("struct Storage"):
            in_struct = True
        elif in_struct:
            in_struct = line != "};"
            method = line.startswith((" ", "Storage", "void mark"))
            member = None if method else MEMBER.match(line)
            if member and member[1] not in ("aotContext", "argv"):
                if not KNOWN.match(member[1]):
                    what = f"{name} has a variable {member[1]}"
                    raise Unreadable(f"{path}:{number}: {what}; {OTHER_QT}")
                declared.add(member[1])
        elif line.startswith(STEP):
            if step == "Ret":
                state = None
            step, before, last = line[len(STEP):].strip(), None, number
            steps += 1
        elif LABEL.match(line):
            if step == "Ret":
                state = None
            label = LABEL.match(line)[1]
            passed.add(label)
            for other in coming.pop(label, []):
                state = set(other) if state is None else state & other
            step = ""
        elif state is not None:
            if step.startswith("Jump") and line.startswith("if ("):
                before = set(state)
            written = SET.match(line)
            filled = GET.search(line)
            for member in USE.findall(line[written.end():] if written else line):
                if member not in declared:
                    what = f"{name} reads {member}, which it does not declare"
                    raise Unreadable(f"{path}:{number}: {what}; {OTHER_QT}")
                is_filled = filled and member == filled[1]
                if member not in state and member[0] != "a" and not is_filled:
                    found.setdefault(member, number)
            state |= set(FILLED.findall(line))
            if written:
                state.add(written[1])
            jump = GOTO.search(line)
            if jump:
                if jump[1] not in passed:
                    coming.setdefault(jump[1], []).append(set(state))
                state = before
    if not steps or coming:
        where = f"{path}:{last or first}"
        raise Unreadable(f"{where}: the ways through {name} cannot be told; {OTHER_QT}")
    return found


def check(names):
    """The findings, one line each, the number of functions and of files."""
    files = []
    for name in map(pathlib.Path, names):
        if name.is_dir():
            files += generated_files(name)
        elif name.is_file():
            files.append(name)
        else:
            raise Unreadable(f"{name}: not there")
    findings, count = [], 0
    for path in files:
        for place, name, first, lines in functions_of(path):
            count += 1
            for member, number in unset_reads(path, name, first, lines).items():
                what = f"a value that not every way sets ({member} at {path}:{number})"
                findings.append(f"{place}: {name}: {what}")
    if not count:
        raise Unreadable(f"no compiled function in {len(files)} generated files")
    return findings, count, len(files)


def run(names):
    try:
        findings, count, files = check(names)
    except Unreadable as reason:
        print(f"cannot check the compiled QML: {reason}")
        return 2
    fine = f"{count} compiled functions of {files} files set all they read"
    print("\n".join(findings) if findings else fine)
    return 1 if findings else 0


# What qmlcachegen of Qt 6.11.3 makes of these two, cut down to what is read here:
#     function chosen(): var { return root.flag ? { a: 1 } : { a: 2 } }
#     function byIf(): var { let r; if (root.flag) r = { a: 1 }; else r = { a: 2 }; return r }
PIECE = """    [](const QQmlPrivate::AOTCompiledContext *aotContext, void **argv) {
// %(name)s at line %(line)s, column 5
struct Storage : QQmlPrivate::AOTTrackedLocalsStorage {
const QQmlPrivate::AOTCompiledContext *aotContext;
void **argv;
QObject *v2_0 = nullptr;
QVariant v2_10;
QVariant v2_20;
QVariant v2_31;
bool v2_2;
};
Storage s(aotContext, argv);
// generate_LoadQmlContextPropertyLookup
while (!aotContext->loadContextIdLookup(10, &s.v2_0)) {
}
// generate_GetLookup
while (!aotContext->getObjectLookup(11, s.v2_0, &s.v2_2)) {
}
// generate_JumpFalse
if (!s.v2_2) {
    goto label_0;
}
// generate_DefineObjectLiteral
s.v2_10 = QVariantMap {
};
// generate_Jump
{
%(first)s    goto label_1;
}
label_0:;
// generate_DefineObjectLiteral
s.v2_20 = QVariantMap {
};
%(second)slabel_1:;
// generate_Ret
if (argv[0]) {
    *static_cast<QVariant *>(argv[0]) = std::move(s.%(result)s);
}
return;
}
"""
FILE = "// /qt/qml/Sample/%s\nnamespace QmlCacheGeneratedCode {\n%s}\n"
CHOSEN = PIECE % {"name": "chosen", "line": 5, "first": "", "second": "", "result": "v2_20"}
BY_IF = PIECE % {
    "name": "byIf", "line": 6, "result": "v2_31",
    "first": "s.v2_31 = s.v2_10;\n",
    "second": "// generate_StoreReg\n{\ns.v2_31 = s.v2_20;\n}\n",
}
# Set only where it jumps, and read where it does not
ON_THE_JUMP = BY_IF.replace("s.v2_10 = QVariantMap", "s.v2_20 = QVariantMap").replace(
    "if (!s.v2_2) {\n", "if (!s.v2_2) {\ns.v2_10 = s.v2_2;\n"
)


def self_test():
    """Whether each piece has the outcome it should have."""
    fine = "1 compiled functions of 1 files"
    nothing = PIECE.partition("\n")[0] + "\n" + "\n".join(EMPTY) + "\n"
    arrow = CHOSEN.replace("chosen", "")
    no_place = BY_IF.replace(" at line", " in line")
    no_label = BY_IF.replace("label_1:;", "end_1:;")
    # what it is, the file's pieces, the files that the list names, the exit code and what is said
    cases = [
        ("the faulty form", {"A": BY_IF + CHOSEN}, ["A"], 1, "/qt/qml/Sample/A.qml:5: chosen: "),
        ("the safe form", {"A": BY_IF}, ["A"], 0, fine),
        ("set on another way", {"A": ON_THE_JUMP}, ["A"], 1, "(v2_10 at "),
        ("a file that is left over", {"A": BY_IF, "Old": CHOSEN}, ["A"], 0, fine),
        ("an arrow function", {"A": arrow}, ["A"], 1, "A.qml:5: a function without a name: "),
        ("one that does nothing", {"A": nothing + BY_IF}, ["A"], 0, fine),
        ("one without functions", {"A": BY_IF, "B": ""}, ["A", "B"], 0, "functions of 2 files"),
        ("no function at all", {"A": ""}, ["A"], 2, "no compiled function in 1 generated files"),
        ("no generated file", {}, None, 2, "no code that qmlcachegen has generated"),
        ("one is not built", {"A": BY_IF}, ["A", "B"], 2, "generated from /qt/qml/Sample/B.qml"),
        ("no steps", {"A": BY_IF.replace(STEP, "// ")}, ["A"], 2, "cannot be told"),
        ("no place", {"A": no_place}, ["A"], 2, "without its place"),
        ("other variables", {"A": BY_IF.replace("v2_31", "r31")}, ["A"], 2, "a variable r31"),
        ("a way to nowhere", {"A": no_label}, ["A"], 2, "cannot be told"),
        ("another head", {"A": None}, ["A"], 2, "not a file that qmlcachegen"),
    ]
    wrong = 0
    for title, pieces, listed, code, text in cases:
        with tempfile.TemporaryDirectory() as name:
            folder = pathlib.Path(name) / "src" / ".rcc" / "qmlcache"
            folder.mkdir(parents=True)
            for file, piece in pieces.items():
                empty = f"// /qt/qml/Sample/{file}.qml\n"
                content = empty if piece is None else FILE % (f"{file}.qml", piece)
                (folder / f"Sample_{file}_qml.cpp").write_text(content, encoding="utf-8")
            if listed is not None:
                paths = "".join(f"/qt/qml/Sample/{file}.qml\n" for file in listed)
                (folder / f"Sample_qml{LIST_END}").write_text(paths, encoding="utf-8")
            try:
                findings, count, files = check([name])
                got = 1 if findings else 0
                said = "\n".join(findings) or f"{count} compiled functions of {files} files"
            except Unreadable as reason:
                got, said = 2, str(reason)
        if got != code or text not in said or said.count("\n"):
            print(f"self-test: {title}: {got}, {said}")
            wrong += 1
    return 1 if wrong else 0


def main():
    if sys.argv[1:] == ["--self-test"]:
        return self_test()
    if not sys.argv[1:] or sys.argv[1].startswith("-"):
        print(__doc__)
        return 2
    return run(sys.argv[1:])


if __name__ == "__main__":
    sys.exit(main())
