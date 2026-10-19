"""Добавляет/убирает ключевое слово typename по сообщениям компилятора.

MSVC прощал отсутствие typename перед зависимым именем типа и лишний
typename перед не-зависимым. clang — нет:

  * «missing 'typename' prior to dependent type name 'X'» — вставить typename;
  * «expected a qualified name after 'typename'» — убрать typename.

Скрипт разбирает вывод компилятора и правит файл ровно в тех местах,
где clang его отверг.

Запуск:  python3 tools/fix_typename.py [максимум_итераций]
"""
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
BUILD = os.path.join(ROOT, 'build', 'android')

MISSING = re.compile(
    r"^(?P<file>/[^\s:]+\.(?:cpp|h|hpp|inl)):(?P<line>\d+):(?P<col>\d+): "
    r"error: missing 'typename' prior to dependent type name",
    re.M)
EXTRA = re.compile(
    r"^(?P<file>/[^\s:]+\.(?:cpp|h|hpp|inl)):(?P<line>\d+):(?P<col>\d+): "
    r"error: expected a qualified name after 'typename'",
    re.M)


def insert_typename(path, line, col):
    try:
        lines = open(path, encoding='utf-8', errors='ignore').read().split('\n')
    except OSError:
        return False
    if line - 1 >= len(lines):
        return False
    text = lines[line - 1]
    pos = col - 1
    # ищем начало имени типа: идентификатор перед позицией ошибки
    # ищем начало составного имени типа: «A::B::C»
    best = None
    for mm in re.finditer(r'\b[A-Za-z_][A-Za-z_0-9]*\b(?:::[A-Za-z_][A-Za-z_0-9]*)*', text[:pos + 1]):
        best = mm
    if not best:
        return False
    # если перед именем уже стоит typename — ничего не делаем
    before = text[:best.start()].rstrip()
    if before.endswith('typename'):
        return False
    lines[line - 1] = text[:best.start()] + 'typename ' + text[best.start():]
    open(path, 'w', encoding='utf-8').write('\n'.join(lines))
    return True


def strip_typename(path, line, col):
    try:
        lines = open(path, encoding='utf-8', errors='ignore').read().split('\n')
    except OSError:
        return False
    if line - 1 >= len(lines):
        return False
    text = lines[line - 1]
    pos = col - 1
    idx = text.rfind('typename', 0, pos + 1)
    if idx < 0:
        return False
    end = idx + len('typename')
    while end < len(text) and text[end] in ' \t':
        end += 1
    lines[line - 1] = text[:idx] + text[end:]
    open(path, 'w', encoding='utf-8').write('\n'.join(lines))
    return True


def main():
    max_iter = int(sys.argv[1]) if len(sys.argv) > 1 else 8
    for it in range(max_iter):
        p = subprocess.run(['ninja', '-C', BUILD, '-k', '0'],
                           capture_output=True, text=True, cwd=ROOT)
        out = p.stdout + p.stderr
        added = removed = 0
        seen = set()
        for m in MISSING.finditer(out):
            key = (m.group('file'), m.group('line'), m.group('col'))
            if key in seen:
                continue
            seen.add(key)
            if insert_typename(m.group('file'), int(m.group('line')), int(m.group('col'))):
                added += 1
        # снятие лишнего typename не делаем автоматически: это вызывает
        # «качели» добавление/удаление в одном и том же месте.
        print('итерация %d: добавлено typename %d, убрано %d' % (it + 1, added, removed))
        if added == 0 and removed == 0:
            print('прогресса нет — останавливаюсь')
            break


if __name__ == '__main__':
    main()
