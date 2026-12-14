// Record real keyboard play from the checked-in solution. No state injection.
'use strict'
const {webkit}=require('playwright')
const fs=require('node:fs/promises')
const path=require('node:path')
const {spawn}=require('node:child_process')
const {once}=require('node:events')
const {serve,keys,parseSolution}=require('../tests/browser.cjs')
const root=path.resolve(__dirname,'..')
async function record(slug,browser) {
    if(!/^[a-z][a-z0-9-]*$/.test(slug))throw Error('Expected a game slug')
    const meta=JSON.parse(await fs.readFile(path.join(root,'games',slug,'meta.json'),'utf8'))
    const server=await serve(path.join(root,'dist',slug,'web'))
    const viewport=meta.renderer==='2.5d'?{width:1280,height:720}:{width:960,height:540}
    const page=await browser.newPage({viewport,hasTouch:meta.controls==='duet' || slug==='floe-post'})
    const out=path.join(root,'build/tutorial')
    await fs.mkdir(out,{recursive:true})
    const ff=spawn('ffmpeg',['-nostdin','-loglevel','error','-y','-f','image2pipe','-framerate','15',
        '-vcodec','png','-i','pipe:0','-an','-vcodec','libx264','-preset','veryfast','-crf','14',
        '-pix_fmt','yuv420p',path.join(out,slug+'.mp4')],{stdio:['pipe','inherit','inherit']})
    const done=once(ff,'close')
    const tick=n=>page.evaluate(n=>{window.arcade.tick(n);return window.arcade.state.screen},n)
    let frames=0, elapsed=0
    async function frame() {
        let png=await page.screenshot()
        if(frames===0||frames===45)await fs.writeFile(path.join(out,slug+(frames?'-action':'')+'.png'),png)
        if(!ff.stdin.write(png))await once(ff.stdin,'drain')
        frames++
    }
    async function advance(n) {
        while(n>0&&frames<172){
            const delta=Math.min(4-elapsed%4,n)
            const screen=await tick(delta)
            if(screen!=='play')return false
            elapsed+=delta;n-=delta
            if(elapsed%4===0)await frame()
        }
        return frames<172
    }
    try{
        await page.goto('http://127.0.0.1:'+server.address().port+'/?test=1')
        await page.waitForFunction(()=>typeof window.arcade?.tick==='function')
        await tick(0)
        await page.keyboard.press('Enter')
        if(await tick(1)!=='play')throw Error('Did not start')
        await frame()
        const rests={'gust-and-gable':14,'floe-post':20,'moss-vault':16,'sprout-cafe':16,'velvet-heist':18}
        for(const {action,ticks} of parseSolution(meta.solution)) {
            const buttons=action==='.'?[]:action.split('+')
            for(const button of buttons)await page.keyboard.down(keys[button])
            if(!await advance(ticks))break
            for(const button of buttons)await page.keyboard.up(keys[button])
            if(!await advance(rests[slug]||1))break
        }
        console.log(slug,frames,'frames')
    }finally{
        ff.stdin.end()
        await page.close()
        server.close()
        const [status]=await done
        if(status!==0)throw Error('Video encoder failed')
    }
}
async function main(){
    const browser=await webkit.launch()
    try {for(const slug of process.argv.slice(2))await record(slug,browser)}
    finally {await browser.close()}
}
main().catch(error=>{console.error(error);process.exitCode=1})
