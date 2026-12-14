// Desktop WebKit smoke test at phone aspect with touch enabled. No clock overrides.
const { webkit } = require("playwright")
const assert = require('node:assert/strict')
const fs = require('node:fs')
const out='build/qa'
fs.mkdirSync(out,{recursive:true})
;(async()=>{
  const browser=await webkit.launch()
  try{
    const context=await browser.newContext({viewport:{width:852,height:393},isMobile:true,hasTouch:true,deviceScaleFactor:3})
    const p=await context.newPage()
    const errors=[]
    console.log("WebKit",browser.version())
    p.on('pageerror',e=>{errors.push(e.message);console.error(e)})
    p.on('console',m=>{if(/error|warning|WebGL|Audio device/i.test(m.text()))console.log(m.text())})
    await p.goto('http://127.0.0.1:8765/')
    const boot=async()=>{
      await p.waitForFunction(()=>!document.querySelector('#loading'),null,{timeout:18000})
      await p.waitForFunction(()=>document.querySelector('#canvas').width===2556)
      await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r))))
    }
    await boot()
    await p.screenshot({path:out+'/webkit-title.png'})
    await p.touchscreen.tap(610,178)
    await p.waitForFunction(()=>localStorage.getItem('wick.weir.v1'),null,{timeout:6000})
    await p.waitForFunction(()=>window.miniaudio?.devices.some(d=>d?.webaudio?.state==='running'),null,{timeout:6000})
    await p.keyboard.down('d')
    await p.evaluate(()=>new Promise(resolve=>{
      let count=0
      const next=()=>++count===12?resolve():requestAnimationFrame(next)
      requestAnimationFrame(next)
    }))
    await p.keyboard.up('d')
    await p.touchscreen.tap(786,326)
    await p.screenshot({path:out+'/webkit-play.png'})
    await p.reload()
    await boot()
    await p.touchscreen.tap(610,226)
    await p.screenshot({path:out+'/webkit-resume.png'})
    await p.setViewportSize({width:393,height:852})
    await p.waitForFunction(()=>document.querySelector('#canvas').width===1179)
    await p.screenshot({path:out+'/webkit-rotate.png'})
    await p.setViewportSize({width:852,height:393})
    await boot()
    assert.equal(errors.length,0)
    console.log('PASS WebKit boot, touch play, Web Audio context, save and portrait switch')
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
