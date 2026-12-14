// node tests/live.cjs — normal browser time, read-only game snapshots.
'use strict'
const { chromium } = require('playwright')
const assert = require('node:assert/strict')
const http = require('node:http')
const { readFile } = require('node:fs/promises')
const { setTimeout: delay } = require('node:timers/promises')
const path = require('node:path')
const landscape = { width:852, height:393 }
const games = ['floe-post','chime-grove','gust-and-gable']

// Playwright evaluate/waitForFunction can themselves grant user activation.
// Observe startup without a synthetic gesture until real touch unlocks audio.
async function startByTouch(page, cdp) {
    const snapshot = () => ({
        active: navigator.userActivation.hasBeenActive,
        screen: window.arcade?.state?.screen,
        start: window.arcade?.state?.buttons.start,
        audioTime: window.miniaudio?.devices?.find(d =>
            d?.webaudio?.state === 'running')?.webaudio.currentTime
    })
    const observe = async (ready, message) => {
        const end = Date.now()+10000
        do {
            const {result,exceptionDetails} = await cdp.send('Runtime.evaluate',{
                expression:'('+snapshot+')()', userGesture:false, returnByValue:true
            })
            assert.equal(exceptionDetails, undefined)
            if (ready(result.value)) return result.value
            await delay(20)
        } while (Date.now()<end)
        assert.fail(message)
    }
    const title = await observe(s => s.screen === 'title', 'No title screen')
    assert.equal(title.active, false, 'User activation before Start')
    assert.equal(title.audioTime, undefined, 'Audio playing before Start')
    await page.touchscreen.tap(title.start[0], title.start[1])
    const play = await observe(s => s.active && s.audioTime !== undefined, 'Start tap failed to unlock audio')
    await observe(s => s.audioTime > play.audioTime + .04, 'Web Audio clock stalled')
}

async function play(browser, base, slug) {
    const page = await browser.newPage({viewport:landscape, hasTouch:true, isMobile:true, deviceScaleFactor:3})
    const cdp = await page.context().newCDPSession(page)
    const errors = []
    page.on('pageerror', error => errors.push(error.message))
    page.setDefaultTimeout(10000)
    const state = () => page.evaluate(() => window.arcade?.state)
    const wait = predicate => page.waitForFunction(predicate)
    const tap = async (key, dx=0, dy=0) => {
        const [x,y,r] = (await state()).buttons[key]
        await page.touchscreen.tap(x + dx*r*.92, y + dy*r*.92)
    }
    // Start reading before the tap so short effects are caught even on slow frames.
    const tapWithSound = key => Promise.all([
        wait(() => window.miniaudio.devices.some(d =>
            d?.intermediaryBufferView?.some(v => Math.abs(v) > .0001))),
        tap(key)
    ])
    const idle = () => wait(() => {
        const {dx,dy,holdA,holdB} = window.arcade.state
        return !dx && !dy && !holdA && !holdB
    })
    try {
        await page.goto(base + '/' + slug + '/?observe=1')
        await startByTouch(page, cdp)
        assert.equal(await page.evaluate(() => typeof window.arcade.tick), 'undefined')
        await wait(() => window.arcade.state.screen === 'play' && window.arcade.state.ticks > 2)
        if (slug === 'floe-post') {
            await tap('stick', .58, .58)
            await wait(() => window.arcade.state.status.includes('Bag Red'))
            await tapWithSound('a')
            await wait(() => window.arcade.state.status.includes('Bag Empty') &&
                             window.arcade.state.hint.includes('undone'))
        } else if (slug === 'chime-grove') {
            await tap('stick', .58, -.58)
            await wait(() => window.arcade.state.ticks >= 10)
            await tapWithSound('a')
            await wait(() => window.arcade.state.status.includes('Note 1/3'))
            await tap('b')
            await wait(() => window.arcade.state.hint.includes('Watch the order'))
        } else {
            const start = await state()
            assert.equal(start.world, true)
            assert.equal(start.heading, 0)
            // Follow the first sail's approach. Wait for each visible step to
            // settle, including three distinct presses in the same direction.
            let x = start.focusX, y = start.focusY
            for (const [dx,dy] of [[1,0],[1,0],[1,0],[0,-1]]) {
                await tap('stick', dx, dy)
                x += dx
                y += dy
                await page.waitForFunction(([x,y]) =>
                    window.arcade.state.focusX === x && window.arcade.state.focusY === y, [x,y])
            }
            await tapWithSound('a')
            await wait(() => window.arcade.state.status.includes('Seals 1/3'))
            await tap('b')
            await wait(() => window.arcade.state.status.includes('Seals 0/3'))
        }
        await idle()
        const {status,hint,buttons} = await state()
        const [x,y,r] = buttons.stick
        await cdp.send('Input.dispatchTouchEvent', {type:'touchStart', touchPoints:[{x:x+.9*r,y,id:7}]})
        await wait(() => window.arcade.state.dx === 1)
        await page.setViewportSize({width:393, height:852})
        await wait(() => window.arcade.state.portrait)
        const frozen = (await state()).ticks
        await cdp.send('Input.dispatchTouchEvent', {type:'touchEnd', touchPoints:[]})
        await page.evaluate(() => new Promise(resolve => {
            let count = 8
            function frame() { if (--count) requestAnimationFrame(frame); else resolve() }
            requestAnimationFrame(frame)
        }))
        assert.equal((await state()).ticks, frozen, 'Portrait failed to stop play')
        await page.setViewportSize(landscape)
        await page.waitForFunction(n => !window.arcade.state.portrait && window.arcade.state.ticks > n+6, frozen)
        await idle()
        assert.deepEqual(errors, [])
        console.log('PASS', slug, status, hint, '| tap unlocked Web Audio, nonzero PCM (silent output), portrait freeze at', frozen,
                    'ticks, resumed with no held controls')
    } catch (e) {
        console.error(slug, await state().catch(() => null), errors)
        throw e
    } finally { await page.close() }
}

async function main() {
    // Use Chromium's silent output on runners with no active speaker device.
    // The real Web Audio graph must start on a trusted tap and advance its clock.
    const browser = await chromium.launch({args:['--enable-unsafe-swiftshader','--disable-audio-output']})
    const server = http.createServer(async (request, response) => {
        const route = /^\/([a-z-]+)\/(game\.js|game\.wasm|touch\.js)?$/.exec(request.url.split('?')[0])
        if (!route || !games.includes(route[1])) return response.writeHead(404).end()
        const file = route[2] || 'index.html'
        const type = file.endsWith('.js') ? 'text/javascript' : file.endsWith('.wasm') ? 'application/wasm' : 'text/html'
        try {
            const data = await readFile(path.join(__dirname, '..', 'dist', route[1], 'web', file))
            response.writeHead(200, {'Content-Type':type}).end(data)
        } catch { response.writeHead(404).end() }
    })
    try {
        await new Promise((resolve, reject) => server.once('error', reject).listen(0, '127.0.0.1', resolve))
        const url = 'http://127.0.0.1:' + server.address().port
        for (const slug of games) await play(browser, url, slug)
    } finally {
        server.close()
        await browser.close()
    }
}
main().catch(error => { console.error(error); process.exitCode = 1 })
