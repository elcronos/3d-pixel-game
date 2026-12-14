// node tests/browser.cjs <slug> after building the cartridge for the web.
// Only the clock is driven directly. The game receives browser input events.
'use strict'
const assert = require('node:assert/strict')
const fs = require('node:fs/promises')
const http = require('node:http')
const path = require('node:path')
const { chromium, webkit } = require('playwright')

const root = path.resolve(__dirname, '..')
const landscape = { width: 852, height: 393 }
const portrait = { width: 393, height: 852 }
// Four buttons point along the projected board axes.
const diamond = { R:[1,1], L:[-1,-1], U:[1,-1], D:[-1,1] }
const vectors = { R: [1,0], L: [-1,0], U: [0,-1], D: [0,1] }
const keys = { R:'d', L:'a', U:'w', D:'s', A:'Space', B:'e', start:'Enter', pause:'Escape' }

// Match iso::playback in lib/iso/kit.hpp, including the neutral tick after a wait.
function parseSolution(solution) {
    const text = solution.replace(/\s+/g, '')
    assert.match(text, /^(?:(?:[UDLR](?:\+[AB])?|[AB.])\d*)+$/, 'Malformed solution in meta.json')
    return Array.from(text.matchAll(/([UDLR](?:\+[AB])?|[AB.])(\d*)/g), ([,action,duration]) => {
        const ticks = Math.max(1, Number(duration))
        assert.ok(ticks <= 72000, 'Command exceeds cartridge clock limit')
        return { action, ticks }
    })
}

async function serve(folder) {
    const types = { '.html':'text/html', '.js':'text/javascript', '.wasm':'application/wasm',
                    '.css':'text/css', '.png':'image/png' }
    await fs.access(path.join(folder, 'index.html'))
    const server = http.createServer(async (request, response) => {
        try {
            const route = new URL(request.url, 'http://localhost').pathname
            const file = path.resolve(folder, route === '/' ? 'index.html' : '.' + decodeURIComponent(route))
            if (!file.startsWith(folder + path.sep)) throw Error('Bad path')
            const data = await fs.readFile(file)
            response.writeHead(200, { 'Content-Type':types[path.extname(file)] || 'application/octet-stream' })
            response.end(data)
        } catch {
            response.writeHead(404).end()
        }
    })
    return new Promise((resolve, reject) => {
        server.once('error', reject)
        server.listen(0, '127.0.0.1', () => resolve(server))
    })
}

async function touchControls(page, getState) {
    const cdp = await page.context().newCDPSession(page)
    const held = new Map()
    const send = (type, touchPoints) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints })
    return {
        async down(action, id=1) {
            const {world} = getState()
            const direction = (world ? vectors : diamond)[action]
            const key = direction ? 'stick' : action.toLowerCase()
            const [x,y,r] = getState().buttons[key]
            const [dx,dy] = direction || [0,0]
            assert.ok(r > 0 && x >= r && y >= r && x+r <= landscape.width && y+r <= landscape.height,
                      'Off-screen control ' + key + ' at ' + [x,y,r])
            assert.ok(!held.has(id), 'Finger already down')
            const reach = world ? .95 : .53
            held.set(id, { id, x:x+dx*r*reach, y:y+dy*r*reach, radiusX:4, radiusY:4, force:.8 })
            await send('touchStart', [...held.values()])
        },
        async up(action, id=1) {
            const point = held.get(id)
            assert.ok(point, 'Finger already lifted')
            held.delete(id)
            // An empty CDP end releases every finger. Name only the departing contact.
            await send('touchEnd', held.size ? [point] : [])
        },
        async cancel() {
            held.clear()
            await send('touchCancel', [])
        }
    }
}

async function checkInterruptions({ input, tick, page, shot, press }) {
    const held = (s, dx, a, b) => assert.deepEqual(
        [s.dx, s.dy, s.holdA, s.holdB], [dx, 0, a, b], 'Unexpected contact state')
    const duet = (await tick(0)).duet
    if (duet) {
        await input.down('A')
        await input.down('B',2)
        held(await tick(),0,true,true)
        await input.up('B',2)
        held(await tick(),0,true,false)
    } else {
        await input.down('R')
        await input.down('A', 2)
        held(await tick(), 1, true, false)
        await input.up('A', 2)
        held(await tick(), 1, false, false)
        await input.down('B', 2)
        held(await tick(), 1, false, true)
        await input.up('R')
        held(await tick(), 0, false, true)
        await input.cancel()
        held(await tick(), 0, false, false)

        await input.down('L')
        await input.down('A', 2)
        held(await tick(), -1, true, false)
    }
    await page.setViewportSize(portrait)
    const turned = await tick(0)
    assert.ok(turned.portrait, 'Missing portrait prompt')
    await shot('portrait')
    await input.cancel()
    assert.equal((await tick(15)).ticks, turned.ticks, 'Game advanced in portrait')
    await page.setViewportSize(landscape)
    const restored = await tick(0)
    assert.ok(!restored.portrait, 'Still in portrait')
    held(restored, 0, false, false)
    if (restored.screen === 'play') await press('pause')
    assert.equal((await tick()).screen, 'pause')
    await press('restart')
    const fresh = await tick(0)
    assert.equal(fresh.screen, 'play')
    assert.equal(fresh.ticks, 0)
}

async function run(engine, url, slug, proof, output) {
    const phone = engine === chromium
    const browser = await engine.launch(phone ? { args:['--enable-unsafe-swiftshader'] } : {})
    const tag = phone ? 'chromium-touch' : 'webkit-keyboard'
    const viewport = phone ? landscape : { width:960, height:540 }
    const density = phone ? 3 : 1
    let page, state, command = 0
    const errors = []
    const shot = name => page.screenshot({ path:path.join(output, tag + '-' + name + '.png') })
    async function tick(n=1) {
        state = await page.evaluate(frames => {
            window.arcade.tick(frames)
            return window.arcade.state
        }, n)
        assert.deepEqual(errors, [])
        return state
    }
    try {
        page = await browser.newPage({ viewport, isMobile:phone, hasTouch:phone, deviceScaleFactor:density })
        page.on('pageerror', e => errors.push(e.message))
        page.on('request', request => {
            const u = new URL(request.url())
            if (/^https?:$/.test(u.protocol) && u.origin !== url.origin) errors.push('External request ' + u)
        })
        await page.goto(url.href)
        await page.waitForFunction(() => typeof window.arcade?.tick === 'function')
        assert.equal((await tick(0)).screen, 'title')
        const size = await page.locator('#canvas').evaluate(c => [c.width, c.height])
        assert.deepEqual(size, [viewport.width*density, viewport.height*density], 'Framebuffer mismatch')
        await shot('title')
        const input = phone ? await touchControls(page, () => state) : {
            down: action => page.keyboard.down(keys[action]),
            up: action => page.keyboard.up(keys[action])
        }
        async function press(action, ticks=1) {
            const buttons = action === '.' ? [] : action.split('+')
            for (let i=0; i<buttons.length; i++) await input.down(buttons[i],i+1)
            await tick(ticks)
            for (let i=buttons.length-1; i>=0; --i) await input.up(buttons[i],i+1)
        }
        await press('start')
        assert.equal(state.screen, 'play')
        await shot('opening')
        if (phone) await checkInterruptions({ input, tick, page, shot, press })
        await press('pause')
        assert.equal(state.screen, 'pause')
        const paused = state.ticks
        assert.equal((await tick(12)).ticks, paused)
        await press('start')
        assert.equal(state.screen, 'play')
        assert.equal(state.ticks, 0, 'Start or resume advanced the proof')
        if (slug === 'chime-grove') {
            await tick(9000)
            assert.equal(state.screen, 'lost', 'Letting the song expire should cost all blooms')
            await shot('timeout')
            await press('start')
            assert.equal(state.screen, 'play', 'Retry did not return to the grove')
            assert.equal(state.ticks, 0, 'Retry did not reset time')
            console.log('PASS', tag, 'timeout and retry')
        }

        for (const {action,ticks} of proof) {
            command++
            await press(action, ticks)
            await tick() // Exactly one neutral tick before the next command.
            if (state.screen === 'won') break
            assert.equal(state.screen, 'play', 'Unexpected end on ' + action + ticks)
            if (command === Math.ceil(proof.length/2)) await shot('midpoint')
        }
        assert.equal(state.screen, 'won', 'Proof exhausted without victory')
        const elapsed = state.ticks
        await shot('won')
        await press('start')
        assert.equal(state.screen, 'play', 'Play Again failed')
        assert.equal(state.ticks, 0, 'Play Again did not reset time')
        await shot('again')
        // A press latch can hide a blocked held key for exactly one tick.
        // Start a fresh hold immediately after Play Again, with no idle frame.
        if (!phone) {
            await input.down('R')
            assert.equal((await tick()).dx, 1, 'First movement press was missed')
            assert.equal((await tick(2)).dx, 1, 'First movement key did not sustain')
            await input.up('R')
            assert.equal((await tick()).dx, 0, 'Movement continued after key release')
        }
        console.log('PASS', tag, browser.version(), command, 'commands,', elapsed, 'ticks, win and play again')
    } catch (error) {
        if (page) await shot('failure').catch(() => {})
        console.error(tag, 'failed at command', command, state, errors)
        throw error
    } finally {
        await browser.close()
    }
}

async function main(slug) {
    assert.ok(slug && /^[a-z0-9][a-z0-9-]*$/.test(slug), 'Usage: node tests/browser.cjs <slug>')
    const meta = JSON.parse(await fs.readFile(path.join(root, 'games', slug, 'meta.json'), 'utf8'))
    const proof = parseSolution(meta.solution)
    const output = path.join(root, 'build', slug, 'qa')
    await fs.mkdir(output, { recursive:true })
    const server = await serve(path.join(root, 'dist', slug, 'web'))
    try {
        const url = new URL('http://127.0.0.1:' + server.address().port + '/?test=1')
        const failures = []
        for (const engine of [webkit, chromium]) {
            try { await run(engine, url, slug, proof, output) }
            catch (error) { failures.push(error) }
        }
        if (failures.length) throw new AggregateError(failures, 'Browser replay failed')
        console.log('Screenshots in', output)
    } finally {
        server.close()
    }
}
module.exports = {parseSolution, serve, keys}
if (require.main === module) main(process.argv[2]).catch(error => { console.error(error); process.exitCode = 1 })
