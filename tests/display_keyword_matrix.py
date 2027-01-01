"""同じ契約を、日英のキーワードと別名で書いたソースでネイティブ実行する。"""
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
# 元文字列・識別子・コメントは翻訳しない。型名を含む文字列は言語のデータ。
WORDS = [("function","関数"),("var","変数"),("return","返す"),("end","終わり"),
         ("if","もし"),("then","なら"),("else","それ以外"),("for","繰り返す"),
         ("in","の中"),("and","かつ"),("or","または"),("true","真"),("false","偽"),
         ("null","無"),("import","取り込む"),("as","として"),("is_instance","型判定"),
         ("range","範囲"),("length","長さ"),("floor","切り捨て"),("push","追加"),
         ("slice","スライス"),("min","最小"),("regex_match","正規一致"),
         ("to_string","文字列化"),("has","含む")]
TOKENS = re.compile(r'"(?:[^"\\]|\\.)*"|\#[^\n]*|[^\W\d]\w*', re.UNICODE)


def variant(text, mode):
    tables = [{spelling: pair[i] for pair in WORDS for spelling in pair} for i in [0,1]]
    counter = 0
    def replace(match):
        nonlocal counter
        key = match.group()
        if key not in tables[0]:
            return key
        index = counter % 2 if mode == "mix" else int(mode == "jp")
        counter += 1
        return tables[index][key]
    return TOKENS.sub(replace, text)


def main():
    binary = os.environ.get("HAJIMU_BIN", "hajimu")
    program = '''import "./display_rows_v1_public.jp" as Rank
import "./display_batch_v1.jp" as Sheet
var result = []
for scores in [[2,2,-1,4,0],[],[-1],[true],[3]]:
    push(result,Rank["displayRowOrder"](scores,2))
end
push(result,Rank["displayRowOrder"]([2,2,-1,4,0],4))
var rows = [["A",null,true,["0.020",null]],["B",2,true,["同名"]],["C",null,true,["同名"]]]
push(result,Sheet["displayBatch"](rows,null,0,2))
push(result,Sheet["displayRowDiff"](rows,[rows[2],rows[0]]))
表示(JSON化(result))
'''
    expected = [[0,[]],[1,[]],[1,[]],[0,[]],[0,[]],[1,[3,0,1,4]],
                [1,3,2,[[None,0,2],[2,2,1]],[["A",0,None,["0.020",None]],["C",2,None,["同名"]]]],
                [1,[],["B"],[],[["C",2,0],["A",0,1]]]]
    for mode in ["jp", "en", "mix"]:
        with tempfile.TemporaryDirectory(prefix="display-keywords-") as tmp:
            work = Path(tmp)
            for name in ["display_rows_v1.jp","display_rows_v1_public.jp","display_batch_v1.jp"]:
                (work/name).write_text(variant((ROOT/name).read_text(encoding="utf-8"), mode), encoding="utf-8")
            script = work/"run.jp"
            script.write_text(variant(program, mode), encoding="utf-8")
            run = subprocess.run([binary,str(script)], capture_output=True, text=True, timeout=20)
            if run.returncode:
                raise RuntimeError(f"{mode}: {run.stderr}")
            assert json.loads(run.stdout) == expected, (mode, run.stdout)
        print("keywords",mode,": PASS")
if __name__ == "__main__":
    main()
