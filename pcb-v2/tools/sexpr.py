"""Minimal KiCad s-expression reader and writer."""


class Sym(str):
    """An unquoted atom."""


def parse(text):
    pos = 0
    n = len(text)
    stack = [[]]
    while pos < n:
        c = text[pos]
        if c in ' \t\r\n':
            pos += 1
        elif c == '(':
            stack.append([])
            pos += 1
        elif c == ')':
            done = stack.pop()
            stack[-1].append(done)
            pos += 1
        elif c == '"':
            pos += 1
            out = []
            while text[pos] != '"':
                if text[pos] == '\\':
                    pos += 1
                    out.append({'n': '\n', 't': '\t'}.get(text[pos], text[pos]))
                else:
                    out.append(text[pos])
                pos += 1
            pos += 1
            stack[-1].append(''.join(out))
        else:
            start = pos
            while pos < n and text[pos] not in ' \t\r\n()':
                pos += 1
            stack[-1].append(Sym(text[start:pos]))
    return stack[0][0]


def _atom(a):
    if isinstance(a, Sym):
        return str(a)
    if isinstance(a, str):
        return '"' + a.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'
    if isinstance(a, float):
        s = f'{a:.4f}'.rstrip('0').rstrip('.')
        return s if s not in ('', '-0') else '0'
    return str(a)


def dump(node, indent=0):
    if not isinstance(node, list):
        return _atom(node)
    flat = '(' + ' '.join(dump(x) for x in node) + ')'
    if len(flat) < 100 or not any(isinstance(x, list) for x in node):
        return flat
    pad = '\t' * (indent + 1)
    head = []
    rest = list(node)
    while rest and not isinstance(rest[0], list):
        head.append(_atom(rest.pop(0)))
    lines = ['(' + ' '.join(head)]
    for x in rest:
        lines.append(pad + dump(x, indent + 1))
    return '\n'.join(lines) + '\n' + '\t' * indent + ')'


def find(node, name):
    """First child list whose head is name."""
    for x in node:
        if isinstance(x, list) and x and x[0] == name:
            return x
    return None


def find_all(node, name):
    return [x for x in node if isinstance(x, list) and x and x[0] == name]
