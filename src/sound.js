// Web Audio only. Engine harmonics, filtered rain and a generative score.
export function sound(){
 let ctx,bus,motor,rain,skid,seq=0,next=0,enabled=true,music=true
 function tone(hz,time,len,gain=.12,type='sine',end=hz){
  if(!ctx)return
  const o=ctx.createOscillator(),v=ctx.createGain()
  o.type=type;o.frequency.setValueAtTime(hz,time);o.frequency.exponentialRampToValueAtTime(end,time+len)
  v.gain.setValueAtTime(.0001,time);v.gain.exponentialRampToValueAtTime(gain,time+.022);v.gain.exponentialRampToValueAtTime(.0001,time+len)
  o.connect(v).connect(bus);o.start(time);o.stop(time+len+.01)
 }
 function start(){
  if(ctx){ctx.resume();return}
  ctx=new AudioContext();bus=ctx.createGain();bus.gain.value=.66;bus.connect(ctx.destination)
  const buf=ctx.createBuffer(1,ctx.sampleRate*3,ctx.sampleRate)
  const a=buf.getChannelData(0);for(let i=0;i<a.length;i++)a[i]=Math.random()*2-1
  function noise(freq,type,volume){
   const o=ctx.createBufferSource(),f=ctx.createBiquadFilter(),g=ctx.createGain()
   f.type=type;f.frequency.value=freq;g.gain.value=volume;o.buffer=buf;o.loop=true;o.connect(f).connect(g).connect(bus);o.start()
   return g
  }
  rain=noise(1250,'lowpass',.069);skid=noise(2410,'bandpass',0)
  motor=[1,2,3,4.04].map((a,i)=>{
   const o=ctx.createOscillator(),g=ctx.createGain(),f=ctx.createBiquadFilter()
   o.type=i?'triangle':'sawtooth';g.gain.value=0;f.frequency.value=270
   o.connect(f).connect(g).connect(bus);o.start();return {o,g,f,a}
  })
 }
 function effect(key){
  if(!ctx)return
  const t=ctx.currentTime
  if(key==='crash')tone(162,t,.34,.38,'triangle',22)
  if(key==='door'){tone(87,t,.19,.39,'triangle',33);tone(120,t+.12,.146,.3,'sine',39)}
  if(key==='step')tone(126,t,.124,.103,'triangle',38)
  if(key==='money')for(const [i,f] of [440,659,880,1318].entries())tone(f,t+i*.102,.78,.12)
  if(key==='ok')tone(640,t,.265,.079,'sine',922)
 }
 function update(speed,gas,drift,on,wet,paused){
  if(!ctx)return
  const t=ctx.currentTime
  bus.gain.setTargetAtTime(enabled?(paused?.18:.64):0,t,.08)
  rain.gain.setTargetAtTime((wet?.103:.016)+speed*.0013,t,.32)
  skid.gain.setTargetAtTime(drift*.17,t,.07)
  const gear=1+Math.floor(speed/12)
  for(const {o,g,a,f} of motor){
   o.frequency.setTargetAtTime(a*(29+speed*6/(.6+gear*.44)+(gas?9:0)),t,.083)
   f.frequency.setTargetAtTime(149+speed*9+(gas?175:0),t,.1)
   g.gain.setTargetAtTime(on?(.079+(gas?.071:.006))/a:0,t,.09)
  }
  if(t>next&&music&&!paused){
   next=t+.222
   const chord=[[55,65.406,82.407,123.47],[43.654,65.406,82.407,110],[49,73.416,98,123.47],[41.203,61.735,82.407,98]][Math.floor(seq/16)%4]
   if(seq%8===0)chord.forEach((f,i)=>tone(f*(i?2:1),t+.04*i,3.2,i?.046:.139,'triangle'))
   if(on&&seq%4===0)tone(122,t,.24,.23,'sine',38)
   if([2,5,8,14].includes(seq%16))tone(chord[(seq*3)%4]*(seq%3?4:8),t,1.69,.039)
   seq++
  }
 }
 return {start,effect,update,mute(){return enabled=!enabled},radio(){return music=!music}}
}
