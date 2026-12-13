import test from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {streets,blocked,route} from '../src/layout.js'
import {chapters,rolls,deliveries} from '../src/story.js'
import {drive,spawn,exitPosition} from '../src/drive.js'
const map=streets(JSON.parse(readFileSync('assets/euljiro.json')))
const steps=chapters.flatMap(c=>c.steps).map(o=>[o[1],o[2]])
test('All objectives and rolls can be reached without entering a facade',()=>{
 for(const [x,z] of [...steps,...rolls,...deliveries])assert.ok(!blocked(map,x,z,.6),x+','+z)
})
test('Navigation between missions stays on connected streets',()=>{
 for(const [x,z] of [...steps,...rolls,...deliveries]){
  for(const [u,v] of [...steps,...rolls,...deliveries]){
   const r=route(map,x,z,u,v)
   for(let i=1;i<r.length;i++){
    const [a,b]=r[i-1],[c,d]=r[i]
    assert.ok(a===c||b===d)
    for(let k=0;k<1;k+=.03)assert.ok(!blocked(map,a+(c-a)*k,b+(d-b)*k,.28),JSON.stringify(r))
   }
  }
 }
})
function run(car,input,seconds){
 for(let i=0;i<seconds*100;i++)drive(map,car,{turn:0,forward:0,back:0,...input},.01,[],0)
}
test('Accelerate toward first objective, brake, exit',()=>{
 const c=spawn();run(c,{forward:1},3.0);run(c,{brake:1},2.3)
 assert.ok(Math.abs(c.z+31)<11);assert.equal(c.speed,0)
 const p=exitPosition(map,c);assert.ok(!blocked(map,p.x,p.z,.5))
})
test('Buildings stop the coupe at speed and boost recovers',()=>{
 const c=spawn();c.yaw=-Math.PI/2
 run(c,{forward:1,boost:true},2)
 assert.ok(c.x<11);assert.ok(c.energy<1)
 run(c,{brake:true},10);assert.equal(c.energy,1)
})
test('Positive steering turns left and reverse stays bounded',()=>{
 const c=spawn()
 run(c,{forward:1,turn:1},.84);assert.ok(c.x<5.73&&c.yaw>0)
 run(c,{back:1},3);assert.ok(c.speed>=-10)
})
