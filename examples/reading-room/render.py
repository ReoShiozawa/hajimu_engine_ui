"""はじむが返した表示順・原文で、持ち運べる静的HTMLを1つ作る。"""
import html
import json
import os
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
NAMES = ["全体", "寸法", "部品", "測定"]


def render():
    run = subprocess.run([os.environ.get("HAJIMU_BIN", "hajimu"), str(HERE/"reading_room.jp")],
                         capture_output=True, text=True, timeout=20, check=True)
    data = json.loads(run.stdout)
    links, pages = [], []
    for section, group in enumerate(data):
        links.append(f'<a href="#s{section}p0">{NAMES[section]}</a>')
        for page, (ok, total, count, _summary, rows) in enumerate(group):
            if ok != 1 or count != len(group):
                raise ValueError("表示データを作成できませんでした")
            body = []
            for row_id, source, _, cells in rows:
                fields = []
                for cell in cells:
                    if cell is None:
                        fields.append('<td data-missing="true"><span title="値の登録なし">未記入</span></td>')
                    else:
                        fields.append("<td>"+html.escape(cell)+"</td>")
                body.append(f'<tr data-id="{html.escape(row_id, quote=True)}" data-source="{source}">'
                            + "".join(fields) + "</tr>")
            paging = " ".join(f'<a href="#s{section}p{i}" aria-label="{i+1}ページ">{i+1}</a>'
                              if i != page else f'<strong aria-current="page">{i+1}</strong>'
                              for i in range(count))
            pages.append(f'<section id="s{section}p{page}" tabindex="-1"><h2>{NAMES[section]} · {total}件</h2>'
                         '<table><thead><tr><th>対象</th><th>項目</th><th>原文</th></tr></thead><tbody>'
                         + "".join(body) + f'</tbody></table><nav aria-label="ページ">{paging}</nav></section>')
    return """<!doctype html><html lang="ja"><meta charset="utf-8"><meta name="viewport"
content="width=device-width,initial-scale=1"><title>図書室の備品台帳</title><style>
body{max-width:45rem;margin:3rem auto;padding:0 1rem;font:1rem/1.6 system-ui}
h1,h2{line-height:1.25}nav{display:flex;gap:.8rem;flex-wrap:wrap;margin:1rem 0}
section{display:none}section:target,body:not(:has(section:target)) section:first-of-type{display:block}
table{border-collapse:collapse;width:100%}th,td{text-align:left;border-bottom:1px solid #aaa;padding:.5rem}
td[data-missing]{color:#485363}a{color:#174f95}:focus-visible{outline:3px solid #394}
</style><h1>図書室の備品台帳</h1><nav aria-label="分類">"""+"".join(links)+"</nav>"+"".join(pages)+"</html>"

if __name__ == "__main__":
    if len(sys.argv)!=2:
        raise SystemExit("Usage: python3 render.py OUTPUT.html")
    # 既存ファイルには書き込まない。
    markup = render()
    with Path(sys.argv[1]).open("x", encoding="utf-8") as output:
        output.write(markup)
