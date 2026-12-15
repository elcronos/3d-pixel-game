// Headless Chromium integration runner. Only the clock and observer use the test
// interface. All commands travel through the shipped canvas event handlers.
'use strict'
const { chromium } = require('playwright')
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')
const url = 'http://127.0.0.1:8765/?test=1'
const evidence = path.resolve(__dirname, '../build/qa')
const desktop = { width: 1280, height: 720 }
const mobile = { width: 844, height: 390 }
const [Title, Play, Pause, Settings, Retry, Won, Controls] = [0,1,2,3,4,5,6]
const [Hand, Flying, Ground, Socket, Recalling] = [0,1,2,3,4]
const norm = Math.hypot
const dist = (s, t) => norm(s.x - t.x, s.z - t.z)
const near = (a, b, d, what) => assert.ok(Math.abs(a-b)<d, what+' '+a+' vs '+b)
function screenDelta(yaw, x, z) {
    const c=Math.cos(yaw), s=Math.sin(yaw)
    return [c*x-s*z, s*x+c*z]
}

async function session(browser, name, run, touch=false, denied=false) {
    console.log('Starting '+name)
    const ctx = await browser.newContext({
        viewport:touch ? mobile : desktop, hasTouch:touch, isMobile:touch,
        deviceScaleFactor:touch ? 2 : 1
    })
    const page = await ctx.newPage()
    if (denied) await page.addInitScript(() => {
        Object.defineProperty(window,'localStorage',{get() {
            throw new DOMException('Unavailable in this context','SecurityError')
        }})
    })
    const cdp = await ctx.newCDPSession(page)
    const issues=[], audio=new Map()
    const updateAudio = ({context:c}) => audio.set(c.contextId,c.contextState)
    cdp.on('WebAudio.contextCreated', updateAudio)
    cdp.on('WebAudio.contextChanged', updateAudio)
    cdp.on('WebAudio.contextWillBeDestroyed', e => audio.delete(e.contextId))
    await cdp.send('WebAudio.enable')
    page.on('pageerror',e=>{if(!issues.includes(e.message)){issues.push(e.message);console.error(e)}})
    page.on('console',m=>{
        if (m.type()==='error' || process.env.VERBOSE) console.log('browser',m.text())
    })
    page.on('request',r=>{
        if (/^https?:/.test(r.url()) && new URL(r.url()).origin !== new URL(url).origin)
            issues.push('External request '+r.url())
    })
    const a={ctx,page,cdp,audio,points:new Map(),state:null}
    const tick = a.tick = async (n=1) => {
        assert.ok(Number.isInteger(n) && n>=0 && n<=300)
        a.state=await page.evaluate(n=>{
            window.__GAME__.tick(n)
            return window.__GAME__.state
        },n)
        if (process.env.TRACE) {
            const s=a.state
            console.log('tick',n,s.screen,s.area,s.x.toFixed(2),s.z.toFixed(2),s.lamp,s.gates,s.health)
        }
        return a.state
    }
    const boot = a.boot = async (reload=false)=>{
        audio.clear()
        if (reload) await page.reload()
        else await page.goto(url)
        await page.waitForFunction(()=>typeof window.__GAME__?.tick==='function',null,{timeout:20000})
        await tick()
        assert.equal(a.state.screen,Title)
    }
    a.shot=async label=>page.screenshot({path:path.join(evidence,name+'-'+label+'.png')})
    a.button = key=>{
        const b=a.state.buttons[key]
        assert.ok(Array.isArray(b) && b.length>=2 && b.slice(0,2).every(Number.isFinite),'Missing button '+key)
        return b
    }
    a.touch = async (type,id,x,y)=>{
        if (type==='touchEnd'||type==='touchCancel') a.points.clear()
        else a.points.set(id,{id,x,y,radiusX:4,radiusY:4,force:.9})
        await cdp.send('Input.dispatchTouchEvent',{type,touchPoints:Array.from(a.points.values())})
        // Acknowledging a CDP move can precede Chromium's coalesced pointermove.
        // Yield through a presentation boundary before advancing manual time.
        if(type==='touchMove')await page.evaluate(()=>new Promise(r=>requestAnimationFrame(r)))
    }
    a.press = (key,id=1)=>{
        const [x,y]=a.button(key)
        return a.touch('touchStart',id,x,y)
    }
    a.drag = (key,dx,dz,id=1) => {
        const [x,y,r]=a.button(key)
        const [u,v]=screenDelta(a.state.yaw,dx,dz)
        const length=(key==='stick'?r*.93:52)/norm(u,v)
        return a.touch('touchMove',id,x+u*length,y+v*length)
    }
    a.lift = ()=>a.touch('touchEnd')
    a.tap = async (key,n=1) => {
        await a.press(key)
        await a.lift()
        return tick(n)
    }
    a.key = async (key,n=1) => {
        await page.keyboard.down(key)
        await tick()
        await page.keyboard.up(key)
        return tick(Math.max(1,n-1))
    }
    a.hold = async (key,n) => {
        await page.keyboard.down(key)
        await tick(n)
        await page.keyboard.up(key)
        return tick()
    }
    a.settle = async ()=>{
        if (a.state.transition>0) await tick(Math.ceil(60*a.state.transition)+2)
    }
    a.resize = async viewport=>{
        await page.setViewportSize(viewport)
        await page.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))))
        await tick()
        const backing=await page.evaluate(()=>{
            const c=document.querySelector('canvas')
            return [c.width,c.height,Math.round(c.clientWidth*devicePixelRatio),Math.round(c.clientHeight*devicePixelRatio)]
        })
        near(backing[0],backing[2],2,'canvas width')
        near(backing[1],backing[3],2,'canvas height')
    }
    a.audioCheck = async ()=>{
        await page.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))))
        if (!a.state.audio) await tick()
        assert.ok(a.state.audio,'C++ audio failed to start')
        assert.ok([...audio.values()].includes('running'),'No running Web Audio context '+JSON.stringify([...audio.values()]))
    }
    try {
        if(name!=='live') await boot()
        await run(a)
        assert.deepEqual(issues,[])
        console.log('PASS',name)
    } catch(e) {
        console.error('Failed state',JSON.stringify(a.state))
        await a.shot('failure').catch(()=>{})
        throw e
    } finally { await ctx.close() }
}

async function live(a) {
    const {page}=a
    const clean=new URL(url)
    clean.search=''
    await page.goto(clean.href)
    const ready=async()=>{
        await page.waitForFunction(()=>!document.getElementById('loading'))
        assert.ok(await page.evaluate(()=>typeof window.__GAME__==='undefined'),'Test clock on normal URL')
    }
    const key=async k=>{
        await page.keyboard.press(k)
        await page.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))))
    }
    await ready()
    await key('Enter')
    await page.waitForFunction(()=>localStorage.getItem('wick.weir.v1')?.startsWith('WW1 7 1 0 1 '))
    assert.ok([...a.audio.values()].includes('running'),'Normal mode audio was suspended')
    await page.waitForFunction(()=>window.miniaudio?.devices?.some(d=>d?.intermediaryBufferView?.some(v=>Math.abs(v)>.0001)),null,{timeout:6000})
    await a.shot('play')
    for(const k of ['Escape','ArrowDown','ArrowDown','Enter','ArrowRight'])await key(k)
    await page.waitForFunction(()=>localStorage.getItem('wick.weir.v1')?.startsWith('WW1 8 1 0 1 '))
    await page.reload()
    await ready()
    assert.ok(await page.evaluate(()=>localStorage.getItem('wick.weir.v1').startsWith('WW1 8 1 0 1 ')))
    await key('ArrowDown')
    await key('Enter')
    await a.shot('continue')
}

async function keyboard(a) {
    const {page,tick,key,hold}=a
    assert.equal(a.state.canContinue,false,'Fresh profile must have no save')
    assert.equal(a.state.bufferW,640)
    await a.shot('title')
    await key('Enter')
    assert.equal(a.state.screen,Play)
    await a.settle()
    await a.audioCheck()
    await a.shot('start')
    const start=a.state
    await hold('d',79)
    assert.ok(dist(a.state,start)>3.5,'Key hold did not move')
    await key('j',26)
    assert.equal(a.state.lamp,Socket)
    assert.equal(a.state.gates&1,1)
    await key('j',22)
    assert.equal(a.state.lamp,Hand)
    const saved=a.state
    await a.boot(true)
    assert.ok(a.state.canContinue,'Checkpoint missing after reload')
    await key('ArrowDown')
    await key('Enter')
    assert.equal(a.state.screen,Play)
    assert.equal(a.state.gates&1,1)
    near(dist(a.state,saved),0,.2,'checkpoint')
    await a.settle()
    const yaw=a.state.yaw
    await key('q',50)
    near(Math.cos(yaw-a.state.yaw),0,.02,'Q rotation')
    await key('r',50)
    near(Math.cos(yaw-a.state.yaw),1,.02,'R rotation')
    const pre=a.state
    await hold('ArrowDown',12)
    await key('Space',13)
    assert.ok(dist(a.state,pre)>1.8,'Dash failed to move')
    await page.mouse.move(320,360)
    await tick()
    await page.mouse.click(320,360)
    await tick(25)
    assert.ok([Ground,Socket].includes(a.state.lamp),'Click did not throw')
    await page.mouse.click(320,360)
    await tick(18)
    assert.equal(a.state.lamp,Hand)
    await key('Escape')
    assert.equal(a.state.screen,Pause)
    const freeze=a.state
    await hold('w',120)
    assert.equal(dist(freeze,a.state),0)
    await key('Escape')
    assert.equal(a.state.screen,Play)
    await a.resize({width:544,height:306})
    assert.equal(a.state.bufferW,320)
    assert.equal(a.state.bufferH,180)
    await a.shot('fallback')
    await a.resize(desktop)
    assert.equal(a.state.bufferW,640)
    assert.equal(a.state.bufferH,360)
}

// A tilted billboard can slice through the wall even when the feet are clear.
// Replay frames 35, 67 and 95 of clip(). At 2x the teal hat covers about
// 240 pixels in the open and fewer than 10 behind the foreground pine.
async function porch(a) {
    const hatPixels = () => a.page.evaluate(() => {
        // Read the centre of the 1280x720 frame before WebGL clears its buffer.
        window.__GAME__.tick(0)
        const gl=document.querySelector('canvas').getContext('webgl2')
        const pixels=new Uint8Array(200*100*4)
        gl.readPixels(540,310,200,100,gl.RGBA,gl.UNSIGNED_BYTE,pixels)
        let count=0
        for(let i=0;i<pixels.length;i+=4) {
            const red=pixels[i]
            if(pixels[i+1]>red+70 && pixels[i+2]>red+30) count++
        }
        return count
    })
    await a.key('Enter')
    await a.settle()
    await a.tick(60+9*2)
    await a.page.keyboard.down('a')
    await a.page.keyboard.down('w')
    await a.tick(54)
    await a.page.keyboard.up('w')
    near(a.state.z,-.207,.02,'Porch approach')
    assert.ok(await hatPixels()>120,'Cottage obscured the lamplighter in front of the wall')
    await a.tick(64)
    assert.ok(await hatPixels()<60,'Foreground pine should obscure the lamplighter')
    await a.tick(56)
    await a.page.keyboard.up('a')
    assert.ok(await hatPixels()>120,'Lamplighter did not emerge from behind the pine')
}

async function blocked(a) {
    await a.key('Enter')
    assert.equal(a.state.screen,Play)
    await a.settle()
    const start=a.state
    await a.hold('ArrowRight',25)
    assert.ok(dist(a.state,start)>.9)
    await a.boot(true)
    assert.equal(a.state.canContinue,false)
}

async function touchStart(a) {
    await a.tap('row0')
    assert.equal(a.state.screen,Play)
    assert.ok(a.state.touch)
    await a.settle()
    await a.audioCheck()
}

async function aim(a,x,z,id=1) {
    await a.press('lantern',id)
    await a.drag('lantern',x,z,id)
    await a.tick()
    assert.ok(a.state.aiming,'Aim pointer lost')
}

async function heldMove(a,x,z) {
    await a.press('stick')
    await a.drag('stick',x,z)
}

function stopped(s) {
    assert.ok(!s.aiming,'Cancelled gesture still aiming')
    near(norm(s.moveX,s.moveZ),0,.001,'Sticky movement input')
    assert.equal(s.lamp,Hand,'Unexpected throw on cancellation')
}

async function touch(a) {
    const {tick,tap}=a
    await a.shot('title')
    await touchStart(a)
    await a.resize(mobile)
    await a.shot('start')
    for (const key of ['stick','dash','interact','lantern','pause','left','right']) {
        const [x,y,r]=a.button(key)
        assert.ok(x>=r && x<=mobile.width-r && y>=r && y<=mobile.height-r,'Out of bounds '+key)
    }
    const insets={left:44,right:44,top:0,bottom:21}
    await a.cdp.send('Emulation.setSafeAreaInsetsOverride',{insets})
    await a.resize({width:812,height:360})
    assert.equal(await a.page.evaluate(()=>getComputedStyle(document.getElementById('safe')).paddingLeft),'44px')
    for (const key of ['stick','dash','interact','lantern','pause','left','right']) {
        const [x,y,r]=a.button(key)
        assert.ok(x-r>=44 && x+r<=812-44 && y-r>=0 && y+r<=360-21,'Safe area overlap '+key)
    }
    await a.shot('safe')
    await a.cdp.send('Emulation.setSafeAreaInsetsOverride',{insets:{left:0,right:0,top:0,bottom:0}})
    await a.resize(mobile)
    const base=a.state
    await heldMove(a,1,0)
    await aim(a,-1,-.2,2)
    await tick(15)
    assert.ok(dist(a.state,base)>.56 && a.state.aiming,'Simultaneous aim and movement')
    const pending=a.state
    await a.shot('aim')
    await a.lift()
    await tick(27)
    assert.equal(a.state.lamp,Ground)
    near(a.state.lightX,pending.previewX,.09,'Landing preview X')
    near(a.state.lightZ,pending.previewZ,.09,'Landing preview Z')
    await tap('lantern',18)
    assert.equal(a.state.lamp,Hand)
    await a.press('lantern')
    const [x,y]=a.button('lantern')
    await a.touch('touchMove',1,x+3,y+4)
    await a.lift()
    await tick(26)
    assert.ok(a.state.lightX>a.state.x+2,'Small thumb motion should preserve facing')
    await tap('lantern',18)
    const beforeDash=a.state
    await heldMove(a,1,0)
    await tick()
    await a.press('dash',2)
    await tick(12)
    await a.lift()
    await tick()
    assert.ok(dist(a.state,beforeDash)>1.55,'Dash while moving')
    await heldMove(a,1,0)
    await aim(a,1,-1,2)
    await a.touch('touchCancel')
    await tick(24)
    stopped(a.state)
    await aim(a,1,0)
    await a.resize({width:390,height:844})
    await a.lift()
    await tick()
    const portrait=a.state
    assert.ok(portrait.portrait)
    await a.shot('portrait')
    await tick(120)
    assert.equal(dist(portrait,a.state),0)
    await a.resize(mobile)
    assert.ok(!a.state.portrait)
    stopped(a.state)
    if (a.state.screen===Pause) await tap('row0')
    await aim(a,1,0)
    // Playwright forces all headless tabs to be focused. Moving focus to
    // a nested browsing context produces a trusted top-window blur event.
    await a.page.evaluate(()=>{
        const frame=document.createElement('iframe')
        frame.id='focus-check'
        document.body.appendChild(frame)
        frame.contentWindow.focus()
    })
    await tick()
    await a.page.evaluate(()=>{
        document.getElementById('focus-check').remove()
        window.focus()
    })
    await a.lift()
    await tick(2)
    stopped(a.state)
    assert.equal(a.state.screen,Pause,'Window blur should pause')
    await tap('row0')
    await a.audioCheck()
    const yaw=a.state.yaw
    await tap('left',44)
    near(Math.cos(a.state.yaw-yaw),0,.025,'Touch left')
    await tap('right',44)
    near(Math.cos(a.state.yaw-yaw),1,.025,'Touch right')
    await tap('pause')
    assert.equal(a.state.screen,Pause)
    await tap('row1')
    assert.equal(a.state.screen,Controls)
    await a.shot('controls')
    await tap('row0')
    assert.equal(a.state.screen,Pause)
    await tap('row2')
    assert.equal(a.state.screen,Settings)
    await a.shot('settings')
    await tap('row0')
    await tap('row1')
    await tap('row2')
    await tick()
    assert.equal(a.state.bufferW,320)
    await tap('row2')
    await tap('row3')
    assert.equal(a.state.screen,Pause)
    await tap('row0')
    const changed=a.state
    assert.notEqual(changed.volume,base.volume)
    assert.notEqual(changed.shake,base.shake)
    await a.boot(true)
    assert.equal(a.state.volume,changed.volume)
    assert.equal(a.state.shake,changed.shake)
    assert.ok(a.state.canContinue)
    await tap('row1')
    assert.equal(a.state.screen,Play)
}

async function walk(a,x,z) {
    const to={x,z}
    if (dist(a.state,to)<.19) return
    await a.press('stick')
    for(let i=0;i<10 && dist(a.state,to)>=.19;i++) {
        const s=a.state
        await a.drag('stick',x-s.x,z-s.z)
        await a.tick(Math.max(1,Math.min(270,Math.round(dist(s,to)*60/3.05))))
        assert.equal(a.state.screen,Play,'Interrupted walking to '+x+', '+z)
        assert.ok(dist(s,a.state)>.01,'Blocked walking to '+x+', '+z)
    }
    await a.lift()
    await a.tick()
    near(dist(a.state,to),0,.21,'Could not reach '+x+', '+z)
}

async function retry(a) {
    const spawn=a.state
    await walk(a,-3,2)
    await walk(a,-3,-7)
    await walk(a,-2,-9)
    for(let i=0;i<7 && a.state.screen===Play;i++) await a.tick(240)
    assert.equal(a.state.screen,Retry,'Expected a deliberate moth defeat')
    await a.shot('retry')
    await a.tap('row0')
    await a.settle()
    assert.equal(a.state.screen,Play)
    assert.equal(a.state.health,3)
    assert.equal(a.state.beacons,spawn.beacons)
    near(dist(spawn,a.state),0,.3,'Retry checkpoint')
}

async function journey(a,greenOnly=false) {
    const lines=fs.readFileSync(path.join(__dirname,'path.txt'),'utf8').trim().split(/\n/)
    await touchStart(a)
    const start=a.state.frame
    let step=0,throws=0
    for(const raw of lines) {
        step++
        const [px,pz,action,u,v]=raw.trim().split(/\s+/)
        const x=Number(px),z=Number(pz)
        assert.ok(Number.isFinite(x+z),'Bad path at '+step)
        if (process.env.TRACE || action==='interact' || action==='throw') console.log('waypoint',step,raw)
        await walk(a,x,z)
        if (action==='throw') {
            assert.equal(a.state.lamp,Hand)
            await aim(a,Number(u),Number(v))
            if (!throws) await a.shot('socket-preview')
            await a.lift()
            await a.tick()
            assert.equal(a.state.lamp,Flying)
            throws++
        } else if (action==='recall') {
            await a.tap('lantern')
            assert.equal(a.state.lamp,Recalling)
        } else if (action==='wait') {
            let n=Math.round(60*Number(u))
            while(n>0){await a.tick(Math.min(n,300));n-=300}
            if (throws===1 && a.state.lamp===Socket) {
                assert.equal(a.state.gates&1,1,'First sluice did not latch')
                await a.shot('first-sluice')
            }
        } else if (action==='interact') {
            const old=a.state
            await a.tap('interact')
            await a.settle()
            assert.ok(a.state.beacons!==old.beacons || a.state.area!==old.area || a.state.screen!==Play,'Interaction did nothing at '+raw)
            if(a.state.area!==old.area) {
                assert.equal(a.state.area,old.area+1)
                assert.equal(a.state.beacons,(1<<a.state.area)-1)
                await a.shot('area-'+a.state.area)
                if(a.state.area===1) {
                    if(greenOnly)return
                    await a.boot(true)
                    assert.ok(a.state.canContinue)
                    await a.tap('row1')
                    await a.settle()
                    assert.equal(a.state.area,1)
                    assert.equal(a.state.beacons,1)
                    await retry(a)
                }
            } else if (a.state.screen===Play) await a.shot('beacon-'+old.area)
        } else if (action) throw new Error('Unknown route command '+raw)
    }
    assert.equal(a.state.beacons,7)
    assert.equal(a.state.screen,8)
    await a.tick(160)
    await a.shot('lights')
    await a.tick(260)
    assert.equal(a.state.screen,Won)
    await a.shot('ending')
    console.log('Finished',step,'waypoints',throws,'throws',a.state.frame-start,'ticks since last boot')
    await a.tap('row0')
    if (a.state.screen===7) await a.tap('row0')
    assert.equal(a.state.screen,Play)
    assert.equal(a.state.area,0)
    assert.equal(a.state.beacons|a.state.gates|a.state.collectibles,0)
}

async function clip(a) {
    const {execFileSync}=require('node:child_process')
    const docs=path.resolve(__dirname,'../docs')
    const frames=path.join(evidence,'pan')
    fs.mkdirSync(docs,{recursive:true})
    fs.mkdirSync(frames,{recursive:true})
    await a.key('Enter')
    await a.settle()
    await a.tick(60)
    const toggle=async key=>{
        await a.page.keyboard.down(key)
        await a.tick(0)
        await a.page.keyboard.up(key)
        await a.tick(0)
    }
    const shot=name=>a.page.screenshot({path:path.join(docs,name+'.png')})
    await toggle('F6')
    const fixed=a.state
    const finished=await shot('web-pixel')
    await toggle('F1')
    assert.equal(a.state.bufferW,desktop.width)
    const raw=await shot('web-raw')
    assert.ok(!raw.equals(finished),'Raw/finished captures match unexpectedly')
    await toggle('F1')
    assert.equal(a.state.bufferW,640)
    await toggle('F2')
    assert.equal(a.state.bufferW,desktop.width)
    await toggle('F2')
    assert.equal(a.state.bufferW,640)
    for (const [key,label] of [['F3','contours'],['F5','highlights'],['F4','snap']]) {
        await toggle(key)
        const alt=await a.page.screenshot({path:path.join(evidence,'without-'+label+'.png')})
        assert.ok(!alt.equals(finished),'No visual change with '+label+' disabled')
        await toggle(key)
    }
    assert.equal(dist(a.state,fixed),0)
    const n=147
    for(let i=0;i<n;i++) {
        if(i===9){ await a.page.keyboard.down('a');await a.page.keyboard.down('w') }
        if(i===36)await a.page.keyboard.up('w')
        if(i===96)await a.page.keyboard.up('a')
        if(i===106)await a.page.keyboard.down('q')
        if(i===107)await a.page.keyboard.up('q')
        await a.tick(2)
        await a.page.screenshot({path:path.join(frames,String(i).padStart(3,'0')+'.png')})
    }
    assert.ok(a.state.x < -9,'Pine pass obstructed')
    near(Math.cos(fixed.yaw-a.state.yaw),0,.025,'Pan camera turn')
    execFileSync('ffmpeg',['-nostdin','-hide_banner','-loglevel','error','-y',
        '-framerate','30','-i',path.join(frames,'%03d.png'),'-frames:v',String(n),
        '-c:v','libx264','-pix_fmt','yuv420p','-crf','12','-movflags','+faststart',
        path.join(docs,'occlusion.mp4')])
}

async function main() {
    fs.mkdirSync(evidence,{recursive:true})
    const cases={
        keyboard:[keyboard],
        porch:[porch],
        live:[live],
        clip:[clip],
        blocked:[blocked,false,true],
        touch:[touch,true],
        green:[a=>journey(a,true),true],
        journey:[journey,true]
    }
    const chosen=process.argv.length>2 ? process.argv.slice(2) : ['live','keyboard','porch','blocked','touch','journey']
    // Keep the Web Audio graph active on headless Macs without an output device.
    const browser=await chromium.launch({args:['--enable-unsafe-swiftshader','--disable-audio-output']})
    console.log('Chromium',browser.version(),url)
    try {
        for(const name of chosen){
            assert.ok(Object.hasOwn(cases,name),'Unknown case '+name)
            await session(browser,name,...cases[name])
        }
    } finally {await browser.close()}
}
main().catch(e=>{console.error(e);process.exitCode=1})
