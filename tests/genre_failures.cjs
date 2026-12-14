// Build the web editions first. Run all nine with node tests/genre_failures.cjs
// or specify game slugs to check a subset. Each test starts on the title,
// loses through ordinary inputs, retries in place and plays through victory.
'use strict'
const assert = require('node:assert/strict')
const fs = require('node:fs/promises')
const path = require('node:path')
const { chromium } = require('playwright')
const { serve, keys, parseSolution } = require('./browser.cjs')

const root = path.resolve(__dirname, '..')
// A separate tap per token. Repeating B and holding B76 are different inputs.
// Each expected reason is visible on the actual Retry screen.
const losses = {
    'ember-vale':   [['.1100', /cursed/i]],
    'comet-rally':  [['A .2400', /Violet took/i]],
    'tide-cup':     [['A .330 A .330 A .330', /crab wins/i]],
    'frostwatch':   [['.2000', /fire out/i], ['R90 .700', /too cold/i]],
    'cloudbound':   [['R1800', /out of lives/i]],
    'velvet-heist': [['R' + 'B'.repeat(12), /caught in moonlight/i]],
    'sprout-cafe':  [['B'.repeat(76), /closed short/i]],
    'moss-vault':   [['DDRRDDDDDULRDU', /no hp/i]],
    'neon-tides':   [['.2400', /too many misses/i]]
}

async function check(browser, slug) {
    const meta = JSON.parse(await fs.readFile(path.join(root, 'games', slug, 'meta.json'), 'utf8'))
    const page = await browser.newPage({ viewport:{ width:1280, height:720 } })
    const errors = []
    page.on('pageerror', e => errors.push(e.message))
    let server, state
    const tick = async n => {
        state = await page.evaluate(count => {
            window.arcade.tick(count)
            return window.arcade.state
        }, n)
        assert.deepEqual(errors, [])
    }
    const press = async (action, ticks=1) => {
        const pressed = action === '.' ? [] : action.split('+')
        for (const key of pressed) await page.keyboard.down(keys[key])
        await tick(ticks)
        for (const key of pressed.reverse()) await page.keyboard.up(keys[key])
    }
    const play = async (sequence, expected) => {
        for (const {action,ticks} of parseSolution(sequence)) {
            await press(action, ticks)
            await tick(1)
            if (state.screen !== 'play') break
        }
        assert.equal(state.screen, expected, slug + ' finished on ' + state.screen + ' with ' + state.hint)
    }
    try {
        server = await serve(path.join(root, 'dist', slug, 'web'))
        await page.goto('http://127.0.0.1:' + server.address().port + '/?test=1')
        await page.waitForFunction(() => typeof window.arcade?.tick === 'function')
        await tick(0)
        assert.equal(state.screen, 'title')
        await press('start')
        assert.equal(state.screen, 'play')
        assert.equal(state.ticks, 0)
        const fresh = state
        for (const [sequence, reason] of losses[slug]) {
            await play(sequence, 'lost')
            assert.match(state.hint, reason)
            assert.ok(state.ticks > 0)
            const lost = state
            await tick(60)
            assert.deepEqual(state, lost, 'Gameplay continued after losing')
            await press('start')
            // Compare all exported fields, including status, hints, input
            // latches, timer, and camera coordinates where available.
            assert.deepEqual(state, fresh, 'Retry did not restore the opening')
            console.log('PASS', slug, 'loss at tick', lost.ticks, 'and fresh retry |', lost.hint)
        }
        await play(meta.solution, 'won')
        console.log('PASS', slug, 'victory after retry in', state.ticks, 'ticks')
    } catch (error) {
        console.error(slug, state, errors)
        throw error
    } finally {
        server?.close()
        await page.close()
    }
}

async function main(slugs) {
    const games = slugs.length ? slugs : Object.keys(losses)
    for (const slug of games) assert.ok(Object.hasOwn(losses, slug), 'Unknown game ' + slug)
    const browser = await chromium.launch({args:['--enable-unsafe-swiftshader','--disable-audio-output']})
    const failures = []
    try {
        console.log('Chromium', browser.version(), 'keyboard loss and recovery')
        for (const slug of games) {
            try { await check(browser, slug) }
            catch (e) { failures.push(e) }
        }
    } finally { await browser.close() }
    if (failures.length) throw new AggregateError(failures, 'Failed retry checks')
}

main(process.argv.slice(2)).catch(error => { console.error(error); process.exitCode = 1 })
