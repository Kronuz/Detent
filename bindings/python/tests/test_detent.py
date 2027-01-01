"""The Python binding over libdetent_reader, against real stores.

Every check publishes real generations through the shared test writer (libdetent_testing, loaded with
ctypes) into a store under DETENT_TEST_ROOT, and reads them back through detent.Reader. Run by CTest as
`detent_python_test`, or directly with DETENT_TESTING_LIB, DETENT_TEST_ROOT, DETENT_SCENARIOS and
PYTHONPATH set (plain `python3 test_detent.py` or pytest).

Rows (docs/design/client-local-source.md): T1 parity with the shared scenarios.json, T2 store states,
T3 threads, T4 lifetime, the Python-only type checks, and the short-string codec against the shared
short_string.json.
"""
import ctypes
import json
import os
import random
import shutil
import threading
import time
from pathlib import Path

import detent

LIB = ctypes.CDLL(os.environ["DETENT_TESTING_LIB"])
LIB.detent_testing_open.restype = ctypes.c_void_p
LIB.detent_testing_open.argtypes = [ctypes.c_char_p]
LIB.detent_testing_open_error.restype = ctypes.c_char_p
LIB.detent_testing_publish.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_size_t,
                                       ctypes.POINTER(ctypes.c_uint64)]
LIB.detent_testing_error.restype = ctypes.c_char_p
LIB.detent_testing_error.argtypes = [ctypes.c_void_p]
LIB.detent_testing_close.argtypes = [ctypes.c_void_p]

ROOT = Path(os.environ.get("DETENT_TEST_ROOT", Path.cwd() / ".scratch")) / f"python-{os.getpid()}"
UID = os.getuid()
SCENARIOS = json.load(open(os.environ["DETENT_SCENARIOS"]))
SHORT_STRINGS = json.loads((Path(__file__).resolve().parents[2] / "tests" / "short_string.json").read_text())


class Writer:
    """The test generation writer: publish(knobs) writes revision N+1 into the store."""

    def __init__(self, store):
        self.handle = LIB.detent_testing_open(os.fsencode(store))
        assert self.handle, LIB.detent_testing_open_error()

    def publish(self, document):
        text = json.dumps(document).encode()
        revision = ctypes.c_uint64()
        if LIB.detent_testing_publish(self.handle, text, len(text), ctypes.byref(revision)) != 0:
            raise AssertionError(LIB.detent_testing_error(self.handle))
        return revision.value

    def close(self):
        LIB.detent_testing_close(self.handle)
        self.handle = None


def fresh(name):
    path = ROOT / name
    shutil.rmtree(path, ignore_errors=True)
    path.parent.mkdir(parents=True, exist_ok=True)
    return path


def knobs(**values):
    return {"schema_version": 1, "knobs": {f"t:{key}": {"default": value}
                                           for key, value in values.items()}}


def descriptors():
    return len(os.listdir("/dev/fd"))


# T1: the table the C++ and Rust tests also run.
def test_scenarios():
    store = fresh("scenarios")
    writer = Writer(store)
    reader = None
    checked = 0
    for number, document in enumerate(SCENARIOS["publishes"], start=1):
        writer.publish(document)
        if reader is None:
            reader = detent.Reader(store, UID, SCENARIOS["namespaces"])
        for case in SCENARIOS["cases"]:
            if case["after"] != number:
                continue
            check_case(reader, case)
            checked += 1
    assert checked == len(SCENARIOS["cases"])
    writer.close()


def check_case(reader, case):
    op, want = case["op"], case["value"]
    where = json.dumps(case)
    if op == "revision":
        assert reader.revision(case["namespace"]) == want, where
        return
    hash_, switch = case.get("hash"), case.get("switch")
    if op == "get_as" and case["type"] == "short_string":
        got = reader.get_short_string(case["name"], case["fallback"], hash=hash_, switch_value=switch)
        assert got == want and type(got) is str, where
    elif op == "get_as":
        if case["type"] != "bool":
            return  # Python ints have no width: only the bool rows apply (get_bool)
        got = reader.get_bool(case["name"], case["fallback"], hash=hash_, switch_value=switch)
        assert got is want, where
    elif op == "get":
        got = reader.get(case["name"], case["fallback"], hash_, switch)
        assert got == want and type(got) is int, where
    else:
        got = reader.lookup(case["name"], case["fallback"], hash=hash_, switch_value=switch)
        assert got.status.name.lower() == case["status"], (where, got)
        assert bool(got) == (case["status"] == "ok"), where
        assert got.value == want and type(got.value) is int, (where, got)


# The codec on the golden vectors the C++ and Rust tests also run (docs/design/short-string.md).
S12 = 17207401025641025641  # unsigned codes below S(12) = 1 + 40 + ... + 40^12 decode


def signed(code):
    return code - 2**64 if code >= 2**63 else code


def decodes(code):
    try:
        return detent.decode_short_string(code)
    except ValueError:
        return None


def check_decode(code, where):
    text = decodes(code)
    assert (text is not None) == (code % 2**64 < S12), (where, code)
    if text is not None:
        assert detent.encode_short_string(text) == code, (where, code, text)


def test_short_string_vectors():
    table = SHORT_STRINGS
    assert table["max_size"] == 12 and table["largest_code"] == signed(S12 - 1)
    assert table["first_invalid_code"] == signed(S12)
    for vector in table["vectors"]:
        text, code = vector["text"], vector["code"]
        assert detent.encode_short_string(text) == code, vector
        assert detent.decode_short_string(code) == text, vector
    for text in table["invalid_texts"]:
        try:
            detent.encode_short_string(text)
            raise AssertionError(f"encode_short_string({text!r}) accepted")
        except ValueError:
            pass
    for code in table["invalid_codes"]:
        assert decodes(code) is None, code
    # The alphabet's order, read back through the single-character codes.
    assert "".join(detent.decode_short_string(digit) for digit in range(1, 41)) == table["alphabet"]


def test_short_string_bounds():
    for d in range(4096):
        for code in (S12 - 1 - d, S12 + d, 2**64 - 1 - d, 2**63 + d, d):
            check_decode(signed(code), "boundary")
    for bad in (
        lambda: detent.encode_short_string(b"a"),
        lambda: detent.encode_short_string(None),
        lambda: detent.decode_short_string(True),
        lambda: detent.decode_short_string("a"),
    ):
        try:
            bad()
            raise AssertionError("expected TypeError")
        except TypeError:
            pass
    for code in (2**63, -(2**63) - 1):
        try:
            detent.decode_short_string(code)
            raise AssertionError("expected OverflowError")
        except OverflowError:
            pass


def test_short_string_random():
    rng = random.Random(104)
    alphabet = SHORT_STRINGS["alphabet"]
    for _ in range(100_000):
        text = "".join(rng.choice(alphabet) for _ in range(rng.randint(0, 12)))
        assert detent.decode_short_string(detent.encode_short_string(text)) == text, text
        longer = text + "a" * (13 - len(text))
        try:
            detent.encode_short_string(longer)
            raise AssertionError(f"encode_short_string({longer!r}) accepted 13 characters")
        except ValueError:
            pass
    for _ in range(100_000):
        check_decode(signed(rng.getrandbits(64)), "random code")
        check_decode(signed(rng.randrange(S12, 2**64)), "random code past S(12)")


# T2: an absent store opens and answers UNAVAILABLE until a generation appears; an untrusted store refuses.
def test_store_states():
    store = fresh("states")
    reader = detent.Reader(store, UID)
    miss = reader.lookup("t:rev", -1)
    assert miss.status == detent.Status.UNAVAILABLE and miss.value == -1 and not miss, miss
    assert reader.get_bool("t:flag", True) is True and reader.get("t:rev", -9) == -9
    assert reader.revision("t") is None
    writer = Writer(store)
    writer.publish(knobs(rev=1))
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:  # the core retries an absent store at most once per 200 ms
        if reader.lookup("t:rev", -1):
            break
        time.sleep(0.05)
    assert reader.lookup("t:rev", -1).value == 1
    assert reader.refresh() == detent.Status.OK

    os.chmod(store, 0o777)
    for args in ((store, UID), ):
        try:
            detent.Reader(*args)
            raise AssertionError("a world-writable store opened")
        except detent.ReaderError as error:
            assert error.status == detent.Status.UNTRUSTED, error
            assert str(error) == "detent_open: untrusted", error
    os.chmod(store, 0o700)
    try:
        detent.Reader(store, UID + 1)
        raise AssertionError("a store owned by another uid opened")
    except detent.ReaderError as error:
        assert error.status == detent.Status.UNTRUSTED
    writer.close()

    # A store absent at open and created untrusted later answers UNTRUSTED from a lookup.
    late = fresh("late-untrusted")
    reader = detent.Reader(late, UID)
    writer = Writer(late)
    writer.publish(knobs(rev=1))
    os.chmod(late, 0o777)
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline and reader.lookup("t:rev", -1).status != detent.Status.UNTRUSTED:
        time.sleep(0.05)
    refused = reader.lookup("t:rev", -1)
    assert refused.status == detent.Status.UNTRUSTED and refused.value == -1, refused
    os.chmod(late, 0o700)
    writer.close()


# T3: eight threads read while the writer publishes 100 revisions.
def test_threads():
    store = fresh("threads")
    writer = Writer(store)
    writer.publish(knobs(rev=1))
    reader = detent.Reader(store, UID)
    last = 100
    failures = []
    done = threading.Event()

    def read():
        seen = 0
        try:
            while True:
                result = reader.lookup("t:rev", -1)
                if result.status != detent.Status.OK or result.value < seen:
                    failures.append((result, seen))
                    return
                seen = result.value
                if done.is_set() and seen == last:
                    return
        except Exception as error:  # a thread must never die quietly
            failures.append(error)

    threads = [threading.Thread(target=read) for _ in range(8)]
    for thread in threads:
        thread.start()
    for revision in range(2, last + 1):
        assert writer.publish(knobs(rev=revision)) == revision
    done.set()
    for thread in threads:
        thread.join(30)
        assert not thread.is_alive()
    assert not failures, failures
    writer.close()


# T4: opening, looking up and dropping a reader leaves no descriptor or thread behind; a forked child
# keeps a working handle and sees the next publish.
def test_lifetime():
    store = fresh("lifetime")
    writer = Writer(store)
    writer.publish(knobs(rev=1))
    threads = threading.active_count()
    before = descriptors()
    for _ in range(20):
        reader = detent.Reader(store, UID)
        assert reader.get("t:rev", -1) == 1
        assert reader.revision("t") == 1
        del reader
    assert descriptors() == before and threading.active_count() == threads

    reader = detent.Reader(store, UID)
    assert reader.get("t:rev", -1) == 1
    child = os.fork()
    if child == 0:
        status = 1
        try:
            deadline = time.monotonic() + 10
            while time.monotonic() < deadline:
                if reader.get("t:rev", -1) == 2:
                    status = 0
                    break
                time.sleep(0.01)
        finally:
            os._exit(status)
    writer.publish(knobs(rev=2))
    _, wait = os.waitpid(child, 0)
    assert os.waitstatus_to_exitcode(wait) == 0, "the forked child never saw the next publish"
    writer.close()


# Python only: argument types, keywords, path types and no subclassing.
def test_arguments():
    store = fresh("arguments")
    writer = Writer(store)
    writer.publish(knobs(rev=7))
    for opened in (detent.Reader(store, UID), detent.Reader(os.fsencode(store), UID),
                   detent.Reader(str(store), UID, ["t"]), detent.Reader(store, UID, ("t",))):
        assert opened.get("t:rev", 0) == 7

    reader = detent.Reader(store, UID)
    for bad in (lambda: reader.get_bool("t:flag", 1), lambda: reader.get_bool("t:flag", "yes"),
                lambda: reader.get("t:rev", True), lambda: reader.get("t:rev", 1.5),
                lambda: reader.get(b"t:rev", 0), lambda: reader.get_bool("t:flag", False, hash=1),
                lambda: reader.lookup(None, 0), lambda: reader.lookup("t:rev", True), lambda: reader.revision(3),
                lambda: reader.get_bool("t:flag"), lambda: reader.lookup("t:rev"), lambda: reader.get("t:rev", 0, 1),
                lambda: reader.get("t:rev", 0, None, 1), lambda: reader.get("t:rev", 0, hash_value="h"),
                lambda: detent.Reader(store, "0"), lambda: detent.Reader(store, UID, "t"),
                lambda: detent.Reader(store, UID, [3]), lambda: detent.Reader(store, UID, (), "1"),
                lambda: detent.Reader(store, UID, mapping_bytes=True), lambda: detent.Reader(),
                lambda: reader.get_short_string("t:rev", 7), lambda: reader.get_short_string("t:rev", b"a"),
                lambda: reader.get_short_string("t:rev")):
        try:
            bad()
            raise AssertionError("expected TypeError")
        except TypeError:
            pass
    for bad in (lambda: reader.get("t:rev", 2 ** 63), lambda: reader.get("t:rev", -2 ** 63 - 1),
                lambda: detent.Reader(store, 2 ** 32), lambda: detent.Reader(store, -1),
                lambda: detent.Reader(store, UID, mapping_bytes=-1)):
        try:
            bad()
            raise AssertionError("expected OverflowError")
        except OverflowError:
            pass
    assert reader.get("t:rev", -2 ** 63) == 7 and reader.get("t:missing", 2 ** 63 - 1) == 2 ** 63 - 1
    # A short-string fallback that is not one is the caller's error, as an int fallback outside int64.
    for bad in ("A", "aaaaaaaaaaaaa", "a\0"):
        try:
            reader.get_short_string("t:rev", bad)
            raise AssertionError(f"get_short_string accepted the fallback {bad!r}")
        except ValueError:
            pass
    assert reader.get_short_string("t:rev", "none") == "g" and reader.get_short_string("t:missing", "x") == "x"
    # A mapping cap below one pack and its bitmap refuses the open; one at the minimum opens.
    try:
        detent.Reader(store, UID, mapping_bytes=1)
        raise AssertionError("a one-byte mapping cap opened")
    except detent.ReaderError as error:
        assert error.status == detent.Status.INVALID_ARGUMENT, error
    assert detent.Reader(store, UID, (), 1055136).get("t:rev", 0) == 7

    try:
        class Subclass(detent.Reader):
            pass
        raise AssertionError("Reader accepted a subclass")
    except TypeError:
        pass
    assert not hasattr(reader, "close")
    # An unknown C status keeps its integer rather than failing.
    unknown = detent.Status(99)
    assert int(unknown) == 99 and unknown.name == "UNKNOWN_99"
    writer.close()


def run():
    shutil.rmtree(ROOT, ignore_errors=True)
    try:
        for name, test in sorted((n, f) for n, f in globals().items() if n.startswith("test_") and callable(f)):
            test()
            print(f"{name} OK")
    finally:
        shutil.rmtree(ROOT, ignore_errors=True)
    print("all detent python binding tests passed")


if __name__ == "__main__":
    run()
