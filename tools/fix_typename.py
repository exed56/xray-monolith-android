#!/usr/bin/env python3
"""XR_MONOLITH_PORT: убирает лишние ключевые слова typename.

MSVC допускает «typename» перед именем, которое не является зависимым
(например, перед параметром шаблона _data_type или перед
CSGraphEdge::_edge_weight_type в нешаблонном контексте). clang — нет:
«expected a qualified name after 'typename'».

Скрипт разбирает вывод компилятора и убирает typename ровно в тех местах,
где clang его отверг.

Запуск:  python3 tools/fix_typename.py [максимум_итераций]
"""
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
BUILD = os.path.join(ROOT, "build", "android")

ERR_RE = re.compile(
    r"^(?P<file>/[^\s:]+\.(?:cpp|h|hpp|inl)):(?P<line>\d+):(?P<col>\d+): "
    r"error: expected a qualified name after 'typename'",
    re.M)


def strip_typename(path, line, col):
    """Убирает 'typename ' перед позицией (line, col) в файле."""
    try:
        lines = open(path, encoding="utf-8", errors="ignore").read().split("\n")
    except OSError:
        return False
    if line - 1 >= len(lines):
        return False
    text = lines[line - 1]
    pos = col - 1
    # ищем ближайшее 'typename' слева от позиции ошибки
    idx = text.rfind("typename", 0, pos + 1)
    if idx < 0:
        return False
    end = idx + len("typename")
    # пропускаем пробелы
    while end < len(text) and text[end] in " \t":
        end += 1
    lines[line - 1] = text[:idx] + text[end:]
    open(path, "w", encoding="utf-8").write("\n".join(lines))
    return True


def main():
    max_iter = int(sys.argv[1]) if len(sys.argv) > 1 else 8
    for it in range(max_iter):
        p = subprocess.run(["ninja", "-C", BUILD, "-k", "0"],
                           capture_output=True, text=True, cwd=ROOT)
        out = p.stdout + p.stderr
        errs = list(ERR_RE.finditer(out))
        if not errs:
            print("итерация %d: лишних typename нет" % (it + 1))
            break
        changed = 0
        seen = set()
        for m in errs:
            key = (m.group("file"), m.group("line"))
            if key in seen:
                continue
            seen.add(key)
            if strip_typename(m.group("file"), int(m.group("line")), int(m.group("col"))):
                changed += 1
        print("итерация %d: снято typename %d" % (it + 1, changed))
        if not changed:
            print("прогресса нет — останавливаюсь")
            break


if __name__ == "__main__":
    main()
