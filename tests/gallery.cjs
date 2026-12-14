// Run against an HTTP preview or the published GitHub Pages subdirectory.
'use strict'
const {chromium,webkit}=require('playwright')
const assert=require('node:assert/strict')
const fs=require('node:fs/promises')
const path=require('node:path')
const url=process.argv[2] || 'http://127.0.0.1:8787/'
const capture=process.argv.includes('--capture')
const root=path.resolve(__dirname,'..')
const base=new URL(url)
async function inspect(){
    const games=(await fs.readdir(path.join(root,'games'))).sort()
    const browser=await chromium.launch({args:['--enable-unsafe-swiftshader','--disable-audio-output']})
    try {
        const page=await browser.newPage({viewport:{width:1440,height:1000}})
        const errors=[]
        page.on('pageerror',e=>errors.push(e.message))
        page.on('response',r=>{if (r.status()>=400)errors.push(r.url())})
        await page.goto(url)
        await page.waitForFunction(()=>[...document.images].every(i=>i.complete&&i.naturalWidth>0))
        const cards=page.locator('article')
        assert.equal(await cards.count(),games.length)
        assert.deepEqual((await page.locator('a.game').evaluateAll(links=>links.map(a=>a.getAttribute('href').slice(0,-1)))).sort(),games)
        if(capture)await page.screenshot({path:path.join(root,'docs/arcade.png')})
        for (const mode of ['2.5D','Isometric','All']){
            await page.getByRole('button',{name:mode,exact:true}).click()
            const shown=await page.locator('article:visible').evaluateAll(list=>list.map(a=>a.dataset.mode))
            assert.equal(shown.length,mode==='All'?games.length:await page.locator('article[data-mode="'+mode+'"]').count())
            assert.ok(shown.every(m=>mode==='All'||m===mode))
        }
        for(const slug of games){
            const text=await fs.readFile(path.join(root,'briefs',slug+'.txt'),'utf8')
            await page.locator('a[href="prompts/'+slug+'.txt"]').click()
            await page.locator('#brief[open]').waitFor()
            assert.equal(await page.locator('pre').textContent(),text,slug)
            await page.keyboard.press('Escape')
        }
        console.log('PASS',games.length,'original prompts + filters')
        for(const [w,h] of [[390,844],[844,390]]){
            await page.setViewportSize({width:w,height:h})
            assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
            if(capture)await page.screenshot({path:path.join(root,'build/gallery-'+w+'.png')})
        }
        for (const slug of games){
            await page.goto(url)
            const wasm=page.waitForResponse(r=>r.url().endsWith('.wasm')&&r.ok())
            await page.locator('a.game[href="'+slug+'/"]').click()
            await wasm
            await page.waitForFunction(()=>!document.getElementById('loading')&&document.querySelector('canvas')?.width>=320)
            assert.equal(page.url(),new URL(slug+'/',base).href)
            console.log('PASS',slug,await page.title())
        }
        assert.deepEqual(errors,[])
    }finally{await browser.close()}
    // A displayless macOS runner can expose decoded media and captions but
    // freeze WebKit's video clock. Require advancing frames in Chromium.
    for (const engine of [chromium,webkit]){
      const viewer=await engine.launch(engine===chromium?{args:['--disable-audio-output']}:{})
      try{
        const page=await viewer.newPage({viewport:{width:1200,height:770}})
        await page.goto(url)
        await page.locator('#watch').click()
        await page.waitForFunction(()=>{
            const video=document.querySelector('video')
            return video.readyState>=3&&!video.paused&&!video.error
        })
        if(engine===chromium){
            await page.waitForFunction(()=>{
                const video=document.querySelector('video')
                return video.currentTime>.5 && video.getVideoPlaybackQuality().totalVideoFrames>5
            })
            console.log('PASS Chromium video clock and frames')
        }
        await page.locator('video').evaluate(v=>{v.textTracks[0].mode='showing'})
        await page.waitForFunction(()=>document.querySelector('video').textTracks[0].cues?.length>25)
        const info=await page.locator('video').evaluate(v=>[v.duration,v.videoWidth,v.textTracks[0].cues.length])
        assert.equal(info[1],1280)
        assert.ok(info[0]>140)
        await page.locator('#movie .close').click()
        await page.waitForFunction(()=>!document.querySelector('#movie').open&&document.querySelector('video').paused)
        await page.goto(url+'#tutorial')
        await page.reload()
        await page.locator('#movie[open]').waitFor()
        console.log('PASS',engine.name(),'tutorial loaded, captions, close and direct link',info)
      } finally{await viewer.close()}
    }
}
inspect().catch(error=>{console.error(error);process.exitCode=1})
