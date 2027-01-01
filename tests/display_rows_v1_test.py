"""合成入力のみを用いた、はじむ実行系と独立の順位付けとの照合。"""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import os
import random
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BIN = os.getenv("HAJIMU_BIN", "hajimu")
SENTINEL = 999999

def sorted_rows(scores, maximum):
    # はじむ実装のヒストグラムを使わず、Pythonの安定な比較ソートで確認する。
    return sorted((i for i,score in enumerate(scores) if score >= 0),
                  key=lambda i: -scores[i])

def check_batch(cases, *, timeout=120):
    with TemporaryDirectory(prefix="display-rows-v1-test-") as tmp:
        directory = Path(tmp)
        fixture = directory / "cases.json"
        fixture.write_text(json.dumps(cases), encoding="utf-8")
        program = directory / "run.jp"
        program.write_text(f'''
import "{ROOT / "display_rows_v1.jp"}" as Core
import "{ROOT / "display_rows_v1_public.jp"}" as Public
var cases = JSON解析(読み込む("{fixture}"))
var receipts = []
for k in 範囲(length(cases)):
    var c=cases[k]
    var result=Core["displayRowsV1"](c[0],c[1],c[2],c[3],c[4])
    var public=Public["displayRowOrder"](c[2],c[1])
    # 元のscores・出力配列のcopy-on-write性も比較する。
    push(receipts,[result,public,c[2],c[3]])
end
表示(JSON化(receipts))
''',encoding="utf-8")
        run = subprocess.run([BIN,str(program)],stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE,text=True,timeout=timeout)
        if run.returncode:
            raise RuntimeError(run.stderr[:4000])
        return json.loads(run.stdout)

def make_case(scores,maximum):
    return [len(scores),maximum,scores,[SENTINEL]*len(scores),
            [123456]*max(1,maximum+1)]

def assert_valid_batch(cases):
    for c, result in zip(cases, check_batch(cases), strict=True):
        count,m,scores,out,buckets = c
        expected = sorted_rows(scores,m)
        assert result == [[1,len(expected),expected+[SENTINEL]*(count-len(expected))],
                          [1,expected],scores,out], (c[:2],result[0][:2])

def nonfinite_and_alias():
    with TemporaryDirectory(prefix="display-rows-v1-edge-") as tmp:
        program=Path(tmp)/"edge.jp"
        program.write_text(f'''
import "{ROOT/"display_rows_v1.jp"}" as Core
import "{ROOT/"display_rows_v1_public.jp"}" as Public
var nan = to_number("nan")
var pos = to_number("inf")
var neg = to_number("-inf")
var results = []
for n in [nan,pos,neg]:
    push(results,Core["displayRowsV1"](1,0,[n],[{SENTINEL}],[9]))
    push(results,Core["displayRowsV1"](1,n,[0],[{SENTINEL}],[9]))
    push(results,Core["displayRowsV1"](n,0,[0],[{SENTINEL}],[9]))
    push(results,Public["displayRowOrder"]([n],0))
    push(results,Public["displayRowOrder"]([0],n))
end
var scores = [3,1,3,-1,0]
var alias = scores
var public = Public["displayRowOrder"](scores,3)
public[1][0] = 999
push(results,[scores,alias,public])
表示(JSON化(results))
''',encoding="utf-8")
        run=subprocess.run([BIN,str(program)],stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE,text=True,timeout=30,check=True)
        values=json.loads(run.stdout)
        expected=([[0,0,[SENTINEL]]]*3+[[0,[]]]*2)*3+[[[3,1,3,-1,0],[3,1,3,-1,0],[1,[999,2,1,4]]]]
        assert values == expected, values

def main():
    rng=random.Random(20270101)
    good=[make_case(s,m) for s,m in [([],0),([0],0),([-1],0),([64],64),
          ([1,1,1],1),([-1,-1,-1],0),([2,1,2,-1,0,2],2),
          ([0,64,1,64,-1],64)]]
    for n in [1,2,3,4,7,8,9,16,31,53,64,65,128,255]:
        for _ in range(45):
            m=rng.randint(0,64)
            good.append(make_case([rng.randint(-1,m) for _ in range(n)],m))
    assert_valid_batch(good)
    print(f"native exact old-order comparisons: {len(good)}",flush=True)

    # 不正データの途中で失敗しても出力の番兵はそのまま。
    bad=[
        [-1,1,[],[],[0,0]], [4097,2,[],[],[0]*3],
        [1.5,1,[0],[SENTINEL],[0,0]], ["1",1,[0],[SENTINEL],[0,0]],
        [True,1,[0],[SENTINEL],[0,0]], [1,65,[0],[SENTINEL],[0]*66],
        [1,-1,[0],[SENTINEL],[0]], [1,0.5,[0],[SENTINEL],[0,0]],
        [1,"1",[0],[SENTINEL],[0,0]], [1,True,[0],[SENTINEL],[0,0]],
        [2,1,[0,2],[SENTINEL]*2,[0]*2], [2,1,[0,-2],[SENTINEL]*2,[0]*2],
        [2,1,[0,0.5],[SENTINEL]*2,[0]*2], [2,1,[0,"1"],[SENTINEL]*2,[0]*2],
        [2,1,[0,True],[SENTINEL]*2,[0]*2], [2,1,[0,None],[SENTINEL]*2,[0]*2],
        [2,1,[0],[SENTINEL]*2,[0]*2], [2,1,[0]*2,[SENTINEL],[0]*2],
        [2,1,[0]*2,[SENTINEL]*2,[0]], [1,1,"x",[SENTINEL],[0]*2],
        [1,1,[0],"x",[0]*2], [1,1,[0],[SENTINEL],"xx"],
        [1,1,{"0":0},[SENTINEL],[0]*2], make_case([0]*4097,1),
    ]
    for case,result in zip(bad,check_batch(bad),strict=True):
        assert result[0]==[0,0,case[3]],(case,result)
        assert result[2:]==case[2:4],(case,result)
        # public derives its own count and never receives caller work buffers.
        scores,maximum=case[2],case[1]
        valid=(isinstance(scores,list) and len(scores)<=4096 and type(maximum) is int and 0 <= maximum <= 64 and
               all(type(s) is int and -1 <= s <= maximum for s in scores))
        expected=[1,sorted_rows(scores,maximum)] if valid else [0,[]]
        assert result[1]==expected,(case,result[1],expected)
    print(f"native malformed input comparisons: {len(bad)}",flush=True)
    nonfinite_and_alias()
    print("native non-finite and owned-buffer comparisons: 16",flush=True)
    assert_valid_batch([make_case([((i*31)%66)-1 for i in range(4096)],64)])
    print("native 4,096-row ceiling comparison: PASS",flush=True)
if __name__=="__main__":
    main()
