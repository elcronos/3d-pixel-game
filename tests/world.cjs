// node tests/world.cjs [slug] [--clip] after building the 2.5D web target.
// Replay turns at a controlled clock. No test writes game or camera state.
'use strict'
const assert = require('node:assert/strict')
const fs = require('node:fs/promises')
const path = require('node:path')
const http = require('node:http')
const { execFileSync } = require('node:child_process')
const { chromium, webkit } = require('playwright')

const root = path.resolve(__dirname, '..')
const slug = process.argv.slice(2).find(x => !x.startsWith('--')) || 'gust-and-gable'
assert.match(slug, /^[a-z0-9][a-z0-9-]*$/)
const output = path.join(root, 'build', slug, 'qa')
const radians = (from, to) => Math.atan2(Math.sin(to-from), Math.cos(to-from))

// Compare rendered pixels, not compressed PNG bytes or state flags. Read a
// nearest-neighbor grid to leave animation and minor GPU differences room.
async function changed(page, before, after) {
    return page.evaluate(async frames => {
        const canvas = document.createElement('canvas')
        canvas.width = 640
        canvas.height = 360
        const ctx = canvas.getContext('2d')
        ctx.imageSmoothingEnabled = false
        const [a,b] = await Promise.all(frames.map(async source => {
            const image = new Image()
            image.src = 'data:image/png;base64,' + source
            await image.decode()
            ctx.drawImage(image, 0, 0, canvas.width, canvas.height)
            return ctx.getImageData(0,0,canvas.width,canvas.height).data
        }))
        let different = 0
        for (let i=0; i<a.length; i+=4) {
            if (Math.abs(a[i]-b[i])+Math.abs(a[i+1]-b[i+1])+Math.abs(a[i+2]-b[i+2])>30)
                different++
        }
        return different / (canvas.width * canvas.height)
    }, [before.toString('base64'),after.toString('base64')])
}

async function test(engine, url) {
    const phone = engine === chromium
    const tag = phone ? 'chrome-world' : 'webkit-world'
    const video = !phone && process.argv.includes('--clip')
    const viewport = phone ? { width:852, height:393 } : { width:1280, height:720 }
    const browser = await engine.launch(phone ? {args:['--enable-unsafe-swiftshader']} : {})
    let page, state
    const errors = []
    const frames = []
    const shot = name => page.screenshot({path:path.join(output,tag+'-'+name+'.png')})
    const tick = async (n=0) => {
        state = await page.evaluate(n => {
            window.arcade.tick(n)
            return window.arcade.state
        }, n)
        assert.deepEqual(errors,[])
        return state
    }
    const key = async code => {
        await page.keyboard.press(code)
        await tick()
    }
    try {
        page = await browser.newPage({viewport,deviceScaleFactor:phone?3:1,isMobile:phone,hasTouch:phone})
        page.on('pageerror',e=>errors.push(e.message))
        page.on('console',msg=>{
            if (/GL_INVALID|INVALID_(OPERATION|ENUM|VALUE)|failed to compile shader/i.test(msg.text()))
                errors.push(msg.text())
        })
        await page.goto(url)
        await page.waitForFunction(()=>typeof window.arcade?.tick==='function')
        await tick()
        assert.equal(state.world,true,'Expected a 2.5D game')
        assert.equal(state.screen,'title')
        const cdp = phone ? await page.context().newCDPSession(page) : null
        const down = async (name,code) => {
            if (!phone) return page.keyboard.down(code)
            const [cx,y,r] = state.buttons[name]
            const x = name==='stick' ? cx+.95*r : cx
            assert.ok(cx>=r && y>=r && cx+r<=viewport.width && y+r<=viewport.height, 'Offscreen '+name)
            await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x,y,id:7,force:.8}]})
        }
        const up = async code => phone
            ? cdp.send('Input.dispatchTouchEvent',{type:'touchEnd', touchPoints:[]})
            : page.keyboard.up(code)
        const press = async (name,code) => {
            await down(name,code)
            await tick()
            await up(code)
            await tick()
        }
        await press('start','Enter')
        assert.equal(state.screen,'play')
        assert.equal(state.buffer,640)
        assert.equal(state.heading,0)
        const hud = await shot('controls')
        if (!phone) await key('F6')
        const first = await shot('heading-0')
        if (!phone) {
            assert.equal(state.hidden,true)
            assert.ok(await changed(page,hud,first)>.005, 'F6 did not hide the HUD')
            await key('F1')
            assert.ok(state.raw && state.buffer>640, 'Missing display-resolution pass')
            assert.ok(await changed(page,first,await shot('raw'))>.005,'Raw view unchanged')
            await key('F1')
            assert.equal(state.raw,false)
            await key('F3')
            assert.equal(state.outlines,false)
            assert.ok(await changed(page,first,await shot('no-outlines'))>.0001,'Outlines had no effect')
            await key('F3')
            assert.equal(state.outlines,true)
            await key('F4')
            assert.equal(state.snap,false)
            await key('F4')
            assert.equal(state.snap,true)
        }
        const start = state
        let previous = first
        const advance = async n => {
            if (!video) return tick(n)
            for (let i=0;i<n;i+=2) {
                await tick(2)
                frames.push(await page.screenshot())
            }
        }
        for (let i=1; i<=4; i++) {
            if (video) await advance(40)
            const from = state.yaw
            await press('right','r')
            await advance(10)
            const half = Math.abs(radians(from,state.yaw))
            assert.ok(half>.1 && half<1.5,'Expected a smooth intermediate view')
            await advance(10)
            assert.equal(state.heading,i%4)
            assert.ok(Math.abs(radians(start.yaw+i*Math.PI/2,state.yaw))<.002, 'Incorrect camera angle')
            const current = await shot(i===4 ? 'return' : 'heading-'+i)
            assert.ok(await changed(page,previous,current)>.05,'Turning did not change the rendered scene')
            previous = current
        }
        assert.deepEqual([state.focusX,state.focusY],[start.focusX,start.focusY],'A turn moved the player')
        const drift = await changed(page,first,previous)
        assert.ok(drift<.25,'World did not return to the initial framing. Changed fraction '+drift)
        if (video) {
            await advance(40)
            execFileSync('ffmpeg',['-nostdin','-v','error','-y','-framerate','30','-f','image2pipe',
                '-vcodec','png','-i','pipe:0','-an','-c:v','libx264','-preset','fast','-crf','16',
                '-pix_fmt','yuv420p','-movflags','+faststart',path.join(output,'rotation.mp4')],
                {input:Buffer.concat(frames)})
        }
        await press('left','q')
        assert.equal((await tick(20)).heading,3)
        await press('right','r')
        assert.equal((await tick(20)).heading,0)
        await press('right','r')
        await tick(20)
        await down('stick','ArrowRight')
        await tick(2)
        assert.deepEqual([state.dx,state.dy],[0,-1],'Right did not map to north after rotation')
        await up('ArrowRight')
        await tick(2)
        assert.deepEqual([state.dx,state.dy],[0,0],'Movement continued after release')
        if (!phone) {
            await key('F6')
            assert.equal(state.hidden,false)
            await page.setViewportSize({width:480,height:270})
            assert.equal((await tick()).buffer,320,'Missing small-window fallback')
            await shot('compact')
            await page.setViewportSize(viewport)
            assert.equal((await tick()).buffer,640,'Scene did not recover its full resolution')
        }
        console.log('PASS',tag,browser.version(),'full turn, reverse, camera-relative input,',
                    (100*(1-drift)).toFixed(2)+'% return agreement',video?'+ rotation.mp4':'')
    } catch (error) {
        if (page) await shot('failure').catch(()=>{})
        console.error(tag,state,errors)
        throw error
    } finally { await browser.close() }
}

async function main() {
    const folder = path.join(root,'dist',slug,'web')
    await fs.access(path.join(folder,'index.html'))
    await fs.mkdir(output,{recursive:true})
    const types = {'.html':'text/html','.js':'text/javascript','.wasm':'application/wasm'}
    const server = http.createServer(async (req,res)=>{
        const name = new URL(req.url,'http://localhost').pathname.slice(1) || 'index.html'
        const type = types[path.extname(name)]
        if (!type || path.basename(name)!==name) return res.writeHead(404).end()
        try {
            const data = await fs.readFile(path.join(folder,name))
            res.writeHead(200,{'Content-Type':type}).end(data)
        } catch { res.writeHead(404).end() }
    })
    try {
        await new Promise((ok,fail)=>server.once('error',fail).listen(0,'127.0.0.1',ok))
        const url = 'http://127.0.0.1:'+server.address().port+'/?test=1'
        for (const browser of [chromium,webkit]) await test(browser,url)
    } finally { server.close() }
}
main().catch(e=>{ console.error(e); process.exitCode=1 })
