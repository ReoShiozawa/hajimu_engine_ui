"""公開サンプルの表示契約を、はじむと独立のPython実装で照合する。"""
import copy
import json
import os
from pathlib import Path
import random
import statistics
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
BIN = os.environ.get("HAJIMU_BIN", "hajimu")
BAD_BATCH = [0, 0, 0, [], []]
BAD_DIFF = [0, [], [], [], []]


def reference(rows, allowed, page, size):
    """素直な比較用実装。グループ全体を連結してからページを取り出す。"""
    groups = {}
    for source, (key, section, visible, cells) in enumerate(rows):
        if visible and (allowed is None or section in allowed):
            groups.setdefault(section, []).append([key, source, section, cells])
    summary, flat = [], []
    for section, group in groups.items():
        summary.append([section, len(flat), len(group)])
        flat.extend(group)
    return [1, len(flat), (len(flat) + size - 1) // size,
            summary, flat[page * size:(page + 1) * size]]


def reference_diff(before, after):
    old = {r[0]: (i, r) for i, r in enumerate(before)}
    new = {r[0]: (i, r) for i, r in enumerate(after)}
    return [1, [k for k in new if k not in old], [k for k in old if k not in new],
            [k for k, (_, r) in new.items() if k in old and r[1:] != old[k][1][1:]],
            [[k, old[k][0], i] for k, (i, _) in new.items() if k in old and i != old[k][0]]]


def native(cases, body):
    with tempfile.TemporaryDirectory(prefix="display-batch-test-") as tmp:
        work = Path(tmp)
        fixture, entry = work / "rows.json", work / "run.jp"
        fixture.write_text(json.dumps(cases, ensure_ascii=False), encoding="utf-8")
        entry.write_text(f'import "{ROOT}/display_batch_v1.jp" as View\n'
                         f'var inputs = JSON解析(読み込む("{fixture}"))\n' + body,
                         encoding="utf-8")
        p = subprocess.run([BIN, str(entry)], capture_output=True, text=True, timeout=180)
        if p.returncode:
            raise RuntimeError(p.stderr[-3000:])
        return [json.loads(value) for value in p.stdout.splitlines() if value.strip()]


BATCH = '''for c in inputs:
    var result = View["displayBatch"](c[0],c[1],c[2],c[3])
    表示(JSON化(result))
end
'''
DIFF = '''for c in inputs:
    表示(JSON化(View["displayRowDiff"](c[0],c[1])))
end
'''


def verify(cases, expected, body):
    # 複数プロセスに分けるのは検証用ハーネスだけ。公開entryは1回で処理する。
    for start in range(0, len(cases), 20):
        actual = native(cases[start:start+20], body)
        targets = expected[start:start+20]
        assert len(actual) == len(targets)
        for index, (a, b) in enumerate(zip(actual, targets)):
            assert a == b, (start+index, a, b)


def main():
    rng = random.Random(20270102)
    empty = []
    rows = [["item-2", 9, True, ["机", "", None]],
            ["item-12", None, True, ["机", "13.000 mm"]],
            ["item-51", 9, False, ["机", "12.30 mm"]],
            ["item-6", 9, True, []], ["item-7", None, True, ["🌱", "有\n無"]],
            ["item-25", 0, True, ["机", "1\t2", "<3"]]]
    goods = [[rows, allowed, page, size]
             for allowed in [None, [], [None], [9, 9, None], [0], [65535], [None, 0]]
             for page in [0, 1, 5, 2147483647] for size in [1, 2, 128]]
    goods += [[empty, None, 0, 1], [[["__proto__", 65535, True, [None]*16],
               ["constructor", None, False, []], ["r"*96, 0, True, [""]]], [0, 65535], 0, 64]]
    deltas = [[rows, rows], [empty, rows], [rows, empty]]
    for n in [1, 2, 7, 16, 32]:
        for round_index in range(5):
            sample = [[f"sku.{i+1}", rng.choice([None, 0, 2, 7]), rng.choice([True, True, False]),
                       [rng.choice(["図鑑", "", None, "00.100", "同名"])]]
                      for i in range(n)]
            newer = copy.deepcopy(sample)
            rng.shuffle(newer)
            newer[0][2] = not newer[0][2]
            newer[-1][3].append("")
            newer.append([f"new-{round_index}", None, True, [None]])
            deltas.append([sample, newer])
            goods.append([sample, rng.choice([None, [None, 7], []]), rng.randrange(3), rng.randint(1, 9)])
    max_rows = [[f"item-{i}", i % 17, True, [str(i), "同名"]] for i in range(1024)]
    goods.extend([[max_rows, None, 7, 128], [max_rows, [0, 20], 0, 8],
                  [[["text-"+str(i), None, True, ["a"*2048]] for i in range(32)], None, 0, 1]])
    verify(goods, [reference(*args) for args in goods], BATCH)
    verify(deltas, [reference_diff(*args) for args in deltas], DIFF)

    bad_rows = [None, {}, [None], [["x", None, True]], [rows[0], rows[0]],
                [[1, 0, True, []]], [["", 0, True, []]], [["A/B", 0, True, []]],
                [["日本語", None, True, []]], [["x"*97, 0, True, []]],
                [["x", True, True, []]], [["x", 1.5, True, []]],
                [["x", 65536, True, []]], [["x", -1, True, []]],
                [["x", None, 1, []]], [["x", None, True, ""]],
                [["x", None, True, [None]*17]], [["x", None, True, [3.1]]],
                [["x", None, False, [False]]], [["x", None, True, [[]]]],
                [["x", None, True, ["a"*2049]]], max_rows + [["overflow", None, True, []]],
                [["item-"+str(i), None, True, ["a"*2048]] for i in range(33)]]
    bads = [[r, None, 0, 1] for r in bad_rows]
    bads += [[rows, s, 0, 1] for s in ["", False, [True], [65536], [0]*129]]
    bads += [[rows, None, p, z] for p, z in [(-1, 1), (0, 0), (False, 1), (0, 129),
                                               (0, 1.5), (0.5, 2), (2147483648, 2)]]
    verify(bads, [BAD_BATCH]*len(bads), BATCH)
    invalid_diffs = [[r, []] for r in bad_rows] + [[[], r] for r in bad_rows]
    verify(invalid_diffs, [BAD_DIFF]*len(invalid_diffs), DIFF)
    owner = native([rows], '''var rows = inputs[0]
var original = rows
var receipt = View["displayBatch"](rows,null,0,2)
receipt[4][0][3][0] = "変更"
receipt[3][0][0] = 100
表示(JSON化([original,rows]))
''')
    assert owner == [[rows, rows]]
    finite = native([], '''for value in [to_number("nan"),to_number("inf"),to_number("-inf")]:
    表示(JSON化(View["displayBatch"]([],null,value,1)))
    表示(JSON化(View["displayBatch"]([],null,0,value)))
    表示(JSON化(View["displayBatch"]([[ "x",value,true,[] ]],null,0,1)))
end
''')
    assert finite == [BAD_BATCH]*9
    print(f"batch={len(goods)} diff={len(deltas)} invalid={len(bads)+len(invalid_diffs)+9} ownership=1")

    # プロセス起動とJSON処理を含む参考値。描画時間や既存アプリより速いとは限らない。
    if os.environ.get("HAJIMU_BENCH") == "1":
        for n in [64, 256, 1024]:
            start_times = []
            case = [max_rows[:n], None, 0, 32]
            for _ in range(5):
                start = time.monotonic_ns()
                assert native([case], BATCH) == [reference(*case)]
                start_times.append((time.monotonic_ns()-start)/1_000_000)
            print(f"{n} rows, whole CLI process, median={statistics.median(start_times):.1f}ms")
if __name__ == "__main__":
    main()
