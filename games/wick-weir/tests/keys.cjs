// Desktop WebKit. Run from the project root with node tests/keys.cjs and the
// static preview on port 8765. Only actual keyboard events control the player.
'use strict'
const {webkit}=require('playwright')
const fs=require('node:fs')
const path=require('node:path')
const assert=require('node:assert/strict')
const route=fs.readFileSync(path.join(__dirname,'path.txt'),'utf8').trim().split(/\r?\n/)
const headings=['d','ds','s','as','a','aw','w','dw']
const step=3.05/60
const length=Math.hypot

async function play(){
    const browser=await webkit.launch()
    console.log('Desktop WebKit',browser.version())
    const page=await browser.newPage({viewport:{width:960,height:540}})
    const errors=[]
    page.on('pageerror',e=>{if(!errors.includes(e.message)) errors.push(e.message)})
    let s,index=0,throws=0,held=''
    async function tick(n=1) {
        s=await page.evaluate(n=>{
            window.__GAME__.tick(n)
            return window.__GAME__.state
        },n)
        assert.deepEqual(errors,[])
    }
    async function steer(keys) {
        for(const k of held)if(!keys.includes(k))await page.keyboard.up(k)
        for(const k of keys)if(!held.includes(k))await page.keyboard.down(k)
        held=keys
    }
    async function press(k){
        await steer('')
        await page.keyboard.down(k)
        await tick()
        await page.keyboard.up(k)
    }
    function heading(dx,dz){
        return (Math.atan2(dz,dx)+s.yaw)*4/Math.PI+8
    }
    // Keep to the path by splitting a short stride across its two nearest
    // 45-degree headings, re-evaluating from the observed position each time.
    async function walk(x,z){
        for(let i=0;i<30;i++){
            const dx=x-s.x,dz=z-s.z,d=length(dx,dz)
            if(d<.16)return
            const h=heading(dx,dz),lower=Math.floor(h),a=(h-lower)*Math.PI/4
            const ticks=Math.min(1.8,d)/step*Math.SQRT2
            const first=Math.round(ticks*Math.sin(Math.PI/4-a))
            const second=Math.round(ticks*Math.sin(a))
            if(first){await steer(headings[lower%8]);await tick(first)}
            if(second){await steer(headings[(lower+1)%8]);await tick(second)}
            assert.equal(s.screen,1,'Play interrupted')
        }
        throw new Error('Cannot reach waypoint')
    }
    try{
        await page.goto('http://127.0.0.1:8765/?test=1')
        await page.waitForFunction(()=>typeof window.__GAME__?.tick==='function')
        await tick()
        assert.equal(s.screen,0)
        await press('Enter')
        assert.equal(s.screen,1)
        for(const line of route){
            index++
            if(process.env.TRACE)console.log(index,line)
            const [x,z,action,u,v]=line.split(/\s+/)
            if(s.transition>0)await tick(Math.ceil(s.transition*60)+1)
            await walk(+x,+z)
            if(action==='throw'){
                assert.equal(s.lamp,0)
                await steer(headings[Math.round(heading(+u,+v))%8])
                await tick()
                await press('j')
                assert.equal(s.lamp,1)
                throws++
            }else if(action==='recall'){
                await press('j')
                assert.equal(s.lamp,4)
            }else if(action==='wait'){
                await steer('')
                await tick(Math.round(60*Number(u)))
            }else if(action==='interact'){
                const old=s
                await press('e')
                assert.ok(s.area!==old.area||s.beacons!==old.beacons||s.screen===8)
                console.log('Interaction',index,'area',s.area,'beacons',s.beacons,'frame',s.frame)
            }else assert.equal(action,undefined)
        }
        assert.equal(s.screen,8)
        assert.equal(s.beacons,7)
        assert.equal(s.collectibles,0)
        const finish=s.frame
        await tick(200)
        await tick(200)
        assert.equal(s.screen,5)
        await press('Enter')
        assert.equal(s.screen,1)
        assert.equal(s.area|s.collectibles|s.beacons|s.gates,0)
        console.log('PASS keyboard-only campaign and Play Again:',index,'waypoints,',throws,'throws,',finish,'fixed ticks')
    }catch(e){
        console.error('Waypoint',index,route[index-1],s)
        throw e
    }finally{await browser.close()}
}
play().catch(e=>{console.error(e);process.exitCode=1})
