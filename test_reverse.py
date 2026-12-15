"""Omat testit, eivat kurssin viralliset testit. Aja: python3 test_reverse.py"""
import pathlib
import os
import subprocess
import tempfile

EXE = os.environ.get('REVERSE_EXE', str(pathlib.Path(__file__).with_name('reverse').resolve()))
count = 0

def check(name, args=(), data=b'', expected=b'', error=b'', code=0):
    global count
    p = subprocess.run([EXE, *map(str, args)], input=data, capture_output=True)
    assert (p.returncode, p.stdout, p.stderr) == (code, expected, error), (
        name, p.returncode, p.stdout[:200], p.stderr[:200])
    count += 1
    print('OK:', name)

check('stdin', data=b'one\ntwo\nthree\n', expected=b'three\ntwo\none\n')
check('tyhja syote')
check('yksi rivi', data=b'one\n', expected=b'one\n')
check('tyhjat rivit', data=b'a\n\nb\n', expected=b'b\n\na\n')
check('valilyonnit ja tabit', data=b'a  \n\tb\n', expected=b'\tb\na  \n')
check('ei loppurivinvaihtoa: tavut sailytetaan', data=b'one\ntwo', expected=b'twoone\n')
check('yksi rivi ilman rivinvaihtoa', data=b'hello', expected=b'hello')
check('pitka rivi', data=b'a'*1_000_000+b'\nb\n', expected=b'b\n'+b'a'*1_000_000+b'\n')
check('paljon riveja', data=b'a\nb\n'*100_000, expected=b'b\na\n'*100_000)
check('utf8', data='yö\nää\n'.encode(), expected='ää\nyö\n'.encode())
check('liikaa argumentteja', args=['a','b','c'], code=1,
      error=b'usage: reverse <input> <output>\n')
with tempfile.TemporaryDirectory() as tmp:
    root = pathlib.Path(tmp)
    src, dst = root/'input.txt', root/'output.txt'
    src.write_bytes(b'one\ntwo\n')
    check('tiedosto stdoutiin', args=[src], expected=b'two\none\n')
    dst.write_bytes(b'old contents that should disappear')
    check('tiedosto tiedostoon', args=[src,dst])
    assert dst.read_bytes() == b'two\none\n'
    check('sama tiedosto', args=[src,src], code=1,
          error=b'Input and output file must differ\n')
    alias = root/'alias'
    alias.symlink_to(src)
    check('symbolinen linkki', args=[src,alias], code=1,
          error=b'Input and output file must differ\n')
    hard = root/'hard'
    hard.hardlink_to(src)
    check('kova linkki', args=[src,hard], code=1,
          error=b'Input and output file must differ\n')
    assert src.read_bytes() == b'one\ntwo\n', 'Input was corrupted!'
    missing = root/'missing'
    check('puuttuva syote', args=[missing], code=1,
          error=f"error: cannot open file '{missing}'\n".encode())
    invalid = root/'no-directory'/'out'
    check('tulostiedostoa ei voi avata', args=[src,invalid], code=1,
          error=f"error: cannot open file '{invalid}'\n".encode())
    src.write_bytes(b'')
    check('tyhja tiedosto', args=[src,dst])
    assert dst.read_bytes() == b''
print(f'{count} testia lapaisty.')
