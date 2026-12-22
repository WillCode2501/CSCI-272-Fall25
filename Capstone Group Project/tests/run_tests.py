"""Automated tests for LibraVault.

Each test starts the real program in a temporary folder with its own copy of the data,
types a scripted session, then checks the screen output and the saved files.

    python tests/run_tests.py                   build with g++ and run every test
    python tests/run_tests.py --program PATH    test a program that is already built
"""
import argparse
import hashlib
import os
import random
import subprocess
import sys
import tempfile
import threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent
MAX_OUTPUT = 300_000  # an endless loop prints far more than this
TESTS = []
program = None


def test(function):
    TESTS.append((function.__name__, function))
    return function


def test_in_parts(parts):
    """Split a long test into parts that can run at the same time."""
    def add(function):
        for part in range(parts):
            TESTS.append((f"{function.__name__} ({part + 1} of {parts})", lambda part=part: function(part, parts)))
        return function
    return add


def plain(password):
    return password


def hashed(password, salt="00112233445566778899aabbccddeeff"):
    """The program's password format, calculated by Python instead of by the program."""
    key = hashlib.pbkdf2_hmac("sha256", password.encode(), bytes.fromhex(salt), 1000)
    return f"pbkdf2$1000${salt}${key.hex()}"


secret = hashed  # --plain-data switches this, to test versions without password hashing


def data():
    """Small, consistent starting data: Dune has one copy out, to alice."""
    return {
        "bookinfo.txt": ["Dune|Frank Herbert|111-1|SciFi|2|1", "The Hobbit|J.R.R. Tolkien|222-2|Fantasy|3|3"],
        "members.txt": [
            f"admin|{secret('admin1234')}|Admin User|admin@library.com|M001|staff",
            f"alice|{secret('pass1234')}|Alice Johnson|alice@email.com|M002|user",
            f"bob|{secret('pass5678')}|Bob Stone||M003|user",
        ],
        "transactions.txt": ["Dune|alice|2025-01-01|2025-01-15||checked out" + ("" if secret is plain else "|111-1")],
    }


class Result:
    pass


def run(lines, files=None, newline="\n", raw=None, prepare=None):
    """Type the lines into the program. Fails if it crashes, hangs, or prints without end."""
    files = files or data()
    with tempfile.TemporaryDirectory() as folder:
        for name, content in files.items():
            Path(folder, name).write_bytes("".join(line + newline for line in content).encode())
        for name, content in (raw or {}).items():
            Path(folder, name).write_bytes(content)
        if prepare:
            prepare(Path(folder))
        process = subprocess.Popen([str(program)], cwd=folder, stdin=subprocess.PIPE,
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        timer = threading.Timer(60, process.kill)
        timer.start()
        try:
            try:
                process.stdin.write("".join(line + "\n" for line in lines).encode())
                process.stdin.close()
            except OSError:
                pass  # the program closed before reading everything
            output = process.stdout.read(MAX_OUTPUT + 1)
            process.kill() if len(output) > MAX_OUTPUT else None
            process.stdout.close()
            code = process.wait()
        finally:
            timer.cancel()
        assert len(output) <= MAX_OUTPUT, "endless loop"
        assert code in (0, 1), f"crashed or hung (exit code {code}): {output[-300:].decode(errors='replace')}"
        result = Result()
        result.code = code
        result.output = output.decode(errors="replace").replace("\r", "")
        result.files = {p.name: p.read_text(encoding="utf-8").splitlines()
                        for p in Path(folder).iterdir() if p.is_file()}
        result.books = [line.split("|") for line in result.files.get("bookinfo.txt", [])]
        result.members = [line.split("|") for line in result.files.get("members.txt", [])]
        result.loans = [line.split("|") for line in result.files.get("transactions.txt", [])]
        return result


ADMIN = ["admin", "admin1234"]
ALICE = ["alice", "pass1234"]
BOB = ["bob", "pass5678"]
EXIT = ["10"]


def has(result, text):
    assert text in result.output, f"expected {text!r} on screen, got: {result.output[-400:]}"


def lacks(result, text):
    assert text not in result.output, f"did not expect {text!r} on screen"


# ---- normal use ----

@test
def normal_add_checkout_return_remove():
    r = run(ADMIN + ["1", "Emma", "Jane Austen", "333-3", "Romance", "2",
                     "8", "333-3", "2025-03-01", "2025-03-15",
                     "9", "333-3", "", "2025-03-10", "6", "7", "3", "333-3"] + EXIT)
    for text in ("Book added", "checked out successfully", "returned successfully", "removed successfully"):
        has(r, text)
    assert r.code == 0 and len(r.books) == 2
    assert r.loans[-1][:6] == ["Emma", "admin", "2025-03-01", "2025-03-15", "2025-03-10", "returned"]


@test
def user_checkout_and_return():
    r = run(BOB + ["8", "222-2", "2025-03-01", "2025-03-15"] + EXIT)
    assert r.books[1][5] == "2" and r.loans[-1][1] == "bob"
    r = run(ALICE + ["9", "111-1", "2025-01-10"] + EXIT)
    assert r.books[0][5] == "2" and r.loans[0][5] == "returned"


@test
def new_member_can_log_in_after_restart():
    first = run(ADMIN + ["2", "carol", "longpass9", "Carol White", "", "user"] + EXIT)
    r = run(["carol", "longpass9"] + EXIT, files={n: first.files[n] for n in data()})
    has(r, "Welcome, Carol White!")


@test
def no_copies_left():
    r = run(BOB + ["8", "111-1", "2025-03-01", "2025-03-15"] + EXIT)
    assert r.books[0][5] == "0"
    r = run(ADMIN + ["8", "111-1", "2025-03-01", "2025-03-15", "8", "111-1"] + EXIT)
    has(r, "no copies available")


# ---- access control ----

@test
def users_cannot_use_staff_options():
    r = run(ALICE + ["1", "2", "3", "4", "5", "7"] + EXIT)
    assert r.output.count("Access denied") == 6


@test
def wrong_password_is_refused():
    r = run(["admin", "admin12345", "admin", "", "admin", "ADMIN1234", "admin", "admin1234"] + EXIT)
    assert r.output.count("Login failed") == 3
    has(r, "Welcome, Admin User!")


@test
def login_attempts_are_limited():
    r = run(["admin", "wrong"] * 5 + ADMIN + EXIT)
    lacks(r, "Welcome")
    assert r.output.count("Login failed") == 5


@test
def staff_keep_access_with_windows_line_endings():
    r = run(ADMIN + ["5"] + EXIT, newline="\r\n")
    has(r, "Total members: 3")


@test
def cannot_remove_own_account():
    r = run(ADMIN + ["4", "M001", "8", "222-2", "2025-03-01", "2025-03-15"] + EXIT)
    assert len(r.members) == 3


@test
def cannot_return_another_members_loan():
    r = run(BOB + ["9", "111-1", "2025-01-10"] + EXIT)
    assert r.loans[0][5] == "checked out" and r.books[0][5] == "1"


# ---- passwords ----

@test
def plain_passwords_are_replaced_on_start():
    files = data()
    files["members.txt"] = ["admin|admin1234|Admin User||M001|staff"]
    r = run(ADMIN + EXIT, files=files)
    has(r, "Welcome, Admin User!")
    assert "admin1234" not in "".join(r.files["members.txt"]), "password is readable in members.txt"
    _, rounds, salt, key = r.members[0][1].split("$")
    expected = hashlib.pbkdf2_hmac("sha256", b"admin1234", bytes.fromhex(salt), int(rounds))
    assert key == expected.hex(), "hash does not match Python's own PBKDF2"


@test
def new_password_is_not_stored_as_text():
    r = run(ADMIN + ["2", "carol", "samepass1", "Carol", "", "user",
                     "2", "david", "samepass1", "David", "", "user"] + EXIT)
    assert len(r.members) == 5
    assert "samepass1" not in "".join(r.files["members.txt"])
    assert r.members[3][1] != r.members[4][1], "same password must not give the same hash"


@test
def long_password_works():
    long = "x" * 100  # longer than one SHA-256 block, which takes another path
    files = data()
    files["members.txt"][0] = f"admin|{secret(long)}|Admin User||M001|staff"
    has(run(["admin", long] + EXIT, files=files), "Welcome, Admin User!")


@test
def short_password_is_refused():
    r = run(ADMIN + ["2", "carol", "short", "longenough", "Carol", "", "user"] + EXIT)
    assert len(r.members) == 4
    has(run(["carol", "longenough"] + EXIT, files={n: r.files[n] for n in data()}), "Welcome, Carol!")


# ---- loans ----

@test
def cannot_remove_book_with_open_loan():
    r = run(ADMIN + ["3", "111-1"] + EXIT)
    assert len(r.books) == 2


@test
def cannot_remove_member_with_open_loan():
    r = run(ADMIN + ["4", "M002", "4", "M003"] + EXIT)
    assert [m[0] for m in r.members] == ["admin", "alice"]


@test
def staff_can_return_for_a_member():
    r = run(ADMIN + ["9", "111-1", "alice", "2025-01-10", "3", "111-1", "4", "M002"] + EXIT)
    assert r.loans[0][5] == "returned" and len(r.books) == 1 and len(r.members) == 2


@test
def same_title_books_are_kept_apart():
    r = run(ADMIN + ["1", "The Hobbit", "Other Edition", "333-3", "Fantasy", "1",
                     "8", "333-3", "2025-03-01", "2025-03-15",
                     "9", "222-2", "", "2025-03-10"] + EXIT)
    assert r.loans[-1][5] == "checked out" and r.books[2][5] == "0"


@test
def old_transactions_without_isbn_still_work():
    files = data()
    files["transactions.txt"] = ["Dune|alice|2025-01-01|2025-01-15||checked out"]
    r = run(ALICE + ["9", "111-1", "2025-01-10"] + EXIT, files=files)
    assert r.loans[0][5] == "returned"


@test
def dates_are_checked():
    r = run(BOB + ["8", "222-2", "2025-02-31", "2025-02-29", "2024-2-9", "2024-02-29xyz", "abc", "2024-02-29",
                   "2024-02-28", "2024-03-10", "9", "222-2", "2024-02-01", "2024-03-01"] + EXIT)
    assert r.loans[-1][2:6] == ["2024-02-29", "2024-03-10", "2024-03-01", "returned"]


# ---- typed values ----

@test
def separator_cannot_be_typed():
    r = run(ADMIN + ["1", "A|B", "AB", "X", "333-3", "G", "1"] + EXIT)
    assert r.books[-1] == ["AB", "X", "333-3", "G", "1", "1"]


@test
def control_characters_cannot_be_typed():
    r = run(ADMIN + ["1", "\x1b[2JEvil", "Good", "X", "333-3", "G", "1"] + EXIT)
    assert r.books[-1][0] == "Good"


@test
def duplicates_are_refused():
    r = run(ADMIN + ["1", "T", "A", "111-1", "1", "T", "A", "1111"] + EXIT)
    assert len(r.books) == 2, "same ISBN was added twice"
    r = run(ADMIN + ["2", "alice", "2", "ALICE"] + EXIT)
    assert len(r.members) == 3, "same username was added twice"


@test
def numbers_must_be_whole_numbers():
    r = run(ADMIN + ["1", "T", "A", "333-3", "G", "0", "-1", "2abc", "1.5", "99999999999999", "4"] + EXIT)
    assert r.books[-1][4:] == ["4", "4"]


@test
def bad_menu_choices():
    r = run(ADMIN + ["abc", "", "0", "11", "-1", "6 6", "6x", "99999999999999"] + EXIT)
    has(r, "Thank you for using")
    lacks(r, "Book Catalog ===")


@test_in_parts(4)
def input_can_end_anywhere(part, parts):
    session = ADMIN + ["1", "T", "A", "333-3", "G", "1", "2", "carol", "longpass9", "C", "", "user",
                       "8", "333-3", "2025-03-01", "2025-03-15", "9", "333-3", "", "2025-03-10", "3", "333-3", "4", "M004"]
    for length in range(part, len(session) + 1, parts):
        run(session[:length])


# ---- data files ----

@test
def damaged_files_are_reported_and_kept():
    for name, line in [("bookinfo.txt", "A|B|C"), ("bookinfo.txt", "A|B|C|D|x|1"), ("bookinfo.txt", "A|B|C|D|2abc|1"),
                       ("bookinfo.txt", "A|B|C|D|1|5"), ("bookinfo.txt", "A|B|C|D|1|-5"), ("members.txt", "x|p"),
                       ("members.txt", "x|p|n|e|M009|boss"), ("transactions.txt", "A|B"),
                       ("transactions.txt", "A|b|2025-01-01|2025-01-02||lost")]:
        files = data()
        files[name].append(line)
        r = run(ADMIN + EXIT, files=files)
        has(r, f"{name} line {len(files[name])} is damaged")
        assert r.files == files, "files were changed"


@test
def blank_lines_and_notepad_marker():
    files = data()
    for content in files.values():
        content.append("")
    marked = "\ufeff" + "\n".join(files["members.txt"]) + "\n"
    has(run(ADMIN + EXIT, files=files, raw={"members.txt": marked.encode()}), "Welcome, Admin User!")


@test
def missing_file_is_reported():
    for name in data():
        r = run(ADMIN + EXIT, prepare=lambda folder: (folder / name).unlink())
        has(r, f"{name} could not be opened")
        assert r.code == 1


@test
def failed_save_keeps_old_file():
    files = data()
    # a folder with the temporary file's name makes the save fail
    r = run(ADMIN + EXIT, files=files, prepare=lambda folder: (folder / "members.txt.tmp").mkdir())
    has(r, "could not be saved")
    assert r.files["members.txt"] == files["members.txt"]


@test
def member_numbers():
    for last, expected in [("M099", "M100"), ("M999", "M1000"), ("Mabc", "M003"), ("", "M003")]:
        files = data()
        files["members.txt"][2] = f"bob|{secret('pass5678')}|Bob Stone||{last}|user"
        r = run(ADMIN + ["2", "carol", "longpass9", "Carol", "", "user"] + EXIT, files=files)
        assert r.members[-1][4] == expected


@test
def included_sample_data_works():
    files = {n: (PROJECT / n).read_text(encoding="utf-8").splitlines() for n in data()}
    r = run(["admin", "admin1234", "5", "6", "7"] + EXIT, files=files)
    has(r, "Total members: 7")
    has(run(["alice", "pass123"] + EXIT, files=files), "Welcome, Alice Johnson!")


# ---- random sessions ----

@test_in_parts(8)
def random_sessions_keep_the_data_consistent(part, parts):
    values = ["", "111-1", "222-2", "333-3", "Dune", "alice", "bob", "zoe", "M001", "M002", "M003", "2025-01-20",
              "2025-02-30", "2025-03-01", "0", "1", "2", "-3", "abc", "a|b", "user", "é", "x" * 500]
    starts = {"1": 5, "2": 2, "3": 1, "4": 1, "5": 0, "6": 0, "7": 0, "8": 3, "9": 3}
    for seed in range(part, 160, parts):
        chooser = random.Random(seed)
        lines = list(chooser.choice([ADMIN, ALICE, BOB]))
        for _ in range(40):
            option = chooser.choice(list(starts))
            lines.append(option)
            lines += [chooser.choice(values) for _ in range(starts[option])]
        try:
            r = run(lines)
            for book in r.books:
                out = sum(1 for loan in r.loans if loan[6] == book[2] and loan[5] == "checked out")
                assert int(book[4]) - int(book[5]) == out, f"copies and loans disagree for {book}"
            open_loans = [loan for loan in r.loans if loan[5] == "checked out"]
            assert all(loan[1] in [m[0] for m in r.members] for loan in open_loans), "loan without a member"
            assert all(loan[6] in [b[2] for b in r.books] for loan in open_loans), "loan without a book"
            run(ADMIN + EXIT, files={n: r.files[n] for n in data()})  # the saved files load again
        except AssertionError as error:
            raise AssertionError(f"session {seed}: {error}")


def attempt(function):
    try:
        function()
        return None
    except Exception as error:  # report every kind of failure and keep going
        return f"{type(error).__name__}: {error}"


def main():
    global program, secret
    parser = argparse.ArgumentParser()
    parser.add_argument("--program", help="test this program instead of building one")
    parser.add_argument("--plain-data", action="store_true", help="use the old file format without hashes")
    options = parser.parse_args()
    if options.plain_data:
        secret = plain

    with tempfile.TemporaryDirectory() as folder:
        if options.program:
            program = Path(options.program).resolve()
        else:
            program = Path(folder, "libravault.exe" if os.name == "nt" else "libravault")
            sources = [str(p) for p in sorted(PROJECT.glob("*.cpp"))]
            subprocess.run(["g++", "-std=c++11", "-O2", "-Wall", "-Wextra", *sources, "-o", str(program)], check=True)
        with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
            errors = list(pool.map(attempt, [function for _, function in TESTS]))

    for (name, _), error in zip(TESTS, errors):
        print("PASS" if error is None else "FAIL", name)
        if error:
            print("    ", error.replace("\n", " ")[:300])
    failed = sum(error is not None for error in errors)
    print(f"\n{len(TESTS) - failed} of {len(TESTS)} tests passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
