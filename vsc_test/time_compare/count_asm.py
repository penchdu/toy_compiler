#!/usr/bin/env python3
"""
count_asm.py <asm.s> <vsc|llvm> [--detail]

Intel syntax x86 asm instruction counter.
Output line 1: loop body stats
Output line 2: full function stats
Columns: add sub mul div mov ld st br total

  ld/st = memory load/store  (llvm: "Reload"/"Spill" comment, vsc: "#memory ld"/"#memory spill")
  br    = cmp/test/setcc + jcc + jmp + call
  total = sum of all columns

With --detail, outputs 14 columns:
  add sub mul div mov ld st cmp test setcc jcc jmp call total
"""

import sys
import re

# ---------------------------------------------------------------------------
# instruction mnemonics
# ---------------------------------------------------------------------------
# Integer arithmetic (both signed and unsigned variants)
_RE_ADD = re.compile(r'^\s*add\b')
_RE_SUB = re.compile(r'^\s*sub\b')
# imul / mul / imulq / mulq ...
_RE_MUL = re.compile(r'^\s*(?:i?mul)\b')
_RE_DIV = re.compile(r'^\s*(?:i?div)\b')
_RE_MOV = re.compile(r'^\s*mov\b')
_RE_LEA = re.compile(r'^\s*lea\b')

# Memory markers
# llvm  :  mov ..., ...  # N-byte Spill  /  mov ..., ...  # N-byte Reload
# vsc   :  mov ..., ...  #memory ld, ...  /  mov ..., ...  #memory spill ...
_RE_LD_LLVM = re.compile(r'Reload')
_RE_ST_LLVM = re.compile(r'Spill')
_RE_LD_VSC  = re.compile(r'#memory\s+ld\b')
_RE_ST_VSC  = re.compile(r'#memory\s+spill\b')

# gcc: no spill/reload comments; classify by memory operand position
# memory operand looks like: DWORD PTR 8[rsp] / QWORD PTR [rsp] / DWORD PTR [rax+8]
_RE_MEMOP   = re.compile(r'\bPTR\b\s*[-+0-9]*\[|\bPTR\b\s*\[|^\s*\[|^\s*[0-9]*\[|\bPTR\b\s*[0-9x]+\[')
_RE_GCC_MOV = re.compile(r'^\s*mov(?:abs|sx|zx|sxd|zxd|ss|sd|d|q|l)?\b')

# Comparisons
_RE_CMP  = re.compile(r'^\s*cmp\b')
_RE_TEST = re.compile(r'^\s*test\b')

# SETcc
_RE_SETCC = re.compile(r'^\s*set[a-z]+\b')

# Control flow
_RE_JCC = re.compile(r'^\s*j[a-z]+\b')      # jne, je, jg, jl, jmp covered
_RE_JMP = re.compile(r'^\s*jmp\b')
_RE_CALL= re.compile(r'^\s*call\b')

# Prologue / epilogue patterns (always skipped)
_RE_PROLOGUE_LINE = re.compile(
    r'^\s*(?:push\s+rbp|mov\s+rbp\s*[, ]\s*rsp|sub\s+rsp\b|endbr64)')
_RE_EPILOGUE_LINE = re.compile(
    r'^\s*(?:add\s+rsp\b|pop\s+rbp|mov\s+rsp\s*[, ]\s*rbp|leave|ret\b)')

# gcc-specific
_RE_GCC_FUNCEND    = re.compile(r'^\s*\.size\s+test\s*,')
_RE_GCC_LABEL      = re.compile(r'^\.L\d+\s*:')

# clang-specific: inner loop header marker comment
_RE_CLANG_LOOP_HDR = re.compile(r'#\s*=>This\s+Inner\s+Loop\s+Header')
_RE_CLANG_LABEL    = re.compile(r'^\.?\.?LBB\d+_\d+\s*:')
_RE_CLANG_FUNCEND  = re.compile(r'^\.Lfunc_end\d+\s*:')

# vsc-specific labels
_RE_VSC_FUNCSTART  = re.compile(r'^test\s*:')
_RE_VSC_LOOP_START = re.compile(r'^\.L_b\d+_while2_cond\s*:')
_RE_VSC_LOOP_END   = re.compile(r'^\.L_b\d+_while2_tail\s*:')
_RE_VSC_RETURN     = re.compile(r'^\.L_return\s*:')
_RE_VSC_JMP_RETURN = re.compile(r'^\s*jmp\s+\.L_return\b')

# any line that looks like an instruction (starts with whitespace + mnemonic)
_RE_ANY_INST = re.compile(r'^\s+[a-z]')


# ---------------------------------------------------------------------------
def is_asm_instruction(line):
    return bool(_RE_ANY_INST.match(line))


def classify(line, compiler_type):
    """Return one of: add/sub/mul/div/mov/ld/st/cmp/test/setcc/jcc/jmp/call/other"""
    # memory ops have priority
    if compiler_type == 'llvm':
        if _RE_LD_LLVM.search(line):
            return 'ld'
        if _RE_ST_LLVM.search(line):
            return 'st'
        if _RE_CLANG_LOOP_HDR.search(line):
            return 'other'  # label line, not instruction
    elif compiler_type == 'gcc':
        # gcc (intel, no commas): "mov dst src". A mov touching memory is ld or st.
        if _RE_MOV.match(line):
            operands = line.strip()[3:].strip()
            # split by whitespace (gcc intel uses no commas)
            ops = operands.split()
            if ops and _RE_MEMOP.search(operands):
                # memory in source (last operand) -> load; in dest (first) -> store
                # detect which side holds the memory reference
                mem_at = None
                # find the operand token containing memory ref
                # heuristic: Intel "mov reg DWORD PTR 8[rsp]" -> mem in source
                #            Intel "mov DWORD PTR 8[rsp] reg" -> mem in dest
                first = ops[0] if ops else ''
                mem_is_dest = bool(re.match(r'(?:BYTE|WORD|DWORD|QWORD|PTR|\[)', first))
                if mem_is_dest:
                    return 'st'
                return 'ld'
    else:  # vsc
        if _RE_LD_VSC.search(line):
            return 'ld'
        if _RE_ST_VSC.search(line):
            return 'st'
        if _RE_VSC_JMP_RETURN.match(line):
            return 'ret'

    if _RE_ADD.match(line):
        return 'add'
    if _RE_SUB.match(line):
        return 'sub'
    if _RE_MUL.match(line):
        return 'mul'
    if _RE_DIV.match(line):
        return 'div'
    if _RE_CMP.match(line):
        return 'cmp'
    if _RE_TEST.match(line):
        return 'test'
    if _RE_SETCC.match(line):
        return 'setcc'

    # mov must come after ld/st check and before jxx (because mov doesn't overlap)
    if _RE_LEA.match(line):
        return 'lea'
    if _RE_MOV.match(line):
        return 'mov'

    # jmp must come before jcc (jmp is a subset of jxx)
    if _RE_JMP.match(line):
        return 'jmp'
    if _RE_JCC.match(line):
        return 'jcc'
    if _RE_CALL.match(line):
        return 'call'

    return 'other'


# ---------------------------------------------------------------------------
def parse_llvm(lines):
    """Parse clang-generated assembly."""
    labels = {}          # label_name -> line_index
    loop_start = None
    loop_end = None
    in_fn = False
    fn_start = None
    fn_end = None

    # 1st pass: find function boundaries and collect labels
    for i, line in enumerate(lines):
        # detect function start
        if not in_fn and _RE_VSC_FUNCSTART.match(line):
            in_fn = True
            fn_start = i
            continue

        if not in_fn:
            continue

        # detect function end
        if _RE_CLANG_FUNCEND.match(line):
            fn_end = i
            in_fn = False
            continue

        # detect labels inside function
        m = _RE_CLANG_LABEL.match(line)
        if m:
            lbl = line.split(':')[0].strip()
            labels[lbl] = i

    if fn_start is None:
        return None, None, 0, 0

    if fn_end is None:
        fn_end = len(lines)

    # 2nd pass: find loop range using backward-jump detection
    # Scan for jcc/jmp that targets a label ABOVE the current line.
    # The target is the loop header. Loop body = header through the backward-jump
    # line, plus the exit jmp that immediately follows it.
    for i in range(fn_start, fn_end):
        line = lines[i]
        stripped = line.split('#')[0].strip()

        if not is_asm_instruction(line):
            continue

        # check for backward jump
        m_jcc = _RE_JCC.match(line)
        m_jmp = _RE_JMP.match(line)
        m = m_jcc or m_jmp
        if not m:
            continue

        # extract target label from operand
        # Intel syntax: jne .LBB0_2    or    jmp .LBB0_2
        rest = stripped[m.end():].strip()
        target = rest.split(',')[0].strip()  # in case of weird formatting

        if target not in labels:
            continue

        target_idx = labels[target]
        if target_idx < i:  # backward jump → loop found
            loop_start = target_idx
            loop_end = i
            # clang always emits an exit jmp right after the conditional
            # backward jump (jne .LBB0_2 / jmp .LBB0_3); count it too
            if i + 1 < fn_end and _RE_JMP.match(lines[i + 1]):
                loop_end = i + 1
            break  # only handle first (innermost) loop

    return fn_start, fn_end, loop_start, loop_end


# ---------------------------------------------------------------------------
def parse_gcc(lines):
    """Parse gcc (intel, no-comma) assembly. Locate test function and innermost loop."""
    in_fn = False
    fn_start = None
    fn_end = None
    labels = {}

    for i, line in enumerate(lines):
        if not in_fn:
            if _RE_VSC_FUNCSTART.match(line):
                in_fn = True
                fn_start = i
            continue

        if _RE_GCC_FUNCEND.match(line):
            fn_end = i
            break

        m = _RE_GCC_LABEL.match(line)
        if m:
            labels[line.split(':')[0].strip()] = i

    if fn_start is None:
        return None, None, None, None
    if fn_end is None:
        fn_end = len(lines)

    loop_start = None
    loop_end = None
    for i in range(fn_start, fn_end):
        line = lines[i]
        stripped = line.split('#')[0].strip()
        if not is_asm_instruction(line):
            continue
        m_jcc = _RE_JCC.match(line)
        m_jmp = _RE_JMP.match(line)
        m = m_jcc or m_jmp
        if not m:
            continue
        target = stripped[m.end():].strip().split(',')[0].strip()
        if target not in labels:
            continue
        target_idx = labels[target]
        if target_idx < i:
            loop_start = target_idx
            loop_end = i
            if i + 1 < fn_end and _RE_JMP.match(lines[i + 1]):
                loop_end = i + 1
            break

    return fn_start, fn_end, loop_start, loop_end


# ---------------------------------------------------------------------------
def parse_vsc(lines):
    """Parse VSC-generated assembly."""
    in_fn = False
    fn_start = None
    fn_end = None
    loop_start = None
    loop_end = None

    for i, line in enumerate(lines):
        if not in_fn and _RE_VSC_FUNCSTART.match(line):
            in_fn = True
            fn_start = i
            continue

        if not in_fn:
            continue

        if _RE_VSC_RETURN.match(line):
            fn_end = i
            in_fn = False
            continue

        if loop_start is None and _RE_VSC_LOOP_START.match(line):
            loop_start = i
            continue

        if loop_start is not None and loop_end is None and _RE_VSC_LOOP_END.match(line):
            loop_end = i  # exclusive
            continue

    if fn_start is None:
        return None, None, None, None
    if fn_end is None:
        fn_end = len(lines)

    return fn_start, fn_end, loop_start, loop_end


# ---------------------------------------------------------------------------
def count_section(lines, start, end, compiler_type):
    """Count instructions in [start, end)."""
    counts = {
        'add': 0, 'sub': 0, 'mul': 0, 'div': 0,
        'lea': 0,
        'mov': 0, 'ld': 0, 'st': 0,
        'cmp': 0, 'test': 0, 'setcc': 0,
        'jcc': 0, 'jmp': 0, 'call': 0,
        'ret': 0, 'other': 0,
    }

    if start is None:
        return counts

    for i in range(start, end):
        line = lines[i]

        # skip directive / label-only / comment-only lines
        stripped = line.split('#')[0].strip()
        if not stripped or stripped.startswith('.'):
            # but labels with a comment might have the comment part
            # after #. The line without the comment is just a label.
            if '#' not in line and not is_asm_instruction(line):
                continue

        if not is_asm_instruction(line):
            # Skip pure label lines, directives, blank lines, etc.
            # But a line like "mov r14d, r11d  # comment" is OK
            continue

        # Skip prologue/epilogue
        if _RE_PROLOGUE_LINE.match(line) or _RE_EPILOGUE_LINE.match(line):
            continue

        cat = classify(line, compiler_type)
        counts[cat] += 1

    return counts


# ---------------------------------------------------------------------------
def compute_total(c):
    return (c['add'] + c['sub'] + c['mul'] + c['div'] +
            c['lea'] +
            c['mov'] + c['ld'] + c['st'] +
            c['cmp'] + c['test'] + c['setcc'] +
            c['jcc'] + c['jmp'] + c['call'])


def output_compact(c):
    """Output: add sub mul div lea mov ld st br total"""
    br = c['cmp'] + c['test'] + c['setcc'] + c['jcc'] + c['jmp'] + c['call']
    total = (c['add'] + c['sub'] + c['mul'] + c['div'] +
             c['lea'] + c['mov'] + c['ld'] + c['st'] + br)
    return (f"{c['add']} {c['sub']} {c['mul']} {c['div']} {c['lea']} "
            f"{c['mov']} {c['ld']} {c['st']} {br} {total}")


def output_detail(c):
    """Output: add sub mul div mov ld st cmp test setcc jcc jmp call total"""
    total = compute_total(c)
    return (f"{c['add']} {c['sub']} {c['mul']} {c['div']} "
            f"{c['mov']} {c['ld']} {c['st']} "
            f"{c['cmp']} {c['test']} {c['setcc']} "
            f"{c['jcc']} {c['jmp']} {c['call']} "
            f"{total}")


def output_count(loop_c, full_c):
    """Output gen_all_asm .count format: loop_total/st/ld full_total/st/ld
       total = all instructions (add sub mul div mov ld st cmp test setcc jcc jmp call)"""
    lt = compute_total(loop_c)
    ll = loop_c['ld']
    ls = loop_c['st']
    ft = compute_total(full_c)
    fl = full_c['ld']
    fs = full_c['st']
    return f"{lt}/{ls}/{ll} {ft}/{fs}/{fl}"


# ---------------------------------------------------------------------------
def main():
    if len(sys.argv) < 3:
        print("usage: count_asm.py <asm.s> <vsc|llvm> [--detail|--count]", file=sys.stderr)
        sys.exit(1)

    asm_path = sys.argv[1]
    compiler = sys.argv[2].lower()
    mode = 'compact'
    if len(sys.argv) > 3:
        if sys.argv[3] == '--detail':
            mode = 'detail'
        elif sys.argv[3] == '--count':
            mode = 'count'

    if compiler not in ('vsc', 'llvm', 'gcc'):
        print("0 0 0 0 0 0 0 0 0", file=sys.stderr)
        sys.exit(1)

    try:
        with open(asm_path, 'r') as f:
            lines = f.readlines()
    except FileNotFoundError:
        if mode == 'detail':
            print("0 0 0 0 0 0 0 0 0 0 0 0 0 0")
            print("0 0 0 0 0 0 0 0 0 0 0 0 0 0")
        elif mode == 'count':
            print("0/0/0 0/0/0")
        else:
            print("0 0 0 0 0 0 0 0 0")
            print("0 0 0 0 0 0 0 0 0")
        sys.exit(0)

    if compiler == 'llvm':
        fn_start, fn_end, loop_start, loop_end = parse_llvm(lines)
    elif compiler == 'gcc':
        fn_start, fn_end, loop_start, loop_end = parse_gcc(lines)
    else:
        fn_start, fn_end, loop_start, loop_end = parse_vsc(lines)

    if fn_start is None:
        if mode == 'detail':
            print("0 0 0 0 0 0 0 0 0 0 0 0 0 0")
            print("0 0 0 0 0 0 0 0 0 0 0 0 0 0")
        elif mode == 'count':
            print("0/0/0 0/0/0")
        else:
            print("0 0 0 0 0 0 0 0 0")
            print("0 0 0 0 0 0 0 0 0")
        sys.exit(0)

    # full function count (prologue skipped inside count_section)
    full_counts = count_section(lines, fn_start, fn_end, compiler)

    # loop count
    if loop_start is not None and loop_end is not None:
        loop_counts = count_section(lines, loop_start, loop_end + 1, compiler)
    else:
        # no loop detected → report zeros for loop body
        loop_counts = {
            'add': 0, 'sub': 0, 'mul': 0, 'div': 0,
            'lea': 0,
            'mov': 0, 'ld': 0, 'st': 0,
            'cmp': 0, 'test': 0, 'setcc': 0,
            'jcc': 0, 'jmp': 0, 'call': 0, 'ret': 0, 'other': 0,
        }

    if mode == 'detail':
        print(output_detail(loop_counts))
        print(output_detail(full_counts))
    elif mode == 'count':
        print(output_count(loop_counts, full_counts))
    else:
        print(output_compact(loop_counts))
        print(output_compact(full_counts))


if __name__ == '__main__':
    main()