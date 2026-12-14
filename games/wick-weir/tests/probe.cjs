const {chromium}=require("playwright");
const http=require('http'), fs=require('fs');
(async()=>{
 const server=http.createServer((req,res)=>{
   if(req.url==='/')return res.writeHead(200,{"Content-Type":"text/html"}).end('<!doctype html><body style="margin:0"><canvas id="canvas"></canvas><script>var Module={canvas:document.getElementById("canvas")}</script><script src="/wick.js"></script>')
   if(!['/wick.wasm','/wick.js'].includes(req.url)){res.writeHead(404);return res.end()}
   res.setHeader('Content-Type',req.url.endsWith('js')?'text/javascript':'application/wasm')
   res.end(fs.readFileSync('build/probeweb'+req.url));
 }).listen(0,'127.0.0.1');
 const browser=await chromium.launch({args:['--enable-unsafe-swiftshader']});
 const page=await browser.newPage({viewport:{width:640,height:360}});
 page.on('console',m=>console.log(m.text()));page.on('pageerror',console.error);
 await page.goto('http://127.0.0.1:'+server.address().port);
 await page.waitForFunction(()=>window.Module?.canvas?.width===640,{},{timeout:10000});
 await page.screenshot({path:'build/probeweb/probe.png'});
 await browser.close();server.close();
})().catch(e=>{console.error(e);process.exit(1)})
