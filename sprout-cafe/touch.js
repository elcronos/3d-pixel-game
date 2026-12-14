// Install before raylib registers its own legacy touch callbacks. One event
// family owns each contact. Do not capture browser gestures outside the canvas.
function bindArcadeInput(canvas, api) {
  const contacts=new Map();
  let next=1;
  const legacy='ontouchstart' in window;
  const opts={capture:true,passive:false};
  const stop=e=>{if(e.cancelable)e.preventDefault()};
  function cancel(blur=0){
    contacts.clear();
    if(api.ready())api.interrupt(blur);
  }
  function send(kind,key,p,touch){
    if(!api.ready())return;
    if(kind===0){
      if(contacts.has(key))return;
      api.unlock();
      contacts.set(key,next++);
      if(next>0x3fffffff)next=1;
    }
    if(!contacts.has(key) && (touch||kind!==1))return;
    const box=canvas.getBoundingClientRect();
    if(box.width && box.height)api.point(kind,contacts.get(key)||0,
        (p.clientX-box.left)*canvas.width/box.width,
        (p.clientY-box.top)*canvas.height/box.height,touch?1:0);
    if(kind===2){contacts.delete(key);api.recover()}
  }
  if(legacy){
    ['touchstart','touchmove','touchend','touchcancel'].forEach((name,i)=>{
      canvas.addEventListener(name,e=>{
        stop(e);e.stopImmediatePropagation();
        if(i===3){cancel();return}
        for(const t of Array.from(e.changedTouches))send(i,'t'+t.identifier,t,true);
      },opts);
    });
  }
  ['pointerdown','pointermove','pointerup'].forEach((name,i)=>{
    canvas.addEventListener(name,e=>{
      if(legacy&&e.pointerType==='touch')return;
      if(i===0&&e.pointerType==='mouse'&&e.button!==0)return;
      stop(e);
      if(i===0){
        canvas.focus({preventScroll:true});
        try{canvas.setPointerCapture(e.pointerId)}catch(_){}
      }
      send(i,'p'+e.pointerId,e,e.pointerType!=='mouse');
    },opts);
  });
  for(const name of ['pointercancel','lostpointercapture'])canvas.addEventListener(name,e=>{
    if(contacts.has('p'+e.pointerId))cancel();
  });
  canvas.addEventListener('contextmenu',stop);
  canvas.addEventListener('gesturestart',stop,opts);
  window.addEventListener('blur',()=>cancel(1));
  window.addEventListener('pagehide',()=>cancel(1));
  document.addEventListener('visibilitychange',()=>document.hidden?cancel(1):api.recover());
  window.addEventListener('focus',api.recover);
  window.addEventListener('orientationchange',()=>cancel());
  screen.orientation?.addEventListener?.('change',()=>cancel());
  matchMedia('(orientation:portrait)').addEventListener?.('change',()=>cancel());
}
