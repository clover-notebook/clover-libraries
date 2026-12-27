"""Runs a test program and checks the page it saves.

python tests/run.py PROGRAM [EXPECTED_PAGE] [--wrong=NAME,NAME] [--write] [--opens]

The page must be byte for byte the same as EXPECTED_PAGE. Each NAME is a mistake
that the program makes on request, which must end it with a message.
--write saves the page as the expected one. Look at it before you commit it.
--opens checks that the program opens its page, with a browser of our own."""
import base64, io, os, pathlib, re, struct, subprocess, sys, tempfile, time, wave, zlib


def decode_png(data):
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    at, packed = 8, b""
    while at < len(data):
        size, kind = struct.unpack(">I4s", data[at : at + 8])
        body = data[at + 8 : at + 8 + size]
        assert struct.unpack(">I", data[at + 8 + size : at + 12 + size])[0] == zlib.crc32(kind + body)
        if kind == b"IHDR":
            width, height, depth, color = struct.unpack(">IIBB", body[:10])
        if kind == b"IDAT":
            packed += body
        at += 12 + size
    channels = {0: 1, 4: 2, 2: 3, 6: 4}[color]
    rows, stride, pixels = zlib.decompress(packed), width * channels, bytearray()
    assert depth == 8 and len(rows) == (stride + 1) * height
    for y in range(height):
        row = bytearray(rows[y * (stride + 1) + 1 : (y + 1) * (stride + 1)])
        assert rows[y * (stride + 1)] == 1
        for i in range(channels, stride):
            row[i] = (row[i] + row[i - channels]) & 255
        pixels += row
    return width, height, channels, bytes(pixels)


def noise(count):
    seed, values = 1, bytearray()
    for _ in range(count):
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        values.append(seed >> 16 & 255)
    return bytes(values)


def check(page):
    text = page.decode("utf-8")
    pictures = [
        decode_png(base64.b64decode(data, validate=True))
        for data in re.findall(r"data:image/png;base64,([^\"]*)", text)
    ]
    for data in re.findall(r"data:audio/wav;base64,([^\"]*)", text):
        with wave.open(io.BytesIO(base64.b64decode(data, validate=True))) as sound:
            size = sound.getnframes() * sound.getnchannels() * 2
            assert sound.getsampwidth() == 2 and len(sound.readframes(sound.getnframes())) == size
    # What picture/test.c draws
    for width, height, channels, pixels in pictures:
        if (width, height) == (80, 50):
            assert pixels == noise(80 * 50 * 3)
        if (width, height) == (64, 32):
            assert pixels == bytes(
                (i // channels % 64 * 4 + i % channels * 20) & 255
                for i in range(64 * 32 * channels)
            )


def opens(folder, environment):
    """Runs the program with a browser of our own, which writes what it opens."""
    windows, opened = os.name == "nt", pathlib.Path(folder, "opened")
    page = "it's & (my) page.html" if windows else "it's a $(page) & \"1\".html"
    environment.update(CLOVER_OUTPUT=page, DISPLAY=":0")
    if not windows:
        for name in ("open", "xdg-open"):
            script = pathlib.Path(folder, name)
            script.write_text('#!/bin/sh\nprintf %s "$*" > part && mv part opened\n')
            script.chmod(0o755)
        environment["PATH"] = folder + os.pathsep + environment["PATH"]
    # Not a pipe, which would stay open as long as the browser of Windows
    with open(os.path.join(folder, "messages"), "w+") as messages:
        code = subprocess.run(start, cwd=folder, env=environment, stderr=messages).returncode
        messages.seek(0)
        said = messages.read()
    for _ in range(100):
        if windows or opened.exists():
            break
        time.sleep(0.1)
    right = windows or (opened.exists() and opened.read_text() == page)
    if code or "did not open" in said or not right or not pathlib.Path(folder, page).exists():
        sys.exit(f"{program} should open its page: {code} {said}")


options = [a for a in sys.argv[1:] if a.startswith("--")]
program, *expected = [a for a in sys.argv[1:] if not a.startswith("--")]
# For programs of another system, such as "wine"
start = os.environ.get("RUN_WITH", "").split() + [os.path.abspath(program)]
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
    environment = {**os.environ, "CLOVER_OUTPUT": "page.html"}
    run = lambda *more: subprocess.run(
        [*start, *more], cwd=folder, env=environment, capture_output=True, text=True
    )
    # Such a program would open its page here already.
    result = subprocess.CompletedProcess(start, 0) if "--opens" in options else run()
    if result.returncode:
        sys.exit(f"{program} failed: {result.stdout}{result.stderr}")
    if expected:
        with open(os.path.join(folder, "page.html"), "rb") as file:
            page = file.read()
        check(page)
        if "--write" in options:
            open(expected[0], "wb").write(page)
        with open(expected[0], "rb") as file:
            wanted = file.read()
        if page != wanted:
            pairs = zip(page.splitlines(), wanted.splitlines())
            line, (a, b) = next(((i, p) for i, p in enumerate(pairs, 1) if p[0] != p[1]), (0, (b"", b"")))
            sys.exit(f"{program}: line {line} differs from {expected[0]}\n{a[:300]}\n{b[:300]}")
    for option in options:
        for name in option[8:].split(",") if option.startswith("--wrong=") else []:
            result = run(name)
            if result.returncode != 1 or "Clover Notebook: " not in result.stderr:
                sys.exit(f"{program} {name} should end with a message: {result}")
    if "--opens" in options:
        opens(folder, environment)
print("OK", program)
