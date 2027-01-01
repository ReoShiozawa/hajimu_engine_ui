// 生成済み1ファイルを、一時プロファイルのChromeで実際に開く。
// 開発者の普段のセッションに触れず、マウス操作で分類/ページを変更する。
import assert from "node:assert/strict";
import {mkdtemp} from "node:fs/promises";
import {tmpdir} from "node:os";
import {join,resolve} from "node:path";
import {pathToFileURL} from "node:url";
import {spawn} from "node:child_process";
const [, , html, executable] = process.argv;
if (!html || !executable) throw Error("Usage: node tests/display_reading_room.mjs <html> <Chrome>");
const profile = await mkdtemp(join(tmpdir(), "reading-room-chrome-"));
const chrome = spawn(executable, ["--headless", "--disable-background-networking", "--disable-sync",
  "--disable-extensions", "--no-first-run", "--no-default-browser-check", "--disable-component-update",
  "--host-resolver-rules=MAP * ~NOTFOUND", "--remote-debugging-pipe", "--user-data-dir="+profile,
  "about:blank"], {stdio:["ignore","ignore","ignore","pipe","pipe"]});
const pending = new Map(), errors = [];
let next = 0, buffer = "";
function command(method, params = {}, sessionId) {
  return new Promise((success,failure) => {
    const id = ++next;
    const timeout = setTimeout(()=>{pending.delete(id); failure(Error(method+" timeout"));},10000);
    pending.set(id, msg=>{clearTimeout(timeout);msg.error ? failure(Error(msg.error.message)) : success(msg.result)});
    chrome.stdio[3].write(JSON.stringify({id,method,params,sessionId})+"\0");
  });
}
chrome.stdio[4].setEncoding("utf8");
chrome.stdio[4].on("data",chunk=>{
  buffer += chunk;
  let end;
  while ((end = buffer.indexOf("\0")) !== -1) {
    const message = JSON.parse(buffer.slice(0,end)); buffer=buffer.slice(end+1);
    if (message.method==="Runtime.exceptionThrown") errors.push(message.params.exceptionDetails.text);
    const resolve = pending.get(message.id);
    if (resolve) { pending.delete(message.id); resolve(message); }
  }
});

try {
  const version=await command("Browser.getVersion");
  const {targetId}=await command("Target.createTarget",{url:"about:blank"});
  const {sessionId}=await command("Target.attachToTarget",{targetId,flatten:true});
  const rpc=(method,params={})=>command(method,params,sessionId);
  const evaluate=async expression=>(await rpc("Runtime.evaluate",{expression,returnByValue:true})).result.value;
  await rpc("Runtime.enable"); await rpc("Page.enable");
  await rpc("Emulation.setDeviceMetricsOverride",{width:390,height:844,deviceScaleFactor:1,mobile:false});
  await rpc("Page.navigate",{url:pathToFileURL(resolve(html)).href});
  for(let i=0;i<100&&!(await evaluate("document.querySelector('tbody tr')!==null"));i++)
    await new Promise(t=>setTimeout(t,35));
  // CSSによる表示/非表示まで調べる。非表示の別ページが混入しないこと。
  async function visible() {
    return await evaluate(`[...document.querySelectorAll("section")].filter(el=>el.getBoundingClientRect().height>0)
        .map(el=>[el.id,[...el.querySelectorAll("tbody tr")].map(r=>[r.dataset.id,+r.dataset.source,
            [...r.cells].map(c=>c.dataset.missing==="true"?null:c.textContent)])])`);
  }
  async function click(selector) {
    const point=await evaluate(`(()=>{const el=document.querySelector(${JSON.stringify(selector)});
      el.scrollIntoView({block:"center"}); const r=el.getBoundingClientRect();return{x:r.x+r.width/2,y:r.y+r.height/2}})()`);
    await rpc("Input.dispatchMouseEvent",{type:"mousePressed",...point,button:"left",clickCount:1});
    await rpc("Input.dispatchMouseEvent",{type:"mouseReleased",...point,button:"left",clickCount:1});
  }
  const width=["dim.width",0,["棚板","幅","600.00 mm"]], depth=["dim.depth",3,["棚板","奥行","200.0 mm"]];
  const note=["dim.note",6,["棚板","備考",""]], board=["bom.board",1,["棚板","枚数","2"]];
  const screw=["bom.screw",4,["ねじ","個数","8"]], first=["measure.1",2,["棚板","実測","600.030 mm"]];
  const second=["measure.2",5,["棚板","実測",null]];
  assert.deepEqual(await visible(),[["s0p0",[width,depth]]]);
  const visits=[["s0p0","s0p1",[note,board]],["s0p1","s0p2",[screw,first]],
                ["s0p2","s0p3",[second]],["","s1p0",[width,depth]],
                ["s1p0","s1p1",[note]],["","s2p0",[board,screw]],["","s3p0",[first,second]]];
  for (const [previous,page,rows] of visits) {
    const ancestor = previous ? "#"+previous : 'nav[aria-label="分類"]';
    await click(ancestor+` a[href="#${page}"]`);
    assert.deepEqual(await visible(),[[page,rows]]);
  }
  assert.equal(await evaluate("document.documentElement.scrollWidth<=innerWidth"),true);
  assert.deepEqual(errors,[]);
  console.log(JSON.stringify({browser:version.product,viewport:"390x844",views:8,nativeRowsMatched:true,
         clicks:7,horizontalOverflow:false,pageErrors:errors.length}));
} finally {
  await command("Browser.close").catch(()=>{chrome.kill();});
}
