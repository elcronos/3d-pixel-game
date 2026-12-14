// Normal browser frame loop at phone density. The observer only reads snapshots.
// Node tests/live-touch.cjs [http://host:8765] uses a fresh profile per engine.
'use strict'
const assert=require('node:assert/strict')
const {chromium,webkit}=require('playwright')
const landscape={width:852,height:393}
const portrait={width:393,height:852}
const server=process.argv[2]||'http://127.0.0.1:8765'
const observedURL=new URL('/?observe=1',server).href
const distance=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)

async function run(engine){
    const chrome=engine===chromium
    const browser=await engine.launch(chrome?{args:['--enable-unsafe-swiftshader']}:{})
    const page=await browser.newPage({viewport:landscape,deviceScaleFactor:3,isMobile:true,hasTouch:true})
    const cdp=chrome?await page.context().newCDPSession(page):null
    const errors=[]
    const baseline=process.env.BASELINE==='1'
    page.on('pageerror',err=>errors.push(err.message))
    const label=engine.name()+' '+browser.version()
    function log(...args){ console.log(label,...args) }
    const state=()=>page.evaluate(()=>window.__GAME__?.state||null)
    const raf=(count=1)=>page.evaluate(count=>new Promise(resolve=>{
        function f(){if(--count<=0)resolve();else requestAnimationFrame(f)}
        requestAnimationFrame(f)
    }),count)
    const elapsed=async ticks=>{
        const s=await state()
        if(!s){await raf(ticks);return null}
        await page.waitForFunction(n=>window.__GAME__.state.frame>=n,s.frame+ticks,{timeout:8000})
        return state()
    }
    const active=new Map()
    async function contact(kind,id,x=0,y=0) {
        let points
        if(kind==='touchEnd'&&id!=null){
            points=[active.get(id)]
            active.delete(id)
        }else if(kind==='touchEnd'||kind==='touchCancel'){
            active.clear();points=[]
        }else{
            active.set(id,{id,x,y,force:.8,radiusX:4,radiusY:4})
            points=[...active.values()]
        }
        if(cdp)await cdp.send('Input.dispatchTouchEvent',{type:kind,touchPoints:points})
        else await page.evaluate(args=>window.trace.contact(...args),[kind,id,x,y])
    }
    const up=()=>contact('touchEnd')
    const cancel=()=>contact('touchCancel')
    const drag=async (id,[x,y],dx,dy)=>{
        await contact('touchStart',id,x,y)
        await contact('touchMove',id,x+dx,y+dy)
    }
    const still=async s=>{
        const t=await elapsed(9)
        assert.ok(distance(s,t)<.001,'Motion persisted after finger lifted')
        assert.ok(Math.hypot(t.moveX,t.moveZ)<.001,'Stick still engaged')
    }
    async function boot(){
        await page.goto(observedURL)
        await page.waitForFunction(()=>!document.querySelector('#loading')&&document.querySelector('canvas').width===2556)
        await raf(3)
        await page.evaluate(baseline=>{
            const legacy=!baseline && ('ontouchstart' in window)
            window.trace={events:[],active:{},legacy}
            // WebKit's Playwright driver supports taps but no synthetic drag
            // API. Exercise DOM listeners without injecting game actions.
            window.trace.contact=(kind,id,x,y)=>{
                const el=document.querySelector('canvas')
                const points=window.trace.active
                const up=kind==='touchEnd'||kind==='touchCancel'
                if(!up)points[id]={identifier:+id,target:el,clientX:x,clientY:y,pageX:x,pageY:y}
                const ids=up&&id==null?Object.keys(points):[id]
                const changedTouches=ids.map(i=>points[i])
                if(up)ids.forEach(i=>delete points[i])
                const touches=Object.values(points)
                if(legacy){
                    const e=new Event(kind.toLowerCase(),{bubbles:true,cancelable:true})
                    Object.defineProperties(e,{changedTouches:{value:changedTouches},touches:{value:touches},targetTouches:{value:touches}})
                    el.dispatchEvent(e)
                }else{
                    const type={touchStart:'pointerdown',touchMove:'pointermove',touchEnd:'pointerup',touchCancel:'pointercancel'}[kind]
                    for(const p of changedTouches){
                        el.dispatchEvent(new PointerEvent(type,{pointerId:p.identifier,pointerType:'touch',isPrimary:p.identifier===11,
                            clientX:p.clientX,clientY:p.clientY,button:type==='pointermove'?-1:0,buttons:up?0:1,
                            cancelable:true,bubbles:true}))
                    }
                }
            }
            for(const key of ['_wwPointer','_wwInterrupt']){
                const invoke=Module[key]
                if(!invoke)continue
                Module[key]=(...args)=>{
                    window.trace.events.push([key,...args])
                    return invoke(...args)
                }
            }
        },baseline)
        log('synthetic event family',await page.evaluate(()=>window.trace.legacy?'TouchEvent':'PointerEvent'))
        const title=await state()
        const [x,y]=title?.buttons.row0||[608,176]
        await page.touchscreen.tap(x,y)
        await page.waitForFunction(()=>!!localStorage.getItem('wick.weir.v1'))
        const s=await elapsed(3)
        if(s)assert.equal(s.screen,1)
        return s
    }
    try{
        log(chrome?'Chrome DevTools touch contacts':'Playwright taps and synthetic drags',observedURL)
        const start=await boot()
        const {stick,lantern,dash}=start?.buttons||{stick:[84,313,53],lantern:[784,325],dash:[705,344]}
        await drag(11,stick,stick[2]*.92,0)
        const first=await elapsed(10)
        const held=await elapsed(start?63:84)
        await up()
        const released=await elapsed(3)
        log('drag',await page.evaluate(()=>window.trace.events.slice(2,7)))
        if(start){
            log('x start / drag / held / released',[start.x,first.x,held.x,released.x].map(x=>x.toFixed(3)))
            assert.ok(first.x>start.x+.1 && held.x>first.x+2.4,'Stick does not sustain motion')
            await still(released)
        }
        await page.touchscreen.tap(lantern[0],lantern[1])
        await elapsed(32)
        const save=await page.evaluate(()=>localStorage.getItem('wick.weir.v1'))
        log('Saved after walking into throw range and latching first gate',save)
        assert.ok(Number(save.split(' ')[6])&1,'First gate was outside throw range')
        if(!start){
            log('No observer available. Pre-observer launch, drag and gate test passed.')
            return
        }
        await page.touchscreen.tap(lantern[0],lantern[1])
        await elapsed(19)
        await drag(11,stick,-stick[2],0)
        await drag(12,lantern,-38,-18)
        const aim=await elapsed(3)
        const moving=await elapsed(9)
        assert.ok(aim.aiming&&moving.aiming&&distance(aim,moving)>.2,'No movement during aiming')
        await contact('touchEnd',12)
        const afterLift=await elapsed(6)
        assert.ok(distance(moving,afterLift)>.10 && afterLift.moveX<-.6,'Stick lost after lifting aim finger')
        assert.ok(!afterLift.aiming&&afterLift.lamp!==0,'Partial release did not throw')
        await up()
        const landing=await elapsed(28)
        assert.ok([2,3].includes(landing.lamp),'Missed simultaneous release')
        await page.touchscreen.tap(lantern[0],lantern[1])
        await elapsed(18)
        await drag(11,stick,-stick[2],0)
        const beforeDash=await elapsed(2)
        await contact('touchStart',12,dash[0],dash[1])
        await contact('touchEnd',12)
        const afterDash=await elapsed(13)
        assert.ok(afterDash.moveX<-.6,'Dash touch stole the stick')
        await up()
        assert.ok(distance(beforeDash,afterDash)>1.4,'Dash failed with stick held')
        await drag(11,stick,stick[2],0)
        await drag(12,lantern,-42,8)
        await elapsed(3)
        await cancel()
        const stopped=await elapsed(4)
        assert.ok(!stopped.aiming&&stopped.lamp===0,'Interrupted aim fired')
        await still(stopped)
        await drag(11,stick,stick[2],0)
        await drag(12,lantern,-40,12)
        await elapsed(2)
        await page.setViewportSize(portrait)
        await page.waitForFunction(()=>window.__GAME__.state.portrait)
        await up()
        const paused=await state()
        await raf(7)
        assert.ok(distance(paused,await state())<.001,'Moving while portrait')
        await page.setViewportSize(landscape)
        await page.waitForFunction(()=>!window.__GAME__.state.portrait)
        const resumed=await elapsed(3)
        assert.ok(!resumed.aiming&&resumed.lamp===0,'Rotation fired lantern')
        await still(resumed)
        if(resumed.screen===2)await page.touchscreen.tap(...resumed.buttons.row0.slice(0,2))
        await elapsed(3)
        const beforeFlick=await state()
        // Deliberately queue a short swipe between two animation frames.
        await page.evaluate(([x,y,r])=>{
            window.trace.contact('touchStart',24,x,y)
            window.trace.contact('touchMove',24,x+r,y)
            window.trace.contact('touchEnd',24)
        },stick)
        const flick=await elapsed(10)
        log('same-frame synthetic flick displacement',distance(beforeFlick,flick).toFixed(3))
        await still(flick)
        const [sx,sy,sr]=stick
        await drag(11,[sx+sr*2.35,sy-sr],-sr,0)
        const away=await elapsed(10)
        log('off-center left drag',away.moveX.toFixed(3),away.moveZ.toFixed(3))
        await up()
        await still(await elapsed(3))
        if(!baseline){
            assert.ok(flick.x>beforeFlick.x+.01,'Flick was dropped')
            assert.ok(away.moveX<-.60 && away.x<flick.x,'Off-center drag went the wrong way')
        }
        assert.deepEqual(errors,[])
        log('PASS drag, hold, partial lift, simultaneous aim/throw and dash, cancellation, rotation')
    }catch(e){
        log('Last observation',await state().catch(()=>null))
        log('Last events',await page.evaluate(()=>window.trace?.events.slice(-12)).catch(()=>null))
        throw e
    }finally{await browser.close()}
}
;(async()=>{
    for(const engine of [chromium,webkit]){
        try{await run(engine)}catch(e){console.error(e);process.exitCode=1}
    }
})()
